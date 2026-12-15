#ifndef BTCN_PROTOCOL_IDENTITY_V2_H
#define BTCN_PROTOCOL_IDENTITY_V2_H

/*
 * Bitcoin Network protocol identity constants.
 *
 * These identifiers define the V2 namespace only. They do not change V1
 * wire encodings, persisted data, address formats, or consensus rules.
 */
#define BTCN_PROTOCOL_NAMESPACE "BTCN"
#define BTCN_NETWORK_NAME "Bitcoin Network"
#define BTCN_CONSENSUS_NAME "Proof of Network Participation"
#define BTCN_CONSENSUS_ID "PoNP"
#define BTCN_PARTICIPATION_ENGINE_NAME "V-SHA256"

/* Participation accounting is not BFT voting power or validator stake. */
#define BTCN_PARTICIPATION_GRANTS_BFT_POWER 0
#define BTCN_VSHA256_CONSENSUS_ACTIVATED 0

#endif
