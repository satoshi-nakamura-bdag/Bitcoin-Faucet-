package org.bitcoinnetwork.miner

import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.Service
import android.content.Intent
import android.os.Build
import android.os.IBinder
import android.util.Log
import java.io.File
import java.net.HttpURLConnection
import java.net.URL

class BitcoinNetworkNodeService : Service() {
    companion object {
        private const val CHANNEL_ID = "btcn_node_runtime"
        private const val NOTIFICATION_ID = 19444
        private const val BOOTSTRAP_URL = "https://raw.githubusercontent.com/satoshi-nakamura-bdag/Bitcoin-Network/protocol/pon-vsha256-v1/seeds/testnet-v1.txt"
        private const val TAG = "BTCNNodeService"
        init { System.loadLibrary("btcn_node_runtime") }
    }

    private external fun nativeStartNode(dataDir: String, port: Int, peersFile: String): Boolean
    private external fun nativeStopNode()

    override fun onCreate() {
        super.onCreate()
        createNotificationChannel()
        val notification = Notification.Builder(this, CHANNEL_ID)
            .setSmallIcon(android.R.drawable.stat_sys_upload_done)
            .setContentTitle("Bitcoin Network node")
            .setContentText("Discovering BTCN peers over the Internet")
            .setOngoing(true)
            .build()
        startForeground(NOTIFICATION_ID, notification)
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        Thread({
            val peersFile = File(filesDir, "btcn-peers.conf")
            try {
                downloadBootstrapPeers(peersFile)
            } catch (error: Exception) {
                Log.w(TAG, "BTCN bootstrap list unavailable; starting node without outbound peers", error)
                if (!peersFile.exists()) peersFile.writeText("# BTCN bootstrap peers are not published yet.\n")
            }
            if (!nativeStartNode(filesDir.absolutePath, 19444, peersFile.absolutePath)) {
                Log.e(TAG, "Unable to start embedded BTCN node runtime")
                stopSelf(startId)
            }
        }, "btcn-bootstrap-start").start()
        return START_STICKY
    }

    private fun downloadBootstrapPeers(destination: File) {
        val connection = URL(BOOTSTRAP_URL).openConnection() as HttpURLConnection
        connection.requestMethod = "GET"
        connection.connectTimeout = 10_000
        connection.readTimeout = 10_000
        connection.setRequestProperty("Accept", "text/plain")
        connection.setRequestProperty("Cache-Control", "no-cache")
        try {
            check(connection.responseCode == HttpURLConnection.HTTP_OK) {
                "Bootstrap endpoint returned HTTP ${connection.responseCode}"
            }
            val peers = connection.inputStream.bufferedReader(Charsets.UTF_8).useLines { lines ->
                lines.map { it.trim() }
                    .filter { it.isNotEmpty() && !it.startsWith("#") }
                    .onEach { line ->
                        require(line.length <= 255 && line.matches(Regex("[A-Za-z0-9.-]+:[0-9]{1,5}"))) {
                            "Invalid BTCN bootstrap peer entry"
                        }
                        require(line.substringAfterLast(':').toInt() in 1..65535) {
                            "Invalid BTCN bootstrap port"
                        }
                    }
                    .take(16)
                    .toList()
            }
            val temporary = File(destination.parentFile, destination.name + ".tmp")
            temporary.writeText(peers.joinToString(separator = "\n", postfix = if (peers.isEmpty()) "" else "\n"))
            check(temporary.renameTo(destination)) { "Unable to atomically install BTCN peer list" }
            Log.i(TAG, "Loaded ${peers.size} BTCN bootstrap peers")
        } finally {
            connection.disconnect()
        }
    }

    override fun onDestroy() {
        nativeStopNode()
        stopForeground(STOP_FOREGROUND_REMOVE)
        super.onDestroy()
    }

    override fun onBind(intent: Intent?): IBinder? = null

    private fun createNotificationChannel() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            val channel = NotificationChannel(CHANNEL_ID, "Bitcoin Network node", NotificationManager.IMPORTANCE_LOW)
            getSystemService(NotificationManager::class.java).createNotificationChannel(channel)
        }
    }
}
