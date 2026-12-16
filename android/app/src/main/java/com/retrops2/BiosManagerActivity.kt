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
import java.io.File

class BiosManagerActivity : AppCompatActivity() {

    private lateinit var statusText: TextView
    private lateinit var listView: RecyclerView
    private val biosItems = mutableListOf<BiosItem>()
    private lateinit var adapter: BiosAdapter

    companion object {
        private const val REQUEST_IMPORT_BIOS = 1001
        private const val PREFS = "retrops2_prefs"
        private const val KEY_ACTIVE_BIOS = "active_bios_path"
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_bios_manager)
        supportActionBar?.setDisplayHomeAsUpEnabled(true)
        title = getString(R.string.biosManagerTitle)

        statusText = findViewById(R.id.tv_bios_status)
        listView = findViewById(R.id.rv_bios_list)
        adapter = BiosAdapter(biosItems,
            onSelect = { item -> setActiveBios(item) },
            onRemove = { item -> removeBios(item) }
        )
        listView.layoutManager = LinearLayoutManager(this)
        listView.adapter = adapter

        findViewById<Button>(R.id.btn_import_bios).setOnClickListener { importBios() }
        findViewById<Button>(R.id.btn_rescan_bios).setOnClickListener { scanBios() }

        scanBios()
    }

    override fun onSupportNavigateUp(): Boolean {
        finish()
        return true
    }

    private fun importBios() {
        val intent = Intent(Intent.ACTION_OPEN_DOCUMENT).apply {
            addCategory(Intent.CATEGORY_OPENABLE)
            type = "*/*"
            putExtra(Intent.EXTRA_MIME_TYPES, arrayOf("application/octet-stream", "application/x-binary", "*/*"))
        }
        startActivityForResult(intent, REQUEST_IMPORT_BIOS)
    }

    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (requestCode == REQUEST_IMPORT_BIOS && resultCode == Activity.RESULT_OK) {
            val uri = data?.data ?: return
            statusText.text = "Importing BIOS..."
            appImportExecutor.execute {
                var destination: File? = null
                try {
                    val name = queryName(uri) ?: "bios_${System.currentTimeMillis()}.bin"
                    val destDir = File(filesDir, "bios")
                    destination = createUniqueAppFile(destDir, name, "bios_${System.currentTimeMillis()}.bin")
                    copyImportedDocument(contentResolver.openInputStream(uri), destination)
                    val importedFile = destination
                    runOnUiThread {
                        if (isFinishing || isDestroyed) {
                            importedFile.delete()
                            return@runOnUiThread
                        }
                        validateAndAdd(importedFile.absolutePath, importedFile.name)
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
            val nameIndex = cursor.getColumnIndex(OpenableColumns.DISPLAY_NAME)
            if (cursor.moveToFirst() && nameIndex >= 0) return cursor.getString(nameIndex)
        }
        return null
    }

    private fun validateAndAdd(path: String, name: String) {
        val file = File(path)
        if (!file.exists()) {
            Toast.makeText(this, "File not found", Toast.LENGTH_SHORT).show()
            return
        }
        val size = file.length()
        // Basic structural validation: PS2 BIOS is typically 4MB, 2MB, or 512KB
        val validSizes = listOf(512L * 1024, 1024L * 1024, 2L * 1024 * 1024, 4L * 1024 * 1024)
        val sizeOk = validSizes.contains(size)

        // Try native validation if available
        val nativeResult = try {
            NativeBridge.nativeValidateBios(path)
        } catch (_: Throwable) {
            null
        }

        val hasData = hasNonZeroBiosData(file)
        val isValid = nativeResult?.isValid ?: (sizeOk && hasData)
        val region = nativeResult?.region?.ifEmpty { detectRegionHeuristic(file) } ?: detectRegionHeuristic(file)
        val version = nativeResult?.version ?: "Unknown"
        val error = when {
            nativeResult != null && !nativeResult.isValid -> nativeResult.error
            !sizeOk -> "Invalid size (${size} bytes). Expected 512KB/1MB/2MB/4MB."
            !hasData -> "BIOS data appears empty/zeroed."
            else -> ""
        }

        val item = BiosItem(name, path, region, version, size, isValid, error)
        // Replace if same path exists
        val idx = biosItems.indexOfFirst { it.path == path }
        if (idx >= 0) biosItems[idx] = item else biosItems.add(item)
        adapter.notifyDataSetChanged()
        updateStatus()

        if (isValid) {
            Toast.makeText(this, "BIOS imported: $name ($region)", Toast.LENGTH_SHORT).show()
            // Auto-select if none active
            if (getActiveBiosPath().isNullOrEmpty()) setActiveBios(item)
        } else {
            Toast.makeText(this, "BIOS invalid: $error", Toast.LENGTH_LONG).show()
        }
    }

    private fun detectRegionHeuristic(file: File): String {
        // Very basic heuristic: read a small chunk and look for known markers.
        // Real detection is done in native core; this is a UI-side fallback.
        return try {
            val bytes = ByteArray(0x1000)
            val n = file.inputStream().use { it.read(bytes) }
            if (n <= 0) return "Unknown"
            val text = String(bytes, 0, n, Charsets.US_ASCII)
            val lower = text.lowercase()
            when {
                lower.contains("europe") -> "Europe"
                lower.contains("america") || lower.contains("usa") -> "USA"
                lower.contains("japan") -> "Japan"
                else -> "Unknown"
            }
        } catch (_: Exception) {
            "Unknown"
        }
    }

    private fun hasNonZeroBiosData(file: File): Boolean = try {
        file.inputStream().use { input ->
            val sample = ByteArray(4096)
            var bytesRead = 0
            while (bytesRead < sample.size) {
                val count = input.read(sample, bytesRead, sample.size - bytesRead)
                if (count < 0) break
                bytesRead += count
            }
            (0 until bytesRead step 16).any { sample[it] != 0.toByte() }
        }
    } catch (_: Exception) {
        false
    }

    private fun scanBios() {
        biosItems.clear()
        val dir = File(filesDir, "bios")
        if (dir.exists()) {
            dir.listFiles()?.forEach { f ->
                if (f.isFile) validateAndAddSilent(f)
            }
        }
        adapter.notifyDataSetChanged()
        updateStatus()
    }

    private fun validateAndAddSilent(file: File) {
        val size = file.length()
        val validSizes = listOf(512L * 1024, 1024L * 1024, 2L * 1024 * 1024, 4L * 1024 * 1024)
        val sizeOk = validSizes.contains(size)
        val hasData = hasNonZeroBiosData(file)
        val nativeResult = try { NativeBridge.nativeValidateBios(file.absolutePath) } catch (_: Throwable) { null }
        val isValid = nativeResult?.isValid ?: (sizeOk && hasData)
        val region = nativeResult?.region?.ifEmpty { detectRegionHeuristic(file) } ?: detectRegionHeuristic(file)
        val version = nativeResult?.version ?: "Unknown"
        val error = when {
            nativeResult != null && !nativeResult.isValid -> nativeResult.error
            !sizeOk -> "Invalid size"
            !hasData -> "BIOS data appears empty/zeroed."
            else -> ""
        }
        biosItems.add(BiosItem(file.name, file.absolutePath, region, version, size, isValid, error))
    }

    private fun setActiveBios(item: BiosItem) {
        if (!item.isValid) {
            Toast.makeText(this, "Cannot select invalid BIOS", Toast.LENGTH_SHORT).show()
            return
        }
        getSharedPreferences(PREFS, MODE_PRIVATE).edit().putString(KEY_ACTIVE_BIOS, item.path).apply()
        adapter.activePath = item.path
        adapter.notifyDataSetChanged()
        updateStatus()
        Toast.makeText(this, "Active BIOS: ${item.name}", Toast.LENGTH_SHORT).show()
    }

    private fun removeBios(item: BiosItem) {
        val active = getActiveBiosPath()
        biosItems.remove(item)
        if (active == item.path) {
            getSharedPreferences(PREFS, MODE_PRIVATE).edit().remove(KEY_ACTIVE_BIOS).apply()
        }
        // Only remove the copied file inside app storage; never touch user's original
        val appBiosDir = File(filesDir, "bios")
        val biosFile = File(item.path)
        if (isAppManagedFile(biosFile, appBiosDir)) biosFile.delete()
        adapter.activePath = getActiveBiosPath()
        adapter.notifyDataSetChanged()
        updateStatus()
    }

    private fun getActiveBiosPath(): String? =
        getSharedPreferences(PREFS, MODE_PRIVATE).getString(KEY_ACTIVE_BIOS, null)

    private fun updateStatus() {
        val active = getActiveBiosPath()
        val activeItem = biosItems.find { it.path == active }
        statusText.text = when {
            activeItem != null -> "Active: ${activeItem.name} (${activeItem.region}) — ${activeItem.version}"
            biosItems.isEmpty() -> "No BIOS imported. Import a legally obtained PS2 BIOS to continue."
            else -> "No active BIOS selected. Tap a valid BIOS to select it."
        }
        adapter.activePath = active
    }
}

data class BiosItem(
    val name: String,
    val path: String,
    val region: String,
    val version: String,
    val sizeBytes: Long,
    val isValid: Boolean,
    val error: String
)