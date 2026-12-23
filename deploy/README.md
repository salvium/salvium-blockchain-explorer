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

## Startup and reboot

Use `salvium-explorer.service.in` for the rootless Podman service. Transfer the
reviewed administrative files into a root-owned directory under `/root`, extracting
with `tar --no-same-owner`. Do not install administrative files from a directory
writable by the build or deployment account. The installer checks source ownership
and permissions, substitutes the actual Salvium user ID and enables lingering:

```sh
./deploy/install-explorer-service localhost/salvium-explorer:REVIEWED_IMAGE_TAG
systemctl reload-or-restart salvium-explorer
```

Back up the current unit before installation. The unit waits for the user runtime
and daemon, checks the LMDB files, replaces a stale named container and retries
unexpected exits. There is no application hot-reload protocol: use
`reload-or-restart`, which performs a clean restart. An Nginx reload leaves the
backend running.

Do not add filesystem namespaces (`PrivateTmp`/`ProtectSystem`), `ProtectKernel*`,
`ProtectClock` or syscall restrictions to the outer
Podman launcher. Masking host procfs before a rootless namespace is created makes
the kernel reject the container's procfs mount. Implicit no-new-privileges settings
can also prevent its UID/GID helpers from working. The application is confined
inside its rootless container: non-root identity, zero capabilities,
no-new-privileges, seccomp, read-only rootfs and chain data, a writable LMDB reader
lock, and a localhost listener. Host-wide AppArmor and user-namespace restrictions
stay enabled.

When replacing an older unit that already created a masked Podman namespace,
stop its containers and use `podman system migrate` as the Salvium user once to
discard that saved runtime namespace. This is not a recurring startup command.

## Public response cache and CPU use

Ordinary public block pages do not calculate mining proof-of-work hashes.
`--enable-randomx` explicitly enables that expensive diagnostic. The node validates
the chain; rendering a page does not repeat its mining work.

Install `explorer-cache.conf` at Nginx http scope and
`explorer-proxy-cache.conf` inside the existing explorer proxy location. Create
`/var/cache/nginx/salvium-explorer` owned by the Nginx worker account. At **server
scope**, alongside the existing security headers, add:

```nginx
add_header X-Explorer-Cache $upstream_cache_status always;
```

Keep this header out of the location block, so it does not suppress inherited
security headers. Test with `nginx -t` before reloading.

The cache stores successful public responses for two seconds and coalesces
concurrent misses. Only an explicit path allowlist with no query string, cookie
or Authorization header is eligible. Private-route rejection runs first. The
backend's blanket no-store header is overridden only for this controlled internal
cache; clients still receive no-store, and Set-Cookie responses remain uncacheable.
Searches, unknown paths, queries and identity-bearing requests bypass storage and
lookup. Access logging stays disabled. Cached errors or stale-success fallbacks
do not hide an unavailable backend.

For an application-only rebuild, `deploy/Dockerfile.incremental` accepts exact
local `BUILDER_IMAGE` and `RUNTIME_IMAGE` IDs from the same previously reviewed
core/dependency build. It rebuilds the application and runs its tests without
recompiling the chain libraries or installing packages. Use the main Dockerfile
for dependency or core updates.

Verify public HTTP 200 responses, MISS/HIT behavior, query/cookie/auth bypass,
security headers, and private-route HTTP 410 responses. For an uncached availability
check, request `/api/version?health=1`. Check recovery after a process exit,
`reload-or-restart`, and an actual reboot before calling a deployment complete.
