#!/usr/bin/env bash
set -euo pipefail
NODE="$1"; FIXTURE="$2"; TMP="$(mktemp -d)"; A_PID=""; B_PID=""
cleanup(){ [ -z "$A_PID" ] || kill "$A_PID" 2>/dev/null || true; [ -z "$B_PID" ] || kill "$B_PID" 2>/dev/null || true; wait 2>/dev/null || true; rm -rf "$TMP"; }
trap cleanup EXIT
A_PORT=29441; B_PORT=29442
"$FIXTURE" seed "$TMP/a.blocks" "$TMP/a.headers"
"$NODE" --listen "$A_PORT" --headers-file "$TMP/a.headers" --blocks-file "$TMP/a.blocks" >"$TMP/a.log" 2>&1 & A_PID=$!
for _ in $(seq 1 50); do grep -q "listening on port $A_PORT" "$TMP/a.log" && break; kill -0 "$A_PID" 2>/dev/null || { cat "$TMP/a.log"; exit 1; }; sleep 0.1; done
"$NODE" --listen "$B_PORT" --headers-file "$TMP/b.headers" --blocks-file "$TMP/b.blocks" --connect "127.0.0.1:$A_PORT" >"$TMP/b.log" 2>&1 & B_PID=$!
for _ in $(seq 1 100); do "$FIXTURE" check "$TMP/b.blocks" >/dev/null 2>&1 && break; kill -0 "$B_PID" 2>/dev/null || { cat "$TMP/b.log"; exit 1; }; sleep 0.1; done
"$FIXTURE" check "$TMP/b.blocks"
kill "$B_PID"; wait "$B_PID" || true; B_PID=""
"$NODE" --listen "$B_PORT" --headers-file "$TMP/b.headers" --blocks-file "$TMP/b.blocks" --connect "127.0.0.1:$A_PORT" >"$TMP/b-restart.log" 2>&1 & B_PID=$!
for _ in $(seq 1 50); do grep -q "listening on port $B_PORT" "$TMP/b-restart.log" && break; kill -0 "$B_PID" 2>/dev/null || { cat "$TMP/b-restart.log"; exit 1; }; sleep 0.1; done
"$FIXTURE" check "$TMP/b.blocks"
echo "PASS: full block transfer, Merkle/header verification, durable storage, restart recovery."
