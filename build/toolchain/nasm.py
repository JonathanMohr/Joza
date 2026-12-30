import toolchain.toolchain as toolchain
import cache as cache
from compile_commands import Language
from defs import BuildMode, Architecture

from typing import assert_never
from pathlib import Path
import subprocess

def Compile_Assembly_Source(self: toolchain.Toolchain, mode: BuildMode, src: Path, src_rel: Path, out_dir: Path, doCompileCommands: bool, do_not_replace_anything_with_calls: bool) -> Path:
    NASM = toolchain.Require_Tool("nasm")

    match mode.target.architecture:
        case Architecture.x86: fstr = "elf32"

        case _:
            assert_never(mode.target.architecture)

    out_file = out_dir / f"{src_rel}.o"

    args: list[str] = []
    if mode.debuginfo:
        args.extend(["-g", "-F", "dwarf"])

    for define in self.defines:
        k, v = define
        if v: args.extend(["-D", f"{k}={v}"])
        else: args.extend(["-D", k])

    for include in self.includeDirectories:
        args.extend(["-I", str(include)])

    args.extend([
        "-f", fstr,
        str(src),
        "-o", str(out_file)
    ])

    content_hash = cache.hash_files([src], args, self.context.logger)
    rebuild = not self.context.buildCache.is_up_to_date(out_file, content_hash)

    if doCompileCommands:
        self.context.compileCommands.add("nasm", Language.ASSEMBLY, src, out_file, args)

    self.Log(f"Assembling {src} -> {out_file}", rebuild)
    if rebuild:
        out_file.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run([NASM, *args], check=True)

        self.context.buildCache.update(out_file, content_hash)

    return out_file
