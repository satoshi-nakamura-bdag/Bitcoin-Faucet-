package org.bitcoinnetwork.miner

import java.io.DataInputStream
import java.io.DataOutputStream
import java.net.InetSocketAddress
import java.net.Socket
import java.net.SocketTimeoutException
import java.security.MessageDigest
import java.security.SecureRandom
import java.util.concurrent.ConcurrentHashMap

internal object BtcnP2PClient {
    private const val HEADER_SIZE = 24
    private const val MAX_PAYLOAD = 4 * 1024 * 1024
    private val random = SecureRandom()
    private val seenNonces = ConcurrentHashMap.newKeySet<Long>()
    @Volatile private var socket: Socket? = null
    @Volatile private var running = false

    fun connect(host: String, port: Int, magicHex: String, chainHex: String, genesisHex: String,
                callback: (String) -> Unit) {
        Thread({
            disconnect()
            try {
                val magic = decodeHex(magicHex, 4)
                val chain = decodeHex(chainHex, 32)
                val genesis = decodeHex(genesisHex, 32)
                require(magic.any { it.toInt() != 0 } && chain.any { it.toInt() != 0 } && genesis.any { it.toInt() != 0 }) {
                    "Network identity fields cannot be all zero."
                }
                require(host.isNotBlank() && port in 1..65535) { "Invalid peer address." }
                val peer = Socket()
                peer.tcpNoDelay = true
                peer.soTimeout = 15_000
                peer.connect(InetSocketAddress(host, port), 10_000)
                val input = DataInputStream(peer.getInputStream())
                val output = DataOutputStream(peer.getOutputStream())
                val localNonce = random.nextLong().let { if (it == 0L) 1L else it }
                val version = ByteArray(104)
                putU32(version, 0, 2)
                putU32(version, 4, 2)
                putU64(version, 8, 0)
                putU64(version, 16, System.currentTimeMillis() / 1000L)
                putU64(version, 24, localNonce)
                putU64(version, 32, 0)
                System.arraycopy(chain, 0, version, 40, 32)
                System.arraycopy(genesis, 0, version, 72, 32)
                writeFrame(output, magic, "version", version)
                val remote = readFrame(input, magic)
                require(remote.first == "version" && remote.second.size == 104) { "Invalid peer version message." }
                val payload = remote.second
                val minVersion = getU32(payload, 0)
                val maxVersion = getU32(payload, 4)
                val remoteTimestamp = getU64(payload, 16)
                val remoteNonce = getU64(payload, 24)
                require(minVersion > 0 && maxVersion >= minVersion && minVersion <= 2L && maxVersion >= 2L) {
                    "No compatible P2P protocol version."
                }
                require(remoteNonce != 0L && remoteNonce != localNonce) { "Invalid peer nonce." }
                require(remoteTimestamp > 0L && kotlin.math.abs((System.currentTimeMillis() / 1000L) - remoteTimestamp) <= 300L) {
                    "Peer clock differs by more than 300 seconds."
                }
                require(payload.copyOfRange(40, 72).contentEquals(chain)) { "Peer chain ID mismatch." }
                require(payload.copyOfRange(72, 104).contentEquals(genesis)) { "Peer genesis hash mismatch." }
                require(seenNonces.add(remoteNonce)) { "Peer nonce replay detected." }
                writeFrame(output, magic, "verack", ByteArray(0))
                val ack = readFrame(input, magic)
                require(ack.first == "verack" && ack.second.isEmpty()) { "Peer did not complete verack." }
                peer.soTimeout = 25_000
                socket = peer
                running = true
                callback("PEER HANDSHAKE VERIFIED — P2P v2; chain ID and genesis match. Chain sync, transaction relay and mining APIs are not active.")
                var pendingPing: Long? = null
                while (running && !peer.isClosed) {
                    val frame = try { readFrame(input, magic) } catch (_: SocketTimeoutException) {
                        require(pendingPing == null) { "Peer did not answer the keepalive ping." }
                        val nonce = random.nextLong().let { if (it == 0L) 1L else it }
                        val ping = ByteArray(8)
                        putU64(ping, 0, nonce)
                        writeFrame(output, magic, "ping", ping)
                        pendingPing = nonce
                        continue
                    }
                    when (frame.first) {
                        "ping" -> {
                            require(frame.second.size == 8) { "Invalid ping payload." }
                            writeFrame(output, magic, "pong", frame.second)
                        }
                        "pong" -> {
                            require(frame.second.size == 8 && pendingPing != null && getU64(frame.second, 0) == pendingPing) { "Unexpected pong response." }
                            pendingPing = null
                        }
                        "getheaders" -> {
                            require(frame.second.size == 12) { "Invalid getheaders payload." }
                            val requestedHeaders = getU32(frame.second, 8)
                            require(requestedHeaders in 1L..2000L) { "getheaders limit is outside protocol bounds." }
                            // Wallet and miner are lightweight clients; they do not advertise header-serving service.
                        }
                        else -> throw IllegalStateException("Unsupported peer command: ${frame.first}")
                    }
                }
            } catch (error: Exception) {
                disconnect()
                callback("DISCONNECTED — ${error.message ?: "P2P connection failed"}")
            }
        }, "btcn-p2p-client").apply { isDaemon = true; start() }
    }

    @Synchronized fun disconnect() {
        running = false
        try { socket?.close() } catch (_: Exception) { }
        socket = null
    }

    private fun decodeHex(value: String, size: Int): ByteArray {
        val clean = value.trim()
        require(clean.length == size * 2 && clean.all { it in "0123456789abcdefABCDEF" }) {
            "Expected ${size * 2} hexadecimal characters."
        }
        return ByteArray(size) { index -> clean.substring(index * 2, index * 2 + 2).toInt(16).toByte() }
    }

    private fun putU32(out: ByteArray, offset: Int, value: Long) {
        for (i in 0..3) out[offset + i] = (value ushr (8 * i)).toByte()
    }
    private fun putU64(out: ByteArray, offset: Int, value: Long) {
        for (i in 0..7) out[offset + i] = (value ushr (8 * i)).toByte()
    }
    private fun getU32(input: ByteArray, offset: Int): Long {
        var value = 0L
        for (i in 0..3) value = value or ((input[offset + i].toLong() and 255L) shl (8 * i))
        return value
    }
    private fun getU64(input: ByteArray, offset: Int): Long {
        var value = 0L
        for (i in 0..7) value = value or ((input[offset + i].toLong() and 255L) shl (8 * i))
        return value
    }

    private fun checksum(payload: ByteArray): ByteArray {
        val digest = MessageDigest.getInstance("SHA-256")
        return digest.digest(digest.digest(payload)).copyOfRange(0, 4)
    }

    private fun writeFrame(out: DataOutputStream, magic: ByteArray, command: String, payload: ByteArray) {
        require(command.isNotEmpty() && command.length <= 12 && command.all { it in 'a'..'z' || it in '0'..'9' || it == '_' })
        require(payload.size <= MAX_PAYLOAD)
        val header = ByteArray(HEADER_SIZE)
        System.arraycopy(magic, 0, header, 0, 4)
        System.arraycopy(command.toByteArray(Charsets.US_ASCII), 0, header, 4, command.length)
        putU32(header, 16, payload.size.toLong())
        System.arraycopy(checksum(payload), 0, header, 20, 4)
        out.write(header)
        out.write(payload)
        out.flush()
    }

    private fun readFrame(input: DataInputStream, magic: ByteArray): Pair<String, ByteArray> {
        val header = ByteArray(HEADER_SIZE)
        input.readFully(header)
        require(header.copyOfRange(0, 4).contentEquals(magic)) { "Network magic mismatch." }
        val commandBytes = header.copyOfRange(4, 16)
        val end = commandBytes.indexOf(0.toByte()).let { if (it < 0) 12 else it }
        require(end > 0 && commandBytes.drop(end).all { it.toInt() == 0 }) { "Invalid P2P command field." }
        val command = commandBytes.copyOfRange(0, end).toString(Charsets.US_ASCII)
        require(command.all { it in 'a'..'z' || it in '0'..'9' || it == '_' }) { "Invalid P2P command." }
        val length = getU32(header, 16)
        require(length in 0..MAX_PAYLOAD.toLong()) { "P2P payload exceeds limit." }
        val payload = ByteArray(length.toInt())
        input.readFully(payload)
        require(checksum(payload).contentEquals(header.copyOfRange(20, 24))) { "P2P checksum mismatch." }
        return command to payload
    }
}
