# Dugerior

**Your agents’ memory. All really yours.**

Shared Markdown memory for AI agents. Dugerior traces `=`, `≈`, and `≠` claims to infer contradictions and gaps, minimizes tokens with embedded `lua dugerior` data cards (`memory_brief`, `memory_card`, `memory_info`), and tests claims with bounded PyTorch GPU experiments (`braking`, `projectile`) that save reproducible `condition` / `result` / `rerun` cards linked to notes (`memory_record`).

## Try it in one command

Requires Node.js 18+ on macOS or Linux (x64 or ARM64).

```sh
npx dugerior demo
```

The demo runs on eight fictional bakery notes in a temporary folder, finds a contradiction, undoes a deletion, and writes an SVG map without touching your notes or agent settings.

```text
contradiction: fast-menu ≠ patience-pays
  because fast-menu = new-year-plan ; new-year-plan = no-shortcuts ; no-shortcuts = patience-pays ; fast-menu ≠ patience-pays
```

## Connect your agents

```sh
npx dugerior setup
```

Review detected clients and paths before confirming, then start a new session. Supports Claude Code, Codex, Cursor, Gemini CLI, Antigravity and Claude Desktop on macOS. Use `--notes "/path/to/memory"` to pick an existing folder instead of `~/dugerior`.

## Use Dugerior in Obsidian

```sh
npx dugerior setup --obsidian "/path/to/My Vault"
```

Reload the vault and enable **Dugerior** in **Settings → Community plugins**. Open **Dugerior: Open memory map** to inspect notes and claims, or **Dugerior: Open Playground** to run bounded 3D physics simulations (`braking`, `projectile`) and jump between experiments and linked notes. No ESP32 is required.

## Relations and token-saving cards

Plain `[[links]]` connect notes without making a claim. Put a relation on its own line to record a claim:

| Example | Meaning |
| --- | --- |
| `Brain-Eq: = [[other-note]]` | The claims agree. |
| `Brain-Eq: ≈ [[other-note]]` | They partly agree or depend on a condition. |
| `Brain-Eq: ≠ [[other-note]]` | They cannot both be true. |

Attach a compact `lua dugerior` data card to any note with `npx dugerior card NOTE "Short summary"` (or MCP `memory_card`) so agents can scan `npx dugerior brief` (`memory_brief`) without loading full note bodies. Cards are parsed as plain data and never executed as code.

Agents save with `memory_save` (`npx dugerior save NOTE < lines`): short lines such as `s summary`, `r result`, `v speed=27.5`, `l = other-note` and `t worked` become a finished note with card, links and score, as one change with one undo number.

## Playground execution targets

With an optional local Python environment (`torch` and `lupa==2.9` in `~/.dugerior/playground`), `npx dugerior play` and `npx dugerior record` support four targets:

- **Local auto**: `return braking(4, 2, 1024)` or `return projectile(20, 45, 1024)` (auto-detects `cuda` → `mps` → `cpu`).
- **Local explicit**: prefix with `gpu` or `cpu`.
- **Google Colab CLI**: prefix with `colab` (CPU), `colab gpu` (T4), or `colab gpu:T4|L4|A100` (`DUGERIOR_COLAB=1` for AI tools).
- **Remote SSH GPU**: prefix with `ssh` (`DUGERIOR_SSH=1` and `DUGERIOR_SSH_HOST`, or Obsidian **Settings → Playground**) for ESP32 or thin-client setups.

## Inspect or disconnect

```sh
npx dugerior brief
npx dugerior status
npx dugerior discover
npx dugerior history
```

Run `npx dugerior remove` to disconnect desktop agents while keeping your notes on disk.

**Privacy.** Notes are plain text. Keep passwords and keys out of the memory folder.

**License.** Apache-2.0 applies to the original code. Engine source, license, and third-party notices are included.
