# BTCF UTXO Ledger Primitive

## Scope

The UTXO ledger is the Bitcoin-style unspent-output set used as the basis for balance and double-spend validation. Each entry is identified by a transaction ID and output index and stores an integer amount in base units.

## V1 in-memory API

- Create and destroy an empty ledger.
- Add an output, rejecting zero values, values above the supply cap, and duplicate outpoints.
- Query an unspent output amount.
- Spend an existing output exactly once.
- Count current entries.

The implementation uses a dynamically allocated in-memory array. Lookup is linear and is suitable only as a correctness-first primitive and test harness, not as a production-scale database.

## Deliberate limitations

This module does not apply transactions atomically, validate unlocking data, verify signatures, calculate fees, create PoF rewards, persist state, or support chain reorganizations. Callers must not treat a successful lookup as authorization to spend. Consensus integration must validate the full transaction and all input scripts before mutating state.

A persistent indexed database, crash-safe batch updates, undo data, and reorganization handling are required before a public test network or mainnet.
