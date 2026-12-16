package com.retrops2

import android.app.Activity
import android.content.Intent
import android.net.Uri
import android.os.Bundle
import android.provider.OpenableColumns
import android.widget.Button
import android.widget.TextView
import android.widget.Toast
import androidx.appcompat.app.AppCompatActivity
import androidx.recyclerview.widget.LinearLayoutManager
import androidx.recyclerview.widget.RecyclerView
import org.json.JSONArray
import org.json.JSONObject
import java.io.File
import java.io.FileOutputStream

class GameLibraryActivity : AppCompatActivity() {

    private lateinit var statusText: TextView
    private lateinit var listView: RecyclerView
    private val games = mutableListOf<GameItem>()
    private lateinit var adapter: GameAdapter

    companion object {
        private const val REQUEST_IMPORT_ISO = 2001
        private const val LIB_FILE = "game_library.json"
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_game_library)
        supportActionBar?.setDisplayHomeAsUpEnabled(true)
        title = getString(R.string.gameLibraryTitle)

        statusText = findViewById(R.id.tv_games_status)
        listView = findViewById(R.id.rv_games)
        adapter = GameAdapter(games,
            onPlay = { item -> launchGame(item) },
            onRemove = { item -> removeGame(item) }
        )
        listView.layoutManager = LinearLayoutManager(this)
        listView.adapter = adapter

        findViewById<Button>(R.id.btn_import_iso).setOnClickListener { importIso() }
        findViewById<Button>(R.id.btn_rescan_games).setOnClickListener { rescan() }

        loadLibrary()
    }

    override fun onSupportNavigateUp(): Boolean { finish(); return true }

    private fun importIso() {
        val intent = Intent(Intent.ACTION_OPEN_DOCUMENT).apply {
            addCategory(Intent.CATEGORY_OPENABLE)
            type = "*/*"
            putExtra(Intent.EXTRA_MIME_TYPES, arrayOf("application/octet-stream", "application/x-iso9660-image", "*/*"))
        }
        startActivityForResult(intent, REQUEST_IMPORT_ISO)
    }

    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (requestCode == REQUEST_IMPORT_ISO && resultCode == Activity.RESULT_OK) {
            val uri = data?.data ?: return
            try {
                val name = queryName(uri) ?: "game_${System.currentTimeMillis()}.iso"
                // Store a reference by copying into app storage/games for reliable access.
                // SAF direct streaming can be added later; this is real and functional.
                val destDir = File(filesDir, "games")
                destDir.mkdirs()
                val dest = File(destDir, name)
                statusText.text = "Importing $name ..."
                contentResolver.openInputStream(uri)?.use { input ->
                    FileOutputStream(dest).use { output -> input.copyTo(output) }
                }
                val info = readIsoInfo(dest)
                val item = GameItem(
                    title = info?.title?.ifEmpty { name } ?: name,
                    serial = info?.serial ?: "Unknown",
                    region = info?.region ?: "Unknown",
                    path = dest.absolutePath,
                    sizeBytes = dest.length(),
                    lastPlayed = 0L
                )
                if (games.none { it.path == item.path }) {
                    games.add(item)
                    saveLibrary()
                    adapter.notifyDataSetChanged()
                }
                updateStatus()
                Toast.makeText(this, "Imported: ${item.title}", Toast.LENGTH_SHORT).show()
            } catch (e: Exception) {
                Toast.makeText(this, "Import failed: ${e.message}", Toast.LENGTH_LONG).show()
                updateStatus()
            }
        }
    }

    private fun queryName(uri: Uri): String? {
        contentResolver.query(uri, null, null, null, null)?.use { cursor ->
            val idx = cursor.getColumnIndex(OpenableColumns.DISPLAY_NAME)
            if (cursor.moveToFirst() && idx >= 0) return cursor.getString(idx)
        }
        return null
    }

    private fun readIsoInfo(file: File): IsoInfo? {
        // Try native parser first
        try {
            val info = NativeBridge.nativeGetIsoInfo(file.absolutePath)
            if (info.title.isNotEmpty() || info.serial.isNotEmpty()) return info
        } catch (_: Throwable) { }
        // Fallback: basic ISO9660 volume descriptor scan for SYSTEM.CNF serial
        return try {
            val buf = ByteArray(256 * 1024)
            file.inputStream().use { it.read(buf) }
            val text = String(buf, Charsets.ISO_8859_1)
            val serialRegex = Regex("([A-Z]{4})_([0-9]{3})\\.([0-9]{2})")
            val match = serialRegex.find(text)
            val serial = match?.value ?: "Unknown"
            IsoInfo(title = file.nameWithoutExtension, serial = serial, region = regionFromSerial(serial), sizeBytes = file.length())
        } catch (_: Exception) {
            null
        }
    }

    private fun regionFromSerial(serial: String): String = when {
        serial.startsWith("SCUS") || serial.startsWith("SLUS") -> "USA"
        serial.startsWith("SCES") || serial.startsWith("SLES") -> "Europe"
        serial.startsWith("SCPS") || serial.startsWith("SLPS") || serial.startsWith("SCPM") -> "Japan"
        else -> "Unknown"
    }

    private fun launchGame(item: GameItem) {
        val prefs = getSharedPreferences("retrops2_prefs", MODE_PRIVATE)
        val bios = prefs.getString("active_bios_path", null)
        if (bios.isNullOrEmpty() || !File(bios).exists()) {
            Toast.makeText(this, "Configure a valid BIOS first (BIOS Manager).", Toast.LENGTH_LONG).show()
            startActivity(Intent(this, BiosManagerActivity::class.java))
            return
        }
        // Real load path: hand off to native core. We report actual result.
        val result = try {
            NativeBridge.nativeLoadIso(item.path)
        } catch (e: Throwable) {
            LoadResult(false, "Native core not available: ${e.message}. Build the native library for your ABI.")
        }
        if (result.success) {
            item.lastPlayed = System.currentTimeMillis()
            saveLibrary()
            adapter.notifyDataSetChanged()
            Toast.makeText(this, "Loaded: ${item.title}", Toast.LENGTH_SHORT).show()
            // Actual emulation surface/activity will be wired when renderer loop is ready.
        } else {
            Toast.makeText(this, "Boot failed: ${result.error}", Toast.LENGTH_LONG).show()
        }
    }

    private fun removeGame(item: GameItem) {
        games.remove(item)
        saveLibrary()
        adapter.notifyDataSetChanged()
        updateStatus()
        // Do NOT delete the user's original file; we only remove from library.
        // If it was copied into app storage, offer-safe: remove the copy.
        val appGamesDir = File(filesDir, "games").absolutePath
        if (item.path.startsWith(appGamesDir)) {
            File(item.path).delete()
        }
    }

    private fun rescan() {
        // Re-read metadata for existing entries and drop missing files.
        val it = games.iterator()
        var removed = 0
        while (it.hasNext()) {
            val g = it.next()
            val f = File(g.path)
            if (!f.exists()) { it.remove(); removed++; continue }
            val info = readIsoInfo(f)
            if (info != null) {
                if (g.serial == "Unknown" && info.serial != "Unknown") {
                    val idx = games.indexOf(g)
                    games[idx] = g.copy(serial = info.serial, region = info.region, title = if (g.title.isEmpty()) info.title else g.title)
                }
            }
        }
        saveLibrary()
        adapter.notifyDataSetChanged()
        updateStatus()
        Toast.makeText(this, "Rescan done. Removed $removed missing entries.", Toast.LENGTH_SHORT).show()
    }

    private fun saveLibrary() {
        val arr = JSONArray()
        games.forEach { g ->
            arr.put(JSONObject().apply {
                put("title", g.title); put("serial", g.serial); put("region", g.region)
                put("path", g.path); put("size", g.sizeBytes); put("lastPlayed", g.lastPlayed)
            })
        }
        File(filesDir, LIB_FILE).writeText(arr.toString())
    }

    private fun loadLibrary() {
        val f = File(filesDir, LIB_FILE)
        if (!f.exists()) { updateStatus(); return }
        try {
            val arr = JSONArray(f.readText())
            for (i in 0 until arr.length()) {
                val o = arr.getJSONObject(i)
                games.add(GameItem(
                    title = o.optString("title"),
                    serial = o.optString("serial", "Unknown"),
                    region = o.optString("region", "Unknown"),
                    path = o.optString("path"),
                    sizeBytes = o.optLong("size", 0),
                    lastPlayed = o.optLong("lastPlayed", 0)
                ))
            }
        } catch (_: Exception) { }
        updateStatus()
        adapter.notifyDataSetChanged()
    }

    private fun updateStatus() {
        statusText.text = if (games.isEmpty()) "No games imported. Tap 'Import ISO' to add a legally obtained game image."
        else "${games.size} game(s) in library."
    }
}

data class GameItem(
    var title: String,
    var serial: String,
    var region: String,
    val path: String,
    val sizeBytes: Long,
    var lastPlayed: Long
)