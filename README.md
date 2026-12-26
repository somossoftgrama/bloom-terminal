# BLOOM Terminal: Native DOOM in Blood

DOOM episode one rewritten in the [Blood programming language](https://blood-lang.org) by Anomaly (`doom.blood`), adapted into a **native Linux terminal game** rendered in full **ANSI 24-bit Truecolor**.

No browser, no WebAssembly, no JavaScript. Pure native machine code running in your terminal at 35 FPS.

---

## How It Works

1. **Core Engine (`doom.blood`):**
   Written in Blood by Ryan Vogel (Anomaly / OpenCode). The engine compiles into a native static library (`libdoom.a`). It processes the WAD's BSP tree, monsters, sound, and weapon state machines, outputting a 320x200 RGBA software-rendered frame buffer.

2. **Native Terminal Renderer (`doom_term.c`):**
   Reads the frame buffer and maps each pair of vertical pixels to a Unicode half-block character (`▀`, U+2580).
   - Top half: 24-bit foreground color (`\x1b[38;2;R;G;Bm`)
   - Bottom half: 24-bit background color (`\x1b[48;2;R;G;Bm`)
   In an 80x25 or 160x50 terminal, DOOM runs in real-time color with raw non-blocking keyboard input.

---

## Requirements

- **Linux** (x86_64 or aarch64)
- **Blood Compiler** (0.0.20+): `curl -fsSL https://blood-lang.org/install.sh | bash`
- **Clang 16+** (`sudo apt install -y clang`)
- **`doom1.wad`** (Shareware DOOM v1.9 IWAD)

---

## Building

```bash
git clone https://github.com/somossoftgrama/bloom-terminal.git
cd bloom-terminal

# Build native binary
./build_native.sh
```

---

## Running

Ensure you have `doom1.wad` in the directory (or pass its path as an argument):

```bash
./doom_term [doom1.wad]
```

To run a single headless test frame:
```bash
./doom_term --test-frame
```

---

## Controls

| Key | Action |
|---|---|
| `W` | Move forward |
| `S` | Move backward |
| `A` | Strafe left |
| `D` | Strafe right |
| `J` | Turn left |
| `L` | Turn right |
| `Space` | Fire weapon |
| `E` | Open doors / Use switches |
| `1` - `3` | Change weapon |
| `M` | Toggle automap |
| `Q` / `Esc` | Quit game |

---

## Credits & License

- Core DOOM Blood engine: Ryan Vogel / [R44VC0RP/bloom](https://github.com/R44VC0RP/bloom)
- Blood language: [Anomaly](https://github.com/anomalyco/blood)
- Native terminal frontend & port: Softgrama ([@somossoftgrama](https://github.com/somossoftgrama))
- License: [GPL-2.0](LICENSE), same as the original DOOM source code release.
