package com.retrops2

import android.app.Activity
import android.content.Intent
import android.net.Uri
import android.os.Bundle
import android.provider.OpenableColumns
import android.widget.Button
import android.widget.TextView
import android.widget.Toast
import androidx.appcompat.app.AlertDialog
import androidx.appcompat.app.AppCompatActivity
import androidx.recyclerview.widget.LinearLayoutManager
import androidx.recyclerview.widget.RecyclerView
import org.json.JSONArray
import org.json.JSONObject
import java.io.File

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
            onAction = { item -> showGameDetails(item) },
            onRemove = { item -> removeGame(item) },
            actionLabel = getString(R.string.inspectGame)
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
            statusText.text = "Importing selected game..."
            appImportExecutor.execute {
                var destination: File? = null
                try {
                    val name = queryName(uri) ?: "game_${System.currentTimeMillis()}.iso"
                    val destDir = File(filesDir, "games")
                    destination = createUniqueAppFile(destDir, name, "game_${System.currentTimeMillis()}.iso")
                    copyImportedDocument(contentResolver.openInputStream(uri), destination)
                    val importedFile = destination
                    val info = readIsoInfo(importedFile)
                    val item = GameItem(
                        title = info?.title?.ifEmpty { importedFile.nameWithoutExtension } ?: importedFile.nameWithoutExtension,
                        serial = info?.serial ?: "Unknown",
                        region = info?.region ?: "Unknown",
                        path = importedFile.absolutePath,
                        sizeBytes = importedFile.length(),
                        lastPlayed = 0L
                    )
                    runOnUiThread {
                        if (isFinishing || isDestroyed) {
                            importedFile.delete()
                            return@runOnUiThread
                        }
                        if (games.none { it.path == item.path }) {
                            games.add(item)
                            saveLibrary()
                            adapter.notifyDataSetChanged()
                        }
                        updateStatus()
                        Toast.makeText(this, "Imported: ${item.title}", Toast.LENGTH_SHORT).show()
                    }
                } catch (error: Exception) {
                    destination?.delete()
                    runOnUiThread {
                        if (!isFinishing && !isDestroyed) {
                            Toast.makeText(this, "Import failed: ${error.message}", Toast.LENGTH_LONG).show()
                            updateStatus()
                        }
                    }
                }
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

    private fun showGameDetails(item: GameItem) {
        AlertDialog.Builder(this)
            .setTitle(item.title)
            .setMessage(getString(
                R.string.gameDetailsMessage,
                item.serial,
                item.region,
                item.sizeBytes / (1024 * 1024)
            ))
            .setPositiveButton(android.R.string.ok, null)
            .show()
    }

    private fun removeGame(item: GameItem) {
        games.remove(item)
        saveLibrary()
        adapter.notifyDataSetChanged()
        updateStatus()
        // Do NOT delete the user's original file; we only remove from library.
        // If it was copied into app storage, offer-safe: remove the copy.
        val appGamesDir = File(filesDir, "games")
        val gameFile = File(item.path)
        if (isAppManagedFile(gameFile, appGamesDir)) gameFile.delete()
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