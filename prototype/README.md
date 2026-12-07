# UI prototype

Throwaway. Answers one question: **what should Deed's main surface look like?**

Three structural variants of the same screen, same data, same visual language:

| Key | Name | Structure |
|---|---|---|
| `A` | Map + drawer | Full-bleed treemap is the navigator; selection opens an inspector drawer |
| `B` | Roster + detail | Products ranked as a dense list; detail pane on the right |
| `C` | Ledger + plan | Evidence-tiered artifact list; plan preview is the primary affordance |

## Run it

```sh
open prototype/ui.html            # default variant A
open "prototype/ui.html?variant=B"
open "prototype/ui.html?variant=C"
```

No build, no server, no dependencies. `←` / `→` or the floating bar cycle variants.

Data is a hand-built snapshot of this Mac (Dec 2026), including the real numbers: 532 products,
39 GB of plugin bundles, 53 GB of libraries, 312 orphans, 1.7 GB of T-RackS 5 still in the Trash.

Nothing is wired to a backend. Buttons only show a toast.

---

## v1 — the face of the app

`prototype/v1.html` is the consolidated single view: treemap navigator from A, evidence-tiered
inspector from C, plus a product roster, an orphan report and a deeds/manifest list behind the
left rail.

```sh
open prototype/v1.html
```

Deep links for reviewing specific states:

```sh
open "prototype/v1.html?select=waves"        # inspector on the container case
open "prototype/v1.html?view=products"       # roster
open "prototype/v1.html?view=orphans"        # orphan report
open "prototype/v1.html?demo=plan"           # plan review sheet
open "prototype/v1.html?mode=owned"          # treemap without unattributed bytes
```
