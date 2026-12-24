# Security changes

## 2026-12-24

- Calculate proof-of-work hashes only when RandomX diagnostics are explicitly
  enabled. Normal block pages keep the canonical block hash and difficulty
  without repeatedly initializing a mining cache. Add a rendering regression.
- Remove environment-specific operations files and infrastructure references
  from the public source tree. Keep generic container build instructions.

## 2026-12-22

- Remove all HTTP routes for private wallet keys, wallet-file checks and signed
  transaction submission. Remove private-key forms and reject retired feature flags.
- Do not log request targets, including unmatched legacy key-bearing paths and
  query strings. Redact remaining private display fields.
- Bound mempool API pages to 100 transactions and 1 MiB of transaction JSON,
  default to 25 transactions and prevent page-offset overflow.
- Run request-parser and pagination assertions in release builds.
- Reuse the monitor's network RPC client, remove unused recurring clients,
  copy only bounded mempool pages and leave DB destruction to its owning
  Blockchain object. Review applicable upstream lifetime fixes without
  replacing Salvium's core or database format with Monero's newer branches.
