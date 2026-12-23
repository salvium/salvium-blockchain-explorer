# Public explorer deployment controls

Build and test with the pinned Salvium core revision in `Dockerfile`. The image
remains an unprivileged, read-only container with only chain data and its LMDB
reader lock file mounted. Bind the HTTP listener to `127.0.0.1` behind Nginx.
Do not enable the retired private-wallet or transaction-pushing flags.

Install `explorer-privacy.conf` at Nginx http scope and include
`explorer-private-routes.conf` at the **start** of both HTTP and HTTPS server
blocks, before any redirect. Disable access logging and use critical-only error
logging for these virtual hosts. Apply `explorer-limits.conf` as a systemd drop-in
for the explorer service. Test Nginx configuration before reload. The seed-node
service and its resource limits are separate.

Retired paths and named private-key queries must return 410 over both protocols.
Ordinary explorer pages and read-only APIs remain available. Test backend routes
as well as the proxy: old key-processing paths must have no handler, request logs
must omit targets, and mempool pages must retain their size and offset bounds.

The upstream branch remains separate because its newer Monero database/build
changes are not a drop-in Salvium update. This security review ported the relevant
RPC-client lifetime fix (`1fc09c181d`) and corrected DB-owner destruction after
reviewing `f1d2570c98` / `b3ebb86ad8`. Mempool requests copy only their bounded
page instead of repeatedly cloning the whole pool. RandomX inspection stays
disabled on the public deployment.
