#!/usr/bin/env bash
set -euo pipefail
NODE_BIN="$1"
WORK_DIR="$(mktemp -d)"
PORT=$((36000 + ($$ % 20000)))
PID=""
cleanup() {
  if [ -n "$PID" ]; then kill "$PID" 2>/dev/null || true; wait "$PID" 2>/dev/null || true; fi
  rm -rf "$WORK_DIR"
}
trap cleanup EXIT INT TERM
"$NODE_BIN" --listen "$PORT" --headers-file "$WORK_DIR/headers.dat" >"$WORK_DIR/node.log" 2>&1 &
PID=$!
python3 - "$PORT" <<'PY'
import hashlib, socket, struct, sys, time
port = int(sys.argv[1])
magic = bytes.fromhex("42544354")
chain = bytes.fromhex("50ab5b32f3d1cdb39f02cb88dd2514f532e0803ef4a524ca22f1df37ea2a4ea9")
genesis = bytes.fromhex("b56ba9ee09f2f05318b822d75ac4650ac6e11bfbf583242bccc4e6a0accbcebb")
def frame(command, payload=b""):
    checksum = hashlib.sha256(hashlib.sha256(payload).digest()).digest()[:4]
    return magic + command.encode().ljust(12, b"\0") + struct.pack("<I", len(payload)) + checksum + payload
def recv_exact(sock, size):
    data = b""
    while len(data) < size:
        part = sock.recv(size-len(data))
        if not part: raise RuntimeError("peer closed during frame")
        data += part
    return data
def recv_frame(sock):
    head = recv_exact(sock, 24)
    if head[:4] != magic: raise RuntimeError("wrong network magic")
    command = head[4:16].split(b"\0",1)[0].decode()
    size = struct.unpack("<I",head[16:20])[0]
    if size > 4*1024*1024: raise RuntimeError("oversized payload")
    payload = recv_exact(sock,size)
    check = hashlib.sha256(hashlib.sha256(payload).digest()).digest()[:4]
    if check != head[20:24]: raise RuntimeError("bad frame checksum")
    return command,payload
deadline = time.monotonic() + 10.0
last_error = None
s = None
while time.monotonic() < deadline:
    try:
        s = socket.create_connection(("127.0.0.1", port), timeout=1)
        break
    except OSError as error:
        last_error = error
        time.sleep(0.1)
if s is None:
    raise RuntimeError("BTCN node did not open its P2P listener within 10 seconds") from last_error
s.settimeout(8)
nonce = int(time.time_ns() & ((1<<64)-1)) or 1
version = struct.pack("<IIQQQQ",2,2,1,int(time.time()),nonce,0)+chain+genesis
s.sendall(frame("version",version))
cmd,payload=recv_frame(s)
if cmd != "version" or len(payload)!=104: raise RuntimeError("BTCN version handshake failed")
s.sendall(frame("verack"))
cmd,payload=recv_frame(s)
if cmd != "verack" or payload: raise RuntimeError("BTCN verack failed")
# The node initiates peer discovery immediately after verack, then requests headers.
# Send our own getaddr request and accept either response ordering while requiring both.
s.sendall(frame("getaddr"))
seen_getaddr = False
seen_getheaders = False
deadline = time.monotonic() + 8.0
while time.monotonic() < deadline and not (seen_getaddr and seen_getheaders):
    cmd,payload=recv_frame(s)
    if cmd == "getaddr":
        continue
    if cmd == "getheaders":
        seen_getheaders = True
    elif cmd == "addr":
        if len(payload) < 4:
            raise RuntimeError("malformed addr response")
        count = struct.unpack("<I",payload[:4])[0]
        if len(payload) != 4 + count * 30:
            raise RuntimeError("addr payload count/length mismatch")
        seen_getaddr = True
    else:
        raise RuntimeError("unexpected message during peer discovery: "+cmd)
if not seen_getaddr:
    raise RuntimeError("node did not answer getaddr with a valid addr message")
if not seen_getheaders:
    raise RuntimeError("node did not initiate header synchronization")
s.close()
print("BTCN live version/verack, getaddr/addr exchange, and initial getheaders passed.")
PY
