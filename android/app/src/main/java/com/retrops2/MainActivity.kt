package com.retrops2

import android.content.Intent
import android.os.Bundle
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity
import androidx.core.view.GravityCompat
import androidx.drawerlayout.widget.DrawerLayout
import com.google.android.material.navigation.NavigationView
import androidx.recyclerview.widget.LinearLayoutManager
import androidx.recyclerview.widget.RecyclerView
import org.json.JSONArray
import java.io.File

class MainActivity : AppCompatActivity() {

    private lateinit var drawer: DrawerLayout
    private val recentGames = mutableListOf<GameItem>()
    private lateinit var recentGamesAdapter: GameAdapter

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)

        drawer = findViewById(R.id.drawer_layout)
        val nav = findViewById<NavigationView>(R.id.nav_view)
        val toolbar = findViewById<androidx.appcompat.widget.Toolbar>(R.id.toolbar)
        setSupportActionBar(toolbar)
        toolbar.setNavigationIcon(android.R.drawable.ic_menu_sort_by_size)
        toolbar.setNavigationContentDescription(R.string.open_navigation)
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

        findViewById<android.widget.Button>(R.id.btn_open_bios).setOnClickListener {
            startActivity(Intent(this, BiosManagerActivity::class.java))
        }
        findViewById<android.widget.Button>(R.id.btn_open_games).setOnClickListener {
            startActivity(Intent(this, GameLibraryActivity::class.java))
        }
        findViewById<android.widget.Button>(R.id.btn_open_diagnostics).setOnClickListener {
            startActivity(Intent(this, DiagnosticsActivity::class.java))
        }

        val recentList = findViewById<RecyclerView>(R.id.rv_recent_games)
        recentGamesAdapter = GameAdapter(
            recentGames,
            onAction = { startActivity(Intent(this, GameLibraryActivity::class.java)) },
            onRemove = null,
            actionLabel = getString(R.string.home_library_action)
        )
        recentList.layoutManager = LinearLayoutManager(this)
        recentList.adapter = recentGamesAdapter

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
            getString(R.string.home_bios_ready, File(bios!!).name, ver)
        } else {
            getString(R.string.home_bios_missing, ver)
        }

        recentGames.clear()
        recentGames.addAll(loadRecentGames())
        recentGamesAdapter.notifyDataSetChanged()
        findViewById<RecyclerView>(R.id.rv_recent_games).visibility =
            if (recentGames.isEmpty()) android.view.View.GONE else android.view.View.VISIBLE
        findViewById<TextView>(R.id.tv_recent_empty).visibility =
            if (recentGames.isEmpty()) android.view.View.VISIBLE else android.view.View.GONE
    }

    private fun loadRecentGames(): List<GameItem> {
        val libraryFile = File(filesDir, "game_library.json")
        if (!libraryFile.isFile) return emptyList()
        return try {
            val entries = JSONArray(libraryFile.readText())
            (0 until entries.length()).mapNotNull { index ->
                val entry = entries.optJSONObject(index) ?: return@mapNotNull null
                val path = entry.optString("path")
                if (path.isBlank() || !File(path).isFile) return@mapNotNull null
                GameItem(
                    title = entry.optString("title", File(path).nameWithoutExtension),
                    serial = entry.optString("serial", "Unknown"),
                    region = entry.optString("region", "Unknown"),
                    path = path,
                    sizeBytes = entry.optLong("size", 0),
                    lastPlayed = entry.optLong("lastPlayed", 0)
                )
            }.sortedByDescending { it.lastPlayed }.take(3)
        } catch (_: Exception) {
            emptyList()
        }
    }
}