from buildlogger import BuildLogger
from defs import Architecture, Baseline, Firmware, ImageInterface, ImageMedium, Image
from toolchain.toolchain import Require_Tool
from case import Case

from collections import defaultdict
from typing import assert_never
import subprocess
import platform


QEMU_DEVICES: dict[tuple[ImageInterface, ImageMedium], str] = {
    (ImageInterface.IDE, ImageMedium.DISK): "ide-hd",
    (ImageInterface.IDE, ImageMedium.CDROM): "ide-cd",
    (ImageInterface.AHCI, ImageMedium.DISK): "ide-hd",
    (ImageInterface.AHCI, ImageMedium.CDROM): "ide-cd",
    (ImageInterface.SCSI, ImageMedium.DISK): "scsi-hd",
    (ImageInterface.SCSI, ImageMedium.CDROM): "scsi-cd",
    (ImageInterface.USB, ImageMedium.DISK): "usb-storage",
    (ImageInterface.USB, ImageMedium.CDROM): "usb-storage",
    (ImageInterface.NVME, ImageMedium.DISK): "nvme",
    (ImageInterface.VIRTIO_PCI, ImageMedium.DISK): "virtio-blk-pci",
    (ImageInterface.FLOPPY, ImageMedium.DISK): "floppy",
}

SLOT_LIMITS: dict[ImageInterface, int] = {
    ImageInterface.IDE: 4,
    ImageInterface.AHCI: 6,
    ImageInterface.SCSI: 7,
    ImageInterface.FLOPPY: 2,
}

CONTROLLERS: dict[ImageInterface, list[str]] = {
    ImageInterface.AHCI: ["-device", "ahci,id=ahci"],
    ImageInterface.SCSI: ["-device", "lsi53c895a,id=scsi"],
    ImageInterface.USB: ["-device", "qemu-xhci"],
}


def drive_args(image: Image, index: int, slot: int) -> list[str]:
    key = (image.interface, image.medium)
    if key not in QEMU_DEVICES:
        raise RuntimeError(f"Unsupported drive on this machine: {image.interface} / {image.medium} ({image.path})")

    drive_id = f"drive{index}"

    drive = f"file={image.path},format=raw,if=none,id={drive_id}"
    if image.medium is ImageMedium.CDROM:
        drive += ",media=cdrom"

    device = f"{QEMU_DEVICES[key]},drive={drive_id}"

    match image.interface:
        case ImageInterface.IDE:
            device += f",bus=ide.{slot // 2},unit={slot % 2}"
        case ImageInterface.AHCI:
            device += f",bus=ahci.{slot}"
        case ImageInterface.SCSI:
            device += f",bus=scsi.0,scsi-id={slot}"
        case ImageInterface.FLOPPY:
            device += f",unit={slot}"
        case ImageInterface.NVME:
            device += f",serial=nvme{index}"
        case _:
            pass

    return ["-drive", drive, "-device", device]


def Run_Image(logger: BuildLogger, case: Case, images: list[Image], firmware: Firmware, architecture: Architecture, baseline: Baseline, debugRun: bool):
    os_uname = platform.system().lower()
    match os_uname:
        case "windows": display_backend = "sdl"
        case "darwin": display_backend = "cocoa,zoom-to-fit=on,zoom-interpolation=on"
        case "linux": display_backend = "gtk,gl=on,zoom-to-fit=on"

        case _:
            raise RuntimeError(f"Run: Invalid host OS uname: {os_uname}")

    match architecture:
        case Architecture.x86: qemu_name = "qemu-system-i386"

        case _:
            assert_never(architecture)

    match baseline:
        case Baseline.i386: qemu_cpu = "486"
        case Baseline.i486: qemu_cpu = "486"
        case Baseline.i586: qemu_cpu = "pentium"
        case Baseline.i686: qemu_cpu = "pentium2"

        case _:
            assert_never(baseline)

    qemu = Require_Tool(qemu_name)
    try:
        qemu_args = [
            "-m", f"32M",
            "-cpu", qemu_cpu,
            "-display", display_backend,
            "-device", "VGA,edid=on,xres=1280,yres=720",
            "-debugcon", "stdio"
        ]

        if debugRun:
            qemu_args.extend(["-S", "-s"])

        for interface, controller_args in CONTROLLERS.items():
            if any(image.interface is interface for image in images):
                qemu_args.extend(controller_args)

        args = [qemu, *qemu_args]

        slot_counts: defaultdict[ImageInterface, int] = defaultdict(int)
        for index, image in enumerate(images):
            slot = slot_counts[image.interface]

            limit = SLOT_LIMITS.get(image.interface)
            if limit is not None and slot >= limit:
                raise RuntimeError(f"Too many {image.interface} drives (max {limit}): {image.path}")

            slot_counts[image.interface] += 1
            args.extend(drive_args(image, index, slot))

        subprocess.run(args, check=True)

    except subprocess.CalledProcessError as e:
        raise RuntimeError(f"Running QEMU failed: {e}")
