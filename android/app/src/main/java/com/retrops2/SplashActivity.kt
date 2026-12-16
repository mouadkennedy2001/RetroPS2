package com.retrops2

import android.content.Intent
import android.os.Bundle
import androidx.appcompat.app.AppCompatActivity

class SplashActivity : AppCompatActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        // Route to BIOS setup if no valid BIOS is configured, else to main.
        val prefs = getSharedPreferences("retrops2_prefs", MODE_PRIVATE)
        val bios = prefs.getString("active_bios_path", null)
        val hasBios = !bios.isNullOrEmpty() && java.io.File(bios).exists()
        if (hasBios) {
            startActivity(Intent(this, MainActivity::class.java))
        } else {
            // Show main which will guide to BIOS manager; keep flow simple and honest.
            startActivity(Intent(this, MainActivity::class.java))
        }
        finish()
    }
}