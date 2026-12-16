package org.bitcoinfaucet.wallet

import android.app.Activity
import android.app.AlertDialog
import android.content.ClipData
import android.content.ClipboardManager
import android.content.Context
import android.content.Intent
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.view.Gravity
import android.view.View
import android.widget.Button
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import java.io.File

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
    private var p2pStatus = "WAITING"
    private val networkConnected get() = p2pStatus.startsWith("PEER HANDSHAKE VERIFIED")
    @Volatile private var reconnectEnabled = true
    private val reconnectDelayMs = 10_000L
    private val prefs by lazy { getSharedPreferences("wallet_preferences", Context.MODE_PRIVATE) }
    private val mainHandler = Handler(Looper.getMainLooper())
    private val networkMagic = "42544354"
    private val chainId = "50ab5b32f3d1cdb39f02cb88dd2514f532e0803ef4a524ca22f1df37ea2a4ea9"
    private val genesisHash = "b56ba9ee09f2f05318b822d75ac4650ac6e11bfbf583242bccc4e6a0accbcebb"
    private var activePeerHost: String? = null
    private var activePeerPort = 19444

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        startForegroundService(Intent(this, BitcoinNetworkNodeService::class.java))
        currentAddress = ""
        privateKey = ""
        showAccessScreen()
        mainHandler.post(bootstrapDiscoveryRunnable)
    }

    override fun onDestroy() {
        reconnectEnabled = false
        mainHandler.removeCallbacksAndMessages(null)
        BtcnP2PClient.disconnect()
        super.onDestroy()
    }

    private fun text(value: String, size: Float = 16f): TextView =
        TextView(this).apply { text = value; textSize = size; setPadding(0, 8, 0, 8) }

    private fun button(label: String, action: () -> Unit): Button =
        Button(this).apply { text = label; setOnClickListener { action() } }

    private fun networkIndicator(): TextView = text(
        if (networkConnected) "● CONNECTED" else "● WAITING",
        16f
    ).apply {
        setTextColor(if (networkConnected) 0xFF168447.toInt() else 0xFFB3261E.toInt())
        setTypeface(typeface, android.graphics.Typeface.BOLD)
        contentDescription = if (networkConnected) "BTCN network connected" else "Waiting for BTCN network connection"
    }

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
        body.addView(networkIndicator())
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
        body.addView(text(p2pStatus, 14f))
        body.addView(button("AUTOMATIC INTERNET PEER DISCOVERY") { showNetworkInfo() })
        body.addView(text("The wallet discovers BTCN peers from the published HTTPS bootstrap list and verifies the Testnet identity automatically.", 14f))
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
        body.addView(networkIndicator())
        body.addView(text(p2pStatus, 14f))
        body.addView(button("AUTOMATIC INTERNET PEER DISCOVERY") { showNetworkInfo() })
        body.addView(button("TESTNET NETWORK DETAILS") { showNetworkInfo() })
    }

    private fun showPeerDialog() {
        val fields = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; setPadding(24, 8, 24, 0) }
        val host = EditText(this).apply { hint = "Node hostname or IP"; setText(peerHost); isSingleLine = true }
        val port = EditText(this).apply { hint = "P2P port"; setText(peerPort.toString()); inputType = 2; isSingleLine = true }
        fields.addView(host)
        fields.addView(port)
        AlertDialog.Builder(this).setTitle("Connect to BTCN P2P node")
            .setMessage("Enter an operator-run BTCN Testnet V1 node. The app verifies protocol, chain ID and genesis, then reports PEER HANDSHAKE VERIFIED. This is transport-only, not wallet synchronization. Never enter a private key here.")
            .setView(fields).setNegativeButton("CANCEL", null)
            .setPositiveButton("CONNECT") { _, _ ->
                val h = host.text.toString().trim()
                val p = port.text.toString().toIntOrNull()
                if (h.isBlank() || p == null || p !in 1..65535) {
                    showMessage("Enter a valid node hostname/IP and TCP port.")
                } else {
                    activePeerHost = h
                    activePeerPort = p
                    connectToPeer(h, p)
                }
            }.show()
    }

    private fun connectToPeer(host: String, port: Int) {
        activePeerHost = host
        activePeerPort = port
        mainHandler.removeCallbacks(bootstrapDiscoveryRunnable)
        p2pStatus = "CONNECTING — $host:$port"
        BtcnP2PClient.connect(host, port, networkMagic, chainId, genesisHash) { status ->
            mainHandler.post {
                p2pStatus = status
                if (status.startsWith("DISCONNECTED") && reconnectEnabled) {
                    mainHandler.removeCallbacks(reconnectRunnable)
                    mainHandler.postDelayed(reconnectRunnable, reconnectDelayMs)
                } else if (status.startsWith("PEER HANDSHAKE VERIFIED")) {
                    mainHandler.removeCallbacks(reconnectRunnable)
                }
                if (currentAddress.isNotBlank()) showDashboard() else showAccessScreen()
            }
        }
    }

    private val reconnectRunnable = Runnable {
        val host = activePeerHost
        if (reconnectEnabled && !host.isNullOrBlank()) connectToPeer(host, activePeerPort)
        else if (reconnectEnabled) mainHandler.post(bootstrapDiscoveryRunnable)
    }

    private val bootstrapDiscoveryRunnable = object : Runnable {
        override fun run() {
            if (!reconnectEnabled || networkConnected) return
            val peersFile = File(filesDir, "btcn-peers.conf")
            val target = try {
                peersFile.takeIf { it.isFile }?.readLines()?.firstOrNull { line ->
                    val value = line.trim()
                    val port = value.substringAfterLast(':').toIntOrNull()
                    value.isNotEmpty() && !value.startsWith("#") &&
                        value.matches(Regex("[A-Za-z0-9.-]+:[0-9]{1,5}")) &&
                        port != null && port in 1..65535
                }?.trim()
            } catch (_: Exception) { null }
            if (target == null) {
                p2pStatus = "WAITING — no BTCN bootstrap peers published"
                if (currentAddress.isNotBlank()) showDashboard() else showAccessScreen()
                mainHandler.postDelayed(this, 5_000L)
                return
            }
            activePeerHost = target.substringBeforeLast(':')
            activePeerPort = target.substringAfterLast(':').toInt()
            connectToPeer(activePeerHost!!, activePeerPort)
        }
    }

    private fun showNetworkInfo() {
        AlertDialog.Builder(this)
            .setTitle("Bitcoin Network Testnet V1")
            .setMessage(
                "Network: BTCN Testnet V1\n" +
                "Protocol: 2\n" +
                "Network magic: 42544354\n" +
                "P2P port: 19444\n" +
                "Genesis: b56ba9ee09f2f05318b822d75ac4650ac6e11bfbf583242bccc4e6a0accbcebb\n" +
                "Chain ID: 50ab5b32f3d1cdb39f02cb88dd2514f532e0803ef4a524ca22f1df37ea2a4ea9\n\n" +
                "The app automatically downloads the BTCN peer list over HTTPS and dials listed peers on TCP port 19444. The bootstrap list must contain at least one live BTCN node."
            )
            .setPositiveButton("OK", null)
            .show()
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
        body.addView(button("TESTNET NETWORK DETAILS") { showNetworkInfo() })
        body.addView(text("The embedded node downloads the BTCN bootstrap peer list over HTTPS and dials listed peers automatically on TCP port 19444.", 14f))
        body.addView(button("AUTOMATIC INTERNET PEER DISCOVERY") { showNetworkInfo() })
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
