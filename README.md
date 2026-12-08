# Animal Crossing VR: PICO 4 Ultra edition

Play Animal Crossing in first-person VR, **standalone on PICO 4 Ultra**.

> **This repository is a fork of [LiquidAzir/animal-crossing-vr](https://github.com/LiquidAzir/animal-crossing-vr).** The upstream project made the VR port for Windows/SteamVR. This fork adds PICO 4 Ultra support, a set of new VR features and quality-of-life changes, and fixes for crashes found along the way. Upstream is based on [ACGC-PC-Port](https://github.com/flyngmt/ACGC-PC-Port) and [ac-decomp](https://github.com/ACreTeam/ac-decomp).

<a href="https://vimeo.com/1253616389"><img src="docs/doc_assets/vr-gameplay-video.jpg" width="420" alt="Watch Animal Crossing VR played on a PICO 4 Ultra (4-minute video on Vimeo)"></a>

**[Watch it played on a PICO 4 Ultra](https://vimeo.com/1253616389)** (4 minutes, on Vimeo).

**Quick links:** [PICO 4 Ultra release](#pico-4-ultra-release) · [What's new in this fork](#whats-new-in-this-fork) · [Installation](#installation) · [Installing your game ROM](#installing-your-game-rom) · [VR controls](#vr-controls) · [Source code](#source-code)

## PICO 4 Ultra release

The game now runs natively on the **PICO 4 Ultra**, with no PC, streaming or SteamVR. It uses the PICO controllers' own input profile: A/B/X/Y, grips, triggers and stick clicks.

| Version | Download | Requirements |
|---|---|---|
| **Standalone PICO 4 Ultra** | [`AnimalCrossing-PICO-v0.9.3-pico3.zip`](https://github.com/Bfglix/animal-crossing-vr/releases/latest) from [this repository's Releases page](https://github.com/Bfglix/animal-crossing-vr/releases) | PICO 4 Ultra + a Windows computer with a USB cable for setup |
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
- **3D trees.** In VR, the flat tree cards become solid low-poly trunks wrapped in their own bark: broadleaf trees spread into four roots and taper, cedars taper more, and palm trunks are stacked segments, swollen at the ground and gently bowed. Stumps and the trunk pieces that fall when you chop a tree are solid too, and they line up with where the tree splits. Canopies, fruit, coconuts and lights sit centred on their trunks, also during the shake and chop animations. Each tree stands on the centre of its tile, where the game's collision is, so you bump into the trunk itself and not beside it. Broadleaf canopies are drawn a second time, a quarter turn around the trunk, so the leaves have volume from every side.
- **Tree detail setting.** Full-detail trunks are used within a chosen distance of you, and a cheaper solid trunk beyond it. Choose **Tree detail** in VR Settings: all cheap; full detail within 2, 3, 5 (default), 8, 12, 24 or 48 tiles; or all full. The change applies immediately.
- **Arm IK body.** In first person you see your character's body and arms. Each arm bends toward its controller, and held tools and items follow your hands. The body is scaled to a person's arm reach, with its feet on the ground and its shoulders under your head. Toggle it with **Arm IK** in VR Settings (on by default).
- **Grab items with your hands.** In first person outdoors, point a free hand's controller at an item on the ground from within 1.5 m. A hand holding a tool, an umbrella or another item can't select or grab anything. The item is marked with four corners, and its name appears above it in the game's thought bubble. Hold that hand's grip to pick the item up; it follows your hand, turned to face you, while you hold the grip. Release the grip to drop it onto the nearest free spot under your hand. Release it behind your head, over your shoulder, to put it in your pockets; bells go into your wallet. The controller pulses when your hand is in that spot. Only one item is selected at a time: the last one you pointed at. Move your hand more than 1.5 m away and the selection goes.
- **e-Reader gifts at the post office.** The e-Reader Transfer Machine has a new **Special gifts** choice. It mails any of the four NES games that once came on e-Reader cards (Ice Climber, Mario Bros., Super Mario Bros. and The Legend of Zelda) to your house. If your mailbox is full, the post office delivers it later. The other code-only items come by mail as secret codes (see below).
- **Secret codes by mail.** On your second day in town, an anonymous friend writes to you, then mails you Tom Nook's secret codes for every code-only item: the NES games and the Nintendo items, two codes per letter. Each code is made for your own name and town, so Tom Nook accepts it when you give it to him.
- **Physics-based fishing.** In first person, fishing is now a hands-on mini-game:
  - **Casting.** The bobber hangs from the rod tip on its line and swings as you move. Hold the right trigger, swing the rod and let go: the bobber flies the way your hand was moving, farther the faster you swing. On the ground it bounces and rolls. Where it splashes into water, fishing starts.
  - **The rod.** It bends toward the line when you pull and straightens gradually as you lower it. A nibble twitches the tip, a bite pulls it down hard, and pulling hard drags the bobber toward you.
  - **Hooking.** Yank the rod up to hook a fish that bites. Too early, on a nibble, scares it away.
  - **Reeling.** A reel hangs under the rod. Squeeze the left grip at its crank and turn it forward to reel in. A caught fish hangs from your line, and when you land it, only the fish swings back to you, without the bobber.
- **NES games on a TV in your room.** Playing an NES console in your house no longer blacks out the room and switches to the emulated game. The room stays around you, and the game plays on a TV screen that appears right in front of you, with an old-TV look. When you quit, you are back in your room, and the game saves the NES data as usual.
- **Haptics.** The controllers now give feedback:
  - **Axe and shovel.** The hand holding the tool vibrates when it hits: a short jolt on rock or wood, a softer one on bushes and items, a longer rumble when a tree comes down, and a thud for each dig or fill.
  - **Fishing.** The rod hand pulses when you cast. The left hand pulses when it takes the crank, and the reel clicks in both hands as it turns.
  - **Grabbing.** A grabbed item gives a tick, and the controller pulses while you hold the item over your shoulder.

### Quality-of-life changes
- **Seat in the intro train.** In VR you sit on a seat facing Rover across the aisle, at a passenger's eye height, and he looks at you while he talks. The open back of the carriage is closed with a door wall and another row of seats. Set `vr_intro_seat_view = 0` in the game's settings file to use the original camera position.
- **Menus no longer flatten the world.** Opening the inventory or another game menu used to swap the view for a flat snapshot. Now the world keeps rendering in 3D, paused, with the menu floating over it, and the sky stays visible behind it.
- **Full-view fades and door transitions.** Fades and the door wipe now cover your whole view, edge to edge, instead of a floating panel in front of you.
- **Items, flowers and fruit face you.** In VR, items lying on the ground or held in your hand, flowers, weeds and fruit on trees turn to face you, so they no longer look like flat cards from the side.
- **No name bubble when you walk near items.** In VR, the game's own bubble that showed an item's name when you stood near it is turned off; it floated on the flat menu panel, away from the item. Point at an item to see its name instead.
- **Sitting in the boat.** On the boat to the island your body sits on the seat instead of floating above it. While you are seated, the view faces the way your body faces and follows the boat as it turns. Right-stick turning is off; you can still look around with your head.
- **Smaller hands.** The hand visuals are half their old size, closer to a person's hands.

### Visual fixes

- **House lights.** Seen through a house's door from an angle, the dark (or, at night, lit) plane inside used to end just past the door, showing the hollow model behind it. It now fills the shape of the house's front wall, up into the gable, without poking out through the walls or the roof. Nook's Cranny, the tailor and the post office get the same, just behind their front walls, and the police station's plane fills its entrance exactly.
- **Train station.** The fences beside the tracks line up with the platform's edge, and the L-shaped wall where the porter stands is no longer drawn twice.
- **Intro train windows.** Looking down out of the train's windows, you now see ground under the passing trees instead of a dark void.
- **Mailboxes.** Dark flickering lines on the walls and roof of the mailboxes are gone.

### Sound fix

- **Stray notes.** When a villager or an instrument started a short tune, a random note, often a drum hit, could play. The game wrote the tune's new notes while the audio thread was still playing the old ones; it now waits for the audio thread first.

### Crash fixes

These were found on PICO, but they come from shared game code, so they fix every standalone build.

- Talking to villagers could crash the game when the emotion effect above their head appeared.
- Closing the gyroid menu could crash the game.
- An audio sequencer command could run past the end of its function.

## Installation

### Standalone PICO 4 Ultra

You install the game's APK on the headset, then copy your disc image into the game's ROM folder on the headset. You need the headset, its USB cable, a Windows PC and your own disc image (see [Which dump works](#which-dump-works)).

#### 1. Prepare the headset

1. Open **Settings → General → About** and tap **Software Version** repeatedly until developer mode turns on. Then turn on **USB debugging** under **Developer**.
2. Connect the headset to the PC with the USB cable. Put the headset on and accept the USB-debugging prompt.

#### 2. Prepare the PC

1. Download Google's [platform-tools for Windows](https://developer.android.com/tools/releases/platform-tools) and extract it to `C:\platform-tools`.
2. From [this repository's Releases page](https://github.com/Bfglix/animal-crossing-vr/releases/latest), download **`AnimalCrossing-PICO-v0.9.3-pico3.apk`** and save it in `C:\platform-tools`.
3. Copy your disc image into `C:\platform-tools` and rename it **`AnimalCrossing.iso`**. If your file is a `.ciso` or `.gcm`, keep that extension and use it in the commands below.
4. Open `C:\platform-tools` in File Explorer, type `cmd` in the address bar and press Enter. A Command Prompt opens in that folder.
5. Type `adb devices` and press Enter. Your headset must be listed as `device`. If it says `unauthorized`, accept the prompt in the headset and try again.

#### 3. Install the APK

```bat
adb install -r AnimalCrossing-PICO-v0.9.3-pico3.apk
```

Wait until it prints `Success`.

#### 4. Put the ROM in the game's folder

The game reads the ROM only from this folder on the headset:

```text
/data/data/com.liquidazir.animalcrossingquest/files/rom/
```

This is the game's private storage. Windows Explorer, SideQuest's file browser and the headset's file manager cannot open it, so a ROM copied to the headset's normal storage (Download, Android/data, etc.) is not found. Copy it with these two commands:

```bat
adb shell run-as com.liquidazir.animalcrossingquest mkdir -p files/rom
adb exec-in run-as com.liquidazir.animalcrossingquest sh -c "cat > files/rom/AnimalCrossing.iso" < AnimalCrossing.iso
```

Use **Command Prompt**, not PowerShell: PowerShell does not accept the `<` in the second command. The copy shows no progress; a full-size `.iso` can take several minutes. Wait until the prompt comes back.

To check the copy, run:

```bat
adb shell run-as com.liquidazir.animalcrossingquest ls -l files/rom
```

The size it shows must match the size in bytes of your file on the PC (right-click it → **Properties**).

#### 5. Play

Unplug the cable. In the PICO **Library**, switch the source filter to **Unknown**, then open **Animal Crossing**.

> **Shortcut:** the release ZIP (`AnimalCrossing-PICO-v0.9.3-pico3.zip`) contains `Install-Pico.cmd`, which does steps 3 and 4 for you and verifies the copy. Extract the ZIP, put `platform-tools` inside the extracted folder, close the game on the headset, and double-click `Install-Pico.cmd`.

**Updating:** install the new APK with step 3 only. Your ROM, saves and settings are kept. Do not uninstall the game or clear its data: that deletes the ROM and your saves. If `adb install` fails with `INSTALL_FAILED_UPDATE_INCOMPATIBLE`, the copy on your headset came from a different build; back up your saves first (see **MANUAL.md** in the release ZIP) before uninstalling it.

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

The [installation steps](#standalone-pico-4-ultra) copy the ROM by hand (step 4). The `Install-Pico.cmd` shortcut in the release ZIP does it for you:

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

Then copy the new file as in [step 4 of the installation](#4-put-the-rom-in-the-games-folder), or run the installer again and choose it. This removes only the ROM: your saves and settings stay. Do not uninstall the app or clear its data to replace the ROM, because that also deletes your saves.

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
| Grab an item on the ground (first person, outdoors) | Point a free hand at it from within 1.5 m, hold that hand's grip | Point at it, hold that hand's grip |
| Toggle lights in your house / island cottage | Right stick click | Right stick click |
| Toggle first person / third person | Hold left grip, then press **Y** | Hold left grip, then press left **B** |
| Recenter view | Press **X + Y** together | Press left **A + B** together |
| Open VR Settings / pause | Click **both sticks together** | Click **both sticks together** |

Tool shortcuts work during normal outdoor movement and use tools in your pockets. Putting a tool away needs an empty pocket slot. Holding left grip changes the left stick to D-pad input, so release it to walk again.

**Motion tools:** in first person, equip a net, axe or shovel and swing your **right controller** to use it. **A/right trigger** also works. Look toward your target with the axe or shovel; the net follows your hand. Let your hand slow between swings. Gestures are disabled in menus and dialogue, and can be turned off in VR Settings.

**Fishing:** in first person, hold the **right trigger**, swing the rod and let go to cast. Yank the rod up when a fish bites. To reel in, squeeze the **left grip** at the reel's crank and turn it forward, or press **A/right trigger** as before. See [Physics-based fishing](#new-features).

**Grabbing:** a grip only grabs when its hand is free (not holding a tool) and pointing at a selected item within 1.5 m. Otherwise it does its usual job (right grip runs, left grip changes the left stick to D-pad input). See [Grab items with your hands](#new-features) for dropping and pocketing.

**VR Settings:** left stick **up/down** selects a row, **left/right** changes its value, **A/right trigger** confirms, and **B/left trigger** goes back or resumes. Choose **Apply** to save changes, then resume; unapplied edits prompt before being discarded. Settings include hand visuals (**off by default**), **Arm IK** (on by default), **Tree detail**, smooth/snap turning, motion swings, and volume. Open this menu during gameplay; it is unavailable on the title screen or inside NES games.

On PC, **F5** also toggles first person. Custom SteamVR bindings can differ; change them in **SteamVR → Settings → Controllers → Manage Controller Bindings**. [PC installation](#windows-pc-vr).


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
