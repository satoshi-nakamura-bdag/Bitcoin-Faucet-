# BTCF P2P Headers Message V1

**Status:** Initial transport primitive; not a complete chain synchronization protocol.

## Payload

The `headers` message payload is a canonical CompactSize count followed by exactly that many 116-byte `BTCF-BLOCK-HEADER-V1` encodings. The payload is bounded by the existing 4 MiB P2P frame payload limit. No fixed header-count policy beyond this payload bound is introduced here.

The first header is checked for V1 structural validity. Every subsequent header must be the direct child of the previous header: its height must increment by one and its previous-block hash must equal the preceding header identifier. The decoder rejects non-minimal CompactSize values, truncated or trailing bytes, invalid headers, and discontinuous sequences. Output arrays and counts are cleared on decode failure where their sizes are safely bounded by the API.

## Transport

`btcF_p2p_send_headers_fd` and `btcF_p2p_receive_headers_fd` send and receive the `headers` frame over an already-connected blocking socket. The caller owns socket lifecycle, timeouts, peer scoring, request correlation, and the policy for accepting a branch.

## Limitations

This message transports headers only. It does not request or transfer full blocks, validate PoF commitments, verify transaction execution, calculate cumulative chain weight, select a best chain, persist headers, or provide BFT finality. The first header's parent context must be checked by the caller against its known chain state. The current P2P session/request manager is not yet integrated with this message handler.

`btcF_p2p_headers_extend_tip` additionally verifies that a decoded batch starts immediately after the caller's known tip. Callers should use it before accepting the batch into their header store; this helper does not choose among competing branches.
