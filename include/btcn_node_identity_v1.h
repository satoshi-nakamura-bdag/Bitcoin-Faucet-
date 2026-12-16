#ifndef BTCN_NODE_IDENTITY_V1_H
#define BTCN_NODE_IDENTITY_V1_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define BTCN_NODE_ID_V1_PUBLIC_KEY_SIZE 32u
#define BTCN_NODE_ID_V1_SIZE 32u
#define BTCN_NODE_ID_V1_SIGNATURE_SIZE 64u
/* Node ID is derived only from the Ed25519 public key, never from an endpoint. */
bool btcn_node_id_v1_from_ed25519_public_key(const uint8_t public_key[BTCN_NODE_ID_V1_PUBLIC_KEY_SIZE], uint8_t node_id[BTCN_NODE_ID_V1_SIZE]);
/* Verify proof of possession over a fresh caller-generated, one-time challenge. */
bool btcn_node_identity_v1_verify_challenge(const uint8_t public_key[BTCN_NODE_ID_V1_PUBLIC_KEY_SIZE], const uint8_t *challenge, size_t challenge_size, const uint8_t signature[BTCN_NODE_ID_V1_SIGNATURE_SIZE]);
#endif
