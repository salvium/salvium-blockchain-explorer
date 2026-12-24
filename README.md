# Salvium blockchain explorer

A web interface and optional read-only JSON API for the Salvium blockchain.
This project is derived from the Onion Monero Blockchain Explorer.

## Build

Build against the compatible Salvium core revision pinned by this repository.
The container build records its base image and core revision explicitly.

```sh
docker build --build-arg EXPLORER_NPROC="$(nproc)" -t salvium-explorer .
```

For a native build, configure the matching Salvium core and dependencies before
configuring this project with CMake. Build with `cmake --build build --parallel`
and run `ctest --test-dir build --output-on-failure` when tests are enabled.

`Dockerfile.incremental` can rebuild application code against explicitly selected,
compatible builder and runtime images. Review those images before using them.

## Local use

Run `xmrblocks --help` for supported options. Select a local blockchain database,
a compatible daemon endpoint and a loopback listen address. Use a separate local
configuration for the environment where you run the explorer.

The JSON API is optional and enabled with `--enable-json-api`. Browser
page refresh is optional and enabled with `--enable-autorefresh-option`.
Neither option authorizes private wallet operations.

## Public API examples

Replace `http://localhost:8081` with your own local explorer address.

```sh
curl 'http://localhost:8081/api/networkinfo'
curl 'http://localhost:8081/api/supply?mode=circulating'
curl 'http://localhost:8081/api/transactions?page=0&limit=10'
curl 'http://localhost:8081/api/mempool?page=0&limit=25'
curl 'http://localhost:8081/api/version'
```

Mempool pages contain at most 100 transactions and at most 1 MiB of transaction
JSON. Out-of-range pages are empty. Native supply responses distinguish total
issuance from recognized circulating supply where the daemon supports it.

The public explorer accepts no wallet private keys, wallet files or signed
transaction submissions. Use a local wallet for private transaction verification.
See [SECURITY.md](SECURITY.md) for reporting security defects.

## Development

Enable `BUILD_SECURITY_TESTS` in CMake to run the request-parser, pagination and
public-rendering regressions. Container builds run these checks as part of the
build. Keep dependency and core pins under review when updating the project.

The source retains the applicable upstream copyright and license notices.
