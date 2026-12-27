from defs import Architecture, Baseline, Target, Firmware, STDC, STDCPP, Optimization, BuildMode, BuildContext

from toolchain.toolchain import Toolchain
from toolchain.get import Get_Toolchain

from compile_commands import CompileCommands
from cache import BuildCache
import buildlogger as buildlogger

from enum import Enum, auto
from pathlib import Path
from logging.handlers import RotatingFileHandler
from typing import assert_never
import sys
import argparse
import logging
import time
import subprocess


def Build_Sources_To_Objects(logger: logging.Logger, toolchain: Toolchain, mode: BuildMode, src_dir: Path, build_dir: Path, doCompileCommands: bool) -> list[Path]:
    patterns = ["*.c", "*.cpp", "*.asm"]

    files: list[Path] = []
    for pattern in patterns:
        files.extend(src_dir.rglob(pattern))

    objects: list[Path] = []
    for file in files:
        try:
            if file.suffix == ".c":
                object = toolchain.Compile_C_Source(mode, file, file.relative_to(src_dir), build_dir, doCompileCommands)
            elif file.suffix == ".cpp":
                object = toolchain.Compile_CPP_Source(mode, file, file.relative_to(src_dir), build_dir, doCompileCommands)
            elif file.suffix == ".asm":
                object = toolchain.Compile_Assembly_Source(mode, file, file.relative_to(src_dir), build_dir, doCompileCommands)
            else:
                logger.warning(f"Invalid source extension of file {file}")
                continue

        except Exception as e:
            logger.error(f"Compilation of {file} failed: {e}")
            raise e

        objects.append(object)

    return objects


class Loader():
    pass


def build_loader(logger: buildlogger.BuildLogger, build_context: BuildContext, build_mode: BuildMode, toolchain: Toolchain, loader_dir: Path, kernel_boot_dir: Path, build_dir: Path) -> Loader:
    target = build_mode.target
    firmware = Firmware.BIOS # TODO

    loader_interface = loader_dir / "interface"

    loader_arch = loader_dir / "arch" / target.architecture.path_name
    loader_firmware = loader_dir / "firmware" / firmware.path_name
    loader_firmware_arch = loader_firmware / target.architecture.path_name

    loader_core = loader_dir / "core"
    loader_arch_include = loader_arch / "include"
    loader_arch_src = loader_arch / "src"
    loader_firmware_include = loader_firmware / "include"
    loader_firmware_src = loader_firmware / "src"
    loader_firmware_arch_include = loader_firmware_arch / "include"
    loader_firmware_arch_src = loader_firmware_arch / "src"

    return Loader()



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


    compile_commands_path = project_root / "compile_commands.json"

    build_root_dir = project_root / ".build"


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

    if args.debug:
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

    build_dir = build_root_dir / target.path_name / ("debug" if args.debug else "release")


    try:
        # version
        version_include = build_dir / "version-include"
        version_header = version_include / "version.h"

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

        # loader
        loader = build_loader(logger, build_context, build_mode, toolchain.Copy(), project_root / "loader", kernel_boot_dir, build_dir)

    except Exception as e:
        build_cache.save()
        logger.error(f"Building failed: {e}")
        return False


    build_cache.save()
    compile_commands.write(compile_commands_path)
    

    return True

if not main():
    sys.exit(1)
