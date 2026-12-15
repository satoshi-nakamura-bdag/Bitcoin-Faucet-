# BTCN Native Core Hosting V1

This is the BTCN project's own always-on P2P node service packaging. It runs the repository-built `btcn_network_server` binary as a persistent Linux system service. It is not an Oracle, cloud-vendor, hosted RPC, or centralized-consensus dependency.

## Role

- Keep a BTCN Testnet V1 P2P node process running and restart it after failures.
- Listen for direct BTCN P2P peers on TCP port 19444.
- Persist the experimental header store under `/var/lib/btcn/headers.dat`.
- Read optional operator-managed peer endpoints from `/etc/btcn/peers.conf`.
- Let Wallet and Miner connect directly to BTCN P2P nodes; the service does not hold wallet keys or decide balances, rewards, or consensus.

The current node implementation is still a transport/bootstrap milestone. It supports the Testnet identity handshake and bounded linear header exchange. It is not yet a full validating blockchain node: block download/import, transaction relay, mempool, fork choice/reorganizations, complete BFT orchestration, and PoNP reward verification are not active. Do not advertise this experimental service as a production Testnet or Mainnet.

## Install on a Linux host you control

Build from the repository source using the documented CMake instructions, then install the resulting binary and service unit:

```sh
sudo useradd --system --home /var/lib/btcn --shell /usr/sbin/nologin btcn
sudo install -d -o btcn -g btcn -m 0750 /var/lib/btcn
sudo install -d -o root -g btcn -m 0750 /etc/btcn
sudo install -d -o root -g root -m 0755 /opt/btcn/bin
sudo install -m 0755 build/btcn_network_server /opt/btcn/bin/btcn_network_server
sudo install -m 0640 -o root -g btcn /dev/null /etc/btcn/peers.conf
sudo install -m 0644 deploy/native/btcn-network.service /etc/systemd/system/btcn-network.service
sudo systemctl daemon-reload
sudo systemctl enable --now btcn-network.service
sudo systemctl status btcn-network.service
```

Allow inbound TCP/19444 in the host firewall and network perimeter if this node is intended to accept public peers. Add only independently verified BTCN Testnet V1 peer endpoints to `/etc/btcn/peers.conf`, one `HOST:PORT` per line. The file may remain empty for an inbound-only node.

## Operational verification

```sh
sudo journalctl -u btcn-network.service -f
sudo systemctl is-active btcn-network.service
```

A running process or open TCP port proves availability only. It does not prove public reachability from every carrier, peer discovery, chain validity, wallet balances, transactions, BFT finality, or PoNP rewards. A phone behind carrier NAT should use outbound P2P connections.

## Network design

The service is one peer in a peer-to-peer network, not a central authority. Independent nodes remain free to connect directly and validate protocol data as those validation components are completed. Bootstrap availability must never be treated as consensus authority.
