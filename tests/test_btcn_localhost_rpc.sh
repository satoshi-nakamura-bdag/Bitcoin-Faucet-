#!/bin/sh
set -eu
NODE="$1"
TMP="$(mktemp -d)"
PID=""
cleanup() { if [ -n "$PID" ]; then kill "$PID" 2>/dev/null || true; wait "$PID" 2>/dev/null || true; fi; rm -rf "$TMP"; }
trap cleanup EXIT INT TERM
openssl req -x509 -newkey rsa:2048 -nodes -keyout "$TMP/key.pem" -out "$TMP/cert.pem" -days 1 -subj "/CN=localhost" >/dev/null 2>&1
TOKEN="$(openssl rand -hex 32)"
printf '%s\n' "$TOKEN" > "$TMP/token"
read P2P_PORT RPC_PORT <<EOF
$(python3 - <<'PY'
import socket
ss=[]
for _ in range(2):
 s=socket.socket(); s.bind(("127.0.0.1",0)); ss.append(s)
print(ss[0].getsockname()[1],ss[1].getsockname()[1])
for s in ss: s.close()
PY
)
EOF
"$NODE" --listen "$P2P_PORT" --rpc-listen "$RPC_PORT" --tls-cert "$TMP/cert.pem" --tls-key "$TMP/key.pem" --rpc-token-file "$TMP/token" --headers-file "$TMP/headers.dat" --blocks-file "$TMP/blocks.dat" >"$TMP/node.log" 2>&1 &
PID=$!
i=0
until curl --silent --insecure "https://127.0.0.1:$RPC_PORT/health" >/dev/null 2>&1; do i=$((i+1)); [ "$i" -lt 50 ] || { cat "$TMP/node.log"; exit 1; }; sleep 0.1; done
CODE="$(curl --silent --insecure --output "$TMP/no.json" --write-out '%{http_code}' "https://127.0.0.1:$RPC_PORT/health")"
[ "$CODE" = "401" ]
CODE="$(curl --silent --insecure --output "$TMP/yes.json" --write-out '%{http_code}' -H "Authorization: Bearer $TOKEN" "https://127.0.0.1:$RPC_PORT/health")"
[ "$CODE" = "200" ]
grep -q '"network":"BTCN"' "$TMP/yes.json"
if command -v ss >/dev/null 2>&1; then ss -ltn | grep -F "127.0.0.1:$RPC_PORT" >/dev/null; ! ss -ltn | grep -F "0.0.0.0:$RPC_PORT" >/dev/null; fi
echo "PASS: localhost RPC uses TLS, bearer authentication, and loopback-only binding."
