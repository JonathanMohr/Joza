from defs import Architecture, Baseline, Target, Firmware, Loader, BIOS_Loader, STDC, STDCPP, Optimization, BuildMode, BuildContext

from toolchain.toolchain import Toolchain
from toolchain.get import Get_Toolchain

from compile_commands import CompileCommands
from cache import BuildCache, hash_files
import buildlogger as buildlogger
from case import getCase, createImage
from image import Run_Image

from enum import Enum, auto
from pathlib import Path
from logging.handlers import RotatingFileHandler
from typing import assert_never
import sys
import argparse
import logging
import time
import subprocess
import shutil


def Build_Sources_To_Objects(logger: logging.Logger, toolchain: Toolchain, mode: BuildMode, src_dir: Path, build_dir: Path, doCompileCommands: bool, do_not_replace_anything_with_calls: bool = False) -> list[Path]:
    patterns = ["*.c", "*.cpp", "*.asm"]

    files: list[Path] = []
    for pattern in patterns:
        files.extend(src_dir.rglob(pattern))

    objects: list[Path] = []
    for file in files:
        try:
            if file.suffix == ".c":
                object = toolchain.Compile_C_Source(mode, file, file.relative_to(src_dir), build_dir, doCompileCommands, do_not_replace_anything_with_calls)
            elif file.suffix == ".cpp":
                object = toolchain.Compile_CPP_Source(mode, file, file.relative_to(src_dir), build_dir, doCompileCommands, do_not_replace_anything_with_calls)
            elif file.suffix == ".asm":
                object = toolchain.Compile_Assembly_Source(mode, file, file.relative_to(src_dir), build_dir, False) # TODO
            else:
                logger.warning(f"Invalid source extension of file {file}")
                continue

        except Exception as e:
            logger.error(f"Compilation of {file} failed: {e}")
            raise e

        objects.append(object)

    return objects


def build_loader(logger: buildlogger.BuildLogger, build_context: BuildContext, build_mode: BuildMode, toolchain: Toolchain, firmwares: list[Firmware], loader_dir: Path, kernel_boot_dir: Path, build_dir: Path) -> Loader:
    loader = Loader(
        None
    )
    target = build_mode.target

    for firmware in firmwares:
        loader_arch = loader_dir / "arch" / target.architecture.path_name
        loader_firmware = loader_dir / "firmware" / firmware.path_name
        loader_firmware_arch = loader_firmware / target.architecture.path_name
        loader_extra = loader_dir / "extra" / firmware.path_name

        _loader_interface = loader_dir / "interface"
        _loader_firmware_interface = loader_firmware / "interface"

        loader_core = loader_dir / "core"
        loader_base = loader_dir / "base"
        loader_include = loader_dir / "include"
        loader_arch_include = loader_arch / "include"
        loader_arch_src = loader_arch / "src"
        loader_firmware_include = loader_firmware / "include"
        loader_firmware_src = loader_firmware / "src"
        loader_firmware_arch_include = loader_firmware_arch / "include"
        loader_firmware_arch_src = loader_firmware_arch / "src"
        loader_extra_core = loader_extra / "core"
        loader_extra_arch = loader_extra / target.architecture.path_name

        loader_linker_script = loader_firmware_arch / "linker.ld"

        core_build = build_dir / "core"
        base_build = build_dir / "base"
    
        arch_build = build_dir / "arch"

        firmware_build = build_dir / "firmware"
        general_firmware_build = firmware_build / "general"
        arch_firmware_build_dir = firmware_build / "arch"

        extra_build = build_dir / "extra"

        if not loader_arch_include.exists():
            raise RuntimeError(f"Loader Arch Include ({loader_arch_include}) for {target} does not exist")
        if not loader_arch_src.exists():
            raise RuntimeError(f"Loader Arch Source ({loader_arch_src}) for {target} does not exist")

        if not loader_firmware_include.exists():
            raise RuntimeError(f"Loader Firmware Include ({loader_firmware_include}) for {target} does not exist")
        if not loader_firmware_src.exists():
            raise RuntimeError(f"Loader Firmware Source ({loader_firmware_src}) for {target} does not exist")

        if not loader_firmware_arch_include.exists():
            raise RuntimeError(f"Loader Firmware Arch Include ({loader_firmware_arch_include}) for {target} does not exist")
        if not loader_firmware_arch_src.exists():
            raise RuntimeError(f"Loader Firmware Arch Source ({loader_firmware_arch_src}) for {target} does not exist")

        if not loader_linker_script.exists():
            raise RuntimeError(f"Loader Linker Script ({loader_linker_script}) for {target} does not exist")


        loader_toolchain = toolchain.Copy()
        loader_toolchain.Add_Include_Directory(kernel_boot_dir)
        loader_toolchain.Add_Include_Directory(loader_include)
        loader_toolchain.Add_Include_Directory(loader_arch_include)
        loader_toolchain.Add_Include_Directory(loader_firmware_include)
        loader_toolchain.Add_Include_Directory(loader_firmware_arch_include)


        core_objects = Build_Sources_To_Objects(logger, loader_toolchain, build_mode, loader_core, core_build, True)
        base_objects = Build_Sources_To_Objects(logger, loader_toolchain, build_mode, loader_base, base_build, True, True)
        arch_objects = Build_Sources_To_Objects(logger, loader_toolchain, build_mode, loader_arch_src, arch_build, True)
        general_firmware_objects = Build_Sources_To_Objects(logger, loader_toolchain, build_mode, loader_firmware_src, general_firmware_build, True)
        arch_firmware_objects = Build_Sources_To_Objects(logger, loader_toolchain, build_mode, loader_firmware_arch_src, arch_firmware_build_dir, True)

        loader_executable, loader_map = loader_toolchain.Link_Kernel(build_mode, [*core_objects, *base_objects, *arch_objects, *general_firmware_objects, *arch_firmware_objects], [], loader_linker_script, "loader", build_dir)

        match firmware:
            case Firmware.BIOS:
                if not loader_extra_arch.exists():
                    raise RuntimeError(f"Loader Extra Arch ({loader_extra_arch}) for {target} does not exist")

                loader_binary = loader_toolchain.Extract_Binary(build_mode, loader_executable, "loader", build_dir)

                extra_bpb = loader_extra_arch / "bpb"
                extra_el_torito = loader_extra_arch / "el-torito"
                extra_mbr = loader_extra_arch / "mbr"
                extra_vbr = loader_extra_arch / "vbr"

                bpb_objects = Build_Sources_To_Objects(logger, loader_toolchain, build_mode, extra_bpb, extra_build / "bpb", True)
                bpb_executable, bpb_map = loader_toolchain.Link_Kernel(build_mode, bpb_objects, [], extra_bpb / "linker.ld", "bpb", extra_build / "bpb")
                bpb_binary = loader_toolchain.Extract_Binary(build_mode, bpb_executable, "bpb", extra_build / "bpb")

                el_torito_objects = Build_Sources_To_Objects(logger, loader_toolchain, build_mode, extra_el_torito, extra_build / "el-torito", True)
                el_torito_executable, el_torito_map = loader_toolchain.Link_Kernel(build_mode, el_torito_objects, [], extra_el_torito / "linker.ld", "el-torito", extra_build / "el-torito")
                el_torito_binary = loader_toolchain.Extract_Binary(build_mode, el_torito_executable, "el-torito", extra_build / "el-torito")

                mbr_objects = Build_Sources_To_Objects(logger, loader_toolchain, build_mode, extra_mbr, extra_build / "mbr", True)
                mbr_executable, mbr_map = loader_toolchain.Link_Kernel(build_mode, mbr_objects, [], extra_mbr / "linker.ld", "mbr", extra_build / "mbr")
                mbr_binary = loader_toolchain.Extract_Binary(build_mode, mbr_executable, "mbr", extra_build / "mbr")

                vbr_objects = Build_Sources_To_Objects(logger, loader_toolchain, build_mode, extra_vbr, extra_build / "vbr", True)
                vbr_executable, vbr_map = loader_toolchain.Link_Kernel(build_mode, vbr_objects, [], extra_vbr / "linker.ld", "vbr", extra_build / "vbr")
                vbr_binary = loader_toolchain.Extract_Binary(build_mode, vbr_executable, "vbr", extra_build / "vbr")


                partition = extra_build / "partition.bin"
                el_torito = extra_build / "el-torito.bin"

                partition_hash = hash_files([vbr_binary, loader_binary], [], logger)
                el_torito_hash = hash_files([el_torito_binary, loader_binary], [], logger)

                if not build_context.buildCache.is_up_to_date(partition, partition_hash):
                    logger.build(f"Creating loader BIOS partition")
                    with partition.open("wb") as out:
                        with vbr_binary.open("rb") as f:
                            shutil.copyfileobj(f, out)
                        with loader_binary.open("rb") as f:
                            shutil.copyfileobj(f, out)

                        size = out.tell()
                        padding = (-size) % 4096
                        out.write(b"\x00" * padding)

                        size = out.tell()
                        if size > 480 * 1024:
                            raise RuntimeError("BIOS Boot-Partition too big (> 480 KiB)")

                    build_context.buildCache.update(partition, partition_hash)

                if not build_context.buildCache.is_up_to_date(el_torito, el_torito_hash):
                    logger.build(f"Creating loader El-Torito file")
                    with el_torito.open("wb") as out:
                        with el_torito_binary.open("rb") as f:
                            shutil.copyfileobj(f, out)
                        with loader_binary.open("rb") as f:
                            shutil.copyfileobj(f, out)

                        size = out.tell()
                        padding = (-size) % 2048
                        out.write(b"\x00" * padding)

                        size = out.tell()
                        if size > 480 * 1024:
                            raise RuntimeError("BIOS El-Torito file too big (> 480 KiB)")

                    build_context.buildCache.update(el_torito, el_torito_hash)


                loader.bios = BIOS_Loader(
                    mbr_binary,
                    mbr_map,
                    bpb_binary,
                    bpb_map,
                    partition,
                    vbr_map,
                    el_torito,
                    el_torito_map,
                    loader_map
                )


            case _:
                _a = loader_extra_core
                assert_never(firmware)

    return loader



def run_git(cmd: list[str]) -> str | None:
    try:
        return subprocess.check_output(cmd, stderr=subprocess.DEVNULL).decode().strip()
    except subprocess.CalledProcessError:
        return None

def get_version() -> str:
    commit_hash = run_git(["git", "rev-parse", "--short", "HEAD"]) or "unknown"

    last_tag = run_git(["git", "describe", "--tags", "--abbrev=0"])

    if last_tag:
        commits_since_tag = run_git(["git", "rev-list", f"{last_tag}..HEAD", "--count"])
        if commits_since_tag and commits_since_tag != "0":
            version = f"{last_tag}-dev.{commits_since_tag}+{commit_hash}"
        else:
            version = f"{last_tag}+{commit_hash}"
    else:
        branch = run_git(["git", "rev-parse", "--abbrev-ref", "HEAD"]) or "unknown-branch"
        version = f"{branch}+{commit_hash}"

    return version


class RunMode(Enum):
    NONE = auto()
    RUN = auto()
    DEBUG = auto()

def parse_architecture(s: str) -> Architecture:
    try:
        return Architecture.from_string(s)
    except ValueError:
        valid = ", ".join(str(a) for a in Architecture)
        raise argparse.ArgumentTypeError(f"invalid architecture {s!r} (choose from {valid})")

def parse_baseline(s: str) -> Baseline:
    try:
        return Baseline.from_string(s)
    except ValueError:
        valid = ", ".join(str(b) for b in Baseline)
        raise argparse.ArgumentTypeError(f"invalid baseline {s!r} (choose from {valid})")

def main() -> bool:
    project_root = Path(".")

    log_dir = project_root / "logs"
    log_dir.mkdir(parents=True, exist_ok=True)

    argparser = argparse.ArgumentParser()

    argparser.add_argument(
        "-d",
        dest="debug_build",
        action="store_true",
        help="Run debug build"
    )

    argparser.add_argument(
        "-v", "--version",
        dest="version",
        type=str,
        help="Set Version"
    )


    argparser.add_argument(
        "-a", "--architecture",
        dest="architecture",
        type=parse_architecture,
        choices=list(Architecture),
        required=True,
        help="Set architecture"
    )

    argparser.add_argument(
        "-b", "--baseline",
        dest="baseline",
        type=parse_baseline,
        choices=list(Baseline),
        default=None,
        help="Set baseline"
    )


    argparser.add_argument(
        "-c", "--case",
        dest="case",
        type=str,
        default=None,
        help="Set case"
    )


    argparser.add_argument(
        "--run", "-r",
        dest="run",
        action="store_true",
        help="Run"
    )

    argparser.add_argument(
        "--debug", "-g",
        dest="debug",
        action="store_true",
        help="Run with debugger support"
    )

    argparser.add_argument(
        "--debugger", "-e",
        dest="debugger",
        action="store_true",
        help="Run debugger"
    )


    args = argparser.parse_args()


    logger = buildlogger.get("build")
    logger.setLevel(logging.DEBUG)

    console_handler = logging.StreamHandler()
    console_handler.setLevel(buildlogger.BUILD_LEVEL)
    console_formatter = logging.Formatter("[%(levelname)s] %(message)s")
    console_handler.setFormatter(console_formatter)
    logger.addHandler(console_handler)

    log_file = log_dir / "build.log"

    file_handler = RotatingFileHandler(
        str(log_file),
        maxBytes=5_000_000,
        backupCount=3,
        encoding="utf-8"
    )
    file_handler.setLevel(logging.DEBUG)
    file_formatter = logging.Formatter("%(asctime)s [%(levelname)s] %(message)s")
    file_handler.setFormatter(file_formatter)
    logger.addHandler(file_handler)

    current_time = time.strftime("%Y-%m-%d %H:%M:%S")
    logger.debug(f"========== NEW RUN {current_time} ==========")


    if args.version:
        version: str = args.version
    else:
        version: str = get_version()


    architecture: Architecture = args.architecture
    if args.baseline:
        baseline: Baseline = args.baseline
    else:
        baseline: Baseline = Baseline.lowest_for(architecture)
    target = Target(architecture, baseline)


    if args.debug:
        run_mode = RunMode.DEBUG
    elif args.run:
        run_mode = RunMode.RUN
    else:
        run_mode = RunMode.NONE


    case_name: str | None = args.case


    if run_mode != RunMode.NONE and case_name is None:
        logger.error("Cannot run without a case")
        return False


    compile_commands_path = project_root / "compile_commands.json"

    build_root_dir = project_root / ".build"
    dist_dir = project_root / "dist"

    cases_dir = project_root / "cases"

    kernel_dir = project_root / "kernel"
    kernel_boot_dir = kernel_dir / "boot"


    build_cache = BuildCache(build_root_dir / "cache.json", logger)
    compile_commands = CompileCommands()

    build_context = BuildContext(
        logger,
        build_cache,
        compile_commands
    )

    toolchain = Get_Toolchain(build_context)
    toolchain.Set_STDC(STDC.C99)
    toolchain.Set_STDCPP(STDCPP.CPP98)

    if args.debug_build:
        build_mode = BuildMode(
            target=target,
            werror=True,
            lto=False,
            static=True,
            position_independent=False,
            optimization=Optimization.NONE,
            assertions=True,
            sanitizers=True,
            debuginfo=True,
            project_root=str(project_root)
        )
    else:
        build_mode = BuildMode(
            target=target,
            werror=True,
            lto=True,
            static=True,
            position_independent=False,
            optimization=Optimization.SPEED,
            assertions=False,
            sanitizers=False,
            debuginfo=False,
            project_root=str(project_root)
        )

    build_dir = build_root_dir / target.path_name / ("debug" if args.debug_build else "release")


    match architecture:
        case Architecture.x86:
            firmwares = [Firmware.BIOS]

        case _:
            assert_never(architecture)


    try:
        # version
        version_include = build_dir / "version-include"
        version_header = version_include / "version.h"

        if not build_cache.is_up_to_date(version_header, version):
            logger.build("Creating version header")

            version_include.mkdir(parents=True, exist_ok=True)
            with version_header.open("w") as f:
                c_version = version.replace("\\", "\\\\").replace("\"", "\\\"")
                f.write(
                    "#ifndef GENERATED_VERSION_HEADER_H\n"
                    "#define GENERATED_VERSION_HEADER_H\n"
                    "\n"
                    f"#define VERSION \"{c_version}\"\n"
                    "\n"
                    "#endif // GENERATED_VERSION_HEADER_H\n"
                )

            build_cache.update(version_header, version)


        # Loader
        loader = build_loader(logger, build_context, build_mode, toolchain, firmwares, project_root / "loader", kernel_boot_dir, build_dir / "loader")


        # Kernel
        kernel_build_dir = build_dir / "kernel"
        kernel_toolchain = toolchain.Copy()

        kernel_objects = Build_Sources_To_Objects(logger, kernel_toolchain, build_mode, kernel_dir / "test", kernel_build_dir, True)
        kernel, _kernel_map = kernel_toolchain.Link_Kernel(build_mode, kernel_objects, [], kernel_dir / "test" / "linker.ld", "kernel", kernel_build_dir)


        # Dist
        if dist_dir.exists():
            shutil.rmtree(str(dist_dir))
        dist_dir.mkdir(parents=True, exist_ok=True)

        ## Kernel
        dist_kernel = dist_dir / "kernel.sys"
        shutil.copyfile(str(kernel), str(dist_kernel))

        ## Loader
        dist_loader = dist_dir / "loader"
        dist_loader.mkdir(parents=True, exist_ok=True)

        ### BIOS
        if loader.bios is not None:
            dist_loader_bios = dist_loader / "bios"
            dist_loader_bios.mkdir(parents=True, exist_ok=True)

            dist_loader_bios_mbr = dist_loader_bios / "mbr.bin"
            shutil.copyfile(str(loader.bios.mbr), str(dist_loader_bios_mbr))

            dist_loader_bios_bpb = dist_loader_bios / "bpb.bin"
            shutil.copyfile(str(loader.bios.bpb), str(dist_loader_bios_bpb))

            dist_loader_bios_partition = dist_loader_bios / "partition.bin"
            shutil.copyfile(str(loader.bios.partition), str(dist_loader_bios_partition))

            dist_loader_bios_el_torito = dist_loader_bios / "el-torito.bin"
            shutil.copyfile(str(loader.bios.el_torito), str(dist_loader_bios_el_torito))


        # Case
        if case_name is not None:
            image_case = getCase(cases_dir, case_name)
            images = createImage(logger, image_case, loader, kernel, build_dir / "cases", build_dir / "images")

            # Run
            if run_mode != RunMode.NONE:
                debug_run: bool = run_mode == RunMode.DEBUG
                firmware = firmwares[0]
                Run_Image(logger, image_case, images, firmware, architecture, baseline, debug_run)

    except Exception as e:
        build_cache.save()
        logger.error(f"Building failed: {e}")
        return False


    build_cache.save()
    compile_commands.write(compile_commands_path)
    

    return True

try:
    if not main():
        sys.exit(1)
except Exception as e:
    print(f"Exception: {e}")
except KeyboardInterrupt:
    print("Keyboard interrupt")
