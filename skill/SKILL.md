---
name: wolfram-vscode-setup
description: Configure VS Code for editing/running Wolfram Language code with a fast-launch kernel proxy. Use when setting up Mathematica/Wolfram in VS Code, or when the Wolfram kernel cold-start is too slow.
---

# Wolfram + VS Code Configuration Skill

Set up VS Code with Wolfram Language support, including a compiled kernel proxy that
cuts cold-start time from ~15 s to ~3 s by injecting `-noinit -nopaclet`.

## Prerequisites

- **VS Code** with shell command available
- **Mathematica** / **Wolfram Engine** ≥ 12.1 (LSP support requires 12.1+)
- **GCC** (Windows: MinGW/MSYS2, macOS: `xcode-select --install`, Linux: `build-essential`)
- 10 minutes

---

## Step 1: Install the VS Code extension

```bash
code --install-extension wolframresearch.wolfram
```

This is the **official Wolfram Language extension** (v3.x). It provides:
- Syntax highlighting, diagnostics, formatting
- Code completion, hover docs (`WolframKernel` based LSP)
- `.vsnb` notebook with cell execution
- Integrated Wolfram terminal

---

## Step 2: Locate your Wolfram installation

### Windows (typical paths)
```
C:\Program Files\Wolfram Research\Mathematica\14.2
C:\Program Files\Wolfram Research\Wolfram Engine\14.2
D:\APP\Mathematica 14..2.1
```

### macOS
```
/Applications/Mathematica.app
/Applications/Wolfram.app
/Applications/Wolfram Engine 14.2.app
```

### Linux
```
/usr/local/Wolfram/Mathematica/14.2
/usr/local/Wolfram/WolframEngine/14.2
```

Verify the kernel works:
```bash
# Windows
"<install>/wolfram.exe" -run "Print[1+1]; Quit[]"

# macOS / Linux
"<install>/Executables/WolframKernel" -run "Print[1+1]; Quit[]"
```

---

## Step 3: Create the fast-launch kernel proxy

The Wolfram kernel cold-start is dominated by loading `init.m` files and paclets.
The flags `-noinit -nopaclet` skip these, cutting startup from ~15 s to ~3 s.

The VS Code extension does NOT expose a setting for kernel flags, so we create
compiled proxy executables that inject them transparently.

### Step 3a: Create the proxy directory

```bash
mkdir -p .wolfram_fast
```

### Step 3b: Write the proxy source

Create `.wolfram_fast/proxy.c`:

```c
/* Wolfram kernel proxy — injects -noinit -nopaclet for 5× faster cold start.
   Compile:  gcc -O2 -o wolfram.exe proxy.c   (Windows)
             gcc -O2 -o WolframKernel proxy.c  (macOS / Linux)
   The compiled binary is placed at a path where the VS Code extension will find it.
   It forwards ALL arguments to the real Wolfram kernel after prepending the flags. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
  #include <windows.h>
  #define EXEC_PROGRAM  _spawnvp
  #define EXEC_MODE     _P_WAIT
#else
  #include <unistd.h>
  #include <sys/wait.h>
#endif

/* ------------------------------------------------------------------ */
/*  CHANGE THIS to your real Wolfram kernel / wolfram executable path  */
/* ------------------------------------------------------------------ */
#ifdef _WIN32
  static const char *REAL_WOLFRAM = "D:\\APP\\Mathematica 14..2.1\\wolfram.exe";
#else
  static const char *REAL_WOLFRAM =
    "/Applications/Mathematica.app/Contents/MacOS/WolframKernel";
#endif
/* ------------------------------------------------------------------ */

int main(int argc, char *argv[]) {
    /* Build argv: [real_exe, -noinit, -nopaclet, ...user_args, NULL] */
    int nArgs = argc + 2;
    char **newArgv = calloc(nArgs + 1, sizeof(char *));
    if (!newArgv) { perror("calloc"); return 1; }

    newArgv[0] = (char *)REAL_WOLFRAM;
    newArgv[1] = "-noinit";
    newArgv[2] = "-nopaclet";
    for (int i = 1; i < argc; i++)
        newArgv[i + 2] = argv[i];

#ifdef _WIN32
    /* _spawnvp searches PATH + handles .exe; inherits stdio automatically */
    intptr_t rc = _spawnvp(_P_WAIT, REAL_WOLFRAM, newArgv);
    free(newArgv);
    return (rc == -1) ? 1 : (int)rc;
#else
    pid_t pid = fork();
    if (pid == 0) {
        execv(REAL_WOLFRAM, newArgv);
        perror("execv");
        _exit(1);
    } else if (pid > 0) {
        int status;
        waitpid(pid, &status, 0);
        free(newArgv);
        return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
    }
    free(newArgv);
    return 1;
#endif
}
```

### Step 3c: Compile

**Windows** (needs MinGW-w64 or MSVC; the extension spawns `wolfram.exe`):
```bash
gcc -O2 -o .wolfram_fast/wolfram.exe  .wolfram_fast/proxy.c
cp  .wolfram_fast/wolfram.exe  .wolfram_fast/WolframKernel.exe
```

**macOS / Linux** (the extension spawns `WolframKernel` directly):
```bash
gcc -O2 -o .wolfram_fast/WolframKernel  .wolfram_fast/proxy.c
```

---

## Step 4: Configure VS Code

Add these to `.vscode/settings.json`:

```json
{
  "wolfram.systemPath": "${workspaceFolder}\\.wolfram_fast",

  "editor.wordSeparators": "`~!@#%^&*()-=+[{]}\\|;:'\",.<>/?_",

  "terminal.integrated.env.windows": {
    "Path": "<real-mathematica-dir>;${env:Path}"
  }
}
```

> **Why the wordSeparators change?** `$` is letter-like in Wolfram (`$Version`),
> and `_` is NOT letter-like. This makes double-click selection behave correctly.

On macOS/Linux, omit the `terminal.integrated.env.windows` block.

---

## Step 5: Verify

1. Restart VS Code
2. Create a `.vsnb` notebook file
3. Type `1+1` in a cell and run it
4. First evaluation should complete within ~3–5 s (was ~15 s without the proxy)
5. Subsequent evaluations are instant (kernel stays warm)
6. Create a `.wl` file — you should see syntax highlighting and LSP diagnostics

---

## Usage

| Task | How |
|------|-----|
| **Notebook** | Open/create `.vsnb` file, type WL code in cells, press ▶ to run |
| **Run selected code** | Select code in `.wl` → `Ctrl+Shift+P` → `Wolfram Language: Run Selection in Terminal` |
| **Interactive REPL** | `Ctrl+Shift+P` → `Wolfram Language: Create Terminal` |
| **Pre-warm kernel** | `Ctrl+Shift+P` → `Wolfram Language: Launch Default Kernel` |
| **Open config** | `Ctrl+Shift+P` → `Wolfram Language: Open Configurations` |

The kernel stays alive in the background. Closing all `.vsnb` notebooks kills it.
Re-opening a notebook auto-restarts it (~3 s).

---

## Troubleshooting

### Kernel not found
Set `wolfram.systemPath` to the **exact** kernel path (must end with `WolframKernel`
or `WolframKernel.exe`). The extension will accept a precise executable path.

### No syntax highlighting in `.wl` files
Check the VS Code language mode (bottom-right). It should show "Wolfram".
If not, run `Ctrl+K M` and select "Wolfram".

### Proxy compiled but not used
Make sure the `.wolfram_fast` directory contains BOTH `WolframKernel.exe` AND
`wolfram.exe` on Windows. The extension resolves the kernel path then replaces
`WolframKernel.exe` → `wolfram.exe` before spawning.

### Slow even with proxy
The remaining ~3 s is the Wolfram kernel binary loading and license verification.
This cannot be further reduced without a persistent kernel (which the extension
already keeps alive after first launch).

### "Your Wolfram Engine installation is not activated"
Run `wolframscript -activate` or launch Mathematica GUI once to activate the license.
