#include <jni.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <openssl/crypto.h>
#include "btcF_wallet.h"

static char *copy_passphrase(JNIEnv *env, jbyteArray bytes, size_t *length) {
    jsize n;
    char *buffer;
    if (bytes == NULL || length == NULL) return NULL;
    n = (*env)->GetArrayLength(env, bytes);
    if (n < (jsize)BTCF_WALLET_PASSPHRASE_MIN_SIZE || n > 4096) return NULL;
    buffer = OPENSSL_malloc((size_t)n + 1u);
    if (buffer == NULL) return NULL;
    (*env)->GetByteArrayRegion(env, bytes, 0, n, (jbyte *)buffer);
    if ((*env)->ExceptionCheck(env)) {
        OPENSSL_clear_free(buffer, (size_t)n + 1u);
        return NULL;
    }
    buffer[n] = '\0';
    *length = (size_t)n;
    return buffer;
}

static const char *get_path(JNIEnv *env, jstring path, const char **utf) {
    if (path == NULL || utf == NULL) return NULL;
    *utf = (*env)->GetStringUTFChars(env, path, NULL);
    return *utf;
}

JNIEXPORT jstring JNICALL
Java_org_bitcoinfaucet_wallet_MainActivity_nativeCreateWallet(
    JNIEnv *env, jobject self, jstring path, jbyteArray passphrase, jint version) {
    const char *path_utf = NULL;
    char *pass = NULL;
    size_t pass_size = 0u;
    char address[BTCF_ADDRESS_BUFFER_SIZE] = {0};
    jstring result = NULL;
    (void)self;
    if (version < 0 || version > 255 || get_path(env, path, &path_utf) == NULL) return NULL;
    pass = copy_passphrase(env, passphrase, &pass_size);
    if (pass != NULL &&
        btcF_wallet_create_file(path_utf, pass, pass_size, (uint8_t)version,
                                address, sizeof(address))) {
        result = (*env)->NewStringUTF(env, address);
    }
    OPENSSL_cleanse(address, sizeof(address));
    if (pass != NULL) OPENSSL_clear_free(pass, pass_size + 1u);
    (*env)->ReleaseStringUTFChars(env, path, path_utf);
    return result;
}

JNIEXPORT jstring JNICALL
Java_org_bitcoinfaucet_wallet_MainActivity_nativeGetAddress(
    JNIEnv *env, jobject self, jstring path, jbyteArray passphrase, jint version) {
    const char *path_utf = NULL;
    char *pass = NULL;
    size_t pass_size = 0u;
    char address[BTCF_ADDRESS_BUFFER_SIZE] = {0};
    jstring result = NULL;
    (void)self;
    if (version < 0 || version > 255 || get_path(env, path, &path_utf) == NULL) return NULL;
    pass = copy_passphrase(env, passphrase, &pass_size);
    if (pass != NULL &&
        btcF_wallet_get_address_file(path_utf, pass, pass_size, (uint8_t)version,
                                     address, sizeof(address))) {
        result = (*env)->NewStringUTF(env, address);
    }
    OPENSSL_cleanse(address, sizeof(address));
    if (pass != NULL) OPENSSL_clear_free(pass, pass_size + 1u);
    (*env)->ReleaseStringUTFChars(env, path, path_utf);
    return result;
}

JNIEXPORT jboolean JNICALL
Java_org_bitcoinfaucet_wallet_MainActivity_nativeChangePassphrase(
    JNIEnv *env, jobject self, jstring path, jbyteArray old_passphrase,
    jbyteArray new_passphrase) {
    const char *path_utf = NULL;
    char *old_pass = NULL, *new_pass = NULL;
    size_t old_size = 0u, new_size = 0u;
    jboolean result = JNI_FALSE;
    (void)self;
    if (get_path(env, path, &path_utf) == NULL) return JNI_FALSE;
    old_pass = copy_passphrase(env, old_passphrase, &old_size);
    new_pass = copy_passphrase(env, new_passphrase, &new_size);
    if (old_pass != NULL && new_pass != NULL &&
        btcF_wallet_change_passphrase_file(path_utf, old_pass, old_size,
                                           new_pass, new_size)) result = JNI_TRUE;
    if (old_pass != NULL) OPENSSL_clear_free(old_pass, old_size + 1u);
    if (new_pass != NULL) OPENSSL_clear_free(new_pass, new_size + 1u);
    (*env)->ReleaseStringUTFChars(env, path, path_utf);
    return result;
}

JNIEXPORT jstring JNICALL
Java_org_bitcoinfaucet_wallet_MainActivity_nativeImportWif(
    JNIEnv *env, jobject self, jstring wif, jstring path,
    jbyteArray passphrase, jint wif_version, jint address_version) {
    const char *wif_utf = NULL, *path_utf = NULL;
    char *pass = NULL;
    size_t pass_size = 0u;
    char address[BTCF_ADDRESS_BUFFER_SIZE] = {0};
    jstring result = NULL;
    (void)self;
    if (wif_version < 0 || wif_version > 255 ||
        address_version < 0 || address_version > 255 ||
        wif == NULL || path == NULL) return NULL;
    wif_utf = (*env)->GetStringUTFChars(env, wif, NULL);
    path_utf = (*env)->GetStringUTFChars(env, path, NULL);
    if (wif_utf == NULL || path_utf == NULL) goto done;
    pass = copy_passphrase(env, passphrase, &pass_size);
    if (pass != NULL &&
        btcF_wallet_import_wif_file(wif_utf, (uint8_t)wif_version,
            path_utf, pass, pass_size, (uint8_t)address_version,
            address, sizeof(address))) result = (*env)->NewStringUTF(env, address);
done:
    OPENSSL_cleanse(address, sizeof(address));
    if (pass != NULL) OPENSSL_clear_free(pass, pass_size + 1u);
    if (wif_utf != NULL) (*env)->ReleaseStringUTFChars(env, wif, wif_utf);
    if (path_utf != NULL) (*env)->ReleaseStringUTFChars(env, path, path_utf);
    return result;
}

JNIEXPORT jstring JNICALL
Java_org_bitcoinfaucet_wallet_MainActivity_nativeExportWif(
    JNIEnv *env, jobject self, jstring path, jbyteArray passphrase, jint version) {
    const char *path_utf = NULL;
    char *pass = NULL;
    size_t pass_size = 0u;
    char wif[BTCF_WIF_BUFFER_SIZE] = {0};
    jstring result = NULL;
    (void)self;
    if (version < 0 || version > 255 || get_path(env, path, &path_utf) == NULL) return NULL;
    pass = copy_passphrase(env, passphrase, &pass_size);
    if (pass != NULL &&
        btcF_wallet_export_wif_file(path_utf, pass, pass_size, (uint8_t)version,
                                    wif, sizeof(wif))) result = (*env)->NewStringUTF(env, wif);
    OPENSSL_cleanse(wif, sizeof(wif));
    if (pass != NULL) OPENSSL_clear_free(pass, pass_size + 1u);
    (*env)->ReleaseStringUTFChars(env, path, path_utf);
    return result;
}


JNIEXPORT jstring JNICALL
Java_org_bitcoinfaucet_wallet_MainActivity_nativeGeneratePrivateKey(
    JNIEnv *env, jobject self, jint version) {
    uint8_t private_key[32] = {0};
    char wif[BTCF_WIF_BUFFER_SIZE] = {0};
    jstring result = NULL;
    (void)self;
    if (version < 0 || version > 255) return NULL;
    if (btcF_secp256k1_generate_private_key(private_key) &&
        btcF_wif_encode(private_key, (uint8_t)version, wif, sizeof(wif))) {
        result = (*env)->NewStringUTF(env, wif);
    }
    OPENSSL_cleanse(private_key, sizeof(private_key));
    OPENSSL_cleanse(wif, sizeof(wif));
    return result;
}

JNIEXPORT jstring JNICALL
Java_org_bitcoinfaucet_wallet_MainActivity_nativeOpenPrivateKey(
    JNIEnv *env, jobject self, jstring wif, jint wif_version,
    jint address_version) {
    uint8_t private_key[32] = {0};
    uint8_t public_key[BTCF_SECP256K1_COMPRESSED_PUBLIC_KEY_SIZE] = {0};
    char address[BTCF_ADDRESS_BUFFER_SIZE] = {0};
    const char *wif_utf = NULL;
    jstring result = NULL;
    (void)self;
    if (wif == NULL || wif_version < 0 || wif_version > 255 ||
        address_version < 0 || address_version > 255) return NULL;
    wif_utf = (*env)->GetStringUTFChars(env, wif, NULL);
    if (wif_utf == NULL) goto done;
    if (btcF_wif_decode(wif_utf, (uint8_t)wif_version, private_key) &&
        btcF_secp256k1_public_key(private_key, public_key) &&
        btcF_address_from_public_key(public_key, (uint8_t)address_version,
                                      address, sizeof(address))) {
        result = (*env)->NewStringUTF(env, address);
    }
done:
    if (wif_utf != NULL) (*env)->ReleaseStringUTFChars(env, wif, wif_utf);
    OPENSSL_cleanse(private_key, sizeof(private_key));
    OPENSSL_cleanse(public_key, sizeof(public_key));
    OPENSSL_cleanse(address, sizeof(address));
    return result;
}
