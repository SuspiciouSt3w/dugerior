# Dugerior for Obsidian

Install with the [main package](../README.md#use-dugerior-in-obsidian).

- **Memory map** plots notes by speed (horizontal) and success (vertical) with bidirectional axis labels. Select a node to inspect its card, claims, and evidence. Press `Ctrl+I` on any note for compact `memory_info` without reading the full file.
- **Findings** shows contradictions, conclusions, open questions, and suggested missing links.
- **Playground** renders bounded PyTorch simulations on an interactive 3D stage:
  - `return braking(4, 2, 1024)` (stopping distances across low/high friction with limit line) and `return projectile(20, 45, 1024)` (3D drag-perturbed trajectory arcs with ground shadows).
  - Drag to orbit, Shift-drag to pan, scroll to zoom, double-click to reset.
  - Execution prefixes: default local auto GPU (`cuda` / `mps` / `cpu`), explicit `gpu` / `cpu`, `colab` / `colab gpu` / `colab gpu:T4|L4|A100` (signed-in Colab CLI), or `ssh` (remote GPU configured in **Settings → Playground**).
  - Stage HUD links the active experiment to matching memory notes (`=`, `≈`, `≠`, missing-link badges). Notes with a `rerun` card show a user-clicked **Run in Playground** button in both the note header and info modal (never auto-executed).
  - Type `save` to store the Lua snapshot on the connected ESP32, or in the vault when using local mode. Use `save vault` for an explicit vault copy. Use `clear` to reset.
- **System workspace** opens with `linux` in Playground and polls the connected ESP32 every ten seconds while active. It displays Linux uptime, process count, free memory and the last successful update. Select Show processes for the kernel process report. Ctrl+I reads the first note chunk for an embedded card.

The desktop plugin reads the local engine and memory path from your Dugerior setup. SSH host/Python settings stay in machine-local storage and are never written to vault `data.json`. Optional bridge/relay modes connect only to the script or address you configure; mobile requires the relay.

Dugerior code is covered by the [repository license](../LICENSE). The bundle includes [third-party libraries](THIRD_PARTY_LICENSES).

Unscored notes are hollow. Each measured axis anchors its coordinate. Exact ties spread within 0.37 points. A visible map checks for score changes every 15 seconds.

New braking records score the fraction of trials that met the stopping limit from −10 to +10. Projectile trials have no target yet. Launch speed and braking speed are physical inputs. The speed axis measures time to benefit.

Agents can call `memory_feedback` once for an explicit user reaction. Worked/failed update success, fast/slow update speed. The first signal sets ±5, later signals adjust by ±2 up to ±10. Manual and experimental scores are preserved. Only simple flat Markdown frontmatter is supported.

## Board Memory Packs

Export, preview, and import board memory packs from Obsidian or via `memory_pack.py` (`board-publish`, `board-preview`, `board-import`).

- **No upload:** Archives are created and imported locally only; nothing is uploaded.
- **Format:** Markdown notes with inert embedded Lua blocks (stored as plain text, never executed during preview or import).
- **Local bridge only:** Board access runs only through the local bridge path.
- **Limits:** Maximum 64 notes per pack and 4096 bytes per note.
- **Exclusive access:** Use exclusive access with no concurrent writes while publishing or importing.
