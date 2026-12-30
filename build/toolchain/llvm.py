import toolchain.toolchain as toolchain
import cache as cache
from compile_commands import Language
from defs import BuildMode, Architecture, Baseline, STDC, STDCPP, Optimization

from typing import assert_never
from pathlib import Path
import subprocess

def Parse_Dependency_File(dep_file: Path) -> list[str]:
    if not dep_file.exists():
        return []

    content = dep_file.read_text()

    content = content.replace('\\\r\n', ' ').replace('\\\n', ' ')

    tokens: list[str] = []
    current: list[str] = []
    i, n = 0, len(content)

    while i < n:
        c = content[i]

        if c == '\\' and i + 1 < n and content[i + 1] in (' ', '\\', '#'):
            current.append(content[i + 1])
            i += 2
            continue

        if c == '$' and i + 1 < n and content[i + 1] == '$':
            current.append('$')
            i += 2
            continue

        if c.isspace():
            if current:
                tokens.append(''.join(current))
                current = []
            i += 1
            continue

        current.append(c)
        i += 1

    if current:
        tokens.append(''.join(current))

    if not tokens:
        return []

    return tokens[1:]


def Get_Target(mode: BuildMode):
    match mode.target.architecture:
        case Architecture.x86: return "i386-unknown-linux-gnu"
        case _:
            assert_never(mode.target.architecture)


def Get_Portability_Flags(mode: BuildMode) -> list[str]:
    flags: list[str] = []

    match mode.target.baseline:
        case Baseline.i386: flags.append("-march=i386")
        case Baseline.i486: flags.append("-march=i486")
        case Baseline.i586: flags.append("-march=i586")
        case Baseline.i686: flags.append("-march=i686")
        case _:
            assert_never(mode.target.baseline)

    flags.append("-mtune=generic")

    return flags


def Get_Compile_Flags(mode: BuildMode) -> list[str]:
    flags = [
        "-ffreestanding",
        "-nostdlib",
        "-nostdinc",
        "-fno-builtin",
    ]

    # Stuff
    match mode.target.architecture:
        case Architecture.x86:
            flags.extend(["-mno-sse", "-mno-sse2", "-mno-mmx", "-mno-80387", "-mgeneral-regs-only"])
        case _:
            assert_never(mode.target.architecture)

    # Do not leak absolute paths
    flags.append(f"-fdebug-prefix-map={mode.project_root}=project_root")
    flags.append(f"-fmacro-prefix-map={mode.project_root}=project_root")

    # Warnings
    flags.extend([
        "-Wall", "-Wextra", "-Wpedantic", "-Wconversion", "-Wshadow",
        "-Wformat=2", "-Wundef", "-Wunreachable-code",
        "-Wnull-dereference", "-Wunused-parameter", "-Wformat-security",
        "-Wsign-conversion", "-Wcast-align", "-Wdouble-promotion",
        "-Wimplicit-fallthrough", "-Wmisleading-indentation",
        "-Wloop-analysis", "-Wcomma", "-Wshadow-all", "-Wextra-semi", "-Wheader-hygiene"
    ])

    # werror
    if mode.werror: flags.append("-Werror")

    # lto
    if mode.lto: flags.append("-flto=full")

    # Position independent
    if mode.position_independent:
        flags.extend(["-fpic", "-fpie"])
    else:
        flags.extend(["-fno-pic", "-fno-pie"])

    # Optimization
    Useful_Flags = [
        "-ffunction-sections",
        "-fdata-sections",

        "-fno-ident",
        "-fmerge-all-constants"
    ]

    match mode.optimization:
        case Optimization.NONE:
            flags.extend([
                "-O0",
                "-fno-inline",
            ])

        case Optimization.SPEED:
            flags.extend([
                "-O3",
                "-funroll-loops",

                *Useful_Flags,
            ])

        case Optimization.SIZE:
            flags.extend([
                "-Os",

                *Useful_Flags,
            ])

        case _:
            assert_never(mode.optimization)

    # Portability
    flags.extend(Get_Portability_Flags(mode))

    # Assertions
    if not mode.assertions:
        flags.append("-DNDEBUG")

    # Sanitizers
    # TODO
    flags.append("-fno-stack-protector")

    # Debug information
    if mode.debuginfo:
        flags.extend([
            "-g3",
            "-fno-omit-frame-pointer"
        ])
    else:
        flags.append("-fomit-frame-pointer")
    
    return flags

def Get_Link_Flags(mode: BuildMode, full_link: bool) -> list[str]:
    flags = [
        "-fuse-ld=lld",
        "-nostdlib",
        "-Wl,-z,noexecstack",
        "-Wl,--build-id=none",
    ]

    if full_link and mode.static:
        flags.append("-static")

    # Do not leak absolute paths
    # flags.append(f"-fdebug-prefix-map={mode.project_root}=project_root")

    # Warnings

    # werror

    # lto
    if mode.lto: flags.append("-flto=full")

    # Position independent
    if mode.position_independent:
        flags.extend(["-fpic", "-fpie"])
    else:
        flags.extend(["-fno-pic", "-fno-pie"])

    # Optimization
    Useful_Flags = [
        "-Wl,-O2"
    ]
    if full_link:
        Useful_Flags.extend([
            "-Wl,--gc-sections"
        ])

    match mode.optimization:
        case Optimization.NONE:
            flags.append("-Wl,-O0")

            if mode.lto:
                flags.extend([
                    "-O0",
                    "-fno-inline"
                ])

        case Optimization.SPEED:
            flags.extend(Useful_Flags)
            
            if mode.lto:
                flags.extend([
                    "-O3",
                    "-funroll-loops"
                ])

        case Optimization.SIZE:
            flags.extend(Useful_Flags)

            if mode.lto:
                flags.extend([
                    "-Os"
                ])

        case _:
            assert_never(mode.optimization)

    # Portability
    flags.extend(Get_Portability_Flags(mode))

    # Assertions

    # Sanitizers


    # Debug information
    if mode.debuginfo:
        if mode.lto:
            flags.append("-fno-omit-frame-pointer")
    else:
        if full_link:
            flags.append("-Wl,--strip-all")
        if mode.lto:
            flags.append("-fomit-frame-pointer")

    return flags


def Compile_C_Source(self: toolchain.Toolchain, mode: BuildMode, src: Path, src_rel: Path, out_dir: Path, doCompileCommands: bool, do_not_replace_anything_with_calls: bool) -> Path:
    CLANG = toolchain.Require_Tool("clang")

    out_file = out_dir / f"{src_rel}.o"
    dep_file = out_dir / f"{src_rel}.d"

    args: list[str] = []

    flags: list[str] = Get_Compile_Flags(mode)
    match self.stdc:
        case STDC.C89: stdc_str = "c89"
        case STDC.C95: stdc_str = "iso9899:199409"
        case STDC.C99: stdc_str = "c99"
        case STDC.C11: stdc_str = "c11"
        case STDC.C17: stdc_str = "c17"
        case STDC.C23: stdc_str = "c23"
        case _:
            assert_never(self.stdc)

    flags.append(f"-std={stdc_str}")
    flags.append(f"--target={Get_Target(mode)}")

    args.extend(flags)

    for define in self.defines:
        k, v = define
        if v: args.append(f"-D{k}={v}")
        else: args.append(f"-D{k}")

    for includeDirectory in self.includeDirectories:
        args.append(f"-I{includeDirectory}")

    args.extend([
        "-MMD", "-MF", str(dep_file),
        "-c", str(src),
        "-o", str(out_file)
    ])

    deps = Parse_Dependency_File(dep_file)
    content_hash = cache.hash_files([src, *map(Path, deps)], args, self.context.logger)
    rebuild = not self.context.buildCache.is_up_to_date(out_file, content_hash)

    if doCompileCommands:
        self.context.compileCommands.add("clang", Language.C, src, out_file, args)

    self.Log(f"Compiling {src} -> {out_file}", rebuild)
    if rebuild:
        out_file.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run([CLANG, *args], check=True)

        new_deps = Parse_Dependency_File(dep_file)
        new_content_hash = cache.hash_files([src, *map(Path, new_deps)], args, self.context.logger)
        self.context.buildCache.update(out_file, new_content_hash)

    return out_file

def Compile_CPP_Source(self: toolchain.Toolchain, mode: BuildMode, src: Path, src_rel: Path, out_dir: Path, doCompileCommands: bool, do_not_replace_anything_with_calls: bool) -> Path:
    CLANGXX = toolchain.Require_Tool("clang++")

    out_file = out_dir / f"{src_rel}.o"
    dep_file = out_dir / f"{src_rel}.d"

    args: list[str] = []

    flags: list[str] = Get_Compile_Flags(mode)
    match self.stdcpp:
        case STDCPP.CPP98: stdcpp_str = "c++98"
        case STDCPP.CPP03: stdcpp_str = "c++03"
        case STDCPP.CPP11: stdcpp_str = "c++11"
        case STDCPP.CPP14: stdcpp_str = "c++14"
        case STDCPP.CPP17: stdcpp_str = "c++17"
        case STDCPP.CPP20: stdcpp_str = "c++20"
        case STDCPP.CPP23: stdcpp_str = "c++23"
        case _:
            assert_never(self.stdcpp)

    flags.append(f"-std={stdcpp_str}")
    flags.append(f"--target={Get_Target(mode)}")

    args.extend(flags)

    for define in self.defines:
        k, v = define
        if v: args.append(f"-D{k}={v}")
        else: args.append(f"-D{k}")

    for includeDirectory in self.includeDirectories:
        args.append(f"-I{includeDirectory}")

    args.extend([
        "-MMD", "-MF", str(dep_file),
        "-c", str(src),
        "-o", str(out_file)
    ])

    deps = Parse_Dependency_File(dep_file)
    content_hash = cache.hash_files([src, *map(Path, deps)], args, self.context.logger)
    rebuild = not self.context.buildCache.is_up_to_date(out_file, content_hash)

    if doCompileCommands:
        self.context.compileCommands.add("clang++", Language.CPP, src, out_file, args)

    self.Log(f"Compiling {src} -> {out_file}", rebuild)
    if rebuild:
        out_file.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run([CLANGXX, *args], check=True)

        new_deps = Parse_Dependency_File(dep_file)
        new_content_hash = cache.hash_files([src, *map(Path, new_deps)], args, self.context.logger)
        self.context.buildCache.update(out_file, new_content_hash)

    return out_file


def Archive_Objects(self: toolchain.Toolchain, mode: BuildMode, objects: list[Path], name: str, out_dir: Path) -> Path:
    LLVM_AR = toolchain.Require_Tool("llvm-ar")

    lib = out_dir / f"lib{name}.a"

    args: list[str] = [
        "rcs", str(lib),
        *map(str, objects)
    ]

    content_hash = cache.hash_files(objects, [], self.context.logger)
    rebuild = not self.context.buildCache.is_up_to_date(lib, content_hash)

    self.Log(f"Archiving {lib}", rebuild)
    if rebuild:
        lib.unlink(missing_ok=True)
        lib.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run([LLVM_AR, *args], check=True)

        self.context.buildCache.update(lib, content_hash)

    return lib

def Link_Objects_Partially(self: toolchain.Toolchain, mode: BuildMode, objects: list[Path], name: str, out_dir: Path) -> Path:
    CLANG = toolchain.Require_Tool("clang")

    object = out_dir / f"{name}.o"

    args: list[str] = []

    flags: list[str] = Get_Link_Flags(mode, False)
    flags.append(f"--target={Get_Target(mode)}")

    args.extend(flags)

    args.extend([
        "-r", *map(str, objects),
        "-o", str(object)
    ])

    content_hash = cache.hash_files(objects, args, self.context.logger)
    rebuild = not self.context.buildCache.is_up_to_date(object, content_hash)

    self.Log(f"Partially linking {object}", rebuild)
    if rebuild:
        object.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run([CLANG, *args], check=True)

        self.context.buildCache.update(object, content_hash)

    return object


def Link_Executable(self: toolchain.Toolchain, mode: BuildMode, objects: list[Path], libraries: list[Path], linker_script: Path | None, name: str, out_dir: Path) -> tuple[Path, Path]:
    CLANG = toolchain.Require_Tool("clang")

    executable = out_dir / f"{name}"
    map_out = out_dir / f"{name}.map"

    args: list[str] = []
    args.extend(map(str, objects))

    for libraryDirectory in self.libraryDirectories:
        args.append(f"-L{libraryDirectory}")

    args.extend([*map(str, libraries)])
    args.extend([*map(str, self.libraries)])

    lib_deps: list[Path] = [*libraries, *self.libraries]
    for library in self.libraryNames:
        lib, path = library
        args.append(f"-l{lib}")
        if path is not None:
            lib_deps.append(path)

    flags: list[str] = Get_Link_Flags(mode, True)
    flags.append(f"--target={Get_Target(mode)}")

    args.extend(flags)

    if linker_script is not None:
        args.extend(["-T", str(linker_script)])

    args.extend([
        f"-Wl,-Map={map_out}",
        "-o", str(executable)
    ])

    hash_objects = [*objects, *lib_deps]
    if linker_script is not None:
        hash_objects.append(linker_script)

    content_hash = cache.hash_files(hash_objects, args, self.context.logger)
    rebuild = not self.context.buildCache.is_up_to_date(executable, content_hash) or not map_out.exists()

    self.Log(f"Linking {executable}", rebuild)
    if rebuild:
        executable.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run([CLANG, *args], check=True)

        self.context.buildCache.update(executable, content_hash)

    return executable, map_out

def Link_DynamicLibrary(self: toolchain.Toolchain, mode: BuildMode, objects: list[Path], libraries: list[Path], linker_script: Path | None, name: str, out_dir: Path) -> tuple[Path, Path]:
    CLANG = toolchain.Require_Tool("clang")

    dylib = out_dir / f"{name}.so"
    map_out = out_dir / f"{name}.map"

    args: list[str] = []
    args.extend(map(str, objects))

    for libraryDirectory in self.libraryDirectories:
        args.append(f"-L{libraryDirectory}")

    args.extend([*map(str, libraries)])
    args.extend([*map(str, self.libraries)])

    lib_deps: list[Path] = [*libraries, *self.libraries]
    for library in self.libraryNames:
        lib, path = library
        args.append(f"-l{lib}")
        if path is not None:
            lib_deps.append(path)

    flags: list[str] = Get_Link_Flags(mode, True)
    flags.append(f"--target={Get_Target(mode)}")
    flags.append("-shared")

    args.extend(flags)

    if linker_script is not None:
        args.extend(["-T", str(linker_script)])

    args.extend([
        f"-Wl,-Map={map_out}",
        "-o", str(dylib)
    ])

    hash_objects = [*objects, *lib_deps]
    if linker_script is not None:
        hash_objects.append(linker_script)

    content_hash = cache.hash_files(hash_objects, args, self.context.logger)
    rebuild = not self.context.buildCache.is_up_to_date(dylib, content_hash) or not map_out.exists()

    self.Log(f"Linking {dylib}", rebuild)
    if rebuild:
        dylib.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run([CLANG, *args], check=True)

        self.context.buildCache.update(dylib, content_hash)

    return dylib, map_out


def Extract_Binary(self: toolchain.Toolchain, mode: BuildMode, executable: Path, name: str, out_dir: Path) -> Path:
    LLVM_OBJCOPY = toolchain.Require_Tool("llvm-objcopy")

    bin = out_dir / f"{name}.bin"

    args: list[str] = [
        "-O", "binary",
        str(executable),
        str(bin)
    ]

    content_hash = cache.hash_files([executable], [], self.context.logger)
    rebuild = not self.context.buildCache.is_up_to_date(bin, content_hash)

    self.Log(f"Extracting {executable} -> {bin}", rebuild)
    if rebuild:
        bin.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run([LLVM_OBJCOPY, *args], check=True)

        self.context.buildCache.update(bin, content_hash)

    return bin
