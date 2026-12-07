# Removal moves to the Trash and writes a durable manifest; nothing is deleted

Every committed plan moves artifacts to the Trash and writes a manifest recording original path, trash path, size, evidence and per-step outcome. Restore replays the manifest in reverse. `Installer record` entries are forgotten rather than deleted. The Trash is never emptied automatically; the user may empty the artifacts of one manifest, which destroys that manifest's restore path and nothing else.

## Considered options

- **Trash only, no manifest**: Finder's Put Back is per-item, cannot span six directories, and cannot represent a forgotten installer record or an unloaded daemon.
- **Hard delete with a dry-run**: a strictly worse version of the same idea.
- **Automatic emptying after N minutes**: turns one mistake into an unrecoverable one.

## Consequences

- Disk space is not reclaimed until the Trash is emptied. The product must show pending bytes per manifest and offer to free them, or it will be judged broken while being correct. Observed directly: 1.7 GB moved, `df` unchanged.
- A manifest is also the audit trail: "what did I remove, and why did it think it was safe".
- Partial failures degrade to *skip* and *recover*, never abort: one forgotten DAW must not make the tool useless, and a step that fails under privilege can be retried in the user's context. Both outcomes are recorded, because a silent success is the one failure mode that destroys trust.
