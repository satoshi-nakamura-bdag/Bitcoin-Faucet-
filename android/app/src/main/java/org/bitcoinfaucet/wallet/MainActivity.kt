package org.bitcoinfaucet.wallet

import android.app.Activity
import android.app.AlertDialog
import android.content.ClipData
import android.content.ClipboardManager
import android.content.Context
import android.os.Bundle
import android.view.Gravity
import android.view.View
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
    private lateinit var root: LinearLayout
    private lateinit var currentAddress: String
    private lateinit var privateKey: String
    private var p2pStatus = "P2P NOT CONNECTED"
    private val networkPrefs by lazy { getSharedPreferences("btcn_p2p", Context.MODE_PRIVATE) }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        currentAddress = ""
        privateKey = ""
        showAccessScreen()
    }

    override fun onDestroy() {
        BtcnP2PClient.disconnect()
        super.onDestroy()
    }

    private fun text(value: String, size: Float = 16f): TextView =
        TextView(this).apply { text = value; textSize = size; setPadding(0, 8, 0, 8) }

    private fun button(label: String, action: () -> Unit): Button =
        Button(this).apply { text = label; setOnClickListener { action() } }

    private fun base(title: String, subtitle: String? = null) {
        root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(22, 18, 22, 18)
        }
        val top = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }
        top.addView(button("☰") { showSideMenu() }, LinearLayout.LayoutParams(56, -2))
        top.addView(TextView(this).apply {
            text = "BITCOIN NETWORK"
            textSize = 15f
            letterSpacing = .16f
            setPadding(12, 8, 0, 8)
        })
        root.addView(top)
        root.addView(text(title, 28f))
        if (subtitle != null) root.addView(text(subtitle, 14f))
        setContentView(root)
    }

    private fun addScrollContent(): LinearLayout {
        val scroll = ScrollView(this)
        val body = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(0, 10, 0, 18)
        }
        scroll.addView(body)
        root.addView(scroll, LinearLayout.LayoutParams(-1, 0, 1f))
        return body
    }

    private fun showAccessScreen() {
        base("Bitcoin Network Wallet", "Development build only. Do not use this build to store real funds.")
        val body = addScrollContent()
        body.addView(button("GENERATE PRIVATE KEY") {
            val generated = nativeGeneratePrivateKey(DEV_VERSION)
            if (generated == null) {
                showMessage("Key generation failed.")
            } else {
                privateKey = generated
                val input = body.findViewWithTag<EditText>("private_key")
                input?.setText(generated)
                showMessage("A development private key was generated. Keep it offline and never share it.")
            }
        })
        val keyInput = EditText(this).apply {
            hint = "Enter private key (WIF)"
            isSingleLine = true
            tag = "private_key"
            setPadding(0, 18, 0, 18)
        }
        body.addView(keyInput)
        body.addView(button("OPEN WALLET") {
            val key = keyInput.text.toString().trim()
            if (key.isEmpty()) {
                showMessage("Enter a private key first.")
            } else {
                val address = nativeOpenPrivateKey(key, DEV_VERSION, DEV_VERSION)
                if (address == null) showMessage("Invalid development private key.")
                else {
                    privateKey = key
                    currentAddress = address
                    showDashboard()
                }
            }
        })
        body.addView(text("This development build has no node connection. Balance, transfers and network receipts are not active.", 14f))
    }

    private fun showDashboard() {
        base("Wallet", "Your Bitcoin Network account")
        val body = addScrollContent()
        body.addView(text("TOTAL BALANCE", 13f))
        body.addView(text("Unavailable", 34f))
        body.addView(text("Node connection required. No real BTCN balance is being reported.", 14f))
        body.addView(button("SEND") { showSend() })
        body.addView(button("RECEIVE") { showReceive() })
        body.addView(text("WALLET ADDRESS", 13f))
        body.addView(text(currentAddress, 14f))
        body.addView(button("COPY ADDRESS") { copyText("Bitcoin Network address", currentAddress) })
        body.addView(text("NETWORK CONNECTION", 13f))
        body.addView(text(p2pStatus, 14f))
        body.addView(button("CONNECT TO P2P PEER") { showP2PConnectDialog() })
        body.addView(button("DISCONNECT") { BtcnP2PClient.disconnect(); p2pStatus = "P2P NOT CONNECTED"; showDashboard() })
    }



    private fun showP2PConnectDialog() {
        val form = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; setPadding(24, 8, 24, 0) }
        fun field(key: String, hintText: String, numeric: Boolean = false): EditText {
            val input = EditText(this).apply {
                hint = hintText
                isSingleLine = true
                setText(networkPrefs.getString(key, ""))
                if (numeric) inputType = 2
            }
            form.addView(input)
            return input
        }
        form.addView(text("Direct peer connection. Network magic, chain ID and genesis hash must match the node exactly.", 13f))
        val host = field("host", "Peer host or IP")
        val port = field("port", "P2P port", true)
        val magic = field("magic", "Network magic — 8 hex characters")
        val chain = field("chain", "Chain ID — 64 hex characters")
        val genesis = field("genesis", "Genesis hash — 64 hex characters")
        AlertDialog.Builder(this).setTitle("Connect to BTCN Peer").setView(form)
            .setNegativeButton("CANCEL", null)
            .setPositiveButton("CONNECT") { _, _ ->
                val h = host.text.toString().trim()
                val p = port.text.toString().trim().toIntOrNull() ?: 0
                val m = magic.text.toString().trim()
                val c = chain.text.toString().trim()
                val g = genesis.text.toString().trim()
                networkPrefs.edit().putString("host", h).putString("port", port.text.toString().trim())
                    .putString("magic", m).putString("chain", c).putString("genesis", g).apply()
                p2pStatus = "P2P CONNECTING…"
                showDashboard()
                BtcnP2PClient.connect(h, p, m, c, g) { status ->
                    runOnUiThread {
                        p2pStatus = status
                        if (currentAddress.isNotBlank()) showDashboard()
                    }
                }
            }.show()
    }

    private fun showSend() {
        base("Send", "Transfer BTCN to another Bitcoin Network address")
        val body = addScrollContent()
        val recipient = EditText(this).apply { hint = "Recipient address"; isSingleLine = true }
        val amount = EditText(this).apply { hint = "Amount (BTCN)"; inputType = 8194 }
        body.addView(text("RECIPIENT ADDRESS"))
        body.addView(recipient)
        body.addView(text("AMOUNT"))
        body.addView(amount)
        body.addView(text("Sending is unavailable until a verified Bitcoin Network node and transaction broadcast service are connected.", 14f))
        body.addView(button("BACK TO WALLET") { showDashboard() })
    }

    private fun showReceive() {
        base("Receive", "Share this address to receive BTCN")
        val body = addScrollContent()
        body.addView(text("YOUR RECEIVING ADDRESS"))
        body.addView(text(currentAddress, 16f))
        body.addView(button("COPY ADDRESS") { copyText("Bitcoin Network address", currentAddress) })
        body.addView(text("Receiving will become active when the wallet is connected to the Bitcoin Network. Do not send real funds to this development address.", 14f))
        body.addView(button("BACK TO WALLET") { showDashboard() })
    }

    private fun showSettings() {
        base("Settings", "Bitcoin Network Wallet preferences")
        val body = addScrollContent()
        body.addView(text("NETWORK"))
        body.addView(text("Bitcoin Network — development environment"))
        body.addView(text("Connection: $p2pStatus"))
        body.addView(button("CONFIGURE / CONNECT P2P PEER") { showP2PConnectDialog() })
        body.addView(text("Direct TCP only. No central server is used. Enter the exact network identity supplied by your BTCN node operator.", 14f))
        body.addView(text("ADDRESS FORMAT"))
        body.addView(text("Current development address encoding is temporary. The dedicated BTCN mainnet address prefix and checksum specification must be finalized before mainnet use.", 14f))
        body.addView(text("SECURITY"))
        body.addView(text("Never share your private key. This build does not encrypt or persist the key as a production wallet.", 14f))
        body.addView(button("BACK TO WALLET") { showDashboard() })
    }

    private fun showSideMenu() {
        val menu = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(24, 24, 24, 24)
        }
        val dialog = AlertDialog.Builder(this).setView(menu).create()
        menu.addView(text("BITCOIN NETWORK", 18f))
        listOf(
            "Wallet" to { showDashboard() },
            "Send" to { showSend() },
            "Receive" to { showReceive() },
            "Settings" to { showSettings() },
            "Lock wallet" to { currentAddress = ""; privateKey = ""; showAccessScreen() }
        ).forEach { (label, action) ->
            menu.addView(button(label) { dialog.dismiss(); action() })
        }
        dialog.show()
    }


    private fun copyText(label: String, value: String) {
        if (value.isBlank()) return
        val clipboard = getSystemService(Context.CLIPBOARD_SERVICE) as ClipboardManager
        clipboard.setPrimaryClip(ClipData.newPlainText(label, value))
        showMessage("$label copied.")
    }

    private fun showMessage(message: String) {
        AlertDialog.Builder(this).setMessage(message).setPositiveButton("OK", null).show()
    }
}
