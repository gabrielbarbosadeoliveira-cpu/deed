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
- **Mount filtering is correctness, not optimisation.** An unfiltered walk of `/` blocked for 10 m 44 s with 1.24 s of CPU time on a mounted SMB share and had to be killed. The scanner takes a device whitelist and skips `/Volumes`; a walk that crosses mounts is not shippable.
- **Measured cost:** 71 s for 1.44 M entries / 272 GiB allocated across `~`, `/Library` and `/Applications` at 20–32 k entries/s. The 30–90 s estimate holds only for the local volume.
- **Sizes are allocated blocks, never logical size.** The home directory measured 572 GiB logical against 138.5 GiB allocated — dataless iCloud content and sparse files inflate logical size by 4.1×, and removing such a file frees a fraction of what the UI would have promised.
- **Three truths never agree.** `df` on `/` reports the sealed system snapshot (15.5 GiB used), the APFS container reports real occupancy (468 GB), and the walk reports allocated blocks of reachable files. Snapshots, Preboot and swap live in the difference. The map carries an explicit unaccounted region — see ADR-0006.
