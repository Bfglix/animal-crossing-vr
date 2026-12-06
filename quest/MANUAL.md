# Manual PICO setup and save backups

The Windows installer is the simplest route. These commands are for users with **ADB and Python 3** already installed, including macOS/Linux. `device_data.py` is included in the PICO zip.

Enable Developer Mode and authorize USB debugging first. Run `adb devices`, replace `YOUR_PICO_SERIAL` below, and close Animal Crossing on the headset. Use your own **USA Rev 0 / GAFE01_00** ISO, GCM, or CISO.

```sh
adb -s YOUR_PICO_SERIAL install -r AnimalCrossing-PICO.apk
python3 device_data.py --adb /path/to/adb --serial YOUR_PICO_SERIAL --rom /path/to/AnimalCrossing.iso
```

Then, in the PICO **Library**, switch the source filter to **Unknown** and open **Animal Crossing**. When using the separate APK download, substitute its downloaded filename in the install command. The helper creates private app directories under the correct owner and verifies the transfer; do not copy ROMs into Android/data with a file manager.

## Back up or copy a save (optional)

Close the game first. Export to a **new directory** each time:

```sh
python3 device_data.py --adb /path/to/adb --serial YOUR_PICO_SERIAL --export-save /path/to/new-pico-backup
```

To bring a copy of a PC `.gci` save into an empty PICO save slot:

```sh
python3 device_data.py --adb /path/to/adb --serial YOUR_PICO_SERIAL --save /path/to/DobutsunomoriP_MURA.gci
```

The helper refuses to overwrite different existing files. Keep PC and PICO saves separate; they do not sync. Do not import PC settings into the PICO. Updating with the same signed APK preserves app data; uninstalling or clearing storage deletes it.
