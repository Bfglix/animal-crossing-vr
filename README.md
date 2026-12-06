# Animal Crossing VR: PICO 4 Ultra edition

Play Animal Crossing in first-person VR, **standalone on PICO 4 Ultra**.

> **This repository is a fork of [LiquidAzir/animal-crossing-vr](https://github.com/LiquidAzir/animal-crossing-vr).** The upstream project made the VR port for Windows/SteamVR. This fork adds PICO 4 Ultra support, a set of new VR features and quality-of-life changes, and fixes for crashes found along the way. Upstream is based on [ACGC-PC-Port](https://github.com/flyngmt/ACGC-PC-Port) and [ac-decomp](https://github.com/ACreTeam/ac-decomp).

**Quick links:** [PICO 4 Ultra release](#pico-4-ultra-release) · [What's new in this fork](#whats-new-in-this-fork) · [Installation](#installation) · [Installing your game ROM](#installing-your-game-rom) · [VR controls](#vr-controls) · [Source code](#source-code)

## PICO 4 Ultra release

The game now runs natively on the **PICO 4 Ultra**, with no PC, streaming or SteamVR. It uses the PICO controllers' own input profile: A/B/X/Y, grips, triggers and stick clicks.

| Version | Download | Requirements |
|---|---|---|
| **Standalone PICO 4 Ultra** | [`AnimalCrossing-PICO-v0.9.3-pico1.zip`](https://github.com/Bfglix/animal-crossing-vr/releases/latest) from [this repository's Releases page](https://github.com/Bfglix/animal-crossing-vr/releases) | PICO 4 Ultra + a Windows computer with a USB cable for setup |
| Windows PC VR | [Upstream release](https://github.com/LiquidAzir/animal-crossing-vr/releases/latest) | Working recompiled PC version + SteamVR |

All versions require your own **Animal Crossing USA Rev 0 (GAFE01_00)** disc image: `.iso`, `.gcm`, or `.ciso`. No ROMs or saves are included.

**Tested on:** PICO 4 Ultra (`A9210`), PICO OS 5.15.7. The game needs a headset that can run 32-bit (`armeabi-v7a`) apps, which PICO OS 5.15.7 can; the installer checks this before installing anything.

**Known issues**

- Quitting through the Home-button dialog can end with a crash report from PICO's own guardian plugin, after the game has already shut down.
- The first launch compiles its shaders, so the frame rate dips for about the first 30 seconds. Later launches start smoothly.
- Sleep/resume, boat travel and save/reload still need more testing on PICO.

## What's new in this fork

### New features

- **PICO 4 Ultra support.** The app launches in immersive mode on PICO OS and binds the native `pico4_controller` profile on both hands, with a generic controller profile as a fallback. The Windows installer recognises PICO headsets.
- **3D trees.** In VR, the flat tree cards become solid low-poly trunks wrapped in their own bark: broadleaf trees spread into four roots and taper, cedars taper more, and palm trunks are stacked segments, swollen at the ground and gently bowed. Stumps and the trunk pieces that fall when you chop a tree are solid too, and they line up with where the tree splits. Canopies, fruit, coconuts and lights sit centred on their trunks, also during the shake and chop animations. Broadleaf canopies are drawn a second time, a quarter turn around the trunk, so the leaves have volume from every side.
- **Tree detail setting.** Full-detail trunks are used within a chosen distance of you, and a cheaper solid trunk beyond it. Choose **Tree detail** in VR Settings: all cheap; full detail within 2, 3, 5 (default), 8, 12, 24 or 48 tiles; or all full. The change applies immediately.
- **Sharper tree textures.** Tree textures are upscaled 4× with an edge-preserving filter (Scale2x twice) and mipmapped, so close trees look crisp and distant trees don't shimmer.
- **Arm IK body.** In first person you see your character's body and arms. Each arm bends toward its controller, and held tools and items follow your hands. The body is scaled to a person's arm reach, with its feet on the ground and its shoulders under your head. Toggle it with **Arm IK** in VR Settings (on by default).
- **Seat in the intro train.** In VR you sit on a seat facing Rover across the aisle, at a passenger's eye height, and he looks at you while he talks. The open back of the carriage is closed with a door wall and another row of seats. Set `vr_intro_seat_view = 0` in the game's settings file to use the original camera position.

### Quality-of-life changes

- **Menus no longer flatten the world.** Opening the inventory or another game menu used to swap the view for a flat snapshot. Now the world keeps rendering in 3D, paused, with the menu floating over it, and the sky stays visible behind it.
- **Full-view fades and door transitions.** Fades and the door wipe now cover your whole view, edge to edge, instead of a floating panel in front of you.
- **No forced camera turns.** Starting a conversation no longer snaps your view toward the villager, and walking through a door no longer drags your view along the doorway animation. You turn your own head.
- **Steady intro view.** The intro train scene no longer shakes the camera or swings it toward Rover.

### Crash fixes

These were found on PICO, but they come from shared game code, so they fix every standalone build.

- Talking to villagers could crash the game when the emotion effect above their head appeared.
- Closing the gyroid menu could crash the game.
- An audio sequencer command could run past the end of its function.

## Installation

### Standalone PICO 4 Ultra

1. **Enable developer mode on the headset.** Open **Settings → General → About** and tap **Software Version** repeatedly until developer mode turns on. Then turn on **USB debugging** under **Developer**.
2. **Get ADB on Windows.** Install [SideQuest's Advanced Installer](https://sidequestvr.com/setup-howto), or extract Google's [platform-tools](https://developer.android.com/tools/releases/platform-tools) beside the installer (`Install-Pico.cmd`) once you have extracted the package, so that `platform-tools/adb.exe` sits next to it.
3. **Connect the headset by USB** and accept the USB-debugging prompt inside it.
4. Download the standalone package from [this repository's Releases page](https://github.com/Bfglix/animal-crossing-vr/releases) and extract it completely.
5. Close Animal Crossing on the headset if it is running. Open **`Install-Pico.cmd`** and select your own disc image when asked. It installs the APK and copies the ROM. A large ROM can take several minutes. See [Installing your game ROM](#installing-your-game-rom) for which dumps are accepted and how to replace one.
6. Unplug the cable. In the PICO **Library**, switch the source filter to **Unknown**, then open **Animal Crossing**. If a hand-tracking prompt appears, wake your controllers.

**Updating:** run the installer from the new package again. Your ROM, saves and settings are kept; do not uninstall or clear app data. If Animal Crossing is already installed from a different release, back up your saves first (see **MANUAL.md** in the release package): Android cannot update an app with an APK signed by a different key.

### Windows PC VR

PC VR is provided by the upstream project; follow its [PC installation guide](https://github.com/LiquidAzir/animal-crossing-vr#windows-pc-vr). This fork's changes have not been built or tested for PC VR.

## Installing your game ROM

The game runs from your own copy of the GameCube disc. No game data is included, so the app does nothing until a ROM is installed.

### Which dump works

| Requirement | Accepted |
|---|---|
| Game | Animal Crossing, **USA**, **revision 0** |
| Game ID | `GAFE01`, revision `00` (`GAFE01_00`) |
| File format | `.iso`, `.gcm` or `.ciso` |
| Not accepted | Other regions or revisions, `.rvz`, `.gcz`, `.wia`, `.zip`, `.7z` |

To check a dump, add it to [Dolphin](https://dolphin-emu.org/), right-click it, choose **Properties → Info**, and confirm the game ID is `GAFE01` and the revision is `0`.

If your dump is in another format, convert it first: in Dolphin, right-click the game, choose **Convert File…**, set **Format** to **ISO**, and save it. Renaming a file does not convert it. Extract `.zip` or `.7z` archives before you select the file.

A full 1:1 `.iso` of the USA Rev 0 disc has SHA-1 `2d2b1fa3883f49af779ce9ca133db3be17be8f32` (from [docs/extract_game.md](docs/extract_game.md)). A `.ciso` has a different hash. The installer does not use this hash. It reads the disc header instead.

To make your own dump from a disc you own, use a homebrew disc-dumping tool such as [CleanRip](https://wiibrew.org/wiki/CleanRip) on a Wii.

### PICO 4 Ultra: with the installer (Windows)

`Install-Pico.cmd` handles the ROM as part of [step 5 of the installation](#standalone-pico-4-ultra):

1. After the APK installs, it asks you to choose a disc image. It skips the question if a ROM is already on the headset.
2. It checks the file's extension and its disc header. A file that is not a `GAFE01` revision 0 GameCube image is rejected before anything is copied.
3. It copies the ROM into the game's private storage on the headset as `files/rom/AnimalCrossing.<ext>`, then compares the size and SHA-256 hash of the copy with the original. A failed or partial copy is deleted.

If you cancel the file dialog, the app stays installed without a ROM. Run `Install-Pico.cmd` again when your dump is ready.

To skip the dialog, give the ROM path on the command line:

```bat
Install-Pico.cmd -RomPath "D:\Games\AnimalCrossing.iso"
```

Do not copy the ROM onto the headset with a file manager or SideQuest's file browser. The game reads only its private app storage, which those tools cannot reach.

### PICO 4 Ultra: manually (macOS, Linux or Windows)

You need ADB and Python 3. Use `device_data.py` from the release package, as described in the package's **MANUAL.md**:

```sh
adb devices    # note your headset's serial
python3 device_data.py --adb /path/to/adb --serial YOUR_HEADSET_SERIAL --rom /path/to/AnimalCrossing.iso
```

This helper checks only the file extension, not the disc header, so [confirm your dump](#which-dump-works) first.

### Replacing the ROM

The installer and `device_data.py` never overwrite a ROM that is already on the headset. To swap it, for example after installing the wrong dump, close the game and delete the old ROM first:

```sh
adb shell run-as com.liquidazir.animalcrossingquest rm -f files/rom/AnimalCrossing.iso files/rom/AnimalCrossing.gcm files/rom/AnimalCrossing.ciso
```

Then run the installer again and choose the new file. This removes only the ROM: your saves and settings stay. Do not uninstall the app or clear its data to replace the ROM, because that also deletes your saves.

Keep only one ROM on the headset. If there is more than one, the game loads whichever it finds first.

### Windows PC build

A PC build looks for a `.iso`, `.gcm` or `.ciso` file in the folder it is started from, then in `orig/`, then in `rom/`. For a build made with `build_pc.sh`, put your disc image in `pc/build32/bin/rom/` and start `pc/build32/bin/AnimalCrossing.exe`. For the upstream PC VR release, follow its [installation guide](https://github.com/LiquidAzir/animal-crossing-vr#windows-pc-vr).

### ROM troubleshooting

| Installer message | What to do |
|---|---|
| *RVZ/ZIP files are not supported* | Convert the dump to `.iso` in Dolphin, or extract the archive. |
| *different or invalid disc header* | The dump is not USA revision 0, or it is not a GameCube image. Check it in Dolphin. |
| *The disc image is incomplete* / *Invalid CISO disc header* | The file is truncated or damaged. Dump or copy it again. |
| *ROM transfer verification failed* | The USB copy was interrupted. Check the cable and run the installer again. |
| *The app is installed but has no ROM* | Run the installer again, or pass `-RomPath`. |
| *Your existing headset ROM … have been kept* | A ROM is already installed. To change it, see [Replacing the ROM](#replacing-the-rom). |

## VR controls

These are the default bindings. The PICO 4 Ultra column applies to the standalone release; the Valve Index column is for the upstream PC VR version. Grip means the side squeeze button; a stick click means pressing the stick down.

| Action | PICO 4 Ultra | Valve Index (PC) |
|---|---|---|
| Move | Left stick | Left stick |
| Turn / camera | Right stick | Right stick |
| Talk, confirm, use equipped tool | Right **A** or right trigger | Right **A** or right trigger |
| Pick up, cancel / back | Right **B** or left trigger | Right **B** or left trigger |
| Run | Hold right **B**, left trigger, or right grip while moving | Hold right **B**, left trigger, or right grip while moving |
| Open inventory | Left **Y** or left stick click | Left **B** or left stick click |
| Rearrange items in inventory | Left grip to pick up / drop the selected item | Left grip to pick up / drop the selected item |
| Next inventory / collection page | Right grip | Right grip |
| Open town map (once obtained) | Left **X** | Left **A** |
| Previous / next pocket tool | Hold left grip + left stick **left / right** | Hold left grip + left stick **left / right** |
| Put tool away | Hold left grip + left stick **down** | Hold left grip + left stick **down** |
| Toggle lights in your house / island cottage | Right stick click | Right stick click |
| Toggle first person / third person | Hold left grip, then press **Y** | Hold left grip, then press left **B** |
| Recenter view | Press **X + Y** together | Press left **A + B** together |
| Open VR Settings / pause | Click **both sticks together** | Click **both sticks together** |

Tool shortcuts work during normal outdoor movement and use tools in your pockets. Putting a tool away needs an empty pocket slot. Holding left grip changes the left stick to D-pad input, so release it to walk again.

**Motion tools:** in first person, equip a net, axe, shovel, or fishing rod and swing your **right controller** to use it. **A/right trigger** also works. Look toward your target with the axe, shovel, or rod; the net follows your hand. Let your hand slow between swings. Gestures are disabled in menus and dialogue, and can be turned off in VR Settings.

**VR Settings:** left stick **up/down** selects a row, **left/right** changes its value, **A/right trigger** confirms, and **B/left trigger** goes back or resumes. Choose **Apply** to save changes, then resume; unapplied edits prompt before being discarded. Settings include hand visuals (**off by default**), **Arm IK** (on by default), **Tree detail**, smooth/snap turning, motion swings, and volume. Open this menu during gameplay; it is unavailable on the title screen or inside NES games.

On PC, **F5** also toggles first person. Custom SteamVR bindings can differ; change them in **SteamVR → Settings → Controllers → Manage Controller Bindings**. [PC installation](#windows-pc-vr).

## Source code

- **PICO 4 Ultra (this fork):** the `pico/standalone` branch holds the shared game code with this fork's changes. The PICO-specific parts (the Android app, OpenXR layer, installer and build tools) are not published in this repository. Ready-to-install builds are on the [Releases page](https://github.com/Bfglix/animal-crossing-vr/releases).
- **Upstream PC build:** [`master`](https://github.com/LiquidAzir/animal-crossing-vr/tree/master) in [LiquidAzir/animal-crossing-vr](https://github.com/LiquidAzir/animal-crossing-vr).

## Credits & lineage

- **[ACreTeam](https://github.com/ACreTeam)** — the complete Animal
  Crossing decompilation ([ac-decomp](https://github.com/ACreTeam/ac-decomp))
  that makes all of this possible.
- **[flyngmt](https://github.com/flyngmt)** — the
  [PC port](https://github.com/flyngmt/ACGC-PC-Port): the GX→OpenGL
  translation layer, asset pipeline, audio, save system, and everything
  else that turned the decompilation into a runnable native game. The
  VR layer stands entirely on that work.
- **[FIX94](https://github.com/FIX94)** — fixNES, powering the in-game NES
  titles.
- **Valve** — the [OpenVR SDK](https://github.com/ValveSoftware/openvr)
  (BSD-3-Clause, vendored in `pc/lib/openvr/`).
- **Khronos Group** — [OpenXR SDK](https://github.com/KhronosGroup/OpenXR-SDK) for standalone VR on PICO.
- **SDL contributors** — [SDL2](https://www.libsdl.org/) for platform support.
- **[LiquidAzir](https://github.com/LiquidAzir)** — the
  [upstream VR fork](https://github.com/LiquidAzir/animal-crossing-vr)
  (stereo renderer, first person, motion tools, standalone build)
  that this repository forks.

The upstream VR fork was developed with AI assistance, with human direction and hands-on playtesting by LiquidAzir.

## License

Dual/multi-licensed — see [LICENSE](LICENSE):
- Decompiled game code: **CC0 1.0** (ACreTeam/ac-decomp)
- PC port layer: **MIT** © FlyingMeta
- VR fork additions: **MIT** © LiquidAzir
- PICO fork additions: **MIT**, under the same terms as the upstream VR fork
- fixNES: **MIT** © FIX94 · OpenVR: **BSD-3-Clause** © Valve

This project distributes no Nintendo game assets or disc images. A legally obtained
disc image is required to play.
