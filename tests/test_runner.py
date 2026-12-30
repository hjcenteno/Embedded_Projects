"""
Builds and runs every tests/test_*.c on this computer, no board needed.
pytest finds this file by its name and shows each C file as its own test.
 
    make test            run all of them
    make test display    run only tests/test_display.c
 
A C test passes when its main() returns 0. See tests/check.h for the checks.
A failed check does not stop the ones after it, but a crash or a sanitizer
error does, since the program can't be trusted after that.
 
Each C test lists the lib files it needs on a line like this:
    //uses: lib/devices/display_driver.c lib/fonts/minecraftia.c
Leave the line out if the test only needs headers.
"""
 
import re
import signal
import subprocess
from pathlib import Path
 
import pytest
 
TESTS = Path(__file__).resolve().parent
ROOT = TESTS.parent
CMSIS_DEVICE = Path.home() / "cmsis_device_g4" / "Include"  # same place as the makefile
 
# tests/stubs has a fake core_cm4.h, so the real stm32g474xx.h builds on a PC
# -isystem hides the warnings that come from ST's own files
# -funsigned-char matches how the arm compiler treats char
# the sanitizers stop a test on a bad memory access or undefined behavior
CFLAGS = [
    "-std=gnu2x", "-Wall", "-Wextra", "-g", "-O1", "-funsigned-char",
    "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
    "-DSTM32G474xx", "-Itests/stubs", "-Ilib", "-isystem", str(CMSIS_DEVICE),
]
TIMEOUT_S = 60  # so a test stuck in a loop fails instead of hanging
 
 
def lib_files(c_file):
    """Reads the file names on the //uses: lines of a C test."""
    files = []
    for line in c_file.read_text().splitlines():
        if line.startswith("//uses:"):
            files += line.removeprefix("//uses:").split()
    return files
 
 
def run(cmd):
    """Runs a command from the repo root. Returns its exit code and output."""
    result = subprocess.run(
        cmd, cwd=ROOT, timeout=TIMEOUT_S, text=True, errors="replace",
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
    )
    return result.returncode, result.stdout
 
 
def sanitizer_report(output):
    """
    Turns a sanitizer error into (title, short explanation).
    Returns None if the sanitizers did not complain.
    """
    asan = re.search(r"ERROR: (?:Address|Leak)Sanitizer: (.*)", output)
    ubsan = re.search(r"^(\S+?:\d+):\d+: runtime error: (.*)$", output, re.MULTILINE)
 
    if asan:
        # the address, pc, bp and sp numbers are different on every run
        what = re.split(r" on (?:unknown )?address| \(pc ", asan[1])[0]
        details = [f"what:  {what}"]
        access = re.search(r"^(READ|WRITE) of size (\d+)", output, re.MULTILINE)
        if access:
            details.append(f"       tried to {access[1].lower()} {access[2]} byte(s) it should not touch")
        near = re.search(r"is located (.*?)(?: \(0x\w+\))? of size (\d+)", output)
        if near:
            details.append(f"       {near[1]} of size {near[2]}")
        memory = True
    elif ubsan:
        details = [f"what:  {ubsan[2]}"]
        memory = re.search(r"out of bounds|null pointer|misaligned|insufficient space", ubsan[2])
    else:
        return None
 
    # only the first stack trace, and only the lines in this repo
    trace = re.search(r"(?:^ +#\d+ .*\n)+", output, re.MULTILINE)
    where = []
    for func, path, line in re.findall(r" in (\S+) (\S+?):(\d+)", trace[0] if trace else ""):
        path = path.removeprefix(f"{ROOT}/")
        if path.startswith(("lib/", "tests/")):
            where.append(f"{path}:{line} in {func}")
    if not where and ubsan:
        where = [ubsan[1].removeprefix(f"{ROOT}/")]
    for i, place in enumerate(where):
        details.append(("where: " if i == 0 else "  called from ") + place)
 
    return ("MEMORY BUG" if memory else "UNDEFINED BEHAVIOR"), "\n".join(details)
 
 
def before_sanitizer(output):
    """The checks that failed before the sanitizer stopped the program."""
    return re.split(r"^=+$\n==\d+==|^\S+?:\d+:\d+: runtime error|^==\d+==|^AddressSanitizer:", output, flags=re.MULTILINE)[0].strip("\n")
 
 
# makes one pytest test for every C file, named after it: test_knobs.c -> knobs
@pytest.mark.parametrize(
    "c_file",
    [pytest.param(f, id=f.stem.removeprefix("test_")) for f in sorted(TESTS.glob("test_*.c"))],
)
def test_c(c_file, tmp_path, record_property):
    program = tmp_path / c_file.stem
 
    def stop(title, reason):
        record_property("stopped", title)
        pytest.fail(reason, pytrace=False)
 
    if not CMSIS_DEVICE.is_dir():
        stop("NO CMSIS", f"{CMSIS_DEVICE} does not exist. Run: cmake -P bootstrap.cmake")
 
    code, output = run(["gcc", *CFLAGS, str(c_file.relative_to(ROOT)), *lib_files(c_file), "-lm", "-o", str(program)])
    if code != 0:
        stop("DID NOT COMPILE", output)
 
    try:
        code, output = run([str(program)])
    except subprocess.TimeoutExpired:
        code = None
    if code is None:
        stop("STUCK", f"Stopped after {TIMEOUT_S} seconds. Look for a loop that never ends.")
 
    # conftest.py shows this next to PASSED or FAILED
    counts = re.search(r"^(\d+/\d+) checks passed$", output, re.MULTILINE)
    if counts:
        record_property("checks", counts[1])
    failed_checks = re.sub(r"^\d+/\d+ checks passed\n", "", output, flags=re.MULTILINE)
    if code == 0:
        if re.search(r"^FAILED ", output, re.MULTILINE):  # allowed by check_report_expect
            record_property("allowed", failed_checks)
        return
 
    found = sanitizer_report(output)
    if found:
        title, details = found
        if counts:
            why = "All of the checks ran, the problem was found when the program ended."
        elif title == "MEMORY BUG":
            why = ("Testing of this file cannot continue. The memory may be corrupted, so any\n"
                   "checks after this point did not run. Fix this first, then run it again.")
        else:
            why = ("Testing of this file cannot continue. The C standard does not say what\n"
                   "happens after this, so any checks after this point did not run.")
        earlier = before_sanitizer(failed_checks)
        if earlier:
            why += "\n\nBefore it stopped:\n" + earlier
        stop(title, f"{details}\n\n{why}")
 
    if not counts:
        how = f"exit code {code}" if code > 0 else signal.Signals(-code).name
        stop("CRASHED", f"{output}\nThe program ended early with {how}, so any checks after\n"
                        "this point did not run. Does main end with return check_report()?")
    pytest.fail(failed_checks, pytrace=False)
 