# Dugerior for Obsidian

Install with the [main package](../README.md#use-dugerior-in-obsidian).

- **Memory map** plots notes by success (horizontal) and speed (vertical) with bidirectional axis labels. Select a node to inspect its card, claims, and evidence. Press `Ctrl+I` on any note for compact `memory_info` without reading the full file.
- **Findings** shows contradictions, conclusions, open questions, and suggested missing links.
- **Playground** renders bounded PyTorch simulations on an interactive 3D stage:
  - `return braking(4, 2, 1024)` (stopping distances across low/high friction with limit line) and `return projectile(20, 45, 1024)` (3D drag-perturbed trajectory arcs with ground shadows).
  - Drag to orbit, Shift-drag to pan, scroll to zoom, double-click to reset.
  - Execution prefixes: default local auto GPU (`cuda` / `mps` / `cpu`), explicit `gpu` / `cpu`, `colab` / `colab gpu` / `colab gpu:T4|L4|A100` (signed-in Colab CLI), or `ssh` (remote GPU configured in **Settings → Playground**).
  - Stage HUD links the active experiment to matching memory notes (`=`, `≈`, `≠`, missing-link badges). Notes with a `rerun` card show a user-clicked **Run in Playground** button in both the note header and info modal (never auto-executed).
  - Type `save` to write a compact `lua dugerior` snapshot into the vault or `clear` to reset.
- **System workspace** reads recent changes and, when connected to an ESP32, Linux status and saved Lua programs.

The desktop plugin reads the local engine and memory path from your Dugerior setup. SSH host/Python settings stay in machine-local storage and are never written to vault `data.json`. Optional bridge/relay modes connect only to the script or address you configure; mobile requires the relay.

Dugerior code is covered by the [repository license](../LICENSE). The bundle includes [third-party libraries](THIRD_PARTY_LICENSES).
