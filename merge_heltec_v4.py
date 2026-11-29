"""Create one USB-installable ESP32-S3 image from PlatformIO's upload layout."""
from pathlib import Path
import subprocess

Import("env")


def merge_factory_image(source, target, env):
    directory = Path(env.subst("$BUILD_DIR"))
    tool_dir = env.PioPlatform().get_package_dir("tool-esptoolpy")
    arguments = [env.subst("$PYTHONEXE"), str(Path(tool_dir) / "esptool.py"),
                 "--chip", "esp32s3", "merge_bin", "-o", str(directory / "factory.bin")]
    parts = {int(env.subst(str(addr)), 0): env.subst(str(path))
             for addr, path in env.get("FLASH_EXTRA_IMAGES", [])}
    app_offset = int(env.subst("$ESP32_APP_OFFSET"), 0)
    parts[app_offset] = target[0].get_abspath()
    if set(parts) != {0x0, 0x8000, 0xe000, 0x10000}:
        raise RuntimeError(f"Unexpected Heltec flash layout: {sorted(parts)}")
    for addr, path in sorted(parts.items()):
        arguments.extend([hex(addr), path])
    subprocess.run(arguments, check=True)


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", merge_factory_image)
