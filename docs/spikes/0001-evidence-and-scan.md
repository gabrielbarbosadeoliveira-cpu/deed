# Spike 0001 — evidence coverage, scan cost, size semantics, vendor manifests

Measured on the author's Mac, 2026-12-09. Tools: `pkgutil`, `plistlib`, a throwaway
`getattrlistbulk` scanner (`spike/scanbench.c`), `df`, `diskutil apfs list`, `tmutil`.

The point of the spike was to test four assumptions the design rests on. Three held. One did not.

---

## 1. Evidence coverage — the receipt tier is a minority

All 410 `.component` bundles under `/Library/Audio/Plug-Ins/Components`.

| Evidence | Bundles | Share |
|---|---|---|
| `CFBundleIdentifier` present | 410 | 100% |
| `AudioComponents` block present | 387 | 94% |
| Matching `pkgutil` receipt (exact / vendor prefix / token) | 150 | **37%** |
| Vendors with **zero** receipts | 52 of 103 | — |

Vertically, by vendor:

| Vendor | Bundles | With receipt |
|---|---|---|
| `com.plugin-alliance` | 75 | **0** |
| `com.kiloHearts` | 33 | **0** |
| `com.voxengo` | 30 | **0** |
| `com.soundtoys` | 23 | 23 |
| `com.uaudio` | 16 | **0** |
| `com.fabfilter` | 15 | 15 |
| `com.izotope` | 9 | **0** |
| `com.WavesAudio` | 5 | **0** |

**Consequence:** identity is solved (~94%) but *artifact lists* are authoritative for barely a
third of the park, and the largest single vendor on the machine has none at all.

Also tested and rejected: `com.apple.provenance` as an install fingerprint. Present on 34/410
bundles and the value is a flag (`\x01`), not an identifier.

## 2. Vendor managers do not keep file manifests

| Vendor | Local data found | Contains paths? |
|---|---|---|
| Native Instruments | `/Library/Application Support/Native Instruments/Service Center/*.xml` (66 files), `NativeAccess.xml` 5.4 MB, 3,088 `<Product>` entries | **No** — product catalogue, dependencies, authorization |
| Plugin Alliance | `/Applications/Plugin Alliance/<Product>/` (75 dirs) | **No** — each contains a manual PDF |
| Waves | `~/Library/Preferences/Waves Preferences/Waves Central.json` | **No** — `UserSettings`, `SessionData`, `WindowSettings` |
| Arturia | `~/Library/WebKit/com.Arturia.ArturiaSoftwareCenter` | **No** — web cache |

**Consequence:** the v1.1 adapter plan (ADR-0001, Q9) was justified as the fix for residue
discovery. It is not. Adapters recover *identity and authorization state*; they do not recover
the file set. Residue stays a reviewed surface indefinitely, unless Deed learns footprints by
observing installs (FSEvents diff while an installer runs).

## 3. Scan cost and the mount trap

`getattrlistbulk` with `ATTR_FILE_ALLOCSIZE|ATTR_FILE_TOTALSIZE`, dedupe by `(dev, fileid)`,
symlinks not followed.

| Root | Elapsed | Files | Dirs | Allocated | Logical | Entries/s |
|---|---|---|---|---|---|---|
| `/Users/<me>` | 41.02 s | 697,084 | 126,364 | 138.50 GiB | **571.99 GiB** | 20,076 |
| `/Library` | 17.59 s | 398,370 | 69,168 | 78.37 GiB | 80.77 GiB | 26,573 |
| `/Applications` | 12.52 s | 348,786 | 52,021 | 55.33 GiB | 55.92 GiB | 32,024 |
| **total** | **71.1 s** | **1,444,240** | | **272.2 GiB** | | |

Denied directories (TCC, no Full Disk Access): 160 under `~/`, 14 under `/Library`.

**The trap:** an unfiltered scan of `/` ran **10 m 44 s with 1.24 s of CPU time** and had to be
killed. It was blocked in `smbfs` — this machine has `/Volumes/hd-music` and
`/Volumes/homeserver-root` mounted over SMB. Any walker that does not filter by mount will hang.

**Consequence:** the 30–90 s estimate in ADR-0004 is right *for the local volume with mounts
filtered*; without filtering the feature is non-terminating. Device whitelisting is not an
optimisation, it is correctness.

## 4. Size semantics and the `df` gap

| Measurement | Value |
|---|---|
| `df /` used / available | 15.5 GiB / 24.5 GiB |
| APFS container in use | **468.0 GB (94.7%)**, 26.4 GB not allocated |
| Preboot volume | 16.4 GB |
| Local APFS snapshots (`tmutil`) | 3 × `com.apple.os.update-*` |
| Home directory logical vs allocated | **572 GiB vs 138.5 GiB (4.1×)** |

**Consequence:** three separate truths. `df` reports the sealed system snapshot, the container
reports real occupancy, and the walk reports allocated blocks of reachable files. No two of them
agree. A treemap that presents itself as "your disk" without an explicit unaccounted region will
be judged as lying.

The 4.1× logical/allocated ratio is dataless iCloud content and sparse files. Showing logical
size would overstate a removal by up to 4×.

---

## What changes in the design

1. **The promise narrows.** "Proven bundle removal, reviewed residue." Not "zero-residue removal".
   ADR-0001 is amended.
2. **Adapters are demoted.** They answer "is this product installed and licensed", not "which
   files does it own". Recorded in ADR-0001; the v1.1 plan changes shape.
3. **Sizes are allocated bytes, and the map carries an unaccounted region.** ADR-0006.
4. **Mount filtering is a correctness requirement**, not a performance one. ADR-0004 amended.
5. **A new product opportunity:** snapshots are invisible to every file-level cleaner and can hold
   tens of GB. Deed can show them and offer `tmutil thinlocalsnapshots` — a genuinely new claim.

## Not measured (still open)

- Whether a DAW holds a plugin bundle open in a way `lsof` can attribute to the bundle path.
- Whether `killall AudioComponentRegistrar` is still sufficient on macOS 26.
- Deletion throughput and Trash behaviour at 10k-artifact scale.
- Whether observing installs with FSEvents would produce a useful footprint for *future* installs.
