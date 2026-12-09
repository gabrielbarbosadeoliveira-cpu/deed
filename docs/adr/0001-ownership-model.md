# Ownership is a three-layer model with evidence tiers

We model every byte as `Artifact` (a filesystem object) joined to `Product` (publisher + name + version) through an `Ownership` edge that records the kind and tier of evidence for the claim. Products are keyed by `(TeamID, normalised publisher, normalised product name)` with the AU `AudioComponents` maker/subtype pair as a strong alias and the bundle identifier prefix as a weak alias — but the **deletion gate is the strong key only**; name normalisation is used for grouping and display.

## Considered options

- **Name matching** (what AppCleaner does): cheap and apparently obvious, but reverse engineering confirmed it matches on `bundleID` substrings of eight characters or more and admits false positives in its own help text. A false join is invisible and deletes the wrong thing; a missed join is visible and harmless. The asymmetry forces the strong key into the gate.
- **Bundle-centric** (one `.app`/`.component` per product): collapses as soon as a product has no bundle — a sample library, a daemon, a preference domain — and cannot express 122 products present in three formats.

## Consequences

- Evidence tier, not path, decides whether an artifact is `removable` or only `proposed`.
- Any artifact claimed by two live products is `shared` and cannot be removed through either.
- Products may be present in several `Format`s; partial removal is legal and a directory kept for a remaining format is marked as such rather than blocking the plan.
- Choosing name normalisation for grouping means some products appear as two rows. That is the accepted, visible failure.
- **Tier 1 is a bonus, not the backbone.** On a measured machine, installer records covered 37% of `.component` bundles and none of the bundles from the largest vendor (75 of them). The product therefore claims **proven bundle removal and reviewed residue**, never proven residue removal. See `docs/spikes/0001-evidence-and-scan.md`.
- **Vendor managers do not keep file manifests.** Native Instruments, Plugin Alliance, Waves and Arturia were inspected: they hold product catalogues, authorization state and UI preferences, and no path lists. Adapters recover *identity*, not *artifacts*, so residue stays a reviewed surface unless Deed learns footprints by observing installs.

