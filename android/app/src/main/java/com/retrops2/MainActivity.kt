package com.retrops2

import android.content.Intent
import android.os.Bundle
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity
import androidx.core.view.GravityCompat
import androidx.drawerlayout.widget.DrawerLayout
import com.google.android.material.navigation.NavigationView
import java.io.File

class MainActivity : AppCompatActivity() {

    private lateinit var drawer: DrawerLayout

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)

        drawer = findViewById(R.id.drawer_layout)
        val nav = findViewById<NavigationView>(R.id.nav_view)
        val toolbar = findViewById<androidx.appcompat.widget.Toolbar>(R.id.toolbar)
        setSupportActionBar(toolbar)
        toolbar.setNavigationIcon(android.R.drawable.ic_menu_sort_by_size)
        toolbar.setNavigationOnClickListener { drawer.openDrawer(GravityCompat.START) }

        nav.setNavigationItemSelectedListener { item ->
            when (item.itemId) {
                R.id.nav_home -> { /* already here */ }
                R.id.nav_games -> startActivity(Intent(this, GameLibraryActivity::class.java))
                R.id.nav_bios -> startActivity(Intent(this, BiosManagerActivity::class.java))
                R.id.nav_settings -> startActivity(Intent(this, SettingsActivity::class.java))
                R.id.nav_controllers -> startActivity(Intent(this, ControllersActivity::class.java))
                R.id.nav_compatibility -> startActivity(Intent(this, CompatibilityActivity::class.java))
                R.id.nav_about -> startActivity(Intent(this, AboutActivity::class.java))
            }
            drawer.closeDrawer(GravityCompat.START)
            true
        }

        findViewById<com.google.android.material.floatingactionbutton.FloatingActionButton>(R.id.fab)
            .setOnClickListener { startActivity(Intent(this, GameLibraryActivity::class.java)) }

        findViewById<android.widget.Button>(R.id.btn_open_diagnostics).setOnClickListener {
            startActivity(Intent(this, DiagnosticsActivity::class.java))
        }

        refreshStatus()
    }

    override fun onResume() {
        super.onResume()
        refreshStatus()
    }

    private fun refreshStatus() {
        val prefs = getSharedPreferences("retrops2_prefs", MODE_PRIVATE)
        val bios = prefs.getString("active_bios_path", null)
        val hasBios = !bios.isNullOrEmpty() && File(bios).exists()
        val subtitle = findViewById<TextView>(R.id.tv_subtitle)
        val ver = try { NativeBridge.nativeGetVersion() } catch (_: Throwable) { "native not loaded" }
        subtitle.text = if (hasBios) {
            "BIOS ready: ${File(bios!!).name}\nCore: $ver"
        } else {
            "No BIOS configured. Open BIOS Manager to import your legally obtained PS2 BIOS.\nCore: $ver"
        }

        val welcome = findViewById<TextView>(R.id.tv_welcome)
        welcome.text = "RetroPS2"
    }
}