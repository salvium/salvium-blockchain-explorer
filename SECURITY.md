# Security policy

Report security defects privately to the Salvium maintainers before public
disclosure. Do not include private view keys, transaction private keys, wallet
seeds, credentials or live exploit payloads in an issue.

The explorer treats wallet-derived keys as secrets. Sensitive operations use
POST request bodies, private responses disable browser caching and cross-origin
reads, and request bodies are capped at 8 MiB in the embedded HTTP parser.

The repository vendors several C++ dependencies. Their reviewed versions are:

| Dependency | Version | Source |
|---|---:|---|
| Crow | 0.1 with local request-limit hardening | `ext/crow_all.h` |
| nlohmann/json | 3.12.0 | `ext/json.hpp` |
| fmt | 3.0.2 | `ext/fmt` |
| mstch | 1.0.1 | `ext/mstch` |

The production container pins both its Ubuntu base digest and the Salvium core
commit. Review and rebuild those pins whenever security updates are released.
