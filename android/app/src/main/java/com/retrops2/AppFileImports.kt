package com.retrops2

import java.io.File
import java.io.FileOutputStream
import java.io.IOException
import java.io.InputStream
import java.util.concurrent.Executors

internal val appImportExecutor = Executors.newSingleThreadExecutor { task ->
    Thread(task, "retrops2-file-import").apply { isDaemon = true }
}

internal fun createUniqueAppFile(directory: File, requestedName: String, fallbackName: String): File {
    if (!directory.isDirectory && !directory.mkdirs()) {
        throw IOException("Unable to create app storage directory.")
    }

    val safeName = requestedName
        .replace('\\', '/')
        .substringAfterLast('/')
        .trim()
        .takeUnless { it.isEmpty() || it == "." || it == ".." }
        ?: fallbackName
    val extensionStart = safeName.lastIndexOf('.').takeIf { it > 0 } ?: safeName.length
    val baseName = safeName.substring(0, extensionStart)
    val extension = safeName.substring(extensionStart)
    var suffix = 0

    while (true) {
        val candidateName = if (suffix == 0) safeName else "$baseName ($suffix)$extension"
        val candidate = File(directory, candidateName)
        if (candidate.createNewFile()) return candidate
        suffix++
    }
}

internal fun copyImportedDocument(input: InputStream?, destination: File) {
    try {
        val source = input ?: throw IOException("Unable to read the selected document.")
        source.use { stream ->
            FileOutputStream(destination).use { output -> stream.copyTo(output) }
        }
    } catch (error: Exception) {
        destination.delete()
        throw error
    }
}

internal fun isAppManagedFile(file: File, directory: File): Boolean = try {
    file.canonicalFile.parentFile == directory.canonicalFile
} catch (_: IOException) {
    false
}