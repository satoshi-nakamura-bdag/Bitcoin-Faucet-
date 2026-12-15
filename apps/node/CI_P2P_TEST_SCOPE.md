# BTCN Core P2P CI Test Scope

This marker ensures the BTCN P2P integration workflow runs on the active Testnet V1 branch.

The integration currently launches two independent node processes on the same CI runner and verifies:
- node startup and diagnostic health endpoint;
- direct TCP P2P version/verack handshake;
- matching BTCN Testnet V1 identity;
- bounded linear header synchronization and persistent header-store validation;
- outbound reconnection after the remote peer process restarts.

This is a local process integration test. It does not establish public Internet reachability, permanent hosting, full block/transaction synchronization, BFT, or PoNP activation.
