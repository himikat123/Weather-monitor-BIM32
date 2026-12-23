import os

try:
    Import("env")  # type: ignore
except NameError:
    from SCons.Script import Import, DefaultEnvironment
    Import("env")
    env = DefaultEnvironment()

def merge_bin(source, target, env):
    build_dir = env.subst("$BUILD_DIR")
    platform = env.PioPlatform()
    
    esptool_dir = platform.get_package_dir("tool-esptoolpy")
    framework_dir = platform.get_package_dir("framework-arduinoespressif32")
    
    esptool_py = os.path.join(esptool_dir, "esptool.py")
    boot_app0 = os.path.join(framework_dir, "tools", "partitions", "boot_app0.bin")
    
    bootloader = os.path.join(build_dir, "bootloader.bin")
    partitions = os.path.join(build_dir, "partitions.bin")
    firmware = os.path.join(build_dir, "firmware.bin")
    littlefs = os.path.join(build_dir, "littlefs.bin")
    
    # Сохраняем готовый единый файл прямо в твою папку bin/
    os.makedirs("bin", exist_ok=True)
    output_bin = os.path.join("bin", "BIM32.bin")

    if not os.path.exists(littlefs):
        print("WARNING: littlefs.bin not found! Run 'Build Filesystem Image' first.")
        return

    cmd = [
        env.subst("$PYTHONEXE"), esptool_py,
        "--chip", "esp32",
        "merge_bin",
        "-o", output_bin,
        "--flash_mode", "dio",
        "--flash_freq", "40m",
        "--flash_size", "4MB",
        "0x1000", bootloader,
        "0x8000", partitions,
        "0xe000", boot_app0,
        "0x10000", firmware,
        "0x2f1000", littlefs  # Проверь, что адрес совпадает с твоим custom_partitions.csv!
    ]

    print("Merging binaries into bin/BIM32.bin...")
    env.Execute(" ".join(f'"{c}"' if " " in c else c for c in cmd))
    print(f"SUCCESS: Merged firmware saved to {output_bin}")

# Привязываем строго к системной цели сборки PlatformIO
env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", merge_bin)