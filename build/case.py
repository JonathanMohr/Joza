from buildlogger import BuildLogger
from defs import ImageInterface, ImageMedium, Image, Loader
from toolchain.toolchain import Require_Tool

from enum import Enum
from dataclasses import dataclass
from typing import TypeVar, Any, cast
from pathlib import Path

import tomllib
import subprocess


@dataclass()
class BiosConfig:
    bootloader: bool
    mbr: bool
    bpb: bool


class PartitionScheme(Enum):
    MBR = ("MBR", "mbr", "mbr", 1)
    GPT = ("GPT", "gpt", "simple", 1)
    GPT_STAGED = ("GPT-Staged", "gpt", "staged", 2)

    @property
    def name(self) -> str:
        return self.value[0]

    @property
    def phx_type(self) -> str:
        return self.value[1]

    @property
    def phx_bootloader_preset(self) -> str:
        return self.value[2]

    @property
    def phx_first_usable_partitions(self) -> int:
        return self.value[3]

    @classmethod
    def from_string(cls, s: str) -> "PartitionScheme":
        for member in cls:
            if member.value[0].lower() == s.lower():
                return member
        raise ValueError(f"Invalid Partition Scheme: {s!r}")

    def __str__(self) -> str:
        return self.name


class Filesystem(Enum):
    NONE = ("None", "")
    FAT = ("FAT", "fat")

    @property
    def name(self) -> str:
        return self.value[0]

    @property
    def phx_type(self) -> str:
        return self.value[1]

    @classmethod
    def from_string(cls, s: str) -> "Filesystem":
        for member in cls:
            if member.value[0].lower() == s.lower():
                return member
        raise ValueError(f"Invalid Filesystem: {s!r}")

    def __str__(self) -> str:
        return self.name


@dataclass()
class Partition:
    size: int
    filesystem: Filesystem
    root: Path | None
    kernel: str | None

@dataclass()
class PartitionTable:
    scheme: PartitionScheme
    partitions: list[Partition]

@dataclass()
class Disk:
    name: str
    size: int

    interface: ImageInterface
    medium: ImageMedium

    formatting: Filesystem | PartitionTable


    bios: BiosConfig


@dataclass()
class Case:
    name: str
    disks: list[Disk]



T = TypeVar("T")

def getOptionalTomlField(parent: dict[str, Any], name: str, full_name: str, t: type[T], case_name: str) -> T | None:
    raw = parent.get(name)
    if raw is None:
        return None
    if not isinstance(raw, t) or (isinstance(raw, bool) and t is not bool):
        raise RuntimeError(f"Invalid '{full_name}' field in {case_name}: expected {t.__name__}, got {type(raw).__name__}")
    return raw

def getTomlField(parent: dict[str, Any], name: str, full_name: str, t: type[T], case_name: str, default: T | None = None) -> T:
    raw = parent.get(name)
    if default is not None and raw is None: raw = default
    if not isinstance(raw, t) or (isinstance(raw, bool) and t is not bool):
        if raw is None:
            raise RuntimeError(f"No '{full_name}' field in {case_name}")

        raise RuntimeError(f"Invalid '{full_name}' field in {case_name}: expected {t.__name__}, got {type(raw).__name__}")
    return raw


def parseDisk(disk: dict[str, Any], path: str, case_path: Path, case_name: str, index: int) -> Disk:
    name = getTomlField(disk, "name", f"{path}.name", str, case_name)
    size = getTomlField(disk, "size", f"{path}.size", int, case_name)

    interface_str = getTomlField(disk, "interface", f"{path}.bootloader", str, case_name)
    interface = ImageInterface.from_string(interface_str)
    medium_str = getTomlField(disk, "medium", f"{path}.medium", str, case_name)
    medium = ImageMedium.from_string(medium_str)

    filesystem_str = getOptionalTomlField(disk, "filesystem", f"{path}.filesystem", str, case_name)
    scheme_str = getOptionalTomlField(disk, "scheme", f"{path}.scheme", str, case_name)

    if filesystem_str is not None and scheme_str is None:
        filesystem = Filesystem.from_string(filesystem_str)
        formatting = filesystem
    elif filesystem_str is None and scheme_str is not None:
        scheme = PartitionScheme.from_string(scheme_str)
        partitions: list[Partition] = []

        partitions_raw = getTomlField(disk, "partitions", f"{path}.partitions", list, case_name, [])
        for partition_index, partition_raw in enumerate(partitions_raw):
            partition_path = f"{path}.partitions[{partition_index}]"
            if not isinstance(partition_raw, dict):
                raise RuntimeError(f"Invalid {partition_path} entry in {case_name}")

            partition = cast(dict[str, Any], partition_raw)

            partition_size = getTomlField(partition, "size", f"{partition_path}.size", int, case_name)

            partition_filesystem_str = getTomlField(partition, "filesystem", f"{partition_path}.filesystem", str, case_name)
            partition_filesystem = Filesystem.from_string(partition_filesystem_str)

            partition_root = getOptionalTomlField(partition, "root", f"{partition_path}.root", str, case_name)

            partition_kernel = getOptionalTomlField(partition, "kernel", f"{partition_path}.kernel", str, case_name)

            partitions.append(Partition(
                partition_size,
                partition_filesystem,
                case_path / partition_root if partition_root is not None else None,
                partition_kernel
            ))

        formatting = PartitionTable(scheme, partitions)
    elif filesystem_str is not None and scheme_str is not None:
        raise RuntimeError(f"Both filesystem and partition scheme set for {path} in {case_name}")
    else: # filesystem_str is None and scheme_str is None
        raise RuntimeError(f"No filesystem or partition scheme set for {path} in {case_name}")

    bios_raw = cast(dict[str, Any] | None, getOptionalTomlField(disk, "bios", f"{path}.bios", dict, case_name))
    if bios_raw is not None:
        bios_bootloader = getTomlField(bios_raw, "bootloader", f"{path}.bios.bootloader", bool, case_name, False)
        bios_mbr = getTomlField(bios_raw, "mbr", f"{path}.bios.mbr", bool, case_name, False)
        bios_bpb = getTomlField(bios_raw, "bpb", f"{path}.bios.bpb", bool, case_name, False)

        bios_config = BiosConfig(
            bios_bootloader,
            bios_mbr,
            bios_bpb
        )
    else:
        bios_config = BiosConfig(
            False,
            False,
            False
        )


    disk_name = f"disk{index}"
    if name != "":
        disk_name += f"-{name}"


    return Disk(
        name,
        size,
        interface,
        medium,
        formatting,
        bios_config
    )


def readConfig(case_path: Path, config_file: Path, case_name: str) -> Case:
    with config_file.open("rb") as f:
        config_data = tomllib.load(f)

    disks_raw = cast(list[Any], getTomlField(config_data, "disks", "disks", list, case_name))

    disks: list[Disk] = []
    for index, disk_raw in enumerate(disks_raw):
        if not isinstance(disk_raw, dict):
            raise RuntimeError(f"Invalid disks entry in {case_name}")
        disk = parseDisk(cast(dict[str, Any], disk_raw), f"disks[{index}]", case_path, case_name, index)
        disks.append(disk)

    return Case(
        case_name,
        disks
    )


def parseName(cases_dir: Path, case_name: str) -> Path:
    case_parts = case_name.split(".")

    current_dir = cases_dir
    for case_part in case_parts:
        current_dir = current_dir / case_part

    return current_dir


def parseCase(case_path: Path, case_name: str) -> Case:
    case_config = case_path / "config.toml"

    if not case_config.exists():
        raise RuntimeError(f"config.toml does not exist for {case_name}")

    return readConfig(case_path, case_config, case_name)


def getCase(cases_dir: Path, case_name: str) -> Case:
    case_path = parseName(cases_dir, case_name)
    return parseCase(case_path, case_name)


def createImage(logger: BuildLogger, case: Case, loader: Loader, kernel: Path, build_dir: Path, image_dir: Path) -> list[Image]:
    PHX = Require_Tool("phx")

    sectorSize = 512

    images: list[Image] = []
    for disk in case.disks:
        image = image_dir / f"{disk.name}.img"
        image.parent.mkdir(parents=True, exist_ok=True)

        logger.build(f"Creating raw disk image {image}")
        subprocess.run([
            PHX, "disk",
            "create", str(image), "raw", str(disk.size)
        ], check=True)

        if isinstance(disk.formatting, Filesystem):
            if disk.formatting != Filesystem.NONE:
                logger.build(f"Formatting {image} with {disk.formatting}")
                subprocess.run([
                    PHX, "filesystem",
                    "format", str(image), disk.formatting.phx_type
                ], check=True)

            if disk.bios.bootloader:
                raise RuntimeError(f"Cannot set BIOS bootloader on filesystem ({case.name})")
        else: # isinstance(disk.formatting, PartitionTable)
            logger.build(f"Creating {disk.formatting.scheme} partition table for {image}")
            subprocess.run([
                PHX, "partition",
                "create", str(image), disk.formatting.scheme.phx_type,
                "--bootloader-preset", disk.formatting.scheme.phx_bootloader_preset
            ], check=True)

            current_partition_index = disk.formatting.scheme.phx_first_usable_partitions
            current_disk_offset = 1024 * 1024 # TODO

            if disk.bios.bootloader:
                if loader.bios is None:
                    raise RuntimeError(f"No BIOS loader found for case {case.name}")

                boot_partition_size = loader.bios.partition.stat().st_size

                if disk.bios.mbr:
                    logger.build(f"Patching MBR for {image}")

                    patched_mbr = build_dir / f"{disk.name}-mbr.bin"
                    patched_mbr.parent.mkdir(parents=True, exist_ok=True)

                    mbr_content = bytearray(loader.bios.mbr.read_bytes())
                    mbr_content[424:432] = (current_disk_offset // sectorSize).to_bytes(8, "little")
                    mbr_content[432:440] = (boot_partition_size // sectorSize).to_bytes(8, "little")

                    patched_mbr.write_bytes(mbr_content)

                    logger.build(f"Writing patched MBR to {image}")
                    subprocess.run([
                        PHX, "partition",
                        "bootsector", str(image), str(patched_mbr)
                    ], check=True)

                if disk.bios.bpb:
                    # TODO
                    raise RuntimeError(f"BPB currently not supported ({case.name})")

                logger.build(f"Adding BIOS boot partition to image {image}")
                subprocess.run([
                    PHX, "partition",
                    "add", str(image), str(current_partition_index),
                    str(current_disk_offset), str(boot_partition_size), "--bootable"
                ], check=True)

                logger.build(f"Writing boot partition to partition of image {image}")
                subprocess.run([
                    PHX, "device",
                    "write", f"{image}@:{current_partition_index}", str(loader.bios.partition)
                ], check=True)

                current_partition_index += 1
                current_disk_offset += boot_partition_size

            for partition in disk.formatting.partitions:
                logger.build(f"Adding partition {current_partition_index} to {image}")
                subprocess.run([
                    PHX, "partition",
                    "add", str(image), str(current_partition_index),
                    str(current_disk_offset), str(partition.size)
                ], check=True)

                if partition.filesystem != Filesystem.NONE:
                    logger.build(f"Formatting partition {current_partition_index} of {image} with {partition.filesystem}")
                    subprocess.run([
                        PHX, "filesystem",
                        "format", f"{image}@:{current_partition_index}", partition.filesystem.phx_type
                    ], check=True)

                if partition.root is not None:
                    logger.build(f"Adding root directory to filesystem of partition {current_partition_index} of {image}")

                    subprocess.run([
                        PHX, "filesystem",
                        "insert", f"{image}@:{current_partition_index}",
                        "/", str(partition.root)
                    ])

                if partition.kernel is not None:
                    logger.build(f"Adding kernel to filesystem of partition {current_partition_index} of {image}")

                    kernel_parts = partition.kernel.split("/")
                    dir_parts = kernel_parts[:-1]

                    current_path = ""
                    for dir_part in dir_parts:
                        if dir_part == "":
                            continue

                        current_path += f"/{dir_part}"
                        subprocess.run([
                            PHX, "filesystem",
                            "mkdir", f"{image}@:{current_partition_index}",
                            current_path
                        ], check=True)

                    subprocess.run([
                        PHX, "filesystem",
                        "insert", f"{image}@:{current_partition_index}",
                        partition.kernel, str(kernel)
                    ])

                current_partition_index += 1
                current_disk_offset += partition.size

        images.append(Image(image, disk.interface, disk.medium))

    return images
