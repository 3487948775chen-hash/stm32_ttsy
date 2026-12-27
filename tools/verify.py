"""Check project references, run native tests and optionally link the PWM demo."""
import argparse
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys
from xml.etree import ElementTree

ROOT = Path(__file__).resolve().parents[1]
PWM = Path("21_PWMMeasurement")
OUT = Path("build")
HEADER_SHA256 = "43bfd1fe69fbbc2ca70aaf7d43cc3e20f16e0c7f66e1bdef9b51af6dc14b2617"


def run(*args):
    subprocess.run([str(a) for a in args], check=True)


def projects():
    folders = list(Path(".").glob("[0-9]*_*"))
    if sorted(int(p.name.split("_")[0]) for p in folders) != list(range(25)):
        sys.exit("Expected the template and experiments 1 through 24")
    for folder in folders:
        project, = folder.glob("*.uvprojx")
        xml = ElementTree.parse(project)
        if xml.findtext(".//Cads/VariousControls/Define") != "STM32F10X_MD":
            sys.exit(f"{project}: check target MCU definition")
        for entry in xml.iter("FilePath"):
            path = folder / entry.text.replace("\\", "/")
            if not path.is_file():
                sys.exit(f"{project}: missing {path}")
    print("PASS  25 Keil project manifests and source references", flush=True)
    return folders


def arm_build(cmsis, folders):
    if hashlib.sha256((cmsis / "cmsis_gcc.h").read_bytes()).hexdigest() != HEADER_SHA256:
        sys.exit("Expected the unmodified CMSIS 5.9.0 cmsis_gcc.h file")
    flags = ["arm-none-eabi-gcc", "-mcpu=cortex-m3", "-mthumb", "-std=gnu11",
             "-DSTM32F10X_MD", "-D__weak=__WEAK", "-Os", "-ffunction-sections",
             "-fdata-sections", "-Werror=implicit-function-declaration"]
    def includes(root):
        return ["-I" + str(root / name) for name in ("user", "my_lib", "std_periph_driver/inc")] + [
            "-I" + str(cmsis)]
    for folder in folders:
        run(*flags, *includes(folder), "-fsyntax-only", folder / "user/main.c")
    print("PASS  25 Cortex-M3 main translation units (syntax only)", flush=True)
    names = ["user/main.c", "user/system_stm32f10x.c", "user/stm32f10x_it.c",
             "my_lib/delay.c", "my_lib/usart.c"]
    names += ["std_periph_driver/src/stm32f10x_" + n + ".c"
              for n in ("gpio", "rcc", "tim", "usart")]
    elf = OUT / "pwm.elf"
    run(*flags, *includes(PWM), "gcc/startup.c", *(PWM / n for n in names),
        "-Tgcc/pwm.ld", "-nostartfiles", "-Wl,--gc-sections", "-o", elf)
    run("arm-none-eabi-objcopy", "-O", "ihex", elf, OUT / "pwm.hex")
    raw = OUT / "pwm.bin"
    run("arm-none-eabi-objcopy", "-O", "binary", elf, raw)
    binary = raw.read_bytes()
    stack, reset = struct.unpack_from("<II", binary)
    systick, = struct.unpack_from("<I", binary, 15 * 4)
    if stack != 0x20005000 or len(binary) > 65536 or any(
            not (addr & 1 and 0x08000000 <= addr < 0x08000000 + len(binary))
            for addr in (reset, systick)):
        sys.exit("Unexpected image size or startup vector")
    run("arm-none-eabi-size", elf)
    print("PASS  PWM Cortex-M3 firmware linked (no device attached)")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cmsis", type=Path, help="Directory with the CMSIS 5.9.0 GCC header")
    opt = parser.parse_args()
    cmsis = opt.cmsis.resolve() if opt.cmsis else None
    os.chdir(ROOT)
    OUT.mkdir(exist_ok=True)
    folders = projects()
    exe = OUT / ("pwm_test.exe" if os.name == "nt" else "pwm_test")
    run(os.environ.get("CC", "gcc"), "-std=c11", "-Wall", "-Wextra", "-Werror",
        "-pedantic", "-I" + str(PWM / "user"), "tests/pwm.c", "-o", exe)
    run(exe)
    if cmsis:
        arm_build(cmsis, folders)


if __name__ == "__main__":
    main()
