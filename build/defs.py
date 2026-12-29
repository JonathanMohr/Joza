from cache import BuildCache
from compile_commands import CompileCommands
from buildlogger import BuildLogger

from enum import Enum
from dataclasses import dataclass
from pathlib import Path


class Architecture(Enum):
    x86 = ("x86", "x86")

    @property
    def name(self) -> str:
        return self.value[0]

    @property
    def path_name(self) -> str:
        return self.value[1]

    @classmethod
    def from_string(cls, s: str) -> "Architecture":
        for member in cls:
            if member.value[0].lower() == s.lower():
                return member
        raise ValueError(f"Invalid Architecture: {s!r}")

    def __str__(self) -> str:
        return self.name


class Baseline(Enum):
    i386 = ("i386", "i386", Architecture.x86, 1)
    i486 = ("i486", "i486", Architecture.x86, 2)
    i586 = ("i586", "i586", Architecture.x86, 3)
    i686 = ("i686", "i686", Architecture.x86, 4)

    @property
    def name(self) -> str:
        return self.value[0]

    @property
    def path_name(self) -> str:
        return self.value[1]

    @property
    def architecture(self) -> Architecture:
        return self.value[2]

    @property
    def generation(self) -> int:
        return self.value[3]

    @classmethod
    def from_string(cls, s: str) -> "Baseline":
        for member in cls:
            if member.value[0].lower() == s.lower():
                return member
        raise ValueError(f"Invalid Architecture: {s!r}")

    @classmethod
    def lowest_for(cls, architecture: Architecture) -> "Baseline":
        candidates = [b for b in cls if b.architecture == architecture]
        if len(candidates) <= 0:
            raise ValueError(f"No Baseline for Architecture {architecture}")
        return min(candidates, key=lambda b: b.generation)

    def __str__(self) -> str:
        return self.name


@dataclass()
class Target():
    architecture: Architecture
    baseline: Baseline

    @property
    def name(self) -> str:
        return f"{self.architecture.name}-{self.baseline.name}"

    @property
    def path_name(self) -> str:
        return f"{self.architecture.path_name}-{self.baseline.path_name}"

    def __str__(self) -> str:
        return f"{self.architecture}-{self.baseline}"


class Firmware(Enum):
    BIOS = ("BIOS", "bios")

    @property
    def name(self) -> str:
        return self.value[0]

    @property
    def path_name(self) -> str:
        return self.value[1]

    @classmethod
    def from_string(cls, s: str) -> "Firmware":
        for member in cls:
            if member.value[0].lower() == s.lower():
                return member
        raise ValueError(f"Invalid Architecture: {s!r}")

    def __str__(self) -> str:
        return self.name



class ImageInterface(Enum):
    IDE = ("IDE",)
    FLOPPY = ("Floppy",)
    AHCI = ("AHCI",)
    SCSI = ("SCSI",)
    USB = ("USB",)
    NVME = ("NVME",)
    SD = ("SD",)
    FLASH = ("Flash",)
    VIRTIO_PCI = ("virtio-pci",)
    VIRTIO_MMIO = ("virtio-mmio",)

    @property
    def name(self) -> str:
        return self.value[0]

    @classmethod
    def from_string(cls, s: str) -> "ImageInterface":
        for member in cls:
            if member.value[0].lower() == s.lower():
                return member
        raise ValueError(f"Invalid Image Interface: {s!r}")

    def __str__(self) -> str:
        return self.name

class ImageMedium(Enum):
    DISK = ("Disk",)
    CDROM = ("CDROM",)

    @property
    def name(self) -> str:
        return self.value[0]

    @classmethod
    def from_string(cls, s: str) -> "ImageMedium":
        for member in cls:
            if member.value[0].lower() == s.lower():
                return member
        raise ValueError(f"Invalid Image Medium: {s!r}")

    def __str__(self) -> str:
        return self.name

@dataclass()
class Image:
    path: Path
    interface: ImageInterface
    medium: ImageMedium



@dataclass()
class BIOS_Loader():
    mbr: Path
    mbr_map: Path

    bpb: Path
    bpb_map: Path

    partition: Path
    vbr_map: Path

    el_torito: Path
    el_torito_map: Path

    core_map: Path


@dataclass()
class Loader():
    bios: BIOS_Loader | None



class STDC(Enum):
    C89 = 1
    C95 = 2
    C99 = 3
    C11 = 4
    C17 = 5
    C23 = 6

class STDCPP(Enum):
    CPP98 = 1
    CPP03 = 2
    CPP11 = 3
    CPP14 = 4
    CPP17 = 5
    CPP20 = 6
    CPP23 = 7


class Optimization(Enum):
    NONE = 1
    SPEED = 2
    SIZE = 3


@dataclass()
class BuildMode:
    target: Target

    werror: bool

    lto: bool

    static: bool
    position_independent: bool

    optimization: Optimization

    assertions: bool
    sanitizers: bool
    debuginfo: bool

    project_root: str

@dataclass()
class BuildContext:
    logger: BuildLogger
    buildCache: BuildCache
    compileCommands: CompileCommands
