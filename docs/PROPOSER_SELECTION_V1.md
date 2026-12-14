# Proposer Selection Primitive V1 (Experimental)

## Scope

This module provides deterministic, independently reproducible index selection
from a canonical sorted candidate list. It uses SHA-256 with the domain
`BTCF-PROPOSER-SELECT-V1` and rejection sampling over a 64-bit digest prefix
to avoid modulo bias.

## Critical security boundary

The 32-byte randomness seed is an external input. This code does not create,
authenticate, beacon, commit, reveal, or distribute randomness. Until a public
randomness protocol and its anti-bias/withholding protections are specified,
the output is only a deterministic selection result for testing. It is not
secure production proposer election and must not be used to authorize blocks.

Candidate IDs must be unique and strictly lexicographically sorted. The proof
contains the seed, retry counter, and selected index; verifiers recompute the
result from the same chain, epoch, slot, and candidate set.

The 1024-attempt bound is a defensive implementation limit. Failure returns
false. Candidate weighting, validator/proposer admission, epoch freezing,
fallback behavior, and cryptographic randomness remain UNSET.

## Tests

Tests cover deterministic verification, slot binding, and rejection of a
non-canonical candidate list. This is not a complete PoF or consensus test.
