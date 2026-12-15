package org.bitcoinfaucet.wallet

import android.app.Activity
import android.app.AlertDialog
import android.content.ClipData
import android.content.ClipboardManager
import android.content.Context
import android.os.Bundle
import android.view.ViewGroup
import android.widget.Button
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView

class MainActivity : Activity() {
    companion object {
        init { System.loadLibrary("btcF_wallet") }
        private const val DEV_VERSION = 0x42
    }

    private external fun nativeGeneratePrivateKey(version: Int): String?
    private external fun nativeOpenPrivateKey(wif: String, wifVersion: Int, addressVersion: Int): String?
    private lateinit var keyInput: EditText
    private lateinit var status: TextView
    private lateinit var address: TextView

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val page = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(28, 32, 28, 24)
        }
        val scroll = ScrollView(this)
        val content = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        content.addView(TextView(this).apply {
            text = "BITCOIN NETWORK"
            textSize = 13f
            letterSpacing = .18f
        })
        content.addView(TextView(this).apply {
            text = "Bitcoin Network Wallet"
            textSize = 29f
            setPadding(0, 12, 0, 18)
        })
        content.addView(TextView(this).apply {
            text = "Development build only. Mainnet address and private-key formats are not approved. Never send funds to this wallet."
            textSize = 14f
            setPadding(0, 0, 0, 20)
        })
        content.addView(Button(this).apply {
            text = "GENERATE PRIVATE KEY"
            setOnClickListener { generateKey() }
        })
        keyInput = EditText(this).apply {
            hint = "Enter your private key (WIF)"
            isSingleLine = true
            setPadding(0, 18, 0, 18)
        }
        content.addView(keyInput)
        content.addView(Button(this).apply {
            text = "OPEN WALLET"
            setOnClickListener { openWallet() }
        })
        status = TextView(this).apply {
            textSize = 14f
            setPadding(0, 22, 0, 10)
        }
        address = TextView(this).apply {
            textSize = 16f
            setTextIsSelectable(true)
            setPadding(0, 8, 0, 12)
        }
        content.addView(status)
        content.addView(address)
        content.addView(Button(this).apply {
            text = "COPY ADDRESS"
            setOnClickListener {
                val value = address.text.toString()
                if (value.isNotBlank()) {
                    val clipboard = getSystemService(Context.CLIPBOARD_SERVICE) as ClipboardManager
                    clipboard.setPrimaryClip(ClipData.newPlainText("Development address", value))
                    status.text = "Development address copied."
                }
            }
        })
        content.addView(TextView(this).apply {
            text = "Keep your private key offline and secret. Anyone who obtains it can control the wallet. This build does not connect to a node and cannot send, receive, or display real BTC balances."
            textSize = 13f
            setPadding(0, 28, 0, 12)
        })
        scroll.addView(content)
        page.addView(scroll, LinearLayout.LayoutParams(-1, -1))
        setContentView(page)
    }

    private fun generateKey() {
        val key = nativeGeneratePrivateKey(DEV_VERSION)
        if (key == null) {
            status.text = "Key generation failed. No key was created."
            return
        }
        keyInput.setText(key)
        AlertDialog.Builder(this)
            .setTitle("Your private key")
            .setMessage("$key\n\nWrite it down and keep it offline. Never share it. This is a development-only key.")
            .setPositiveButton("COPY PRIVATE KEY") { _, _ ->
                val clipboard = getSystemService(Context.CLIPBOARD_SERVICE) as ClipboardManager
                clipboard.setPrimaryClip(ClipData.newPlainText("Private key", key))
                status.text = "Private key copied. Keep it secret and clear the clipboard."
            }
            .setNegativeButton("CLOSE", null)
            .show()
    }

    private fun openWallet() {
        val key = keyInput.text.toString().trim()
        if (key.isEmpty()) {
            status.text = "Enter a private key first."
            return
        }
        val result = nativeOpenPrivateKey(key, DEV_VERSION, DEV_VERSION)
        if (result == null) {
            address.text = ""
            status.text = "Invalid private key or unsupported development format."
        } else {
            address.text = result
            status.text = "Wallet opened. Development address:"
        }
    }
}
