# Install Animal Crossing on PICO 4 Ultra

**Download [AnimalCrossing-PICO-v0.9.3-pico1.zip](https://github.com/Bfglix/animal-crossing-vr/releases/latest).** This includes the APK and a Windows setup helper. You only need the computer for installation; the game runs entirely on the headset.

1. **Enable developer mode.** In the headset, open **Settings → General → About** and tap **Software Version** repeatedly until developer mode turns on. Then turn on **USB debugging** under **Developer**.
2. **Get ADB on Windows.** Install [SideQuest's Advanced Installer](https://sidequestvr.com/setup-howto), or extract Google's [platform-tools](https://developer.android.com/tools/releases/platform-tools) beside `Install-Quest.cmd` so `platform-tools/adb.exe` is available.
3. **Connect the headset by USB** and accept the USB-debugging prompt inside it.
4. Extract the downloaded zip completely. Have your own **Animal Crossing USA Rev 0 (GAFE01_00)** disc image ready (`.iso`, `.gcm`, or `.ciso`; not RVZ or a zip).
5. Close Animal Crossing on the headset. Double-click **Install-Quest.cmd** (the installer) and choose your disc image when asked. Wait for the success message; a large ROM can take several minutes.
6. Disconnect USB. In the PICO **Library**, switch the source filter to **Unknown**, then open **Animal Crossing**. If a hand-tracking prompt appears, wake your controllers.

No PC installation, SteamVR, or PC streaming is needed. No ROM or save is included.

## Updating

Extract the new package and run its installer again. It updates the app in place and keeps existing ROMs, saves, and settings. **Do not uninstall or clear app data** to update: that removes the stored ROM and progress.

## Playing

See **[all VR controls in one place](https://github.com/Bfglix/animal-crossing-vr#vr-controls)** for movement, inventory, map, tool switching, motion tools, and VR Settings.

## If setup stops

- **No headset / unauthorized:** wake the headset, reconnect USB, and accept its USB-debugging prompt. Disconnect any second headset during setup.
- **ADB not found:** open SideQuest once to finish setup, or extract Google's [platform-tools](https://developer.android.com/tools/releases/platform-tools) beside `Install-Quest.cmd` so `platform-tools/adb.exe` is available.
- **App is running:** quit Animal Crossing in the headset and retry; the installer will not interrupt your game.
- **Game data error:** confirm your dump is USA Rev 0 in one of the supported formats. Renaming RVZ to ISO does not convert it.

The separate `.apk` download is for manual installation; installing the APK alone does not supply the ROM. Mac/Linux users, save backups, and manual import: [manual setup](https://github.com/Bfglix/animal-crossing-vr/blob/pico/standalone/quest/MANUAL.md) (also included as MANUAL.md).
