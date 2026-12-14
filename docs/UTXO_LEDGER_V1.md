# BTCF UTXO Ledger Primitive

## Scope

The UTXO ledger is a correctness-first in-memory set of unspent transaction outputs. Each entry is identified by a transaction ID and output index and stores an integer amount plus opaque locking data.

## V1 API

- Create and destroy an empty ledger.
- Add an output, optionally with opaque locking data.
- Query an unspent output amount.
- Spend an existing output exactly once.
- Apply a transaction after validating all referenced inputs, checking value conservation, obtaining authorization approval for every input, and preallocating output storage.
- Return the transaction fee as input value minus output value.

## Transaction application behavior

The btcF_utxo_ledger_apply_transaction function performs a preflight phase before changing the ledger:
1. Validate the transaction's structural encoding.
2. Reject missing or duplicate inputs through UTXO lookup and transaction validation.
3. Sum input and output amounts with supply-bounded arithmetic.
4. Reject outputs exceeding inputs.
5. Invoke the caller-provided authorization callback for every input, passing the previous output's amount and locking data.
6. Reject output outpoint collisions and preallocate output script buffers and ledger capacity.
7. Only after all checks and allocations succeed, remove inputs and insert outputs.

The callback is an integration boundary, not a built-in script engine. It must not be replaced with an unconditional approval callback in production. The transaction signature-hash format, script language, signature verification policy, coinbase/PoF reward path, and consensus rules remain unspecified.

## Limitations

This is still an in-memory primitive with linear lookup. It is not a persistent database, crash-safe journal, block connector, mempool, consensus engine, or reorganization-aware chainstate. The callback interface does not itself prove authorization. No production or Mainnet use is permitted until a normative script/signature model, persistent atomic storage, undo/reorg support, and adversarial testing are complete.

A persistent indexed database, crash-safe batch updates, undo data, and reorganization handling remain required before a public test network or Mainnet.
