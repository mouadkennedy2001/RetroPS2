#!/usr/bin/env node
// AgentMail tool for the RetroPS2 agent.
// Creates or reuses an agent inbox, sends email, and answers incoming mail
// received over the API-key-authenticated AgentMail WebSocket.
import { dirname, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import dotenv from "dotenv";
import { AgentMailClient } from "agentmail";

const scriptDir = dirname(fileURLToPath(import.meta.url));
// The project keeps one .env at the repository root.
dotenv.config({ path: resolve(scriptDir, "../../.env"), quiet: true });

const INBOX_CLIENT_ID = "retrops2-agent-inbox-v1";
const INBOX_DISPLAY_NAME = "RetroPS2 Agent";
const DEFAULT_SUBJECT = "Hello from the RetroPS2 agent";
const DEFAULT_TEXT = "This is a message from the RetroPS2 agent.";
const DEFAULT_REPLY_TEXT = "The RetroPS2 agent received your message and will follow up.";

function usage() {
  console.log(`Usage: node retrops2-agentmail.mjs <command> [options]

Commands:
  inbox                         Create or reuse the RetroPS2 agent inbox
  send --to <email> [--subject <s>] [--text <t>]
                                Send an email from the agent inbox
  listen                        Reply to every incoming email over WebSocket
  run [--to <email>] [--timeout <seconds>]
                                Send a test email, wait for it over WebSocket,
                                and reply to it (defaults to sending to itself)

Options:
  --inbox <inbox_id>            Use an existing inbox (or set AGENTMAIL_INBOX_ID)
  -h, --help                    Show this help

Requires AGENTMAIL_API_KEY in the environment or in the project-root .env file.`);
}

function parseArgs(argv) {
  const flags = {};
  const positionals = [];
  for (let i = 0; i < argv.length; i += 1) {
    const arg = argv[i];
    if (arg === "-h" || arg === "--help") {
      flags.help = true;
      continue;
    }
    if (arg.startsWith("--")) {
      const eq = arg.indexOf("=");
      if (eq !== -1) {
        flags[arg.slice(2, eq)] = arg.slice(eq + 1);
        continue;
      }
      const name = arg.slice(2);
      const next = argv[i + 1];
      if (next === undefined || next.startsWith("--")) {
        flags[name] = true;
        continue;
      }
      flags[name] = next;
      i += 1;
      continue;
    }
    positionals.push(arg);
  }
  return { command: positionals[0] ?? "run", flags };
}

function createClient() {
  const apiKey = (process.env.AGENTMAIL_API_KEY ?? "").trim();
  if (!apiKey) {
    throw new Error("AGENTMAIL_API_KEY is not set. Set it in the environment or in .env at the project root.");
  }
  return new AgentMailClient({ apiKey });
}

async function ensureInbox(client, requestedId) {
  if (requestedId) return client.inboxes.get(requestedId);
  const listed = await client.inboxes.list();
  const existing =
    listed.inboxes.find((inbox) => inbox.clientId === INBOX_CLIENT_ID) ??
    listed.inboxes.find((inbox) => inbox.displayName === INBOX_DISPLAY_NAME);
  if (existing) return existing;
  try {
    return await client.inboxes.create({ clientId: INBOX_CLIENT_ID, displayName: INBOX_DISPLAY_NAME });
  } catch (error) {
    if (error?.statusCode === 403 && listed.inboxes.length > 0) {
      const fallback = listed.inboxes[0];
      console.warn(`Inbox creation is not permitted for this API key; reusing existing inbox ${fallback.email}.`);
      return fallback;
    }
    throw error;
  }
}

function addressOf(value) {
  if (!value) return "";
  const match = /<([^>]+)>/.exec(value);
  return (match ? match[1] : value).trim().toLowerCase();
}

function escapeHtml(value) {
  return value.replace(/[&<>"']/g, (ch) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" })[ch]);
}

function errorMessage(error) {
  const detail = error?.body?.message ?? error?.message ?? String(error);
  return error?.statusCode ? `${error.statusCode}: ${detail}` : detail;
}

function replyBody(message) {
  const about = message.subject ? `"${message.subject}"` : "your message";
  return {
    text: `Hello,\n\n${DEFAULT_REPLY_TEXT} (Re: ${about})\n`,
    html: `<p>Hello,</p><p>${escapeHtml(DEFAULT_REPLY_TEXT)} (Re: ${escapeHtml(about)})</p>`,
  };
}

async function replyToMessage(client, inboxId, message) {
  const body = replyBody(message);
  await client.inboxes.messages.reply(inboxId, message.messageId, body);
  try {
    await client.inboxes.messages.update(inboxId, message.messageId, {
      addLabels: ["replied"],
      removeLabels: ["unreplied"],
    });
  } catch (error) {
    console.warn(`Warning: could not update labels on ${message.messageId}: ${errorMessage(error)}`);
  }
}

function timeoutAfter(ms, message) {
  return new Promise((_, reject) => {
    const timer = setTimeout(() => reject(new Error(message)), ms);
    timer.unref?.();
  });
}

async function openInboxSocket(client, inboxId, onReceived) {
  const socket = await client.websockets.connect();
  let onSubscribed;
  const subscribed = new Promise((resolveSubscribed) => {
    onSubscribed = resolveSubscribed;
  });

  socket.on("message", (event) => {
    if (event.type === "subscribed") {
      console.log(`WebSocket subscribed to ${event.inboxIds.join(", ")}`);
      onSubscribed(event);
      return;
    }
    if (event.type === "event" && event.eventType === "message.received") {
      Promise.resolve(onReceived(event)).catch((error) => {
        console.error(`Failed to handle incoming message: ${errorMessage(error)}`);
      });
      return;
    }
    if (event.type === "error") {
      console.error(`WebSocket error event: ${event.message ?? event.error ?? "unknown"}`);
    }
  });
  socket.on("error", (error) => {
    console.error(`WebSocket error: ${error?.message ?? error}`);
  });
  socket.on("close", (event) => {
    console.warn(`WebSocket closed (code ${event?.code ?? "unknown"})`);
  });

  await socket.waitForOpen();
  socket.sendSubscribe({
    type: "subscribe",
    inboxIds: [inboxId],
    eventTypes: ["message.received"],
  });
  await Promise.race([subscribed, timeoutAfter(15000, "Timed out waiting for the WebSocket subscription")]);
  return socket;
}

async function resolveInbox(client, flags) {
  return ensureInbox(client, typeof flags.inbox === "string" ? flags.inbox : process.env.AGENTMAIL_INBOX_ID);
}

async function commandInbox(client, flags) {
  const inbox = await resolveInbox(client, flags);
  console.log(JSON.stringify({ inboxId: inbox.inboxId, email: inbox.email, displayName: inbox.displayName }, null, 2));
  return 0;
}

async function commandSend(client, flags) {
  const inbox = await resolveInbox(client, flags);
  const to = typeof flags.to === "string" ? flags.to : null;
  if (!to) throw new Error("Missing --to <email> for the send command.");
  const subject = typeof flags.subject === "string" ? flags.subject : DEFAULT_SUBJECT;
  const text = typeof flags.text === "string" ? flags.text : DEFAULT_TEXT;
  const sent = await client.inboxes.messages.send(inbox.inboxId, {
    to,
    subject,
    text,
    html: `<p>${escapeHtml(text)}</p>`,
  });
  console.log(
    JSON.stringify(
      { inboxId: inbox.inboxId, from: inbox.email, to, messageId: sent.messageId, threadId: sent.threadId },
      null,
      2,
    ),
  );
  return 0;
}

async function commandListen(client, flags) {
  const inbox = await resolveInbox(client, flags);
  const ownAddress = addressOf(inbox.email);
  const seen = new Set();
  console.log(`Listening for mail on ${inbox.email} (${inbox.inboxId})...`);
  const socket = await openInboxSocket(client, inbox.inboxId, async (event) => {
    const message = event.message;
    if (!message || seen.has(message.messageId)) return;
    seen.add(message.messageId);
    if (addressOf(message.from) === ownAddress) return; // Never reply to our own inbox.
    console.log(`Received ${message.messageId} from ${message.from}: ${message.subject ?? "(no subject)"}`);
    await replyToMessage(client, inbox.inboxId, message);
    console.log(`Replied to ${message.messageId}`);
  });
  await new Promise((resolveDone) => {
    const stop = () => {
      socket.close();
      resolveDone();
    };
    process.once("SIGINT", stop);
    process.once("SIGTERM", stop);
  });
  console.log("Listener stopped.");
  return 0;
}

async function commandRun(client, flags) {
  const inbox = await resolveInbox(client, flags);
  const to = typeof flags.to === "string" ? flags.to : inbox.email;
  const subject = typeof flags.subject === "string" ? flags.subject : "RetroPS2 agent test";
  const text =
    typeof flags.text === "string"
      ? flags.text
      : `Hello,\n\nThis is a connectivity test from the RetroPS2 agent inbox ${inbox.email}.`;
  const requestedTimeout = Number(flags.timeout);
  const timeoutSeconds = Number.isFinite(requestedTimeout) && requestedTimeout > 0 ? requestedTimeout : 30;

  let onReceived;
  const received = new Promise((resolveReceived) => {
    onReceived = resolveReceived;
  });
  const socket = await openInboxSocket(client, inbox.inboxId, (event) => {
    if (event.message?.subject === subject) onReceived(event);
  });

  try {
    const sent = await client.inboxes.messages.send(inbox.inboxId, {
      to,
      subject,
      text,
      html: `<p>${escapeHtml(text)}</p>`,
    });
    console.log(`Sent test email ${sent.messageId} from ${inbox.email} to ${to}`);

    let event;
    try {
      event = await Promise.race([received, timeoutAfter(timeoutSeconds * 1000, "No incoming message arrived in time")]);
    } catch (error) {
      if (error?.message === "No incoming message arrived in time") {
        console.log(
          `No incoming message arrived within ${timeoutSeconds}s. Send succeeded; run "listen" to answer replies.`,
        );
        return 0;
      }
      throw error;
    }

    const message = event.message;
    console.log(`Received test email ${message.messageId} from ${message.from}: ${message.subject ?? "(no subject)"}`);
    await replyToMessage(client, inbox.inboxId, message);
    console.log(`Replied to ${message.messageId}`);
    return 0;
  } finally {
    socket.close();
  }
}

async function main() {
  const { command, flags } = parseArgs(process.argv.slice(2));
  if (flags.help) {
    usage();
    return 0;
  }
  if (!["inbox", "send", "listen", "run"].includes(command)) {
    usage();
    throw new Error(`Unknown command: ${command}`);
  }
  const client = createClient();
  switch (command) {
    case "inbox":
      return commandInbox(client, flags);
    case "send":
      return commandSend(client, flags);
    case "listen":
      return commandListen(client, flags);
    case "run":
      return commandRun(client, flags);
    default:
      usage();
      return 0;
  }
}

main()
  .then((code) => {
    process.exitCode = code;
  })
  .catch((error) => {
    console.error(`AgentMail error: ${errorMessage(error)}`);
    process.exitCode = 1;
  });
