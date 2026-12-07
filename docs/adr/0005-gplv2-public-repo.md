# GPLv2 and a public repository from the first commit

Deed is licensed GPLv2 and its repository is public from day one, before any shipping code exists.

## Why

GrandPerspective is GPLv2, so any code taken from it forces the licence. Keeping the repo public makes that boundary auditable, and prevents the "we will open source it later" promise that never gets kept. GPL obligations attach on distribution, not on possession, so the cost of going public early is zero until there are users.

## Consequences

- Vendored third-party code must be GPLv2-compatible.
- Any published build ships with its source; a private commercial pivot would require replacing GPL-derived code, not just closing the repo.
