#!/bin/sh
set -eu

NODE_BIN="$1"
WORK_DIR="$(mktemp -d)"
BASE_PORT=$((30000 + ($$ % 20000)))
PORT_A="$BASE_PORT"
PORT_B=$((BASE_PORT + 1))
PORT_C=$((BASE_PORT + 2))
RPC_PORT=$((BASE_PORT + 3))
MAGIC="4254434e"
CHAIN_ID="1111111111111111111111111111111111111111111111111111111111111111"
GENESIS_HASH="2222222222222222222222222222222222222222222222222222222222222222"
PID_A=""
PID_B=""
PID_C=""

cleanup() {
    [ -z "$PID_A" ] || kill "$PID_A" 2>/dev/null || true
    [ -z "$PID_B" ] || kill "$PID_B" 2>/dev/null || true
    [ -z "$PID_C" ] || kill "$PID_C" 2>/dev/null || true
    sleep 1
    [ -z "$PID_A" ] || kill -KILL "$PID_A" 2>/dev/null || true
    [ -z "$PID_B" ] || kill -KILL "$PID_B" 2>/dev/null || true
    [ -z "$PID_C" ] || kill -KILL "$PID_C" 2>/dev/null || true
    [ -z "$PID_A" ] || wait "$PID_A" 2>/dev/null || true
    [ -z "$PID_B" ] || wait "$PID_B" 2>/dev/null || true
    [ -z "$PID_C" ] || wait "$PID_C" 2>/dev/null || true
    rm -rf "$WORK_DIR"
}
trap cleanup EXIT INT TERM

openssl req -x509 -newkey rsa:2048 -nodes -keyout "$WORK_DIR/node.key" \
    -out "$WORK_DIR/node.crt" -days 1 -subj "/CN=localhost" >/dev/null 2>&1

"$NODE_BIN" --listen "$PORT_A" --network-magic "$MAGIC" --chain-id "$CHAIN_ID" --genesis-hash "$GENESIS_HASH" --connect "127.0.0.1:$PORT_B" --rpc-listen "$RPC_PORT" --tls-cert "$WORK_DIR/node.crt" --tls-key "$WORK_DIR/node.key" >"$WORK_DIR/a.log" 2>&1 &
PID_A=$!
"$NODE_BIN" --listen "$PORT_B" --network-magic "$MAGIC" --chain-id "$CHAIN_ID" --genesis-hash "$GENESIS_HASH" --connect "127.0.0.1:$PORT_C" >"$WORK_DIR/b.log" 2>&1 &
PID_B=$!
"$NODE_BIN" --listen "$PORT_C" --network-magic "$MAGIC" --chain-id "$CHAIN_ID" --genesis-hash "$GENESIS_HASH" --connect "127.0.0.1:$PORT_A" >"$WORK_DIR/c.log" 2>&1 &
PID_C=$!

attempt=0
while [ "$attempt" -lt 30 ]; do
    COUNT_A="$(grep -c "peer handshake complete" "$WORK_DIR/a.log" || true)"
    COUNT_B="$(grep -c "peer handshake complete" "$WORK_DIR/b.log" || true)"
    COUNT_C="$(grep -c "peer handshake complete" "$WORK_DIR/c.log" || true)"
    if [ "$COUNT_A" -ge 2 ] && [ "$COUNT_B" -ge 2 ] && [ "$COUNT_C" -ge 2 ]; then
        if curl --insecure --silent --show-error "https://127.0.0.1:$RPC_PORT/health" >"$WORK_DIR/health.json"; then
            if grep -q '"status":"ok"' "$WORK_DIR/health.json" &&
               grep -q '"network":"BTCN"' "$WORK_DIR/health.json"; then
                exit 0
            fi
        fi
    fi
    attempt=$((attempt + 1))
    sleep 1
done

cat "$WORK_DIR/a.log" "$WORK_DIR/b.log" "$WORK_DIR/c.log"
echo "Three-node BTCN transport handshake did not converge." >&2
exit 1
