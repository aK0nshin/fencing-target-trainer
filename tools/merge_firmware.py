import subprocess

Import("env")


images = list(env["FLASH_EXTRA_IMAGES"]) + [("$ESP32_APP_OFFSET", "$BUILD_DIR/${PROGNAME}.bin")]
offsets = [env.subst(str(offset)) for offset, _ in images]


def merge_firmware(source, target, env):
    if min(int(address, 0) for address in offsets) != 0:
        raise ValueError("Первый образ должен начинаться с адреса 0")

    board = env.BoardConfig()
    command = [
        env.subst("$PYTHONEXE"), env.subst("$UPLOADER"),
        "--chip", board.get("build.mcu"), "merge_bin",
        "--flash_mode", board.get("build.flash_mode", "dio"),
        "--flash_size", board.get("upload.flash_size", "4MB"),
        "-o", str(target[0]),
    ]
    for address, path in zip(offsets, source):
        command.extend([address, str(path)])
    subprocess.run(command, check=True)


merged = env.Command("$BUILD_DIR/merged.bin", [path for _, path in images], merge_firmware)
env.Depends(merged, env.Value(tuple(offsets)))
env.Depends(merged, "$PROJECT_DIR/tools/merge_firmware.py")
env.Depends("buildprog", merged)
