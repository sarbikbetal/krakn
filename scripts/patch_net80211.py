# Weaken ieee80211_raw_frame_sanity_check in Espressif's prebuilt
# libnet80211.a so our firmware can override it and transmit deauth/
# disassoc frames via esp_wifi_80211_tx. Without this, the closed
# Wi-Fi stack rejects those management subtypes with
# "E wifi:unsupport frame type: 0c0".
#
# Same approach Bruce firmware uses (objcopy --weaken-symbol). Runs once
# per framework package install; stamped with .patched so rebuilds are
# cheap. Adapted from Bruce's patch.py for ESP32-S3 / pioarduino.
Import("env")  # type: ignore

from os.path import isfile, join
from os import remove, rename

FRAMEWORK_DIR = env.PioPlatform().get_package_dir("framework-arduinoespressif32-libs")
mcu = env.BoardConfig().get("build.mcu", "")
lib_dir = join(FRAMEWORK_DIR, mcu, "lib")
patchflag_path = join(lib_dir, ".patched")
original_file = join(lib_dir, "libnet80211.a")
patched_file = join(lib_dir, "libnet80211.a.patched")
backup_file = "%s.old" % original_file

# Recover from a previous half-failed patch (stamp present but .a missing).
if isfile(patchflag_path) and not isfile(original_file) and isfile(backup_file):
    rename(backup_file, original_file)
    remove(patchflag_path)
    print("patch_net80211: restored %s from .old after incomplete patch" % mcu)

if isfile(patchflag_path):
    print("patch_net80211: already patched (%s)" % mcu)
elif not isfile(original_file):
    print("patch_net80211: original libnet80211.a not found -- skip")
else:
    if mcu in ("esp32c5", "esp32c6"):
        env.Execute(
            "pio pkg exec -p toolchain-riscv32-esp -- "
            "riscv32-esp-elf-objcopy --weaken-symbol=ieee80211_raw_frame_sanity_check %s %s"
            % (original_file, patched_file)
        )
    elif mcu == "esp32p4":
        print("patch_net80211: skipping %s (no weaken needed)" % mcu)
        with open(patchflag_path, "w") as fp:
            fp.write("")
    else:
        # pioarduino ships toolchain-xtensa-esp-elf; older packages used
        # toolchain-xtensa-<mcu>. Prefer the unified toolchain, fall back.
        env.Execute(
            "pio pkg exec -p toolchain-xtensa-esp-elf -- "
            "xtensa-esp-elf-objcopy --weaken-symbol=ieee80211_raw_frame_sanity_check %s %s"
            % (original_file, patched_file)
        )
        if not isfile(patched_file):
            env.Execute(
                "pio pkg exec -p toolchain-xtensa-%s -- "
                "xtensa-%s-elf-objcopy --weaken-symbol=ieee80211_raw_frame_sanity_check %s %s"
                % (mcu, mcu, original_file, patched_file)
            )

    if not isfile(patched_file):
        print("patch_net80211: objcopy failed -- leaving original intact "
              "(deauth TX will still be blocked)")
    else:
        if isfile(backup_file):
            remove(backup_file)
        rename(original_file, backup_file)
        rename(patched_file, original_file)
        with open(patchflag_path, "w") as fp:
            fp.write("")
        print("patch_net80211: weakened ieee80211_raw_frame_sanity_check in %s" % mcu)
