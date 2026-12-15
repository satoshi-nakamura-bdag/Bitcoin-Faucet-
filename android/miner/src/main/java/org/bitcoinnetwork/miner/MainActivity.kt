package org.bitcoinnetwork.miner

import android.app.Activity
import android.app.AlertDialog
import android.graphics.Typeface
import android.os.Bundle
import android.view.Gravity
import android.widget.Button
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView

class MainActivity : Activity() {
    private lateinit var content: LinearLayout
    private var selectedDevice = "BTCN STARTER"
    private var isPremium = false

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        renderDashboard()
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

    private fun card(title: String, detail: String, buttonText: String, callback: () -> Unit) {
        val panel = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(20, 16, 20, 16)
            setBackgroundColor(0xFFF0F4F8.toInt())
        }
        panel.addView(label(title, 19f, true))
        panel.addView(label(detail))
        panel.addView(action(buttonText, callback))
        content.addView(panel, LinearLayout.LayoutParams(-1, -2).apply { bottomMargin = 14 })
    }

    private fun renderDashboard() {
        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(20, 18, 20, 16)
            setBackgroundColor(0xFFFFFFFF.toInt())
        }
        root.addView(label("BITCOIN NETWORK", 14f, true))
        root.addView(label("MINER", 30f, true))
        root.addView(label("Proof of Network Participation • V-SHA256"))
        val scroll = ScrollView(this)
        content = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        scroll.addView(content)
        root.addView(scroll, LinearLayout.LayoutParams(-1, 0, 1f))

        card("NETWORK STATUS", "OFFLINE\nNode connection: Not configured\nConsensus verification: Inactive", "NETWORK SETTINGS") {
            showInfo("Network connection is not configured. No participation event can be submitted or verified.")
        }
        card("PARTICIPATION ENGINE", "V-SHA256 is the virtual participation scheduler. It is not physical SHA-256 proof-of-work or measured hardware hashrate. Engine activation awaits consensus rules.", "ENGINE DETAILS") {
            showInfo("The engine will only become active after deterministic event verification, replay protection, Sybil controls, canonical state and reward accounting are implemented and tested.")
        }
        card("SELECT DEVICE", "Current selection: $selectedDevice\nDevice profiles do not create blocks or rewards while the network engine is inactive.", "DEVICE CATALOGUE") {
            showDevices()
        }
        card("LIVE MONITOR", "Verified VFH/s: —\nVFD: —\nAccepted VShares: —\nAttributed blocks: —\nRewards: —", "REFRESH STATUS") {
            showInfo("No live values are available because no node is connected. The app will not fabricate hashrate, shares, blocks or rewards.")
        }
        card("ACCOUNT", "Miner identity and account eligibility are not configured.", "ACCOUNT STATUS") {
            showInfo("Account credentials and privacy-preserving anti-Sybil verification must be defined by the network protocol.")
        }
        root.addView(action("SETTINGS") { showSettings() })
        setContentView(root)
    }

    private fun showDevices() {
        val items = arrayOf(
            "BTCN STARTER — FREE — one attributed block at most per rolling 24 hours per account",
            "BTCN ASIC S1 — paid profile — provisional 1.0x illustration",
            "BTCN ASIC S3 — paid profile — provisional 1.5x illustration",
            "BTCN ASIC S5 — paid profile — provisional 2.0x illustration",
            "BTCN ASIC X — enterprise profile — parameters pending"
        )
        AlertDialog.Builder(this)
            .setTitle("Virtual Device Catalogue")
            .setItems(items) { _, which ->
                selectedDevice = when (which) {
                    0 -> "BTCN STARTER"
                    1 -> "BTCN ASIC S1"
                    2 -> "BTCN ASIC S3"
                    3 -> "BTCN ASIC S5"
                    else -> "BTCN ASIC X"
                }
                isPremium = which != 0
                showInfo("$selectedDevice selected. Selection does not activate mining, payment, block production or rewards. Premium purchase is disabled until entitlement and payment rules are finalized.")
                renderDashboard()
            }
            .setNegativeButton("CANCEL", null)
            .show()
    }

    private fun showSettings() {
        AlertDialog.Builder(this)
            .setTitle("Miner Settings")
            .setMessage("Application: Bitcoin Network Miner\nPackage: org.bitcoinnetwork.miner\nWallet: Separate application\nNetwork endpoint: Not configured\nPower mode and background operation: Disabled until verified node integration and device safety controls are implemented.")
            .setPositiveButton("OK", null)
            .show()
    }

    private fun showInfo(message: String) {
        AlertDialog.Builder(this).setMessage(message).setPositiveButton("OK", null).show()
    }
}
