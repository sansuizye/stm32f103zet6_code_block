"""Build the portable application, UI and services without either MCU toolchain."""
import os
import hashlib
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
INCLUDES = ["Common", "STM32_Master/BSP", "STM32_Master/Drivers", "STM32_Master/App", "STM32_Master/Services", "STM32_Master/UI",
            "CT107D_Slave/Services", "CT107D_Slave/Drivers"]
SOURCES = ["Common/crc8.c", "Common/protocol.c", "STM32_Master/App/app_access.c",
           "STM32_Master/App/app_menu.c", "CT107D_Slave/Services/relay_service.c",
           "CT107D_Slave/Services/sensor_service.c"]
for folder in ("STM32_Master/Services", "STM32_Master/UI"):
    SOURCES.extend(sorted(p.relative_to(ROOT).as_posix() for p in (ROOT/folder).glob("*.c")))

if __name__ == "__main__":
    (ROOT/"build").mkdir(exist_ok=True)
    binary = ROOT/"build"/("test.exe" if os.name == "nt" else "test")
    args = [os.environ.get("CC","gcc"), "-std=c99", "-Wall", "-Wextra", "-Werror"]
    args.extend("-I"+folder for folder in INCLUDES)
    subprocess.run(args+["tests/test.c","tests/test_alarm.c","tests/test_services.c","tests/test_lcd.c","STM32_Master/Drivers/drv_st7920.c"]+SOURCES+["-o",str(binary)],
                   check=True,cwd=ROOT)
    subprocess.run([str(binary)], check=True,cwd=ROOT)
    replay = binary.with_name("replay"+binary.suffix)
    core = [p for p in SOURCES if not p.startswith("CT107D_Slave/")]
    subprocess.run(args+["tests/replay.c"]+core+["-o",str(replay)], check=True,cwd=ROOT)
    trace = subprocess.check_output([str(replay)],cwd=ROOT)
    # Golden trace produced by building replay.c with -DBASELINE against b823e5d.
    expected = "7730b3c72a9d7be14eac953ea8f1b01d8f093af29ba7f6e48183478e612b08fe"
    if hashlib.sha256(trace).hexdigest()!=expected:
        raise SystemExit("LCD or response trace differs from b823e5d")
    print("PASS: 24000 LCD and response snapshots match b823e5d",flush=True)
    subprocess.run([sys.executable,"tests/hex.py"], check=True,cwd=ROOT)
