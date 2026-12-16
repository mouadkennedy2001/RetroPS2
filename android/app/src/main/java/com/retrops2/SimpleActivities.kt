package com.retrops2

import android.os.Bundle
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity

/**
 * Placeholder-but-honest screens for sections not yet fully implemented.
 * They display real status/capability info where possible and clearly state
 * what is not implemented. No fake functionality.
 */
open class SimpleInfoActivity(private val titleRes: Int, private val body: () -> String) : AppCompatActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val tv = TextView(this).apply {
            setPadding(32, 32, 32, 32)
            textSize = 14f
            setTextColor(0xFFFFFFFF.toInt())
            setBackgroundColor(0xFF1E1E1E.toInt())
            text = body()
        }
        setContentView(tv)
        supportActionBar?.setDisplayHomeAsUpEnabled(true)
        title = getString(titleRes)
    }
    override fun onSupportNavigateUp(): Boolean { finish(); return true }
}

// SettingsActivity implemented as a real screen in SettingsActivity.kt

class ControllersActivity : SimpleInfoActivity(R.string.controllersTitle, {
    """
    |Controller support (planned / partial)
    |  - Touchscreen controls: not implemented
    |  - Bluetooth/USB controllers: Android input mapping pending
    |  - Android TV remote: pending
    |
    |PS2 button map (target):
    |  D-pad, Left/Right sticks (L3/R3), Cross/Circle/Square/Triangle,
    |  L1/L2/R1/R2, Start, Select
    |
    |Features pending:
    |  Remapping, analog sensitivity, deadzones, vibration, profiles, on-screen layout editor.
    |
    |Status: UI placeholder. Real input pipeline not yet connected to core.
    """.trimMargin()
})

class CompatibilityActivity : SimpleInfoActivity(R.string.compatibilityTitle, {
    """
    |Compatibility Database
    |
    |No games have been tested yet. Status definitions:
    |  Not Tested / Boots / Intro Works / Playable / Minor Issues / Major Issues / Not Working
    |
    |A game will only be marked tested after an actual test run is recorded.
    |Automatic population is not implemented.
    |
    |Current tested entries: 0
    """.trimMargin()
})

class AboutActivity : SimpleInfoActivity(R.string.aboutTitle, {
    val ver = try { NativeBridge.nativeGetVersion() } catch (_: Throwable) { "0.1.0 (native not loaded)" }
    """
    |RetroPS2
    |Version: $ver
    |
    |An independent, from-scratch PlayStation 2 emulator project.
    |License: (to be set by repository owner)
    |
    |Important:
    |  - No PS2 BIOS is bundled or downloaded. You must supply your own legally obtained BIOS.
    |  - No game files are bundled or downloaded.
    |  - This is early development software. Many subsystems are stubs.
    |
    |Goals: accuracy first, ARMv7/Android TV support, OpenGL ES 2.0 baseline, software renderer fallback.
    """.trimMargin()
})