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
            val padding = resources.getDimensionPixelSize(R.dimen.activity_horizontal_margin)
            setPadding(padding, padding, padding, padding)
            setBackgroundColor(getColor(R.color.surfaceColorDark))
        }
        root.addView(col)

        fun label(t: String) = TextView(this).apply { text=t; setTextColor(getColor(R.color.textPrimary)); textSize=15f }
        fun note(t: String) = TextView(this).apply { text=t; setTextColor(getColor(R.color.textSecondary)); textSize=12f }

        col.addView(label("Graphics / Performance Settings"))
        col.addView(note("Settings are saved locally. Some options are placeholders until the renderer/core are implemented."))

        val renderer = Spinner(this)
        val rendererItems = listOf("Auto", "Software (stub)", "OpenGL ES 2.0 (stub)", "OpenGL ES 3.x (stub)")
        renderer.adapter = ArrayAdapter(this, android.R.layout.simple_spinner_dropdown_item, rendererItems)
        renderer.setSelection(prefs.getInt("renderer", 0).coerceIn(rendererItems.indices))
        val rendererState = applyRendererSelection(renderer.selectedItemPosition)
        col.addView(label("Renderer"))
        col.addView(renderer)

        val resolution = Spinner(this)
        val resItems = listOf("Native", "1.5x", "2x", "3x")
        resolution.adapter = ArrayAdapter(this, android.R.layout.simple_spinner_dropdown_item, resItems)
        resolution.setSelection(prefs.getInt("resolution", 0).coerceIn(resItems.indices))
        col.addView(label("Internal resolution"))
        col.addView(resolution)

        val aspect = Spinner(this)
        val aspectItems = listOf("Auto", "4:3", "16:9")
        aspect.adapter = ArrayAdapter(this, android.R.layout.simple_spinner_dropdown_item, aspectItems)
        aspect.setSelection(prefs.getInt("aspect", 0).coerceIn(aspectItems.indices))
        col.addView(label("Aspect ratio"))
        col.addView(aspect)

        val frameLimit = CheckBox(this).apply { text="Frame limiter"; isChecked=prefs.getBoolean("frame_limit", true); setTextColor(getColor(R.color.textPrimary)) }
        val vsync = CheckBox(this).apply { text="VSync (when renderer available)"; isChecked=prefs.getBoolean("vsync", true); setTextColor(getColor(R.color.textPrimary)) }
        val audioSync = CheckBox(this).apply { text="Audio sync (when audio implemented)"; isChecked=prefs.getBoolean("audio_sync", true); setTextColor(getColor(R.color.textPrimary)) }
        col.addView(frameLimit); col.addView(vsync); col.addView(audioSync)

        val status = TextView(this).apply {
            setTextColor(getColor(R.color.colorAccent))
            textSize = 12f
            text = "Selected renderer: $rendererState"
        }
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
            val selectedRenderer = applyRendererSelection(renderer.selectedItemPosition)
            val caps = try { NativeBridge.nativeGetRendererCapabilities() } catch (_: Throwable) { "native unavailable" }
            status.text = "Saved locally. Renderer: $selectedRenderer. $caps"
        }
        col.addView(save)

        col.addView(note("\nTransparency: renderer backends and emulation loop are not fully implemented yet; these settings are stored for upcoming integration."))

        setContentView(root)
        title = getString(R.string.settingsTitle)
        supportActionBar?.setDisplayHomeAsUpEnabled(true)
    }

    private fun applyRendererSelection(selection: Int): String = try {
        if (NativeBridge.nativeSetRenderer(selection)) {
            NativeBridge.nativeGetActiveRenderer()
        } else {
            "selection rejected"
        }
    } catch (_: Throwable) {
        "native unavailable"
    }

    override fun onSupportNavigateUp(): Boolean { finish(); return true }
}