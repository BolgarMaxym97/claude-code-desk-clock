"""Build steps of env:sdc2 (ESP32-C2), run by PlatformIO before the build. By garmck, see issue #1."""
import pathlib

Import("env")  # noqa: F821

# The chip has no atomic instructions. Flags in build_flags reach only the compiler; without them in the link the
# standard libraries of the default RV32GC variant are taken.
ISA = ["-march=rv32imc_zicsr_zifencei", "-mabi=ilp32"]
env.Append(CCFLAGS=ISA, LINKFLAGS=ISA, ASFLAGS=ISA)  # noqa: F821

# TFT_eSPI 2.5.43 has no ESP32-C2 code: its ESP32 backends write SPI registers directly and hang here. The generic
# backend uses the Arduino SPI API, which works. Only the copy downloaded for this environment is patched.
MARK = "CONFIG_IDF_TARGET_ESP32C2"
PATCHES = {
    "TFT_eSPI.h": (
        '#if defined(CONFIG_IDF_TARGET_ESP32S3)\n  #include "Processors/TFT_eSPI_ESP32_S3.h"',
        f'#if defined({MARK})\n  #include "Processors/TFT_eSPI_Generic.h"\n  #define GENERIC_PROCESSOR\n'
        '#elif defined(CONFIG_IDF_TARGET_ESP32S3)\n  #include "Processors/TFT_eSPI_ESP32_S3.h"',
    ),
    "TFT_eSPI.cpp": (
        "#if defined (ESP32)\n  #if defined(CONFIG_IDF_TARGET_ESP32S3)",
        f'#if defined({MARK})\n  #include "Processors/TFT_eSPI_Generic.c"\n'
        "#elif defined (ESP32)\n  #if defined(CONFIG_IDF_TARGET_ESP32S3)",
    ),
}
lib = pathlib.Path(env.subst("$PROJECT_LIBDEPS_DIR/$PIOENV/TFT_eSPI"))  # noqa: F821
for name, (old, new) in PATCHES.items():
    path = lib / name
    text = path.read_bytes().decode("utf-8").replace("\r\n", "\n")
    if new in text:
        continue
    if text.count(old) != 1:
        raise SystemExit(f"sdc2/build.py: {name} is not from TFT_eSPI 2.5.43")
    path.write_bytes(text.replace(old, new).encode("utf-8"))
    print(f"TFT_eSPI: {name} patched for the ESP32-C2")
