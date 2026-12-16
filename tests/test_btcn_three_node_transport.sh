#!/bin/sh
set -eu

NODE_BIN="$1"
FIXTURE_BIN="$2"
WORK_DIR="$(mktemp -d)"
BASE_PORT=$((30000 + ($$ % 20000)))
SOURCE_PORT="$BASE_PORT"
SYNC_PORT=$((BASE_PORT + 1))
RPC_PORT=$((BASE_PORT + 2))
PID_SOURCE=""
PID_SYNC=""

cleanup() {
    [ -z "$PID_SOURCE" ] || kill "$PID_SOURCE" 2>/dev/null || true
    [ -z "$PID_SYNC" ] || kill "$PID_SYNC" 2>/dev/null || true
    sleep 1
    [ -z "$PID_SOURCE" ] || kill -KILL "$PID_SOURCE" 2>/dev/null || true
    [ -z "$PID_SYNC" ] || kill -KILL "$PID_SYNC" 2>/dev/null || true
    [ -z "$PID_SOURCE" ] || wait "$PID_SOURCE" 2>/dev/null || true
    [ -z "$PID_SYNC" ] || wait "$PID_SYNC" 2>/dev/null || true
    rm -rf "$WORK_DIR"
}
trap cleanup EXIT INT TERM

"$FIXTURE_BIN" seed "$WORK_DIR/source.headers"
openssl req -x509 -newkey rsa:2048 -nodes -keyout "$WORK_DIR/node.key" \
    -out "$WORK_DIR/node.crt" -days 1 -subj "/CN=localhost" >/dev/null 2>&1
RPC_TOKEN="$(openssl rand -hex 32)"
printf '%s\n' "$RPC_TOKEN" >"$WORK_DIR/rpc.token"

"$NODE_BIN" --listen "$SOURCE_PORT" --headers-file "$WORK_DIR/source.headers" \
    --rpc-listen "$RPC_PORT" --tls-cert "$WORK_DIR/node.crt" \
    --tls-key "$WORK_DIR/node.key" --rpc-token-file "$WORK_DIR/rpc.token" \
    >"$WORK_DIR/source.log" 2>&1 &
PID_SOURCE=$!

attempt=0
while [ "$attempt" -lt 15 ]; do
    if curl --insecure --silent --show-error \
        -H "Authorization: Bearer $RPC_TOKEN" \
        "https://127.0.0.1:$RPC_PORT/health" >"$WORK_DIR/source-health.json" 2>/dev/null &&
       grep -q '"status":"ok"' "$WORK_DIR/source-health.json"; then
        break
    fi
    attempt=$((attempt + 1))
    sleep 1
done
if [ "$attempt" -ge 15 ]; then
    cat "$WORK_DIR/source.log"
    echo "BTCN source node did not become ready." >&2
    exit 1
fi

printf '127.0.0.1:%s\n' "$SOURCE_PORT" >"$WORK_DIR/peers.conf"
"$NODE_BIN" --listen "$SYNC_PORT" --headers-file "$WORK_DIR/sync.headers" \
    --peers-file "$WORK_DIR/peers.conf" >"$WORK_DIR/sync.log" 2>&1 &
PID_SYNC=$!

attempt=0
while [ "$attempt" -lt 30 ]; do
    HEADER_FILE_SIZE=0
    if [ -f "$WORK_DIR/sync.headers" ]; then
        HEADER_FILE_SIZE="$(wc -c < "$WORK_DIR/sync.headers" | tr -d ' ')"
    fi
    if [ "$HEADER_FILE_SIZE" = "364" ]; then
        sleep 1
    fi
    if [ "$HEADER_FILE_SIZE" = "364" ] &&
       "$FIXTURE_BIN" check "$WORK_DIR/sync.headers" 2>/dev/null; then
        if grep -q "peer handshake complete" "$WORK_DIR/source.log" &&
           grep -q "peer handshake complete" "$WORK_DIR/sync.log" &&
           curl --insecure --silent --show-error \
             -H "Authorization: Bearer $RPC_TOKEN" \
             "https://127.0.0.1:$RPC_PORT/health" >"$WORK_DIR/health.json" &&
           grep -q '"status":"ok"' "$WORK_DIR/health.json" &&
           grep -q '"network":"BTCN"' "$WORK_DIR/health.json"; then
            # Prove automatic outbound reconnection after the remote peer restarts.
            kill "$PID_SOURCE"
            wait "$PID_SOURCE" 2>/dev/null || true
            PID_SOURCE=""
            "$NODE_BIN" --listen "$SOURCE_PORT" --headers-file "$WORK_DIR/source.headers" \
                --rpc-listen "$RPC_PORT" --tls-cert "$WORK_DIR/node.crt" \
                --tls-key "$WORK_DIR/node.key" --rpc-token-file "$WORK_DIR/rpc.token" \
                >"$WORK_DIR/source-restarted.log" 2>&1 &
            PID_SOURCE=$!
            reconnect_attempt=0
            while [ "$reconnect_attempt" -lt 20 ]; do
                reconnect_count="$(grep -c "outbound peer connected" "$WORK_DIR/sync.log" || true)"
                if [ "$reconnect_count" -ge 2 ] &&
                   grep -q "peer handshake complete" "$WORK_DIR/source-restarted.log"; then
                    echo "BTCN P2P sync and automatic outbound reconnection passed."
                    exit 0
                fi
                reconnect_attempt=$((reconnect_attempt + 1))
                sleep 1
            done
            cat "$WORK_DIR/source-restarted.log" "$WORK_DIR/sync.log"
            echo "BTCN outbound peer did not reconnect after remote restart." >&2
            exit 1
        fi
    fi
    attempt=$((attempt + 1))
    sleep 1
done

cat "$WORK_DIR/source.log" "$WORK_DIR/sync.log"
echo "BTCN P2P header synchronization did not converge." >&2
exit 1
