# Dugerior

**Your agents’ memory. All yours.**

```sh
npx dugerior
```

See a contradiction in eight fictional notes. The preview runs locally without reading your notes or changing your agent settings. Use Node.js 18+ and npm on macOS or Linux. No account or ESP32 is required.

Dugerior is an experiential logic core for AI agents. It stores experiences in Markdown and shows the evidence behind each conclusion or contradiction. Explore the [memory map in Obsidian](#use-dugerior-in-obsidian) or build the [ESP32 version](#esp32).

Run `npx dugerior setup` to connect your agents. You can review the proposed changes before applying them.

## Try the demo

```sh
npx dugerior demo
```

The demo uses fictional bakery notes in a temporary folder. It leaves your agent settings alone and prints the path to an SVG map. One finding looks like this.

```text
contradiction: fast-menu ≠ patience-pays
  because fast-menu = new-year-plan ; new-year-plan = no-shortcuts ; no-shortcuts = patience-pays ; fast-menu ≠ patience-pays
```

## How relations work

An ordinary `[[link]]` connects two notes. To make a claim, put a relation on its own line.

| Markdown | Meaning |
| --- | --- |
| `Brain-Eq: = [[other-note]]` | The claims agree. |
| `Brain-Eq: ≈ [[other-note]]` | They overlap or agree under a condition. |
| `Brain-Eq: ≠ [[other-note]]` | They cannot both be true. |

The engine traces these claims to identify contradictions, conclusions and open questions. Suggested links are ranked by shared neighbors. A high score is a reason to inspect a pair, not a probability. Search matches words.

The [Colab experiment](colab/contradiction.ipynb) shows why two observations about a wet surface can disagree. It replays simulated trials and records the missing condition in temporary notes. The notebook uses scripted decisions and leaves your own memory alone.

## Connect your agents

Dugerior can serve as a shared, persistent memory core across AI sessions. For example, Claude Code can record a failed experiment and its conditions. In a later session, Codex can retrieve the evidence, check what contradicts it and suggest what to test next. Both agents must point to the same memory folder.

### Claude Duet and ChatGPT Dot

The maintainer has used Dugerior with both **Claude Duet** and **ChatGPT Dot (GPT Dot)** in his own setup. Neither is configured automatically. Access depends on the tools and folder permissions available to each agent. Start with a separate folder containing only test notes.

To check the connection, ask one agent to save a unique phrase in a Dugerior note. In a fresh conversation, ask the other agent to find the note by title and quote the phrase without giving it the answer. Then switch roles.

For clients that support local Model Context Protocol (MCP) servers over stdio, the server command is `npx --yes dugerior@0.4.2 mcp`. Only connect trusted clients, since the server also exposes tools that can edit and delete notes.

Try this prompt in a connected agent:

> Search memory for our last experiment. Compare the two most relevant notes, show the chain of evidence behind any contradiction, and propose one test that could resolve it. Ask before saving anything.

### Automatic setup for supported clients

```sh
npx dugerior setup
```

Setup lists detected clients and asks before changing settings. It supports Claude Code, Codex, Cursor, Gemini CLI, Antigravity and Claude Desktop on macOS. Start a new session after setup. Claude Code loads the `me` note at startup and looks for relevant notes on each prompt. Other clients decide when to use the tools.

- The default memory folder is `~/dugerior`. Use `--notes "/path/to/memory"` to select another folder.
- Run `npx dugerior status`, `npx dugerior discover` or `npx dugerior history` to inspect your memory.
- Run `npx dugerior remove` to disconnect the desktop integration. Notes and Obsidian plugins stay in place.

**Privacy.** Notes are plain text. Keep passwords and keys out of them. An agent may send the passages it reads to its model provider.

## Use Dugerior in Obsidian

To install the desktop engine and [plugin](obsidian/README.md) together, choose an existing vault.

```sh
npx dugerior setup --obsidian "/path/to/My Vault"
```

Reload the vault and enable **Dugerior** in **Settings → Community plugins**. Setup leaves plugin activation to you and stops if a different version occupies the target folder.

| Command | What you can inspect |
| --- | --- |
| Open memory map | Success on the horizontal axis, speed on the vertical axis. Select a point to read the experience and its relations. |
| Open findings | The chain of claims behind a contradiction or conclusion. |
| Open system workspace | Recent changes, plus Linux status and saved Lua programs when connected to an ESP32. Run history requires the local bridge. |

Choose a local bridge or relay in Dugerior settings to read a running board. The plugin does not flash the board or import its notes into the vault.

## ESP32

**Tested on a physical ESP32.** The [open Wi-Fi build](esp32/README.md) booted Linux on a classic ESP32 with 520 KB of RAM and 4 MB of flash. The Dugerior service started, and the board obtained an IP address and responded to a Mac over Wi-Fi.

The test updated only the kernel and root filesystem. It kept the existing bootloader. A fresh installation with the source-built bootloader remains untested on hardware. The installer has only been tested with simulated devices.

**Installation overwrites flash.** Use a spare board with no data you need. No prebuilt firmware is included. Read the [installation guide](esp32/INSTALL-WITH-AI.md) and [hardware test report](esp32/REPORT.md) first.

## Development preview · 0.5

Use `node cli.js info NAME` for a compact card with incoming and outgoing links. `node cli.js review` counts notes by relation and scoring. Plain links assert no claim. A missing score is null and zero is valid. The equivalent agent tools are `memory_info` and `memory_review`.

[Playground](playground/README.md) runs a bounded Lua job locally or in a separate Colab notebook. Optional cards appear at the top of a Markdown file after any frontmatter. The desktop reader inspects the first 4 KiB for a data table and never executes note contents. The C engine can still read the body to index links. Existing notes remain unchanged.

```lua dugerior
return {
  summary = "Simulated braking",
  speed_m_s = 4,
  samples_per_group = 512,
  low_friction_pass = 208,
}
```

## Tests and local packaging

For development, clone the repository with `git clone https://github.com/SuspiciouSt3w/dugerior.git`. Run `npm test` from the repository root to test the desktop engine, plugin integration and offline package installation. To build and try the local archive, run

```sh
npm run pack:local
npx --offline --yes --package ./dist/dugerior-0.5.0-alpha.1.tgz dugerior demo
```

The archive includes the desktop engine, examples, Obsidian plugin and licenses. ESP32 sources and Colab experiments stay in the repository.

Desktop binaries are included for macOS and Linux on x64 and ARM64. The engine has been tested on Linux x64 and macOS ARM64. Windows requires WSL. In Obsidian 1.16.2 on macOS, the map and findings used the real engine through a test bridge. Linux metrics and Lua files were simulated. Automatic desktop detection and a physical board still need in-app verification.

## Credits and licensing

[avenoxbeyin](https://github.com/avenoxai/avenoxbeyin) inspired the project. [LinaX(cyd)](https://hackaday.io/project/207415) also runs Linux on a classic ESP32 without extra RAM. Most of the code was written with AI agents under human direction and testing.

The desktop code uses [Apache-2.0](LICENSE). The license does not grant rights to the Dugerior name. See [desktop notices](THIRD_PARTY_LICENSES), [plugin notices](obsidian/THIRD_PARTY_LICENSES) and [ESP32 licenses](esp32/LICENSES.md) for component terms, including the GPL-2.0 Linux kernel.
