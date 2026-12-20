"""Run the Lab 7 monitor and sync-watch tests on a temporary copy of uCore."""

import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
from threading import Timer


ROOT = Path(__file__).resolve().parents[1]
PREFIX = os.environ.get("GCCPREFIX", "riscv64-unknown-elf-")
QEMU = os.environ.get("QEMU", "qemu-system-riscv64")


def build(tree, *targets):
    command = ["make", "-s", f"GCCPREFIX={PREFIX}",
               f"CC={PREFIX}gcc -march=rv64imac_zicsr_zifencei -mabi=lp64", *targets]
    result = subprocess.run(command, cwd=tree, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True)
    if result.returncode:
        raise RuntimeError(result.stdout)
    return result.stdout


def boot(tree, expect_monitor=False):
    command = [QEMU, "-machine", "virt", "-nographic", "-bios", "default",
               "-device", "loader,file=bin/ucore.img,addr=0x80200000", "-monitor", "none"]
    with subprocess.Popen(command, cwd=tree, stdin=subprocess.DEVNULL,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT) as guest:
        deadline = Timer(30, guest.kill)
        deadline.start()
        output = bytearray()
        try:
            while chunk := guest.stdout.read1(4096):
                output.extend(chunk)
                if b"K> " in output:
                    guest.terminate()
                    break
            code = guest.wait()
        finally:
            deadline.cancel()
    text = output.decode(errors="replace").replace("\r", "")
    if "panic" in text or ("K> " in text) != expect_monitor or (not expect_monitor and code):
        raise RuntimeError(text[-2000:])
    return text


def insert_call(source, function):
    # 只在临时副本中补充启动入口，保留小组原有的 init_main 和评分脚本。
    anchor = "    size_t allocated_before = kallocated();"
    if source.count(anchor) != 1:
        raise RuntimeError("Cannot locate init_main memory snapshot")
    return source.replace(anchor, f"{anchor}\n    extern void {function}(void);\n    {function}();")


def check(tree):
    proc = tree / "kern/process/proc.c"
    original = proc.read_text()
    if not re.search(r"\bcheck_sync\s*\(\s*\)\s*;", original):
        proc.write_text(insert_call(original, "check_sync"))
        print("Temporary init_main calls check_sync before user_main.", flush=True)
    grade = build(tree, "grade", f"GRADE_TMP={tree.parent / 'grade'}")
    print(grade[grade.index("Running Lab7 tests..."):].strip(), flush=True)

    shutil.copy(tree / "tools/test_sync_watch.c", tree / "kern/sync")
    proc.write_text(insert_call(proc.read_text(), "test_watch_contention"))
    build(tree, "-j4")
    output = boot(tree)
    if "[sync-watch] contention resolved" not in output or "init check memory pass." not in output:
        raise RuntimeError(output[-2000:])
    for version in ("sema", "condvar"):
        for i in range(5):
            for iteration in range(1, 5):
                line = f"Iter {iteration}, No.{i} philosopher_{version} is eating"
                if output.count(line) != 1:
                    raise RuntimeError(f"Expected once: {line}")
            if output.count(f"No.{i} philosopher_{version} quit") != 1:
                raise RuntimeError(f"Missing or duplicate exit: {version} {i}")
        print(f"{version}: 5 threads x 4 meals, 5 exits", flush=True)
    print("Contention resolved; init check memory pass.", flush=True)

    for case, reason in (("cycle", "circular wait"), ("reentry", "reentry"), ("overlap", "overlap")):
        proc.write_text(insert_call(original, f"test_watch_{case}"))
        build(tree, "-j4")
        output = boot(tree, expect_monitor=True)
        if f"[sync-watch] {reason}:" not in output or "Welcome to the kernel debug monitor" not in output:
            raise RuntimeError(output[-2000:])
        if case == "cycle" and output.count("waits for fork-") != 2:
            raise RuntimeError("Incomplete wait chain")
        print(output[output.index("[sync-watch]"):output.index("K> ") + 2], flush=True)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="lab7-b-") as work:
        tree = Path(work) / "src"
        shutil.copytree(ROOT, tree, ignore=shutil.ignore_patterns("obj", "bin", ".git", ".qemu.out"))
        check(tree)
