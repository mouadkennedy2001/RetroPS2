package com.retrops2

import android.content.Intent
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import androidx.test.uiautomator.By
import androidx.test.uiautomator.UiDevice
import androidx.test.uiautomator.Until
import java.io.File
import java.io.IOException
import java.io.ByteArrayInputStream
import java.util.regex.Pattern
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith

@RunWith(AndroidJUnit4::class)
class AppDemoCaptureTest {
    @Test
    fun appImportsAreUniqueAndScoped() {
        val context = InstrumentationRegistry.getInstrumentation().targetContext
        val importDirectory = File(context.cacheDir, "import-safety").apply {
            deleteRecursively()
            mkdirs()
        }

        val first = createUniqueAppFile(importDirectory, "game.iso", "game.iso")
        first.writeText("first")
        val second = createUniqueAppFile(importDirectory, "game.iso", "game.iso")
        second.writeText("second")
        assertEquals("game (1).iso", second.name)
        assertEquals("first", first.readText())
        assertTrue(isAppManagedFile(first, importDirectory))

        val siblingDirectory = File(context.cacheDir, "import-safety-neighbor").apply { mkdirs() }
        val outsideFile = File(siblingDirectory, "user.iso").apply { writeText("keep") }
        assertFalse(isAppManagedFile(outsideFile, importDirectory))

        val failedImport = createUniqueAppFile(importDirectory, "empty.iso", "empty.iso")
        try {
            copyImportedDocument(null, failedImport)
            throw AssertionError("Missing input stream should fail")
        } catch (_: IOException) {
            assertFalse(failedImport.exists())
        }

        val copiedFile = createUniqueAppFile(importDirectory, "copy.bin", "copy.bin")
        copyImportedDocument(ByteArrayInputStream(byteArrayOf(1, 2, 3)), copiedFile)
        assertEquals(3L, copiedFile.length())
        importDirectory.deleteRecursively()
        siblingDirectory.deleteRecursively()
    }

    @Test
    fun captureCurrentAppScreens() {
        val instrumentation = InstrumentationRegistry.getInstrumentation()
        val context = instrumentation.targetContext
        val device = UiDevice.getInstance(instrumentation)
        val captureDirectory = File(context.filesDir, "demo-captures")
        captureDirectory.deleteRecursively()
        assertTrue(captureDirectory.mkdirs())

        context.startActivity(Intent(context, MainActivity::class.java).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK))
        waitFor(device, "BIOS NOT CONFIGURED")
        capture(device, "home", captureDirectory)

        device.findObject(By.text(context.getString(R.string.home_bios_action))).click()
        waitFor(device, "Import BIOS")
        capture(device, "bios", captureDirectory)
        device.pressBack()
        waitFor(device, "GAME LIBRARY")

        device.findObject(By.text(context.getString(R.string.home_games_action))).click()
        waitFor(device, "Import ISO")
        capture(device, "games", captureDirectory)
        device.pressBack()
        waitFor(device, "EE / ELF DIAGNOSTICS")

        device.findObject(By.desc(context.getString(R.string.open_navigation))).click()
        device.findObject(By.text(context.getString(R.string.settingsTitle))).click()
        waitFor(device, "Graphics / Performance Settings")
        capture(device, "settings", captureDirectory)
        device.pressBack()
        waitFor(device, "EE / ELF DIAGNOSTICS")

        device.findObject(By.text(context.getString(R.string.home_diagnostics_action))).click()
        waitFor(device, "Diagnostic mode")
        capture(device, "diagnostics", captureDirectory)
    }

    private fun waitFor(device: UiDevice, expectedText: String) {
        val textPattern = Pattern.compile("(?i).*${Pattern.quote(expectedText)}.*")
        assertTrue("Expected screen text: $expectedText", device.wait(Until.hasObject(By.text(textPattern)), 10_000))
        device.waitForIdle()
    }

    private fun capture(device: UiDevice, name: String, directory: File) {
        assertTrue("Could not capture $name screen", device.takeScreenshot(File(directory, "$name.png")))
    }
}