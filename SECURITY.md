# Security policy

Report security defects privately to the Salvium maintainers before public
disclosure. Do not include private view keys, transaction private keys, wallet
seeds, credentials or live exploit payloads in an issue.

The explorer does not accept wallet private keys or wallet files. Public responses
carry browser security headers, and request bodies are capped at 8 MiB in the
embedded HTTP parser. The production proxy only permits read-only methods.

The repository vendors several C++ dependencies. Their reviewed versions are:

| Dependency | Version | Source |
|---|---:|---|
| Crow | 0.1 with local request-limit hardening | `ext/crow_all.h` |
| nlohmann/json | 3.12.0 | `ext/json.hpp` |
| fmt | 3.0.2 | `ext/fmt` |
| mstch | 1.0.1 | `ext/mstch` |

The production container pins both its Ubuntu base digest and the Salvium core
commit. Review and rebuild those pins whenever security updates are released.

## Public explorer policy

Wallet-key submission, wallet-file checks and transaction pushing have been
removed from the HTTP routes and transaction page. The retired feature flags
fail at startup. Use a local wallet to inspect private receipts or payments.
The HTTP logger records neither request targets nor request bodies, including
unknown paths and query strings. This also covers historical URL-key formats.

`/api/mempool` defaults to 25 transactions, accepts at most 100 per page and
refuses transaction data exceeding 1 MiB. Out-of-range pages are empty, without
unsigned multiplication wrapping to another page.

The `deploy/` snippets keep private paths and secret-bearing queries out of
both HTTP redirects and the HTTPS backend. The separate systemd limits bound
the explorer's CPU, memory and task use; they do not change daemon resources.
