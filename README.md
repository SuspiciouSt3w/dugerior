# Dugerior

**Your agents’ memory. All really yours.**

```sh
npx dugerior
```

See a contradiction in eight fictional notes. The preview runs locally without reading your notes or changing your agent settings. Use Node.js 18+ and npm on macOS or Linux. No account or ESP32 is required.

Dugerior is a shared Markdown memory core for AI agents. It traces `=`, `≈`, and `≠` claims to infer contradictions and missing links, minimizes token usage via compact `lua dugerior` data cards (`memory_brief`, `memory_card`, `memory_info`), and tests claims with bounded PyTorch GPU experiments (`braking`, `projectile`) that write reproducible `condition` / `result` / `rerun` cards linked back to notes (`memory_record`). Explore the [memory map in Obsidian](#use-dugerior-in-obsidian) or build the [ESP32 version](#esp32).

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

The [Colab experiment](colab/contradiction.ipynb) shows why two observations about a wet surface can disagree. It replays simulated trials and records the missing condition in temporary notes.

## Token-minimizing Lua cards

Any Markdown note can carry a compact `lua dugerior` data block after optional YAML frontmatter. The desktop reader parses only the first 4 KiB as a restricted data table and never executes note contents as code.

```lua dugerior
return {
  summary = "Simulated braking v1, mu=0.2..0.9",
  condition = "v=4 m/s, limit=2 m, mu=0.2..0.9, n=1024, cuda",
  result = "low 208/512, high 512/512 pass",
  speed_m_s = 4.0000,
  limit_m = 2.0000,
  samples_per_group = 512,
  low_friction_pass = 208,
  high_friction_pass = 512,
  rerun = "return braking(4, 2, 1024)",
}
```

- `memory_save` (`npx dugerior save NOTE < lines`): creates or updates a note from short lines such as `s summary`, `r result`, `v speed=27.5`, `l = other-note` and `t worked`. The card, links, score and merging are done for the agent, as one change with one undo number. On the ESP32 board, `f` adds a check and `i ! other-note n.loss < m.loss` a relation that is active only while its condition holds.
- `memory_brief` (`npx dugerior brief [GROUP] [OFFSET]`): scans up to 20 notes with their cards and link/score status without loading note bodies.
- `memory_card` (`npx dugerior card NOTE SUMMARY`): adds or updates a note’s Lua card while preserving YAML frontmatter, body text, and undo history.
- `memory_info` (`npx dugerior info NOTE`): returns the parsed card, scores, and direct links without reading the note body.
- `memory_review` (`npx dugerior review [GROUP]`): counts notes by relation and score status.

## Playground · bounded GPU experiments

[Playground](playground/README.md) runs registered PyTorch experiments (`return braking(speed, limit, samples)` and `return projectile(speed, angle_deg, samples)`) or bounded local numeric Lua. `memory_record` stores the resulting `condition` / `result` / `rerun` card in a new `run-*` note and can optionally link it to an existing note with `-`, `=`, `≈`, or `≠`.

Four execution targets are supported:

| Target | Command prefix | Notes |
| --- | --- | --- |
| Local auto | *(none)* | Auto-detects NVIDIA `cuda` → Apple `mps` → `cpu`. |
| Local explicit | `gpu` / `cpu` | Forces local GPU (`cuda`/`mps`) or `cpu`. |
| Google Colab CLI | `colab` / `colab gpu` / `colab gpu:T4\|L4\|A100` | Uses the signed-in official Colab CLI (`DUGERIOR_COLAB=1` for AI tools). |
| Remote SSH GPU | `ssh` | Runs on a remote GPU host via `DUGERIOR_SSH=1` + `DUGERIOR_SSH_HOST` (or Obsidian **Settings → Playground**), useful for ESP32 or thin-client setups. |

## Connect your agents

Dugerior serves as a shared, persistent memory core across AI sessions. Claude Code can record a failed trial and its conditions; in a later session, Codex can scan `memory_brief`, check contradictions, and propose the next experiment. Both agents point to the same memory folder.

```sh
npx dugerior setup
```

Setup lists detected clients and asks before changing settings. It supports Claude Code, Codex, Cursor, Gemini CLI, Antigravity and Claude Desktop on macOS. Start a new session after setup.

- Default memory folder: `~/dugerior` (override with `--notes "/path/to/memory"`).
- Generic MCP stdio command for the preview is `node /absolute/path/to/dugerior/cli.js mcp`. Only connect trusted clients, since the server also exposes write/delete tools.
- Inspect from the terminal: `npx dugerior brief`, `npx dugerior status`, `npx dugerior discover`, `npx dugerior history`.
- Disconnect: `npx dugerior remove` (notes and Obsidian plugins stay in place).

**Privacy.** Notes are plain text. Keep passwords and keys out of them. An agent may send the passages it reads to its model provider.

### Use an ESP32 board as the memory

```sh
npx dugerior setup --board
```

It asks once for the board address and key, then connects Claude Code, Codex and Antigravity. New sessions read the board first and save to it themselves. In a cloud session, set `DUGERIOR_BOARD` and `DUGERIOR_KEY_HEX` and run `npx dugerior setup --board --yes` in the setup script. Undo with `npx dugerior remove --board`.

## Use Dugerior in Obsidian

Install the desktop engine and [Obsidian plugin](obsidian/README.md) into an existing vault:

```sh
npx dugerior setup --obsidian "/path/to/My Vault"
```

Reload the vault and enable **Dugerior** in **Settings → Community plugins**.

| Command | What you can inspect |
| --- | --- |
| Open memory map | Speed on the horizontal axis, success on the vertical axis. Hollow circles have no scores. Select a point to inspect its card, evidence, and relations. |
| Open Playground | Interactive 3D stage for `braking` and `projectile`, stage-to-memory link HUD, and one-click **Run in Playground** from any note with a `rerun` card. |
| Open findings | The chain of claims behind a contradiction, conclusion, or missing link. |
| Open system workspace | Recent changes, plus Linux status and saved Lua programs when connected to an ESP32. |
| Publish Memory | Save selected ESP32 notes to a local archive through the desktop bridge. Nothing is uploaded. |
| Import Memory | Preview a memory archive and confirm before writing new notes to the connected board. |

## ESP32

**Tested on a physical ESP32.** The [open Wi-Fi build](esp32/README.md) booted Linux on a classic ESP32 with 520 KB of RAM and 4 MB of flash, started the Dugerior service, and responded over Wi-Fi. Installation overwrites flash; read the [installation guide](esp32/INSTALL-WITH-AI.md) and [hardware test report](esp32/REPORT.md) first.

## Tests and local packaging

Clone with `git clone https://github.com/SuspiciouSt3w/dugerior.git` and run `npm test` to exercise the card parser, C engine, Obsidian plugin, isolated E2E demo, and offline package build. To build and test the local archive:

```sh
npm run pack:local
npx --offline --yes --package ./dist/dugerior-0.7.0.tgz dugerior demo
```

Desktop binaries are included for macOS and Linux on x64 and ARM64 (Windows requires WSL).

## Credits and licensing

[avenoxbeyin](https://github.com/avenoxai/avenoxbeyin) inspired the project. [LinaX(cyd)](https://hackaday.io/project/207415) also runs Linux on a classic ESP32 without extra RAM. Most of the code was written with AI agents under human direction and testing.

The desktop code uses [Apache-2.0](LICENSE). The license does not grant rights to the Dugerior name. See [desktop notices](THIRD_PARTY_LICENSES), [plugin notices](obsidian/THIRD_PARTY_LICENSES) and [ESP32 licenses](esp32/LICENSES.md) for component terms.
