#include <jni.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int btcn_node_run(int argc, char **argv);
void btcn_node_prepare_start(void);
void btcn_node_request_stop(void);

typedef struct {
    char data_dir[1024];
    char port[6];
    char peers_file[1100];
} btcn_runtime_args;

static pthread_mutex_t runtime_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_t runtime_thread;
static int runtime_active;

static void *btcn_runtime_worker(void *opaque)
{
    btcn_runtime_args *args = (btcn_runtime_args *)opaque;
    char headers_path[1100];
    char blocks_path[1100];
    char peer_book_path[1100];
    char *argv[11];
    int result;
    if (args == NULL) return NULL;
    if (snprintf(headers_path, sizeof(headers_path), "%s/btcn-testnet-headers.dat", args->data_dir) >= (int)sizeof(headers_path) ||
        snprintf(blocks_path, sizeof(blocks_path), "%s/btcn-testnet-blocks.dat", args->data_dir) >= (int)sizeof(blocks_path) ||
        snprintf(peer_book_path, sizeof(peer_book_path), "%s/btcn-testnet-peerbook.dat", args->data_dir) >= (int)sizeof(peer_book_path)) {
        free(args);
        return NULL;
    }
    argv[0] = (char *)"btcn-node";
    argv[1] = (char *)"--listen";
    argv[2] = args->port;
    argv[3] = (char *)"--headers-file";
    argv[4] = headers_path;
    argv[5] = (char *)"--blocks-file";
    argv[6] = blocks_path;
    argv[7] = (char *)"--peers-file";
    argv[8] = args->peers_file;
    argv[9] = (char *)"--peer-book-file";
    argv[10] = peer_book_path;
    result = btcn_node_run(11, argv);
    (void)result;
    free(args);
    (void)pthread_mutex_lock(&runtime_mutex);
    runtime_active = 0;
    (void)pthread_mutex_unlock(&runtime_mutex);
    return NULL;
}

static jboolean btcn_start_node(JNIEnv *env, jstring data_dir, jint port, jstring peers_file)
{
    const char *path;
    const char *peer_path;
    btcn_runtime_args *args;
    int result;
    if (data_dir == NULL || peers_file == NULL || port < 1 || port > 65535) return JNI_FALSE;
    path = (*env)->GetStringUTFChars(env, data_dir, NULL);
    if (path == NULL) return JNI_FALSE;
    peer_path = (*env)->GetStringUTFChars(env, peers_file, NULL);
    if (peer_path == NULL) {
        (*env)->ReleaseStringUTFChars(env, data_dir, path);
        return JNI_FALSE;
    }
    args = (btcn_runtime_args *)calloc(1u, sizeof(*args));
    if (args == NULL || strlen(path) >= sizeof(args->data_dir) ||
        strlen(peer_path) >= sizeof(args->peers_file)) {
        free(args);
        (*env)->ReleaseStringUTFChars(env, data_dir, path);
        (*env)->ReleaseStringUTFChars(env, peers_file, peer_path);
        return JNI_FALSE;
    }
    (void)memcpy(args->data_dir, path, strlen(path) + 1u);
    (void)memcpy(args->peers_file, peer_path, strlen(peer_path) + 1u);
    (void)snprintf(args->port, sizeof(args->port), "%d", (int)port);
    (*env)->ReleaseStringUTFChars(env, data_dir, path);
    (*env)->ReleaseStringUTFChars(env, peers_file, peer_path);

    (void)pthread_mutex_lock(&runtime_mutex);
    if (runtime_active) {
        (void)pthread_mutex_unlock(&runtime_mutex);
        free(args);
        return JNI_TRUE;
    }
    btcn_node_prepare_start();
    runtime_active = 1;
    result = pthread_create(&runtime_thread, NULL, btcn_runtime_worker, args);
    if (result != 0) runtime_active = 0;
    (void)pthread_mutex_unlock(&runtime_mutex);
    if (result != 0) free(args);
    return result == 0 ? JNI_TRUE : JNI_FALSE;
}

static void btcn_stop_node(void)
{
    pthread_t thread;
    int should_join;
    (void)pthread_mutex_lock(&runtime_mutex);
    should_join = runtime_active;
    thread = runtime_thread;
    (void)pthread_mutex_unlock(&runtime_mutex);
    if (should_join) {
        btcn_node_request_stop();
        (void)pthread_join(thread, NULL);
    }
}

JNIEXPORT jboolean JNICALL
Java_org_bitcoinfaucet_wallet_BitcoinNetworkNodeService_nativeStartNode(
    JNIEnv *env, jobject thiz, jstring data_dir, jint port, jstring peers_file)
{
    (void)thiz;
    return btcn_start_node(env, data_dir, port, peers_file);
}

JNIEXPORT void JNICALL
Java_org_bitcoinfaucet_wallet_BitcoinNetworkNodeService_nativeStopNode(
    JNIEnv *env, jobject thiz)
{
    (void)env; (void)thiz;
    btcn_stop_node();
}

JNIEXPORT jboolean JNICALL
Java_org_bitcoinnetwork_miner_BitcoinNetworkNodeService_nativeStartNode(
    JNIEnv *env, jobject thiz, jstring data_dir, jint port, jstring peers_file)
{
    (void)thiz;
    return btcn_start_node(env, data_dir, port, peers_file);
}

JNIEXPORT void JNICALL
Java_org_bitcoinnetwork_miner_BitcoinNetworkNodeService_nativeStopNode(
    JNIEnv *env, jobject thiz)
{
    (void)env; (void)thiz;
    btcn_stop_node();
}
