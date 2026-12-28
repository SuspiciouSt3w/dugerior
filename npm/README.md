# Dugerior

Dugerior helps AI agents remember what worked and spot conflicting advice. It saves experiences as Markdown files, follows the links between their claims and shows the chain of evidence behind each finding.

## Try it in one command

Use Node.js 18 or later on macOS or Linux, on Intel/AMD x64 or ARM64.

```sh
npx dugerior demo
```

The demo creates eight fictional bakery notes in a temporary folder. It finds a contradiction, undoes a deletion and prints the path to an SVG map you can open in a browser. It leaves your notes and agent settings alone.

```text
contradiction: fast-menu ≠ patience-pays
  because fast-menu = new-year-plan ; new-year-plan = no-shortcuts ; no-shortcuts = patience-pays ; fast-menu ≠ patience-pays
```

Three links imply that the two claims agree. Another link says they conflict. You can follow the chain and decide which claim needs a condition or a correction.

## Connect your agents

```sh
npx dugerior setup
```

Review the detected clients and file paths before confirming. Then start a new agent session. Supported clients include Claude Code, Codex, Cursor, Gemini CLI, Antigravity and Claude Desktop on macOS.

The default memory folder is `~/dugerior`. To use an existing folder, add `--notes "/path/to/memory"` to setup. Choose a folder you are comfortable sharing with every connected agent.

## Use Dugerior in Obsidian

For an existing desktop vault, use this setup command instead.

```sh
npx dugerior setup --obsidian "/path/to/My Vault"
```

Reload the vault and enable **Dugerior** under **Settings → Community plugins**. In the command palette, choose **Dugerior: Open memory map**. The horizontal axis shows success and the vertical axis shows speed. Select a point to inspect its evidence.

The plugin reads from the same memory as your agents. The vault can stay separate. No ESP32 is required. This package does not contain board firmware.

## Write a relation

Add one of these lines to a note. Plain `[[links]]` connect notes without making a claim.

| Example | Meaning |
| --- | --- |
| `Brain-Eq: = [[other-note]]` | The claims agree. |
| `Brain-Eq: ≈ [[other-note]]` | They partly agree or depend on a condition. |
| `Brain-Eq: ≠ [[other-note]]` | They cannot both be true. |

## Inspect or disconnect

```sh
npx dugerior status
npx dugerior discover
npx dugerior history
```

Run `npx dugerior remove` to disconnect desktop agents. Your notes remain on disk. Remove the optional plugin separately in Obsidian.

**Privacy.** Notes are plain text. Connected agents can read and edit them and may send passages to their model providers. Keep passwords and keys out of the memory folder.

**License.** Apache-2.0 applies to the original code. The package includes the engine source, license and third-party notices.
