# Dugerior for Obsidian

Install with the [main package](../README.md#use-dugerior-in-obsidian). This is a local build of the existing map and system workspace. No marketplace submission is required to test it.

- **Memory map** reads the engine’s scores and relations. Select an experience to inspect its claims and evidence.
- **Findings** shows contradictions, inferences, open questions and possible links.
- **System workspace** reads recent changes. When connected to an ESP32, it also reads Linux status and saved Lua programs. Refresh requests a new snapshot.

The desktop plugin reads the installed engine and memory location from your local Dugerior setup. The optional bridge runs the Python script you choose. Select only a trusted script. Relay mode connects to the address you provide using a device-local secret. Mobile requires the relay. No notes are imported into your vault. Run history can contain code and output. Review it before sharing your screen.

The existing plugin and its board credentials stay separate. Disable the earlier plugin if it is still active. Select your connection again in Dugerior settings.

Dugerior code is covered by the [repository license](../LICENSE). The bundle includes [third-party libraries](THIRD_PARTY_LICENSES).
