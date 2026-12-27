package com.retrops2

/**
 * JNI bridge to the RetroPS2 native core.
 * All methods are implemented in C++ (android/jni/retrops2_jni.cpp).
 * 
 * IMPORTANT: This is a real JNI interface. Methods return actual status
 * from the native core, not hardcoded values.
 */
object NativeBridge {

    init {
        try {
            System.loadLibrary("retrops2_core")
        } catch (e: UnsatisfiedLinkError) {
            // Library not yet built for this target - UI can still show status
            e.printStackTrace()
        }
    }

    // Core lifecycle
    external fun nativeInit(): Boolean
    external fun nativeShutdown()
    external fun nativeGetVersion(): String

    // BIOS
    external fun nativeValidateBios(path: String): BiosValidationResult
    external fun nativeGetBiosInfo(path: String): BiosInfo

    // Game loading
    external fun nativeLoadIso(path: String): LoadResult
    external fun nativeGetIsoInfo(path: String): IsoInfo

    // Emulation control
    external fun nativeStart(): Boolean
    external fun nativePause()
    external fun nativeResume()
    external fun nativeReset()
    external fun nativeStop()
    external fun nativeIsRunning(): Boolean

    // Stats
    external fun nativeGetFps(): Float
    external fun nativeGetSpeedPercent(): Float
    external fun nativeGetFrameTimeMs(): Float
    external fun nativeGetActiveRenderer(): String

    // Diagnostics (real EE subset stepping, not full PS2 emulation)
    external fun nativeLoadBios(path: String): Boolean
    external fun nativeLoadElf(path: String): Boolean
    external fun nativeStepEE(steps: Int): Int
    external fun nativeRunEEUntilError(maxSteps: Int): Int
    external fun nativeRunEEDiagnostic(maxSteps: Int, traceEvery: Int, stopOnException: Boolean, maxCycles: Long): String
    external fun nativeGetRunSummary(): String
    external fun nativeGetBootDiagnosticReport(maxMmioItems: Int): String
    external fun nativeRunBiosDiagnosticAndReport(maxSteps: Int, maxMmioItems: Int, stopOnException: Boolean): String
    external fun nativeRunDiagnosticAndReport(maxSteps: Int, maxMmioItems: Int, stopOnException: Boolean): String
    external fun nativeRunElfDiagnosticAndReport(path: String, maxSteps: Int, maxMmioItems: Int, stopOnException: Boolean): String
    external fun nativeSetMmioLogging(enabled: Boolean)
    external fun nativeSetBreakpoint(pc: Int)
    external fun nativeAddBreakpoint(pc: Int)
    external fun nativeRemoveBreakpoint(pc: Int): Boolean
    external fun nativeBreakpointCount(): Int
    external fun nativeGetBreakpoints(): String
    external fun nativeClearBreakpoint()
    external fun nativeGetMmioLog(maxItems: Int): String
    external fun nativeGetMmioStatistics(): String
    external fun nativeGetKnownMmioLog(maxItems: Int): String
    external fun nativeGetLastError(): String
    external fun nativeGetCpuState(): String
    external fun nativeGetTrace(maxItems: Int): String
    external fun nativeGetTraceEvents(maxItems: Int): String
    external fun nativeExportTrace(eventsOnly: Boolean): String
    external fun nativeClearTrace()
    external fun nativeSetTraceMax(maxItems: Int)
    external fun nativeRaiseIntcLine(line: Int)
    external fun nativeAcknowledgeIntcLine(line: Int)
    external fun nativeSetIntcMask(mask: Int)
    external fun nativeGetIntcStatus(): String
    external fun nativeSetVBlankEnabled(enabled: Boolean)
    external fun nativeSetVBlankFrameCycles(cycles: Long)
    external fun nativeGetVBlankStatus(): String
    external fun nativeGetSchedulerStatus(): String
    external fun nativeGetTimerStatus(): String

    // Renderer
    external fun nativeSetRenderer(renderer: Int): Boolean // 0=auto,1=sw,2=gles2,3=gles3
    external fun nativeGetRendererCapabilities(): String
}

data class BiosValidationResult(
    val isValid: Boolean,
    val region: String,
    val version: String,
    val error: String
)

data class BiosInfo(
    val filename: String,
    val region: String,
    val version: String,
    val sizeBytes: Long
)

data class LoadResult(
    val success: Boolean,
    val error: String
)

data class IsoInfo(
    val title: String,
    val serial: String,
    val region: String,
    val sizeBytes: Long
)