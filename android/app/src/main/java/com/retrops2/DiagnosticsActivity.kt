package com.retrops2

import android.app.Activity
import android.content.Intent
import android.net.Uri
import android.os.Bundle
import android.widget.Button
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity
import java.io.File
import java.io.FileOutputStream

class DiagnosticsActivity : AppCompatActivity() {

    private lateinit var out: TextView
    private var elfPath: String? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val scrollView = android.widget.ScrollView(this)
        val layout = android.widget.LinearLayout(this).apply {
            orientation = android.widget.LinearLayout.VERTICAL
            val padding = resources.getDimensionPixelSize(R.dimen.activity_horizontal_margin)
            setPadding(padding, padding, padding, padding)
            setBackgroundColor(getColor(R.color.surfaceColorDark))
        }
        fun btn(label: String, onClick: () -> Unit) = Button(this).apply {
            text = label
            setOnClickListener { onClick() }
        }
        out = TextView(this).apply {
            setTextColor(getColor(R.color.textPrimary))
            textSize = 13f
            text = "Diagnostic mode (real EE subset stepping). Not full PS2 emulation."
        }

        layout.addView(btn("Init native core") {
            val ok = try { NativeBridge.nativeInit() } catch (e: Throwable) { false }
            append("nativeInit=$ok version=${safe { NativeBridge.nativeGetVersion() }}")
        })
        layout.addView(btn("Load active BIOS and step 1000") {
            val biosPath = getSharedPreferences("retrops2_prefs", MODE_PRIVATE).getString("active_bios_path", null)
            if (biosPath.isNullOrEmpty()) {
                append("No active BIOS selected. Import a BIOS in BIOS Manager first.")
                return@btn
            }
            val loaded = try { NativeBridge.nativeLoadBios(biosPath) } catch (e: Throwable) {
                append("loadBios error: ${e.message}"); return@btn
            }
            append("loadBios(${File(biosPath).name})=$loaded lastError=${safe { NativeBridge.nativeGetLastError() }}")
            if (!loaded) return@btn
            val done = try { NativeBridge.nativeStepEE(1000) } catch (e: Throwable) { append("step error: ${e.message}"); return@btn }
            append("step(1000) => executed=$done")
            append(safe { NativeBridge.nativeGetCpuState() } ?: "cpu state unavailable")
            append(safe { NativeBridge.nativeGetTrace(16) } ?: "trace unavailable")
        })
        layout.addView(btn("Pick ELF (homebrew) and load") {
            val intent = Intent(Intent.ACTION_OPEN_DOCUMENT).apply {
                addCategory(Intent.CATEGORY_OPENABLE)
                type = "*/*"
            }
            startActivityForResult(intent, 9001)
        })
        layout.addView(btn("Step 1") { step(1) })
        layout.addView(btn("Step 100") { step(100) })
        layout.addView(btn("Step 1000") { step(1000) })
        layout.addView(btn("Run 10000 (until error)") {
            val done = try { NativeBridge.nativeRunEEUntilError(10000) } catch (e: Throwable) { append("run error: ${e.message}"); return@btn }
            append("run(10000) => executed=$done")
            append(safe { NativeBridge.nativeGetRunSummary() } ?: "summary unavailable")
            append(safe { NativeBridge.nativeGetCpuState() } ?: "cpu state unavailable")
        })
        layout.addView(btn("Run diagnostic with 5000-cycle budget") {
            val summary = try { NativeBridge.nativeRunEEDiagnostic(100000, 4096, false, 5000) } catch (e: Throwable) {
                append("cycle run error: ${e.message}"); return@btn
            }
            append("=== Cycle-budget run ===")
            append(summary)
            append(safe { NativeBridge.nativeGetCpuState() } ?: "cpu state unavailable")
        })
        layout.addView(btn("Run loaded ELF/BIOS diagnostic report (50000)") {
            val report = try { NativeBridge.nativeRunDiagnosticAndReport(50000, 24, false) } catch (e: Throwable) {
                append("run diagnostic error: ${e.message}"); return@btn
            }
            append("=== Diagnostic report (current state) ===")
            append(report)
        })
        layout.addView(btn("Run 50000 diagnostic report (stop on exception)") {
            val report = try { NativeBridge.nativeRunDiagnosticAndReport(50000, 24, true) } catch (e: Throwable) {
                append("run diagnostic error: ${e.message}"); return@btn
            }
            append("=== Diagnostic report (stop on exception) ===")
            append(report)
            append(safe { NativeBridge.nativeGetRunSummary() } ?: "summary unavailable")
        })
        layout.addView(btn("Run active BIOS diagnostic (50000)") {
            val biosPath = getSharedPreferences("retrops2_prefs", MODE_PRIVATE).getString("active_bios_path", null)
            if (biosPath.isNullOrEmpty()) {
                append("No active BIOS selected. Import a BIOS in BIOS Manager first.")
                return@btn
            }
            val loaded = try { NativeBridge.nativeLoadBios(biosPath) } catch (e: Throwable) {
                append("loadBios error: ${e.message}"); return@btn
            }
            append("loadBios(${File(biosPath).name})=$loaded")
            if (!loaded) {
                append("lastError=${safe { NativeBridge.nativeGetLastError() }}")
                return@btn
            }
            val report = try { NativeBridge.nativeRunBiosDiagnosticAndReport(50000, 24, false) } catch (e: Throwable) {
                append("run error: ${e.message}"); return@btn
            }
            append("=== BIOS diagnostic report ===")
            append(report)
            append(safe { NativeBridge.nativeGetTrace(16) } ?: "trace unavailable")
        })
        layout.addView(btn("Show CPU state") { append(safe { NativeBridge.nativeGetCpuState() } ?: "cpu state unavailable") })
        layout.addView(btn("Show trace (last 32)") { append(safe { NativeBridge.nativeGetTrace(32) } ?: "trace unavailable") })
        layout.addView(btn("Show trace events (last 32)") { append(safe { NativeBridge.nativeGetTraceEvents(32) } ?: "trace events unavailable") })
        layout.addView(btn("Export full trace (all retained)") { append(safe { NativeBridge.nativeExportTrace(false) } ?: "trace export unavailable") })
        layout.addView(btn("Export trace events (all retained)") { append(safe { NativeBridge.nativeExportTrace(true) } ?: "trace event export unavailable") })
        layout.addView(btn("Clear trace") {
            try { NativeBridge.nativeClearTrace(); append("Trace cleared (including drop counter).") }
            catch (e: Throwable) { append("clear trace error: ${e.message}") }
        })
        layout.addView(btn("Set trace limit (1024)") {
            try { NativeBridge.nativeSetTraceMax(1024); append("Trace limit set to 1024 entries.") }
            catch (e: Throwable) { append("set trace limit error: ${e.message}") }
        })
        layout.addView(btn("Raise INTC Timer0 line (9) + status") {
            try {
                NativeBridge.nativeRaiseIntcLine(9)
                append(safe { NativeBridge.nativeGetIntcStatus() } ?: "intc status unavailable")
            } catch (e: Throwable) { append("raise INTC error: ${e.message}") }
        })
        layout.addView(btn("Acknowledge INTC Timer0 line (9) + status") {
            try {
                NativeBridge.nativeAcknowledgeIntcLine(9)
                append(safe { NativeBridge.nativeGetIntcStatus() } ?: "intc status unavailable")
                append(safe { NativeBridge.nativeGetSchedulerStatus() } ?: "scheduler status unavailable")
            } catch (e: Throwable) { append("acknowledge INTC error: ${e.message}") }
        })
        layout.addView(btn("Set INTC mask = 0x200 (Timer0) + status") {
            try {
                NativeBridge.nativeSetIntcMask(0x200)
                append(safe { NativeBridge.nativeGetIntcStatus() } ?: "intc status unavailable")
            } catch (e: Throwable) { append("set INTC mask error: ${e.message}") }
        })
        layout.addView(btn("Clear INTC mask (0x0000) + status") {
            try {
                NativeBridge.nativeSetIntcMask(0)
                append(safe { NativeBridge.nativeGetIntcStatus() } ?: "intc status unavailable")
            } catch (e: Throwable) { append("clear INTC mask error: ${e.message}") }
        })
        layout.addView(btn("Show INTC status") { append(safe { NativeBridge.nativeGetIntcStatus() } ?: "intc status unavailable") })
        layout.addView(btn("Enable VBlank events (diagnostic clock)") {
            try {
                NativeBridge.nativeSetVBlankEnabled(true)
                append("VBlank events enabled (diagnostic frame clock).")
                append(safe { NativeBridge.nativeGetVBlankStatus() } ?: "vblank status unavailable")
            } catch (e: Throwable) { append("enable VBlank error: ${e.message}") }
        })
        layout.addView(btn("Disable VBlank events") {
            try {
                NativeBridge.nativeSetVBlankEnabled(false)
                append("VBlank events disabled.")
                append(safe { NativeBridge.nativeGetVBlankStatus() } ?: "vblank status unavailable")
            } catch (e: Throwable) { append("disable VBlank error: ${e.message}") }
        })
        layout.addView(btn("Show VBlank status") { append(safe { NativeBridge.nativeGetVBlankStatus() } ?: "vblank status unavailable") })
        layout.addView(btn("Show scheduler / EE IRQ status") { append(safe { NativeBridge.nativeGetSchedulerStatus() } ?: "scheduler status unavailable") })
        layout.addView(btn("Show EE timer status") { append(safe { NativeBridge.nativeGetTimerStatus() } ?: "timer status unavailable") })
        layout.addView(btn("Show run summary") { append(safe { NativeBridge.nativeGetRunSummary() } ?: "summary unavailable") })
        layout.addView(btn("Show boot diagnostic report (MMIO top 24)") {
            append(safe { NativeBridge.nativeGetBootDiagnosticReport(24) } ?: "boot diagnostic report unavailable")
        })
        layout.addView(btn("Set breakpoint = current PC (replace list)") {
            val pc = currentPc()
            if (pc == null) { append("Cannot read PC from CPU state"); return@btn }
            try {
                NativeBridge.nativeSetBreakpoint(pc)
                append("Breakpoints replaced with 0x${pc.toUInt().toString(16).uppercase()}")
            } catch (e: Throwable) { append("set breakpoint error: ${e.message}") }
        })
        layout.addView(btn("Add breakpoint = current PC") {
            val pc = currentPc()
            if (pc == null) { append("Cannot read PC from CPU state"); return@btn }
            try {
                NativeBridge.nativeAddBreakpoint(pc)
                append("Added breakpoint 0x${pc.toUInt().toString(16).uppercase()}")
            } catch (e: Throwable) { append("add breakpoint error: ${e.message}") }
        })
        layout.addView(btn("Remove breakpoint = current PC") {
            val pc = currentPc()
            if (pc == null) { append("Cannot read PC from CPU state"); return@btn }
            try {
                val removed = NativeBridge.nativeRemoveBreakpoint(pc)
                append("Removed breakpoint at current PC=$removed")
            } catch (e: Throwable) { append("remove breakpoint error: ${e.message}") }
        })
        layout.addView(btn("Show breakpoints") {
            append(safe { NativeBridge.nativeGetBreakpoints() } ?: "breakpoints unavailable")
        })
        layout.addView(btn("Clear breakpoint") {
            try { NativeBridge.nativeClearBreakpoint(); append("All breakpoints cleared.") }
            catch (e: Throwable) { append("clear breakpoint error: ${e.message}") }
        })
        layout.addView(btn("Enable MMIO logging (clear)") {
            try { NativeBridge.nativeSetMmioLogging(true); append("MMIO logging enabled (log cleared).") }
            catch (e: Throwable) { append("MMIO logging error: ${e.message}") }
        })
        layout.addView(btn("Disable MMIO logging") {
            try { NativeBridge.nativeSetMmioLogging(false); append("MMIO logging disabled.") }
            catch (e: Throwable) { append("MMIO logging error: ${e.message}") }
        })
        layout.addView(btn("Show MMIO log (last 64)") { append(safe { NativeBridge.nativeGetMmioLog(64) } ?: "mmio log unavailable") })
        layout.addView(btn("Show MMIO statistics") { append(safe { NativeBridge.nativeGetMmioStatistics() } ?: "mmio statistics unavailable") })
        layout.addView(btn("Show known MMIO only (last 64)") { append(safe { NativeBridge.nativeGetKnownMmioLog(64) } ?: "known mmio log unavailable") })
        layout.addView(btn("Show last error") { append("lastError=${safe { NativeBridge.nativeGetLastError() }}") })
        layout.addView(out)

        scrollView.addView(layout)
        setContentView(scrollView)
        title = "Diagnostics"
        supportActionBar?.setDisplayHomeAsUpEnabled(true)
    }

    override fun onSupportNavigateUp(): Boolean { finish(); return true }

    private fun step(n: Int) {
        val done = try { NativeBridge.nativeStepEE(n) } catch (e: Throwable) { append("step error: ${e.message}"); return }
        append("step($n) => executed=$done lastError=${safe { NativeBridge.nativeGetLastError() }}")
    }

    private fun currentPc(): Int? {
        val text = safe { NativeBridge.nativeGetCpuState() } ?: return null
        val match = Regex("pc=0x([0-9A-Fa-f]+)").find(text) ?: return null
        return try { match.groupValues[1].toLong(16).toInt() } catch (e: NumberFormatException) { null }
    }

    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (requestCode == 9001 && resultCode == Activity.RESULT_OK) {
            val uri = data?.data ?: return
            try {
                val name = "diag_${System.currentTimeMillis()}.elf"
                val dest = File(filesDir, name)
                contentResolver.openInputStream(uri)?.use { inp -> FileOutputStream(dest).use { inp.copyTo(it) } }
                elfPath = dest.absolutePath
                val ok = NativeBridge.nativeLoadElf(dest.absolutePath)
                append("loadElf(${dest.name})=$ok lastError=${safe { NativeBridge.nativeGetLastError() }}")
            } catch (e: Exception) {
                append("ELF load failed: ${e.message}")
            }
        }
    }

    private fun append(msg: String) { out.text = out.text.toString() + "\n" + msg }
    private fun <T> safe(f: () -> T): T? = try { f() } catch (ignored: Throwable) { null }
}