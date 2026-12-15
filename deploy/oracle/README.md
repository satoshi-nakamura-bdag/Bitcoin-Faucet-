# Always-on BTCN Testnet V1 node (Oracle Cloud Always Free)

This deployment recipe provisions the standalone BTCN Network Server built from the BTCN core as a
systemd service on an Ubuntu ARM64 VM. It is designed for an Oracle Cloud
Infrastructure Ampere A1 Always Free instance.

## Important status

This creates one reachable experimental Testnet transport node, not a
complete blockchain network or Mainnet node. The current software supports the
V1 peer handshake and bounded linear header exchange only. It does not yet
validate consensus, download/validate blocks, relay transactions, run complete
BFT finality, or issue PoNP rewards. Do not use it for real funds.

GitHub Actions is used to test and build code, not as the 24/7 host. The VM is
the always-on host. Oracle requires the account owner to create and control
their own cloud account and VM; this repository cannot provision resources in
someone else's tenancy.

## 1. Create the free VM

1. Create an Oracle Cloud Free Tier account at https://www.oracle.com/cloud/free/.
2. Select your home region. Free A1 capacity is not guaranteed in every region
   at every moment; Oracle may report "out of host capacity".
3. Create an Ubuntu 22.04 or 24.04 ARM64 VM using VM.Standard.A1.Flex.
4. Keep the shape within the Always Free monthly allowance: up to 2 OCPUs and
   12 GB memory in total. A 2 OCPU / 12 GB instance is the intended target.
5. Assign a public IPv4 address and use an SSH key you control.
6. In the instance's VCN Security List or Network Security Group, add an
   ingress TCP rule for destination port 19444 from 0.0.0.0/0.
   Keep SSH (TCP 22) restricted to your own IP where practical.
7. In the instance's Advanced options / cloud-init user data field, paste the
   complete contents of cloud-init.yaml, then create the VM.

Oracle's Always Free resources have eligibility, home-region, capacity, and
usage limits. The account signup may require identity/payment verification.
Do not enable paid upgrades or create resources outside the Always Free
allowance if a zero-cost deployment is required.

## 2. What cloud-init does

- Installs the C build dependencies.
- Checks out the exact source revision recorded in cloud-init.yaml.
- Builds the standalone btcn_network_server target from the BTCN core on the VM (ARM64).
- Creates an unprivileged btcn service account.
- Starts the node under systemd with automatic restart.
- Persists the header store under /var/lib/btcn/headers.dat.
- Opens the host firewall for TCP 19444 and preserves SSH access.

## 3. Verify after provisioning

Connect by SSH and run:

    sudo systemctl status btcn-node --no-pager
    sudo journalctl -u btcn-node -n 100 --no-pager
    sudo ss -lntp | grep 19444

From another internet connection, test that TCP port 19444 is reachable. A
successful TCP connection alone is not proof of a valid BTCN handshake; the
peer handshake must also complete.

The server's public IP is shown in the Oracle instance details. Do not publish
it as an official bootstrap peer until the operator has verified uptime,
handshake, persistence, and restart behavior.

## 4. Limitations

- The standalone server reads outbound peers from `/etc/btcn/peers.conf`
  (one `HOST:19444` per line, comments begin with `#`). It retries each
  configured peer after failed dials or disconnected sessions.
- No public seed peer is currently deployed, so the file is intentionally
  empty until a real peer has completed the BTCN V1 handshake. Do not invent
  or publish a placeholder address.
- To add a verified peer, edit `/etc/btcn/peers.conf`, then run
  `sudo systemctl restart btcn-node`.
- After a real peer is independently verified, add it to systemd:
  
      sudo systemctl edit btcn-node
  
  Add:
  
      [Service]
      ExecStart=
      ExecStart=/opt/btcn/bin/btcn_node --listen 19444 --headers-file /var/lib/btcn/headers.dat --connect PEER_PUBLIC_IP:19444
  
  Then run `sudo systemctl daemon-reload && sudo systemctl restart btcn-node`.
  Replace the example with the verified peer address.
- A public IP and cloud ingress rule are required for inbound peers.
- The current implementation is experimental header transport, not full chain
  validation or consensus.
- Oracle may reclaim resources or change Free Tier terms. Always Free does not
  mean guaranteed capacity or an SLA.
