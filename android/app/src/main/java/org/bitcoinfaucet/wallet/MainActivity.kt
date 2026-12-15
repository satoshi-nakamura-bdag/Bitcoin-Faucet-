package org.bitcoinfaucet.wallet

import android.app.Activity
import android.content.ClipData
import android.content.ClipboardManager
import android.content.Context
import android.content.Intent
import android.net.Uri
import android.os.Bundle
import android.text.InputType
import android.view.Gravity
import android.view.ViewGroup
import android.widget.Button
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import java.io.File
import java.io.FileInputStream
import java.io.FileOutputStream

class MainActivity : Activity() {
    companion object {
        init { System.loadLibrary("btcF_wallet") }
        private const val DEVELOPMENT_ADDRESS_VERSION = 0x42
    }

    private external fun nativeCreateWallet(path: String, passphrase: ByteArray, version: Int): String?
    private external fun nativeGetAddress(path: String, passphrase: ByteArray, version: Int): String?
    private external fun nativeChangePassphrase(path: String, oldPassphrase: ByteArray, newPassphrase: ByteArray): Boolean

    private lateinit var status: TextView
    private lateinit var addressView: TextView
    private lateinit var passphrase: EditText
    private lateinit var confirmation: EditText
    private lateinit var newPassphrase: EditText
    private lateinit var oldPassphrase: EditText

    private val walletFile: File by lazy { File(noBackupFilesDir, "btcf-wallet-v1.dat") }
    private val backupTempFile: File by lazy { File(cacheDir, "btcf-wallet-import.tmp") }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        buildScreen()
        status.text = if (walletFile.exists()) {
            "An encrypted local wallet exists on this device. Unlock it to view its address."
        } else {
            "No local wallet exists yet. Create one to generate a new private key on this device."
        }
    }

    private fun passwordField(hintText: String): EditText = EditText(this).apply {
        hint = hintText
        inputType = InputType.TYPE_CLASS_TEXT or InputType.TYPE_TEXT_VARIATION_PASSWORD
        isSingleLine = true
    }

    private fun buildScreen() {
        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(28, 28, 28, 28)
        }
        val scroll = ScrollView(this)
        val content = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            layoutParams = ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT
            )
        }
        content.addView(TextView(this).apply {
            text = "BITCOIN FAUCET"
            textSize = 13f
            letterSpacing = 0.18f
        })
        content.addView(TextView(this).apply {
            text = "BTCF Wallet"
            textSize = 30f
            setPadding(0, 8, 0, 16)
        })
        content.addView(TextView(this).apply {
            text = "Experimental local wallet"
            textSize = 16f
        })
        content.addView(TextView(this).apply {
            text = "IMPORTANT: BTCF Mainnet is not launched and its official address and WIF version bytes have not been approved. This build uses address version 0x42 for local development only. Do not send funds to this address."
            textSize = 14f
            setPadding(0, 12, 0, 18)
        })
        status = TextView(this).apply {
            textSize = 14f
            setPadding(0, 8, 0, 12)
        }
        content.addView(status)
        passphrase = passwordField("Wallet passphrase (minimum 12 characters)")
        confirmation = passwordField("Confirm passphrase")
        content.addView(passphrase)
        content.addView(confirmation)
        content.addView(Button(this).apply {
            text = "Create encrypted wallet"
            setOnClickListener { createWallet() }
        })
        content.addView(Button(this).apply {
            text = "Unlock wallet"
            setOnClickListener { unlockWallet() }
        })
        content.addView(Button(this).apply {
            text = "Export encrypted wallet backup"
            setOnClickListener { exportBackup() }
        })
        content.addView(Button(this).apply {
            text = "Import encrypted wallet backup"
            setOnClickListener { importBackup() }
        })

        addressView = TextView(this).apply {
            textSize = 14f
            setTextIsSelectable(true)
            setPadding(0, 14, 0, 8)
        }
        content.addView(addressView)
        content.addView(Button(this).apply {
            text = "Copy development address"
            setOnClickListener {
                val value = addressView.text.toString()
                if (value.isNotBlank()) {
                    val clipboard = getSystemService(Context.CLIPBOARD_SERVICE) as ClipboardManager
                    clipboard.setPrimaryClip(ClipData.newPlainText("BTCF development address", value))
                    status.text = "Development address copied. It cannot receive Mainnet BTCF."
                }
            }
        })

        content.addView(TextView(this).apply {
            text = "Change wallet passphrase"
            textSize = 18f
            setPadding(0, 24, 0, 6)
        })
        oldPassphrase = passwordField("Current passphrase")
        newPassphrase = passwordField("New passphrase (minimum 12 characters)")
        content.addView(oldPassphrase)
        content.addView(newPassphrase)
        content.addView(Button(this).apply {
            text = "Change passphrase"
            setOnClickListener { changePassphrase() }
        })

        content.addView(TextView(this).apply {
            text = "Security and current limitations\n• The private key is generated locally and stored in an encrypted app-private file.\n• Android cloud backup is disabled. Export the encrypted backup and keep it and the passphrase separately.\n• WIF export is disabled until BTCF's official WIF prefix is approved. No recovery phrase is used.\n• This version does not connect to a BTCF node and has no balance, send, receive, or transaction history functions.\n• Do not use this development build to store funds."
            textSize = 13f
            setPadding(0, 24, 0, 24)
        })
        scroll.addView(content)
        root.addView(scroll, LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.MATCH_PARENT
        ))
        setContentView(root)
    }

    private fun consume(edit: EditText): ByteArray {
        val value = edit.text.toString().toByteArray(Charsets.UTF_8)
        edit.text?.clear()
        return value
    }

    private fun clearAllInputs() {
        passphrase.text?.clear()
        confirmation.text?.clear()
        oldPassphrase.text?.clear()
        newPassphrase.text?.clear()
    }

    private fun createWallet() {
        val first = consume(passphrase)
        val second = consume(confirmation)
        try {
            if (first.size < 12 || !first.contentEquals(second)) {
                status.text = "Passphrases must match and contain at least 12 characters."
                return
            }
            if (walletFile.exists()) {
                status.text = "A wallet file already exists. Unlock it or back it up before replacing anything."
                return
            }
            val address = nativeCreateWallet(walletFile.absolutePath, first, DEVELOPMENT_ADDRESS_VERSION)
            if (address == null) {
                status.text = "Wallet creation failed. No wallet was confirmed."
                addressView.text = ""
            } else {
                status.text = "Encrypted wallet created locally. This is a development-only address."
                addressView.text = address
            }
        } finally {
            first.fill(0)
            second.fill(0)
            clearAllInputs()
        }
    }

    private fun unlockWallet() {
        val secret = consume(passphrase)
        try {
            if (secret.size < 12) {
                status.text = "Enter the wallet passphrase (at least 12 characters)."
                return
            }
            val target = if (pendingRestore) backupTempFile else walletFile
            val address = nativeGetAddress(target.absolutePath, secret, DEVELOPMENT_ADDRESS_VERSION)
            if (address == null) {
                status.text = "Unable to unlock wallet. Check the passphrase and wallet file."
                addressView.text = ""
            } else {
                if (pendingRestore) {
                    if (!backupTempFile.renameTo(walletFile)) {
                        status.text = "Backup validated, but final import failed. The temporary file remains in app cache."
                        return
                    }
                    pendingRestore = false
                }
                status.text = "Wallet unlocked. The address below is development-only."
                addressView.text = address
            }
        } finally {
            secret.fill(0)
            clearAllInputs()
        }
    }

    private fun exportBackup() {
        if (!walletFile.exists()) {
            status.text = "Create or import a wallet before exporting a backup."
            return
        }
        val intent = Intent(Intent.ACTION_CREATE_DOCUMENT).apply {
            addCategory(Intent.CATEGORY_OPENABLE)
            type = "application/octet-stream"
            putExtra(Intent.EXTRA_TITLE, "btcf-wallet-encrypted-backup.dat")
        }
        startActivityForResult(intent, 4101)
    }

    private fun importBackup() {
        if (walletFile.exists()) {
            status.text = "A wallet already exists. Export its backup and move it safely before restoring another wallet."
            return
        }
        val intent = Intent(Intent.ACTION_OPEN_DOCUMENT).apply {
            addCategory(Intent.CATEGORY_OPENABLE)
            type = "application/octet-stream"
        }
        startActivityForResult(intent, 4102)
    }

    private var pendingRestore = false

    @Deprecated("Uses the platform document picker for broad Android compatibility.")
    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (resultCode != RESULT_OK || data?.data == null) return
        val uri: Uri = data.data!!
        try {
            when (requestCode) {
                4101 -> {
                    contentResolver.openOutputStream(uri, "w")?.use { output ->
                        FileInputStream(walletFile).use { input -> input.copyTo(output) }
                    } ?: throw IllegalStateException("Unable to open backup destination")
                    status.text = "Encrypted wallet backup exported. Keep it and the passphrase separately."
                }
                4102 -> {
                    contentResolver.openInputStream(uri)?.use { input ->
                        FileOutputStream(backupTempFile, false).use { output -> input.copyTo(output) }
                    } ?: throw IllegalStateException("Unable to open selected backup")
                    if (backupTempFile.length() != 81L) {
                        backupTempFile.delete()
                        throw IllegalArgumentException("Unsupported wallet backup size")
                    }
                    pendingRestore = true
                    status.text = "Backup copied temporarily. Enter its passphrase above, then tap Unlock wallet to validate and import it."
                }
            }
        } catch (error: Exception) {
            status.text = "Backup operation failed: " + (error.message ?: "unknown error")
        }
    }

    private fun changePassphrase() {
        val old = consume(oldPassphrase)
        val fresh = consume(newPassphrase)
        try {
            if (old.size < 12 || fresh.size < 12) {
                status.text = "Both passphrases must contain at least 12 characters."
                return
            }
            status.text = if (nativeChangePassphrase(walletFile.absolutePath, old, fresh)) {
                "Wallet passphrase changed successfully."
            } else {
                "Passphrase change failed. The previous wallet file should remain intact."
            }
        } finally {
            old.fill(0)
            fresh.fill(0)
            clearAllInputs()
        }
    }
}
