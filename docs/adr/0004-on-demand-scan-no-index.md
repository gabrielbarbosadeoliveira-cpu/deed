# Scan on demand, keep no file index, render with Metal

A scan walks the chosen volume with `getattrlistbulk`, produces the artifact set, resolves ownership lazily for what the user selects, and is discarded afterwards. Only the ownership database and manifests persist. The treemap is drawn by our own Metal renderer. The boot volume is the default target; external volumes run the same pipeline when explicitly chosen.

## Considered options

- **Persistent index with FSEvents deltas**: instant after the first run, but inherits hardlinks, firmlinks, APFS snapshots, iCloud placeholders and sparse bundles — a correctness project that would consume the first release. It is a cache that can be added later without rewriting the scanner.
- **Scoped scan of known plugin roots only**: seconds instead of a minute, but it stops being a disk visualiser and the merge with GrandPerspective disappears.
- **Vendoring GrandPerspective's engine**: reverse engineering showed its scanner is `fts(3)` with `FTS_PHYSICAL|FTS_XDEV` and its renderer is recursive CoreGraphics/`NSBezierPath` with no GPU path. Inheriting that inherits its ceiling. It is retained as a behavioural reference, not as code.

## Consequences

- The treemap contract must survive unattributed bytes: unknown artifacts are selectable and explained, never hidden, because a treemap that lies about disk usage is the failure mode that makes cleaners distrusted.
- Every artifact belongs to an inode; size is counted once and an artifact with several paths lists every owner.
- Ownership resolution is lazy, so a scan is fast even though evidence is expensive.
