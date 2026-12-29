# Dugerior installation guide for assistants

## “Install on my ESP32”

The [hardware test](REPORT.md#hardware-test) confirmed that Linux booted and Wi-Fi worked after updating the kernel and root filesystem on an existing ESP32 installation.
The test kept the existing bootloader. The source-built bootloader and a fresh installation remain untested on hardware. The installer has only been tested with simulated devices. Explain this before proceeding.

Use Python 3.10+ in a private, writable folder. On Windows use the Python
launcher `py -3` in place of `python3`. File permissions on Windows inherit
the folder's access controls. Keep it accessible only to the owner.
Use the unpacked, trusted dugerior-esp32-images package. No build needed.
Check its published SHA256 if available. Internal hashes detect corruption.
No download URL is configured. From a source checkout append
`--package PATH_TO_IMAGES` to check or install if needed.
The installer sets up esptool 5 in .installer if missing (needs internet).

1. Connect one classic ESP32 with 4 MB flash via USB. Close serial monitors.
2. Run `python3 install.py check` to check images and board without writing.
   Connecting can reset the board. Let the person choose among multiple ports.
3. Explain that EVERYTHING on the board will be replaced, including notes.
   Never erase or pass `--yes-erase-everything` unless the person agreed in
   their own words. Prefer the typed ERASE prompt. Never bypass safety checks.
4. Have the person run this one command in their own private terminal.

   `python3 install.py install`

   It verifies a full private backup first. Have the person keep it together
   with its .sha256 file. Never read or display a backup, key or device ID.
   Never ask for or see the Wi-Fi password in chat, commands, files or logs.
   Let the person type both hidden answers in their terminal. The strongest
   matching Wi-Fi name wins. Use a distinctive name (1–31 UTF-8 bytes)
   and WPA2 password (8–63 bytes). KEEP reuses the existing bridge key.
   The erase flag cannot replace the private terminal.
5. Wait for the result. The installer saves the address to bridge/adres.txt
   and keeps the secret in bridge/kart.anahtar. Do not request raw serial logs.

If a write fails, keep the backup. After consent use the exact recovery
command printed by the installer, or `python3 install.py restore BACKUP_PATH`.
Restore checks the sidecar, backs up the current flash and asks for ERASE.
It writes only changed sectors and verifies the full flash.
It restores flash only. Keep the matching original bridge files separately.

No port? Check the USB data cable, driver and port access. Wrong chip, size,
secure boot or encryption? Stop. Checksum error? Get an intact trusted copy.
No address after 90 seconds? Check power and 2.4 GHz WPA2 coverage.
Let the person verify the name and password privately before any retry.

## “Install on my PC”

Use only the repository's `dugerior setup` command. It is NOT published on npm.
If that command is unavailable, stop and ask for the repository.
