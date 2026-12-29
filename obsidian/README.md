# Dugerior for Obsidian

Install with the [main package](../README.md#use-dugerior-in-obsidian). This is a local build of the existing map and system workspace. No marketplace submission is required to test it.

- **Memory map** reads the engine’s scores and relations. Select an experience to inspect its claims and evidence.
- **Findings** shows contradictions, inferences, open questions and possible links.
- **System workspace** reads recent changes. When connected to an ESP32, it also reads Linux status and saved Lua programs. Refresh requests a new snapshot.

The desktop plugin reads the installed engine and memory location from your local Dugerior setup. The optional bridge runs the Python script you choose. Select only a trusted script. Relay mode connects to the address you provide using a device-local secret. Mobile requires the relay. No notes are imported into your vault. Run history can contain code and output. Review it before sharing your screen.

The existing plugin and its board credentials stay separate. Disable the earlier plugin if it is still active. Select your connection again in Dugerior settings.

Dugerior code is covered by the [repository license](../LICENSE). The bundle includes [third-party libraries](THIRD_PARTY_LICENSES).

The orbiting flatworm opens Memory map. Press Ctrl+I on a note to inspect its scores and links. Desktop folder mode also shows a compact Lua card when present. The list filters connections and scores independently. A missing score differs from zero.

The cube opens Playground. With the optional local Python environment installed, enter `return braking(4, 2, 1024)`. Drag horizontally or vertically to orbit, Shift-drag to pan, scroll to zoom and double-click to reset. Try `local v=4; return v^2` for a calculation, or prefix a braking job with `colab` to use the signed-in Colab CLI. Purple and green dots show sampled stopping distances on low and high friction surfaces. The orange line marks the limit. Type `save` to create a compact snapshot in the current vault or `clear` to reset the view. The system workspace remains in the command palette.
