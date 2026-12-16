package org.bitcoinnetwork.miner

import android.app.Activity
import android.app.AlertDialog
import android.content.Context
import android.content.Intent
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.Typeface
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
import java.util.concurrent.Executors

class MainActivity : Activity() {
    private lateinit var content: LinearLayout
    private var connected = false
    private var p2pStatus = "WAITING"
    @Volatile private var reconnectEnabled = true
    private val reconnectDelayMs = 10_000L
    private val networkMagic = "42544354"
    private val chainId = "50ab5b32f3d1cdb39f02cb88dd2514f532e0803ef4a524ca22f1df37ea2a4ea9"
    private val genesisHash = "b56ba9ee09f2f05318b822d75ac4650ac6e11bfbf583242bccc4e6a0accbcebb"
    private val selectedDevice = "BTCN STARTER"
    private val executor = Executors.newSingleThreadExecutor()
    private val mainHandler = Handler(Looper.getMainLooper())
    private val prefs by lazy { getSharedPreferences("miner_preferences", Context.MODE_PRIVATE) }
    private val rewardAddress get() = prefs.getString("reward_wallet_address", "") ?: ""
    private var activePeerHost: String? = null
    private var activePeerPort = 19444

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        startForegroundService(Intent(this, BitcoinNetworkNodeService::class.java))
        renderDashboard()
        mainHandler.post(bootstrapDiscoveryRunnable)
    }

    override fun onDestroy() {
        reconnectEnabled = false
        mainHandler.removeCallbacksAndMessages(null)
        BtcnP2PClient.disconnect()
        executor.shutdownNow()
        super.onDestroy()
    }

    private fun label(value: String, size: Float = 14f, bold: Boolean = false): TextView =
        TextView(this).apply {
            text = value
            textSize = size
            setTextColor(0xFF17212B.toInt())
            if (bold) setTypeface(typeface, Typeface.BOLD)
            setPadding(0, 7, 0, 7)
        }

    private fun action(value: String, callback: () -> Unit): Button =
        Button(this).apply { text = value; setOnClickListener { callback() } }

    private fun panel(title: String, detail: String, callback: (() -> Unit)? = null) {
        val card = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(18, 14, 18, 14)
            setBackgroundColor(0xFFF0F4F8.toInt())
        }
        card.addView(label(title, 17f, true))
        card.addView(label(detail))
        if (callback != null) card.addView(action("OPEN") { callback() })
        content.addView(card, LinearLayout.LayoutParams(-1, -2).apply { bottomMargin = 12 })
    }

    private fun renderDashboard() {
        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(18, 14, 18, 14)
            setBackgroundColor(0xFFFFFFFF.toInt())
        }
        root.addView(label("BITCOIN NETWORK", 13f, true))
        root.addView(label("MINER", 30f, true))
        root.addView(label("Proof of Network Participation • V-SHA256"))
        val connectionIndicator = label(if (connected) "● CONNECTED" else "● WAITING", 18f, true)
        connectionIndicator.setTextColor(if (connected) 0xFF168447.toInt() else 0xFFB3261E.toInt())
        connectionIndicator.contentDescription = if (connected) "BTCN network connected" else "Waiting for BTCN network connection"
        root.addView(connectionIndicator)
        root.addView(action("NETWORK DETAILS") { showNetworkInfo() })
        val scroll = ScrollView(this)
        content = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; setPadding(0, 12, 0, 12) }
        scroll.addView(content)
        root.addView(scroll, LinearLayout.LayoutParams(-1, 0, 1f))

        panel("P2P NETWORK", p2pStatus) { showNetworkInfo() }
        panel("REWARD WALLET ADDRESS", if (rewardAddress.isBlank()) "No reward address set. Mining rewards cannot be assigned until an address is entered." else rewardAddress) { showRewardWallet() }
        panel("PARTICIPATION ENGINE", "V-SHA256 is a virtual participation scheduler, not physical SHA-256 proof-of-work. Live participation remains disabled until consensus verification and reward accounting are activated.")
        panel("DEVICE CATALOGUE", "Selected: $selectedDevice\nFree and paid virtual device profiles.",) { showDevices() }
        panel("LIVE MINING DATA", if (connected) "Peer handshake verified; transport is reachable. Live VFH/s, VFD, VShare and reward data remain unavailable until the authenticated participation API is implemented." else "VFH/s: —   VFD: —   Accepted VShares: —   Blocks: —   Rewards: —")
        panel("DEPOSITS", "USDT-BEP20 and BTC-BEP20 deposit support is not activated. Deposit addresses must come from a verified BSC deposit service; do not send funds to an unverified address.") { showDepositInfo() }
        root.addView(action("AUTOMATIC INTERNET PEER DISCOVERY") { showNetworkInfo() })
        root.addView(action("NETWORK DETAILS") { showNetworkInfo() })
        root.addView(action("SETTINGS") { showNetworkInfo() })
        setContentView(root)
    }

    private fun showPeerDialog() {
        val fields = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; setPadding(24, 8, 24, 0) }
        val host = EditText(this).apply { hint = "Node hostname or IP"; setText(peerHost); isSingleLine = true }
        val port = EditText(this).apply { hint = "P2P port"; setText(peerPort.toString()); inputType = 2; isSingleLine = true }
        fields.addView(host)
        fields.addView(port)
        AlertDialog.Builder(this).setTitle("Connect to BTCN P2P node")
            .setMessage("Enter the address of an operator-run BTCN Testnet V1 node. The app verifies protocol, chain ID and genesis before reporting PEER HANDSHAKE VERIFIED. This does not activate mining or rewards. Do not enter a website URL.")
            .setView(fields).setNegativeButton("CANCEL", null)
            .setPositiveButton("CONNECT") { _, _ ->
                val h = host.text.toString().trim()
                val p = port.text.toString().toIntOrNull()
                if (h.isBlank() || p == null || p !in 1..65535) {
                    showInfo("Enter a valid node hostname/IP and TCP port.")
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
        connected = false
        p2pStatus = "CONNECTING — $host:$port"
        renderDashboard()
        BtcnP2PClient.connect(host, port, networkMagic, chainId, genesisHash) { status ->
            mainHandler.post {
                p2pStatus = status
                connected = status.startsWith("PEER HANDSHAKE VERIFIED")
                if (status.startsWith("DISCONNECTED") && reconnectEnabled) {
                    mainHandler.removeCallbacks(reconnectRunnable)
                    mainHandler.postDelayed(reconnectRunnable, reconnectDelayMs)
                } else if (connected) {
                    mainHandler.removeCallbacks(reconnectRunnable)
                }
                renderDashboard()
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
            if (!reconnectEnabled || connected) return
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
                renderDashboard()
                mainHandler.postDelayed(this, 5_000L)
                return
            }
            activePeerHost = target.substringBeforeLast(':')
            activePeerPort = target.substringAfterLast(':').toInt()
            connectToPeer(activePeerHost!!, activePeerPort)
        }
    }

    private fun showRewardWallet() {
        val input = EditText(this).apply {
            hint = "Bitcoin Network wallet address"
            setText(rewardAddress)
            isSingleLine = true
        }
        AlertDialog.Builder(this)
            .setTitle("Mining Reward Wallet")
            .setMessage("Paste your public Bitcoin Network receiving address from Bitcoin Network Wallet. Never enter a private key or recovery phrase here.")
            .setView(input)
            .setNegativeButton("CANCEL", null)
            .setPositiveButton("SAVE") { _, _ ->
                val value = input.text.toString().trim()
                if (value.isEmpty()) {
                    showInfo("Enter a receiving address.")
                } else {
                    prefs.edit().putString("reward_wallet_address", value).apply()
                    renderDashboard()
                    showInfo("Address saved on this device. Network-side address validation and reward registration are pending BTCN wallet/RPC integration.")
                }
            }.show()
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
                "The embedded node downloads BTCN bootstrap peers over HTTPS and dials them automatically on TCP port 19444. A live public BTCN bootstrap node is required. Mining is not active and no rewards are being earned."
            )
            .setPositiveButton("OK", null)
            .show()
    }

    private fun showDevices() {
        val names = arrayOf("BTCN STARTER — FREE", "BTCN ASIC S1 — PAID PROFILE", "BTCN ASIC S3 — PAID PROFILE", "BTCN ASIC S5 — PAID PROFILE", "BTCN ASIC X — ENTERPRISE")
        val details = arrayOf(
            "One successful attributed block at most per rolling 24 hours per account; not guaranteed.",
            "Illustrative device design only. Power and price are not finalized.",
            "Illustrative device design only. Power and price are not finalized.",
            "Illustrative device design only. Power and price are not finalized.",
            "Enterprise profile. Parameters pending approval."
        )
        val list = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; setPadding(22, 12, 22, 12) }
        val dialog = AlertDialog.Builder(this).setTitle("Virtual Device Catalogue").setView(list).setNegativeButton("CLOSE", null).create()
        names.forEachIndexed { index, name ->
            val row = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER_VERTICAL; setPadding(0, 10, 0, 10) }
            row.addView(DeviceArtView(this, index), LinearLayout.LayoutParams(104, 76))
            val textColumn = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; setPadding(10, 0, 0, 0) }
            textColumn.addView(label(name, 13f, true))
            textColumn.addView(label(details[index], 12f))
            textColumn.addView(action("SELECT") {
                dialog.dismiss()
                renderDashboard()
            })
            row.addView(textColumn, LinearLayout.LayoutParams(0, -2, 1f))
            list.addView(row)
        }
        dialog.show()
    }

    private fun showDepositInfo() {
        showInfo("USDT-BEP20 and BTC-BEP20 deposits require a verified BNB Smart Chain deposit address, token contract allowlist, confirmation tracking and secure crediting service. No deposit address is currently configured. BTC-BEP20 is the selected deposit-network label. The exact supported asset and contract must be confirmed with the configured deposit provider before deposits are enabled.")
    }

    private fun showInfo(message: String) {
        AlertDialog.Builder(this).setMessage(message).setPositiveButton("OK", null).show()
    }

    private class DeviceArtView(context: Context, private val variant: Int) : View(context) {
        private val paint = Paint(Paint.ANTI_ALIAS_FLAG)
        override fun onDraw(canvas: Canvas) {
            super.onDraw(canvas)
            val w = width.toFloat(); val h = height.toFloat()
            paint.color = 0xFFE0E8F0.toInt()
            canvas.drawRoundRect(4f, 5f, w - 4f, h - 5f, 12f, 12f, paint)
            paint.color = when (variant) { 0 -> 0xFF4C789D.toInt(); 1 -> 0xFF657A8B.toInt(); 2 -> 0xFF3D657D.toInt(); 3 -> 0xFF294C66.toInt(); else -> 0xFF5B536F.toInt() }
            canvas.drawRoundRect(w * .18f, h * .22f, w * .82f, h * .76f, 8f, 8f, paint)
            paint.color = 0xFFB9D9E8.toInt()
            for (i in 0..3) canvas.drawCircle(w * (.30f + i * .13f), h * .43f, 3.5f, paint)
            paint.color = 0xFF263746.toInt()
            canvas.drawRect(w * .28f, h * .58f, w * .72f, h * .63f, paint)
            paint.color = 0xFF83CFA5.toInt()
            canvas.drawCircle(w * .72f, h * .30f, 3f, paint)
        }
    }
}
