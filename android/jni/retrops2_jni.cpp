#include <jni.h>
#include <string>
#include <vector>
#include <fstream>
#include <cstdint>
#include <cstring>
#include <sstream>
#include <android/log.h>
#include <cstdio>

#include "bios/bios_validator.h"
#include "loader/iso_loader.h"
#include "core/system/emulator.h"

#define LOG_TAG "RetroPS2-JNI"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

static std::string g_activeRenderer = "none";
static bool g_running = false;
static std::string g_loadedIso;
static std::string g_lastError;
static retrops2::system::Emulator g_emulator;

static jclass findClass(JNIEnv* env, const char* name) {
    jclass local = env->FindClass(name);
    if (!local) return nullptr;
    return (jclass)env->NewGlobalRef(local);
}

extern "C" {

JNIEXPORT jboolean JNICALL
Java_com_retrops2_NativeBridge_nativeInit(JNIEnv*, jobject) {
    LOGI("nativeInit called");
    g_running = false;
    g_lastError.clear();
    return g_emulator.init() ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_retrops2_NativeBridge_nativeShutdown(JNIEnv*, jobject) {
    LOGI("nativeShutdown called");
    g_running = false;
    g_loadedIso.clear();
    g_emulator.shutdown();
}

JNIEXPORT jstring JNICALL
Java_com_retrops2_NativeBridge_nativeGetVersion(JNIEnv* env, jobject) {
    return env->NewStringUTF("0.1.0-alpha (core stubs)");
}

static std::string detectRegionFromBuffer(const uint8_t* buf, size_t len) {
    // Heuristic: look for ASCII markers in the BIOS header area.
    std::string s(reinterpret_cast<const char*>(buf), len);
    // Normalize to lowercase for search
    std::string lower = s;
    for (auto& c : lower) if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
    if (lower.find("europe") != std::string::npos) return "Europe";
    if (lower.find("america") != std::string::npos || lower.find("usa") != std::string::npos) return "USA";
    if (lower.find("japan") != std::string::npos) return "Japan";
    return "Unknown";
}

static std::string detectVersionFromBuffer(const uint8_t* buf, size_t len) {
    // Look for common version-like patterns e.g. "ver 01.00"
    std::string s(reinterpret_cast<const char*>(buf), len);
    for (size_t i = 0; i + 8 < s.size(); ++i) {
        if ((s[i] == 'v' || s[i] == 'V') && s[i+1] == 'e' && s[i+2] == 'r') {
            // extract a small window
            size_t end = std::min(s.size(), i + 24);
            std::string v = s.substr(i, end - i);
            // trim non-printable
            std::string out;
            for (char c : v) {
                if (c >= 32 && c < 127) out.push_back(c);
                else break;
            }
            if (!out.empty()) return out;
        }
    }
    return "Unknown";
}

JNIEXPORT jobject JNICALL
Java_com_retrops2_NativeBridge_nativeValidateBios(JNIEnv* env, jobject, jstring pathJ) {
    const char* pathC = env->GetStringUTFChars(pathJ, nullptr);
    std::string path(pathC);
    env->ReleaseStringUTFChars(pathJ, pathC);

    auto r = retrops2::bios::validateBiosFile(path);
    jclass cls = env->FindClass("com/retrops2/BiosValidationResult");
    jmethodID ctor = env->GetMethodID(cls, "<init>", "(ZLjava/lang/String;Ljava/lang/String;Ljava/lang/String;)V");
    return env->NewObject(cls, ctor, r.valid ? JNI_TRUE : JNI_FALSE,
        env->NewStringUTF(r.region.c_str()),
        env->NewStringUTF(r.version.c_str()),
        env->NewStringUTF(r.error.c_str()));
}

JNIEXPORT jobject JNICALL
Java_com_retrops2_NativeBridge_nativeGetBiosInfo(JNIEnv* env, jobject, jstring pathJ) {
    const char* pathC = env->GetStringUTFChars(pathJ, nullptr);
    std::string path(pathC);
    env->ReleaseStringUTFChars(pathJ, pathC);

    auto r = retrops2::bios::validateBiosFile(path);
    std::string filename = path.substr(path.find_last_of("/\\") + 1);
    // size
    long size = 0;
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (f) size = (long)f.tellg();

    jclass cls = env->FindClass("com/retrops2/BiosInfo");
    jmethodID ctor = env->GetMethodID(cls, "<init>", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;J)V");
    return env->NewObject(cls, ctor,
        env->NewStringUTF(filename.c_str()),
        env->NewStringUTF(r.region.c_str()),
        env->NewStringUTF(r.version.c_str()),
        (jlong)size);
}

struct IsoParseResult { std::string title; std::string serial; std::string region; long size; };

static std::string regionFromSerial(const std::string& serial) {
    if (serial.rfind("SCUS",0)==0 || serial.rfind("SLUS",0)==0) return "USA";
    if (serial.rfind("SCES",0)==0 || serial.rfind("SLES",0)==0) return "Europe";
    if (serial.rfind("SCPS",0)==0 || serial.rfind("SLPS",0)==0 || serial.rfind("SCPM",0)==0) return "Japan";
    return "Unknown";
}

static IsoParseResult parseIsoBasic(const std::string& path) {
    IsoParseResult r{"", "Unknown", "Unknown", 0};
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) return r;
    r.size = (long)f.tellg();
    f.seekg(0);
    // Read first 2MB to find SYSTEM.CNF reference / serial pattern
    size_t toRead = (size_t)std::min<long>(r.size, 2 * 1024 * 1024);
    std::vector<char> buf(toRead);
    if (!f.read(buf.data(), buf.size())) return r;
    std::string s(buf.data(), buf.size());
    // Find serial like SLUS_203.12
    for (size_t i = 0; i + 11 <= s.size(); ++i) {
        if (std::isupper((unsigned char)s[i]) && std::isupper((unsigned char)s[i+1]) &&
            std::isupper((unsigned char)s[i+2]) && std::isupper((unsigned char)s[i+3]) &&
            s[i+4] == '_' && std::isdigit((unsigned char)s[i+5]) && std::isdigit((unsigned char)s[i+6]) &&
            std::isdigit((unsigned char)s[i+7]) && s[i+8] == '.' &&
            std::isdigit((unsigned char)s[i+9]) && std::isdigit((unsigned char)s[i+10])) {
            r.serial = s.substr(i, 11);
            r.region = regionFromSerial(r.serial);
            break;
        }
    }
    // Title fallback: filename
    auto slash = path.find_last_of("/\\");
    r.title = (slash == std::string::npos) ? path : path.substr(slash + 1);
    // strip extension
    auto dot = r.title.rfind('.');
    if (dot != std::string::npos) r.title = r.title.substr(0, dot);
    return r;
}

JNIEXPORT jobject JNICALL
Java_com_retrops2_NativeBridge_nativeLoadIso(JNIEnv* env, jobject, jstring pathJ) {
    const char* pathC = env->GetStringUTFChars(pathJ, nullptr);
    std::string path(pathC);
    env->ReleaseStringUTFChars(pathJ, pathC);

    auto info = retrops2::loader::inspectIso(path);
    if (!info.valid) {
        g_lastError = "ISO invalid: " + info.error;
        jclass cls = env->FindClass("com/retrops2/LoadResult");
        jmethodID ctor = env->GetMethodID(cls, "<init>", "(ZLjava/lang/String;)V");
        return env->NewObject(cls, ctor, JNI_FALSE, env->NewStringUTF(g_lastError.c_str()));
    }

    g_loadedIso = path;
    // Use emulator facade for state tracking (honest: boot not implemented).
    // We don't require BIOS path here because the Android side already enforces it.
    g_lastError = "ISO parsed (serial=" + info.serial + ", region=" + info.region +
                  "). Emulation core is not implemented yet (EE/IOP/GS/SPU2 are stubs). Cannot boot game.";
    LOGI("LoadIso: %s -> %s", path.c_str(), g_lastError.c_str());

    jclass cls = env->FindClass("com/retrops2/LoadResult");
    jmethodID ctor = env->GetMethodID(cls, "<init>", "(ZLjava/lang/String;)V");
    return env->NewObject(cls, ctor, JNI_FALSE, env->NewStringUTF(g_lastError.c_str()));
}

JNIEXPORT jobject JNICALL
Java_com_retrops2_NativeBridge_nativeGetIsoInfo(JNIEnv* env, jobject, jstring pathJ) {
    const char* pathC = env->GetStringUTFChars(pathJ, nullptr);
    std::string path(pathC);
    env->ReleaseStringUTFChars(pathJ, pathC);
    auto info = retrops2::loader::inspectIso(path);
    jclass cls = env->FindClass("com/retrops2/IsoInfo");
    jmethodID ctor = env->GetMethodID(cls, "<init>", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;J)V");
    return env->NewObject(cls, ctor,
        env->NewStringUTF(info.title.c_str()),
        env->NewStringUTF(info.serial.c_str()),
        env->NewStringUTF(info.region.c_str()),
        (jlong)info.sizeBytes);
}

JNIEXPORT jboolean JNICALL Java_com_retrops2_NativeBridge_nativeStart(JNIEnv*, jobject) {
    // Cannot start: core not implemented
    g_lastError = "Cannot start: emulation core not implemented.";
    return JNI_FALSE;
}
JNIEXPORT void JNICALL Java_com_retrops2_NativeBridge_nativePause(JNIEnv*, jobject) { g_running = false; }
JNIEXPORT void JNICALL Java_com_retrops2_NativeBridge_nativeResume(JNIEnv*, jobject) { /* no-op until core exists */ }
JNIEXPORT void JNICALL Java_com_retrops2_NativeBridge_nativeReset(JNIEnv*, jobject) { g_running = false; }
JNIEXPORT void JNICALL Java_com_retrops2_NativeBridge_nativeStop(JNIEnv*, jobject) { g_running = false; g_loadedIso.clear(); }
JNIEXPORT jboolean JNICALL Java_com_retrops2_NativeBridge_nativeIsRunning(JNIEnv*, jobject) { return g_running ? JNI_TRUE : JNI_FALSE; }

JNIEXPORT jfloat JNICALL Java_com_retrops2_NativeBridge_nativeGetFps(JNIEnv*, jobject) { return 0.0f; }
JNIEXPORT jfloat JNICALL Java_com_retrops2_NativeBridge_nativeGetSpeedPercent(JNIEnv*, jobject) { return 0.0f; }
JNIEXPORT jfloat JNICALL Java_com_retrops2_NativeBridge_nativeGetFrameTimeMs(JNIEnv*, jobject) { return 0.0f; }
JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeGetActiveRenderer(JNIEnv* env, jobject) {
    return env->NewStringUTF(g_activeRenderer.c_str());
}

JNIEXPORT jboolean JNICALL Java_com_retrops2_NativeBridge_nativeLoadBios(JNIEnv* env, jobject, jstring pathJ) {
    const char* pathC = env->GetStringUTFChars(pathJ, nullptr);
    std::string path(pathC);
    env->ReleaseStringUTFChars(pathJ, pathC);
    bool ok = g_emulator.loadBios(path);
    g_lastError = g_emulator.status().lastError;
    return ok ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL Java_com_retrops2_NativeBridge_nativeLoadElf(JNIEnv* env, jobject, jstring pathJ) {
    const char* pathC = env->GetStringUTFChars(pathJ, nullptr);
    std::string path(pathC);
    env->ReleaseStringUTFChars(pathJ, pathC);
    bool ok = g_emulator.loadElf(path);
    if (!ok) g_lastError = g_emulator.status().lastError;
    return ok ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jint JNICALL Java_com_retrops2_NativeBridge_nativeStepEE(JNIEnv*, jobject, jint steps) {
    return (jint)g_emulator.stepEE((int)steps);
}

JNIEXPORT jint JNICALL Java_com_retrops2_NativeBridge_nativeRunEEUntilError(JNIEnv*, jobject, jint maxSteps) {
    return (jint)g_emulator.runEEUntilError((int)maxSteps);
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeRunEEDiagnostic(JNIEnv* env, jobject, jint maxSteps, jint traceEvery, jboolean stopOnException, jlong maxCycles) {
    int steps = (maxSteps > 0) ? static_cast<int>(maxSteps) : 50000;
    int every = (traceEvery > 0) ? static_cast<int>(traceEvery) : 4096;
    uint64_t cycles = (maxCycles > 0) ? static_cast<uint64_t>(maxCycles) : 0u;
    g_emulator.runEEDiagnostic(steps, every, stopOnException == JNI_TRUE, cycles);
    return env->NewStringUTF(g_emulator.runSummaryText().c_str());
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeGetRunSummary(JNIEnv* env, jobject) {
    return env->NewStringUTF(g_emulator.runSummaryText().c_str());
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeGetBootDiagnosticReport(JNIEnv* env, jobject, jint maxMmioItems) {
    size_t n = (maxMmioItems > 0) ? static_cast<size_t>(maxMmioItems) : 16;
    return env->NewStringUTF(g_emulator.bootDiagnosticReport(n).c_str());
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeRunBiosDiagnosticAndReport(JNIEnv* env, jobject, jint maxSteps, jint maxMmioItems, jboolean stopOnException) {
    int steps = (maxSteps > 0) ? static_cast<int>(maxSteps) : 50000;
    size_t n = (maxMmioItems > 0) ? static_cast<size_t>(maxMmioItems) : 16;
    return env->NewStringUTF(g_emulator.runBiosDiagnosticAndReport(steps, n, 4096, stopOnException == JNI_TRUE).c_str());
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeRunDiagnosticAndReport(JNIEnv* env, jobject, jint maxSteps, jint maxMmioItems, jboolean stopOnException) {
    int steps = (maxSteps > 0) ? static_cast<int>(maxSteps) : 50000;
    size_t n = (maxMmioItems > 0) ? static_cast<size_t>(maxMmioItems) : 16;
    return env->NewStringUTF(g_emulator.runDiagnosticAndReport(steps, n, 4096, stopOnException == JNI_TRUE).c_str());
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeRunElfDiagnosticAndReport(JNIEnv* env, jobject, jstring path, jint maxSteps, jint maxMmioItems, jboolean stopOnException) {
    const char* p = env->GetStringUTFChars(path, nullptr);
    std::string sp = p ? p : "";
    env->ReleaseStringUTFChars(path, p);
    int steps = (maxSteps > 0) ? static_cast<int>(maxSteps) : 50000;
    size_t n = (maxMmioItems > 0) ? static_cast<size_t>(maxMmioItems) : 16;
    return env->NewStringUTF(g_emulator.runElfDiagnosticAndReport(sp, steps, n, 4096, stopOnException == JNI_TRUE).c_str());
}

JNIEXPORT void JNICALL Java_com_retrops2_NativeBridge_nativeSetMmioLogging(JNIEnv*, jobject, jboolean enabled) {
    g_emulator.setMmioLogging(enabled == JNI_TRUE);
    g_emulator.clearMmioLog();
}

JNIEXPORT void JNICALL Java_com_retrops2_NativeBridge_nativeSetBreakpoint(JNIEnv*, jobject, jint pc) {
    g_emulator.setBreakpoint(static_cast<uint32_t>(pc));
}

JNIEXPORT void JNICALL Java_com_retrops2_NativeBridge_nativeAddBreakpoint(JNIEnv*, jobject, jint pc) {
    g_emulator.addBreakpoint(static_cast<uint32_t>(pc));
}

JNIEXPORT jboolean JNICALL Java_com_retrops2_NativeBridge_nativeRemoveBreakpoint(JNIEnv*, jobject, jint pc) {
    return g_emulator.removeBreakpoint(static_cast<uint32_t>(pc)) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jint JNICALL Java_com_retrops2_NativeBridge_nativeBreakpointCount(JNIEnv*, jobject) {
    return static_cast<jint>(g_emulator.breakpointCount());
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeGetBreakpoints(JNIEnv* env, jobject) {
    return env->NewStringUTF(g_emulator.breakpointsText().c_str());
}

JNIEXPORT void JNICALL Java_com_retrops2_NativeBridge_nativeClearBreakpoint(JNIEnv*, jobject) {
    g_emulator.clearBreakpoint();
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeGetMmioLog(JNIEnv* env, jobject, jint maxItems) {
    return env->NewStringUTF(g_emulator.mmioLogText((size_t)maxItems).c_str());
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeGetMmioStatistics(JNIEnv* env, jobject) {
    return env->NewStringUTF(g_emulator.mmioStatisticsText().c_str());
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeGetKnownMmioLog(JNIEnv* env, jobject, jint maxItems) {
    size_t n = (maxItems > 0) ? static_cast<size_t>(maxItems) : 64;
    return env->NewStringUTF(g_emulator.mmioLogText(n, true).c_str());
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeGetLastError(JNIEnv* env, jobject) {
    const auto& st = g_emulator.status();
    std::string msg = st.lastError.empty() ? g_lastError : st.lastError;
    return env->NewStringUTF(msg.c_str());
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeGetCpuState(JNIEnv* env, jobject) {
    char buf[320];
    const auto& st = g_emulator.status();
    unsigned int pc = (unsigned int)g_emulator.eePc();
    unsigned int v0 = (unsigned int)g_emulator.eeReg(2);
    unsigned int v1 = (unsigned int)g_emulator.eeReg(3);
    unsigned int ra = (unsigned int)g_emulator.eeReg(31);
    unsigned int epc = (unsigned int)g_emulator.eeCop0(14);
    unsigned int cause = (unsigned int)g_emulator.eeCop0(13);
    unsigned int sr = (unsigned int)g_emulator.eeCop0(12);
    snprintf(buf, sizeof(buf), "state=%d pc=0x%08X v0=0x%08X v1=0x%08X ra=0x%08X epc=0x%08X cause=0x%08X sr=0x%08X err=%s",
             (int)st.state, pc, v0, v1, ra, epc, cause, sr, st.lastError.c_str());
    return env->NewStringUTF(buf);
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeGetTrace(JNIEnv* env, jobject, jint maxItems) {
    size_t n = (maxItems > 0) ? static_cast<size_t>(maxItems) : 32;
    return env->NewStringUTF(g_emulator.traceText(n).c_str());
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeGetTraceEvents(JNIEnv* env, jobject, jint maxItems) {
    size_t n = (maxItems > 0) ? static_cast<size_t>(maxItems) : 32;
    return env->NewStringUTF(g_emulator.traceText(n, true).c_str());
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeExportTrace(JNIEnv* env, jobject, jboolean eventsOnly) {
    return env->NewStringUTF(g_emulator.traceExportText(0, eventsOnly == JNI_TRUE).c_str());
}

JNIEXPORT void JNICALL Java_com_retrops2_NativeBridge_nativeClearTrace(JNIEnv*, jobject) {
    g_emulator.clearTrace();
}

JNIEXPORT void JNICALL Java_com_retrops2_NativeBridge_nativeSetTraceMax(JNIEnv*, jobject, jint maxItems) {
    if (maxItems > 0) g_emulator.setTraceMax(static_cast<size_t>(maxItems));
}

JNIEXPORT void JNICALL Java_com_retrops2_NativeBridge_nativeRaiseIntcLine(JNIEnv*, jobject, jint line) {
    if (line >= 0 && line < 16) g_emulator.intcRaise(static_cast<uint32_t>(line));
}

JNIEXPORT void JNICALL Java_com_retrops2_NativeBridge_nativeAcknowledgeIntcLine(JNIEnv*, jobject, jint line) {
    if (line >= 0 && line < 16) g_emulator.intcAcknowledge(static_cast<uint32_t>(line));
}

JNIEXPORT void JNICALL Java_com_retrops2_NativeBridge_nativeSetIntcMask(JNIEnv*, jobject, jint mask) {
    g_emulator.intcSetMask(static_cast<uint16_t>(mask & 0xFFFF));
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeGetIntcStatus(JNIEnv* env, jobject) {
    return env->NewStringUTF(g_emulator.intcStatusText().c_str());
}

JNIEXPORT void JNICALL Java_com_retrops2_NativeBridge_nativeSetVBlankEnabled(JNIEnv*, jobject, jboolean enabled) {
    g_emulator.setVBlankEnabled(enabled == JNI_TRUE);
}

JNIEXPORT void JNICALL Java_com_retrops2_NativeBridge_nativeSetVBlankFrameCycles(JNIEnv*, jobject, jlong cycles) {
    if (cycles > 0) g_emulator.setVBlankFrameCycles(static_cast<uint64_t>(cycles));
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeGetVBlankStatus(JNIEnv* env, jobject) {
    return env->NewStringUTF(g_emulator.vBlankStatusText().c_str());
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeGetSchedulerStatus(JNIEnv* env, jobject) {
    return env->NewStringUTF(g_emulator.schedulerStatusText().c_str());
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeGetTimerStatus(JNIEnv* env, jobject) {
    return env->NewStringUTF(g_emulator.eeTimerStatusText().c_str());
}

JNIEXPORT jboolean JNICALL Java_com_retrops2_NativeBridge_nativeSetRenderer(JNIEnv*, jobject, jint renderer) {
    // Record selection; actual renderer init will be wired when backends exist.
    switch (renderer) {
        case 0: g_activeRenderer = "auto (no backend initialized)"; break;
        case 1: g_activeRenderer = "software (stub)"; break;
        case 2: g_activeRenderer = "opengles2 (stub)"; break;
        case 3: g_activeRenderer = "opengles3 (stub)"; break;
        default: return JNI_FALSE;
    }
    return JNI_TRUE;
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeGetRendererCapabilities(JNIEnv* env, jobject) {
    // Honest static report; runtime GL probing will be added with renderer backend.
    return env->NewStringUTF(
        "Build target: Android ARMv7/ARM64. "
        "Software renderer: stub. "
        "GLES2: stub (not initialized). "
        "GLES3: stub (not initialized). "
        "Vulkan: not used. "
        "Runtime capability probing: not yet implemented.");
}

} // extern "C"