# Privileged work runs from an ephemeral, per-plan authorization — no persistent daemon

Operations that touch root-owned locations (plugin directories, `/Library` preferences, installer records) are executed by a privileged process that is launched for one signed, typed plan, does the work, and exits. Deed installs no launch daemon, no privileged helper and no XPC service.

## Considered options

- **Persistent `SMAppService` helper** (the plan we started with): best UX, one prompt forever, but it adds an always-present root surface and an upgrade lifecycle that must be maintained for the life of the product.
- **Per-file authorization**: unusable at forty files.
- **`sudo` CLI**: hostile, and incompatible with an unsandboxed GUI.

## Why

Reverse engineering AppCleaner showed the cost of the persistent route: older versions installed a root launch daemon, and version 3.7 still ships code whose only job is to detect and clean up that old helper. Its current privilege path resolves `AuthorizationExecuteWithPrivileges` through `dlsym` because Apple removed it from the SDK. A one-time admin prompt per plan costs one click; a permanently installed root component costs an attack surface and an upgrade story forever.

## Consequences

- The privileged step accepts only a serialized plan (paths plus an operation enum), never a command string.
- The user's own files must be moved by the unprivileged process: macOS TCC protects `~/Documents`, `~/Desktop` and `~/Downloads` per-process, and a root helper does not inherit the user's grant. Verified empirically during the first real uninstall.
- If prompting per plan proves painful in daily use, a persistent helper becomes a deliberate v1.1 decision with its upgrade cost understood — not an accident.
