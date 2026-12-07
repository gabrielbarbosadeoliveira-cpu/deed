# Deed

Deed answers one question about a Mac: **who owns each byte on this disk, and what happens when the owner goes away.** This glossary fixes the vocabulary the code, the issues and the ADRs use. Definitions describe what a thing *is*, never how it is implemented.

## Language

### Ownership

**Artifact**:
A single filesystem object — a file, a bundle, a directory — that Deed can show and, if it has an owner, remove.
_Avoid_: File, item, entry

**Product**:
The thing a user thinks they installed: one publisher, one name, one version. A product may ship as several bundles across several formats.
_Avoid_: App, plugin, package, bundle

**Ownership**:
The claim that an artifact belongs to a product, carrying the evidence for that claim. Ownership is an assertion, never a fact read directly from disk.
_Avoid_: Association, match, relation

**Evidence**:
The trace that supports an ownership claim: an installer record, a vendor manager record, bundle metadata, a path convention, or a name.
_Avoid_: Signal, hint, heuristic

**Evidence tier**:
The strength of an evidence kind, ordered from authoritative to circumstantial. Tier decides whether an artifact may be removed or only proposed.
_Avoid_: Confidence score, ranking

**Installer record**:
A remnant of the act of installing that names the files an installer wrote, or that the product was installed at all.
_Avoid_: Receipt, package (both overloaded — keep them out of prose)

**Shared artifact**:
An artifact claimed by two or more live products. A shared artifact is never removable through any one of them.
_Avoid_: Common file, system file

**Container**:
A product bundle that hosts several products inside it, so that removing one hosted product means removing the host and everything in it.
_Avoid_: Shell, wrapper, meta-bundle

**Inode**:
The single underlying object that several artifact paths may point at. Removing one path frees no space while another remains.
_Avoid_: Hardlink (a path relationship, not the object), physical file

**Format**:
One of the plugin or application shapes a product can be present in — the thing a user recognises as "the AU version" or "the AAX version".
_Avoid_: Type, variant, flavour

### Scanning

**Scan**:
One walk of a directory tree that produces the set of artifacts Deed knows about, with sizes.
_Avoid_: Index, crawl, sweep

**Footprint**:
The set of artifacts attributed to one product, across every root and every format.
_Avoid_: Related files, leftovers, residue

**Orphan**:
An artifact whose owning product has authoritative evidence of ownership but no remaining installed bundle.
_Avoid_: Leftover, junk, leftover file

**Unknown artifact**:
An artifact with no ownership claim strong enough to name an owner. It is still shown, and is still explained, but nothing can be uninstalled from it.
_Avoid_: Unowned, system file, hidden

### Removal

**Plan**:
An ordered set of operations, with preconditions, that together remove one product or one chosen part of it. A plan is a proposal until committed.
_Avoid_: Action list, batch, job

**Operation**:
A single reversible step inside a plan.
_Avoid_: Step, task, command

**Manifest**:
The durable record of a committed plan: what was moved, where it went, what evidence justified it, and what happened when it ran.
_Avoid_: Log, receipt, audit trail

**Uninstall**:
Committing a plan that removes a product's artifacts and forgets its installer record.
_Avoid_: Delete, clean, purge

**Restore**:
Applying a manifest in reverse to return artifacts to their original paths.
_Avoid_: Undo, rollback
