# Dugerior

**A $5 experiential logic core for your AI agents. All yours.**

Your agents write down what happened and how it relates to what they already know: `=` says the same, `≈` partly the same, `≠` cannot both be true. Dugerior follows those relations and tells you what nobody wrote: a new conclusion, a contradiction, a gap worth testing. Every result comes with its evidence, in plain `.md` files you can open and read.

It works with Claude Code, Codex, Cursor, Gemini CLI and Antigravity, on your computer or on an ESP32 with 520 KB of RAM that boots its own Linux from a wall charger.

The computer version runs without a board. [Try the demo](#try-it-on-your-computer), [open the map in Obsidian](#use-dugerior-in-obsidian), or [explore the ESP32 version](esp32/README.md).

## ESP32

The [ESP32 source](esp32/) targets a classic ESP32 with 4 MB of flash and no extra RAM. An earlier build connected to Wi-Fi on a real board. The current image and source-built bootloader have not been tested on hardware. The installer has only been tested with simulated devices.

No prebuilt image is included. See the [build instructions](esp32/README.md) and [installation guide](esp32/INSTALL-WITH-AI.md). Use a spare board with no data you need to keep. Installation overwrites flash.

## Try it on your computer

You need Node.js 18 or newer. The package is not on npm, so run it from a copy of this repository:

```
git clone https://github.com/SuspiciouSt3w/dugerior
cd dugerior
node cli.js demo
```

The demo uses made-up notes in a temporary folder and leaves your settings alone. Part of what it prints:

```
── What follows from the relations? Nobody wrote these lines.
contradiction: fast-menu ≠ patience-pays
  because fast-menu = new-year-plan ; new-year-plan = no-shortcuts ; no-shortcuts = patience-pays ; fast-menu ≠ patience-pays
```

## Use it

```
node cli.js setup
```

It lists the agents it found and asks before changing anything. Then open a new session and say: *"Get to know me and remember it."* Already have a folder of notes? `node cli.js setup --notes FOLDER`. To disconnect everything and keep your notes: `node cli.js remove`.

## Use Dugerior in Obsidian

From the repository root, pass the path of an existing Obsidian vault on macOS or Linux.

```sh
node cli.js setup --obsidian "/path/to/My Vault"
```

This installs the computer engine, offers to connect detected agents and copies the [Dugerior plugin](obsidian/) into the vault. Add `--notes "/path/to/memory"` to select an existing Dugerior folder. The vault and memory can live in different places.

Reload the vault and enable **Dugerior** in **Settings → Community plugins**. Open **Dugerior: Open memory map** from the command palette. The map reads scores and relations directly from the engine. The symbols `=`, `≈` and `≠` keep their original meanings.

Open **Dugerior: Open system workspace** to see memory changes. To inspect a running ESP32, choose the local bridge or relay in Dugerior settings. The workspace shows Linux uptime, process count, free memory and saved Lua programs. Run history requires the local bridge. The plugin only reads from the board. This command does not flash it.

Setup leaves other plugins and their enablement settings alone. A different plugin at the same path stops installation. To uninstall the plugin, use Obsidian's community plugin settings. `node cli.js remove` only removes the computer integration.

### Test a local npm package

From a Git checkout with Node.js and npm installed, run `npm run pack:local`. This builds the archive in `dist/` and tests it offline in a temporary home. From the repository root, use the local archive directly.

```sh
npx --offline --yes --package ./dist/dugerior-0.4.0.tgz dugerior setup --obsidian "/path/to/My Vault"
```

The first confirmation applies to the local package. Dugerior still previews which agents it can connect and asks before changing your settings. The archive contains the desktop engine, examples, licenses and Obsidian plugin. ESP32 firmware and Colab experiments stay in the Git repository.

## Experiment in Google Colab

Colab is not a second AI here. It is the place for experiments, so that an idea does not stay a theory: your own agent thinks of an experiment, Colab simulates it and only gives back the result. Your agent then judges the result and writes the lesson into the memory, together with the condition under which it holds. Colab does not write to your memory.

[`colab/contradiction.ipynb`](colab/contradiction.ipynb) is a first small example with a made-up world: two lessons contradict each other, both runs are replayed, and the missing condition becomes a note. The loop is not automatic yet: in this notebook ready-made code plays the agent's part, only for the demonstration, and writes to a temporary made-up memory. It needs no key and no personal notes. It has been run in Google Colab.

## What is different

- **It reasons over relations.** A small engine reports contradictions, conclusions and open questions, each with the chain of notes behind it. No second AI model is involved.
- **A map of what worked.** Notes sit by success and speed, judged from your reactions.
- **Everything can be undone.** Agents may change any note; every change is kept in a history.
- **Sessions start knowing you.** In Claude Code, the note `me` is loaded at the start and related notes are looked up on every message.
- **No server, no account, no dependencies.** One C program under 200 KB. The memory itself stays on your disk; what an agent reads goes to that agent's provider, like anything else you show it.

## What it does not do

- It does not make a model smarter. It works on what your agents have written down.
- Search is by words, not by meaning.
- Discovery is only as good as the relations written in the notes. A gap percentage is a ranking score, not a probability.
- Automatic loading at session start works in Claude Code only. Other agents get the tools and the rules, and decide themselves.
- Windows only through WSL. Engines for macOS and Linux, Intel/AMD and ARM, are included; the desktop engine has been tested on Linux x64 and macOS ARM64. In Obsidian 1.16.2 on macOS, a test vault displayed the map, linked experiences and findings from the desktop engine through a test bridge. Linux metrics and Lua files were simulated. Automatic desktop detection and a physical ESP32 still need in-app verification.
- Notes are plain text. Do not store passwords in them.

## Related work

- [avenoxbeyin](https://github.com/avenoxai/avenoxbeyin) was the first inspiration for this project.
- [LinaX(cyd)](https://hackaday.io/project/207415) also boots Linux on a classic ESP32 without extra RAM.

Most of the code was written with AI agents, under human direction and testing.

## License

The computer version uses [Apache-2.0](LICENSE). It does not grant the right to use the Dugerior name. The prebuilt engines contain musl libc and may contain parts of the Zig runtime, see `THIRD_PARTY_LICENSES`.

The ESP32 version includes the GPL-2.0 Linux kernel and components under other licenses. See [ESP32 licenses and credits](esp32/LICENSES.md).
