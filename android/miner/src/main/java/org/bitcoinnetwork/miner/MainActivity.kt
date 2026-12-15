package org.bitcoinnetwork.miner

import android.app.Activity
import android.app.AlertDialog
import android.content.Context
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
import java.util.concurrent.Executors

class MainActivity : Activity() {
    private lateinit var content: LinearLayout
    private lateinit var connectionButton: Button
    private var connected = false
    private var p2pStatus = "P2P NOT CONNECTED"
    private val networkPrefs by lazy { getSharedPreferences("btcn_p2p", Context.MODE_PRIVATE) }
    private var selectedDevice = "BTCN STARTER"
    private val executor = Executors.newSingleThreadExecutor()
    private val mainHandler = Handler(Looper.getMainLooper())
    private val prefs by lazy { getSharedPreferences("miner_preferences", Context.MODE_PRIVATE) }
    private val rewardAddress get() = prefs.getString("reward_wallet_address", "") ?: ""

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        renderDashboard()
    }

    override fun onDestroy() {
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
        connectionButton = action(if (connected) "🟢 P2P CONNECTED" else "🔴 P2P NOT CONNECTED") { showNetworkSettings() }
        connectionButton.setBackgroundColor(if (connected) 0xFF16834A.toInt() else 0xFFB3261E.toInt())
        connectionButton.setTextColor(0xFFFFFFFF.toInt())
        root.addView(connectionButton)
        val scroll = ScrollView(this)
        content = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; setPadding(0, 12, 0, 12) }
        scroll.addView(content)
        root.addView(scroll, LinearLayout.LayoutParams(-1, 0, 1f))

        panel("P2P NETWORK", p2pStatus) { showNetworkSettings() }
        panel("REWARD WALLET ADDRESS", if (rewardAddress.isBlank()) "No reward address set. Mining rewards cannot be assigned until an address is entered." else rewardAddress) { showRewardWallet() }
        panel("PARTICIPATION ENGINE", "V-SHA256 is a virtual participation scheduler, not physical SHA-256 proof-of-work. Live participation remains disabled until consensus verification and reward accounting are activated.")
        panel("DEVICE CATALOGUE", "Selected: $selectedDevice\nFree and paid virtual device profiles.",) { showDevices() }
        panel("LIVE MINING DATA", if (connected) "Node reachable. Live VFH/s, VFD, VShare and reward data require the authenticated participation API." else "VFH/s: —   VFD: —   Accepted VShares: —   Blocks: —   Rewards: —")
        panel("DEPOSITS", "USDT-BEP20 and BTC-BEP20 deposit support is not activated. Deposit addresses must come from a verified BSC deposit service; do not send funds to an unverified address.") { showDepositInfo() }
        root.addView(action("P2P CONNECTION STATUS") { showNetworkSettings() })
        root.addView(action("SETTINGS") { showNetworkSettings() })
        setContentView(root)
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


    private fun showNetworkSettings() {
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
        form.addView(label("Direct TCP peer connection. No central server. Network identity must match the node.", 13f))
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
                connected = false
                p2pStatus = "P2P CONNECTING…"
                renderDashboard()
                BtcnP2PClient.connect(h, p, m, c, g) { status ->
                    mainHandler.post {
                        p2pStatus = status
                        connected = status.startsWith("CONNECTED")
                        renderDashboard()
                    }
                }
            }.show()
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
                selectedDevice = name.substringBefore(" —")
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
