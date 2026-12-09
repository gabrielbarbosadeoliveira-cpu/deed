# Sizes are allocated bytes, and the map carries an unaccounted region

Every size Deed shows is the file's allocated size, not its logical size, and the treemap always reserves a region for space that exists on the volume but is not reachable as files.

## Why

Measured on the reference machine: the home directory is 572 GiB logical and 138.5 GiB allocated, a 4.1× gap caused by dataless iCloud content and sparse files. A cleaner that promises logical bytes overstates every removal by up to four times, and the user checks the number against Finder afterwards.

The same machine disagrees with itself three ways: `df /` reports 15.5 GiB used (the sealed system snapshot), the APFS container reports 468 GB in use (94.7%), and a full `getattrlistbulk` walk of the three meaningful roots sums 272 GiB. Local APFS snapshots, the 16.4 GB Preboot volume and swap account for the rest.

## Consequences

- `ATTR_FILE_ALLOCSIZE` is the only size that may be shown as "will free". Logical size may be shown beside it, labelled, never instead of it.
- The unaccounted region is rendered distinctly and is clickable, with an explanation naming snapshots and system volumes. It is not silently omitted and it is not fake-filled with the remainder of the disk.
- The region is derived from `diskutil apfs list` and `tmutil listlocalsnapshots`, not guessed by subtraction.
- Snapshots become a first-class finding: they are invisible to every file-level cleaner and can hold tens of GB. Offering to thin them is a claim no competitor makes from a treemap.
