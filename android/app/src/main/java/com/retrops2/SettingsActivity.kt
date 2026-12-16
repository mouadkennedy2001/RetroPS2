package com.retrops2

import android.os.Bundle
import android.widget.*
import androidx.appcompat.app.AppCompatActivity

class SettingsActivity : AppCompatActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val prefs = getSharedPreferences("retrops2_prefs", MODE_PRIVATE)

        val root = ScrollView(this)
        val col = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(24,24,24,24)
            setBackgroundColor(0xFF101828.toInt())
        }
        root.addView(col)

        fun label(t: String) = TextView(this).apply { text=t; setTextColor(0xFFEAF4FF.toInt()); textSize=15f }
        fun note(t: String) = TextView(this).apply { text=t; setTextColor(0xFFB7C7DD.toInt()); textSize=12f }

        col.addView(label("Graphics / Performance Settings"))
        col.addView(note("Settings are saved locally. Some options are placeholders until the renderer/core are implemented."))

        val renderer = Spinner(this)
        val rendererItems = listOf("Auto", "Software (stub)", "OpenGL ES 2.0 (stub)", "OpenGL ES 3.x (stub)")
        renderer.adapter = ArrayAdapter(this, android.R.layout.simple_spinner_dropdown_item, rendererItems)
        renderer.setSelection(prefs.getInt("renderer", 0))
        col.addView(label("Renderer"))
        col.addView(renderer)

        val resolution = Spinner(this)
        val resItems = listOf("Native", "1.5x", "2x", "3x")
        resolution.adapter = ArrayAdapter(this, android.R.layout.simple_spinner_dropdown_item, resItems)
        resolution.setSelection(prefs.getInt("resolution", 0))
        col.addView(label("Internal resolution"))
        col.addView(resolution)

        val aspect = Spinner(this)
        val aspectItems = listOf("Auto", "4:3", "16:9")
        aspect.adapter = ArrayAdapter(this, android.R.layout.simple_spinner_dropdown_item, aspectItems)
        aspect.setSelection(prefs.getInt("aspect", 0))
        col.addView(label("Aspect ratio"))
        col.addView(aspect)

        val frameLimit = CheckBox(this).apply { text="Frame limiter"; isChecked=prefs.getBoolean("frame_limit", true); setTextColor(0xFFEAF4FF.toInt()) }
        val vsync = CheckBox(this).apply { text="VSync (when renderer available)"; isChecked=prefs.getBoolean("vsync", true); setTextColor(0xFFEAF4FF.toInt()) }
        val audioSync = CheckBox(this).apply { text="Audio sync (when audio implemented)"; isChecked=prefs.getBoolean("audio_sync", true); setTextColor(0xFFEAF4FF.toInt()) }
        col.addView(frameLimit); col.addView(vsync); col.addView(audioSync)

        val status = TextView(this).apply { setTextColor(0xFF9EE7A8.toInt()); textSize=12f }
        col.addView(status)

        val save = Button(this).apply { text = "Save settings" }
        save.setOnClickListener {
            prefs.edit()
                .putInt("renderer", renderer.selectedItemPosition)
                .putInt("resolution", resolution.selectedItemPosition)
                .putInt("aspect", aspect.selectedItemPosition)
                .putBoolean("frame_limit", frameLimit.isChecked)
                .putBoolean("vsync", vsync.isChecked)
                .putBoolean("audio_sync", audioSync.isChecked)
                .apply()
            val caps = try { NativeBridge.nativeGetRendererCapabilities() } catch (_: Throwable) { "native unavailable" }
            status.text = "Saved. Native capabilities: $caps"
        }
        col.addView(save)

        col.addView(note("\nTransparency: renderer backends and emulation loop are not fully implemented yet; these settings are stored for upcoming integration."))

        setContentView(root)
        title = getString(R.string.settingsTitle)
        supportActionBar?.setDisplayHomeAsUpEnabled(true)
    }

    override fun onSupportNavigateUp(): Boolean { finish(); return true }
}