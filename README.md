# Jet Set Radio Future for PC

### Not an emulator. Not a recompilation. A source port.

Jet2PC takes [Jet2](https://github.com/2Jet2Set/Jet2), the complete source decompilation of Jet Set Radio Future, and
compiles that C++ into a native 64-bit Windows game with DirectX 11 or Vulkan rendering. It's a proper source port with many new features.

**[⬇ Download the latest release](https://github.com/2Jet2Set/Jet2PC/releases)** · bring your own ISO · press Play

https://github.com/user-attachments/assets/c224a427-4835-4aa4-8990-719c1f141d5b

*The original game at 60 fps (left) vs Jet2PC at 240 fps (right), 1/4 speed.*


## Features

- **Any resolution, real widescreen.** The picture keeps its proportions and the HUD moves to the screen edges.
- **DirectX 11 or Vulkan rendering.** Choose the renderer in the launcher; Vulkan falls back to DirectX 11 when unavailable.
- **60, 120 or 240 Hz.** The game logic actually runs that fast, not frame interpolation, and the game plays at
  the same speed at every rate.
- **Draw distance up to 22,000 units.** The original stops at 5,000.
- **Boot straight into any level**
- **Authentic mode.** Play the untouched original code, compiled exactly as on the Xbox, at 640x480 and 60 Hz.
- **Freelook camera** on the right stick.
- **Music shuffle.** Random songs from the chapter or from the whole soundtrack.
- **Hold Start to skip cutscenes**
- **Xbox controller or keyboard**


## Play it in 3 steps

1. **Download** the `Jet2PC-…zip` from [Releases](https://github.com/2Jet2Set/Jet2PC/releases) (under **Assets**,
   not "Source code") and unzip it anywhere.
2. **Drop your ISO** of Jet Set Radio Future (USA Xbox release) into that folder.
3. **Run `launcher.exe`** and press **Play**.

The first launch unpacks the ISO into a `game` folder (a minute or two). After that you can delete the ISO.

Saves go in `save/`. Settings are in the launcher, and in game the same settings menu opens with **Y** on the title
screen and the pause screen, and from **Save → Settings** in the garage. The display and graphics settings (resolution,
update rate, draw distances, filtering, fog) show the game behind them as you change them.

## Building

In addition to the XDK 4361 and MASM 6.15 used by `build.py`, install Vulkan-Headers under `.local/vulkan-headers`
and DirectXShaderCompiler under `.local/dxc` (with the DXC headers in `inc/` and runtime files in `bin/x64/`).
`build.py` copies `dxcompiler.dll` beside the game so Vulkan can compile its shaders at runtime. Vulkan
1.3 with push descriptors is required to use that renderer; the D3D11 renderer remains available as a fallback.
