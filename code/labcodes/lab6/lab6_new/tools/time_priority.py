"""Measure priority's serial-output interval on three prebuilt Lab 6 images."""
import argparse
import os
from pathlib import Path
import subprocess
import time
from threading import Timer


CLASSES = {
    "rr": "RR_scheduler",
    "stride-list": "stride_list_scheduler",
    "stride": "stride_scheduler",
}


def measure(qemu, image, scheduler):
    command = [qemu, "-machine", "virt", "-nographic", "-bios", "default",
               "-device", f"loader,file={image},addr=0x80200000"]
    with subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          text=True) as guest:
        deadline = Timer(20, guest.kill)
        deadline.start()
        start = end = None
        lines = []
        try:
            for message in guest.stdout:
                now = time.monotonic_ns()
                line = message.strip()
                lines.append(line)
                if line == 'kernel_execve: pid = 2, name = "priority".':
                    start = now
                if line == "main: wait pids over":
                    end = now
            code = guest.wait()
        finally:
            deadline.cancel()
    if (code or start is None or end is None or end < start
            or f"sched class: {scheduler}" not in lines
            or "init check memory pass." not in lines
            or any("panic" in line.lower() for line in lines)):
        raise RuntimeError(f"{image} did not complete the expected run:\n" + "\n".join(lines[-25:]))
    return (end - start) / 1_000_000


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("images", type=Path, help="directory containing rr.img, stride-list.img and stride.img")
    parser.add_argument("--qemu", default=os.environ.get("QEMU", "qemu-system-riscv64"))
    args = parser.parse_args()
    modes = list(CLASSES)
    print("policy trial elapsed_ms", flush=True)
    for trial in range(len(modes)):
        # 轮换每轮的首个策略，复用同一份镜像，编译时间不计入测量。
        for mode in modes[trial:] + modes[:trial]:
            elapsed = measure(args.qemu, args.images / f"{mode}.img", CLASSES[mode])
            print(f"{mode} {trial + 1} {elapsed:.1f}", flush=True)


if __name__ == "__main__":
    main()
