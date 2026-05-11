# wolfram-vscode-fast

**VS Code + Wolfram/Mathematica setup with a compiled kernel proxy that cuts cold-start from ~15 s to ~3 s.**

## Quick start

1. Install the extension:
   ```bash
   code --install-extension wolframresearch.wolfram
   ```
2. Edit `proxy.c` → set `REAL_WOLFRAM` to your Mathematica path.
3. Compile and configure:
   ```bash
   gcc -O2 -o .wolfram_fast/wolfram.exe proxy.c    # Windows
   cp .wolfram_fast/wolfram.exe .wolfram_fast/WolframKernel.exe
   ```
4. Add to `.vscode/settings.json`:
   ```json
   "wolfram.systemPath": "${workspaceFolder}\\.wolfram_fast"
   ```
5. Open a `.vsnb` notebook and run a cell.

## What it does

The Wolfram kernel spends ~12 s loading `init.m` and paclets on every cold start. A tiny compiled proxy injects `-noinit -nopaclet`, skipping that work. The VS Code extension keeps the kernel alive between evaluations, so only the first run pays the ~3 s startup.

## Files

| Path | Purpose |
|------|---------|
| `.wolfram_fast/proxy.c` | Cross-platform kernel proxy (Windows/macOS/Linux) |
| `.claude/skills/wolfram-vscode-setup/SKILL.md` | Full setup guide + Claude Code skill |
| `.vscode/settings.json` | VS Code config example |

## Requirements

- VS Code ≥ 1.95
- Mathematica / Wolfram Engine ≥ 12.1
- GCC (or any C compiler)
