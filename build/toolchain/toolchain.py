from defs import BuildContext, BuildMode, STDC, STDCPP

from typing import Callable, TypeAlias
from pathlib import Path
import shutil
import copy

class Toolchain:
    # self, mode, src, src_rel, out_dir, doCompileCommands, do_not_replace_anything_with_calls -> object
    Compile_Function: TypeAlias = Callable[["Toolchain", BuildMode, Path, Path, Path, bool, bool], Path]

    # self, mode, objects, name, out_dir -> lib
    Archive_Function: TypeAlias = Callable[["Toolchain", BuildMode, list[Path], str, Path], Path]
    # self, mode, objects, name, out_dir -> lib
    Link_Objects_Partially_Function: TypeAlias = Callable[["Toolchain", BuildMode, list[Path], str, Path], Path]

    # self, mode, objects, libraries, linker_script, name, out_dir -> executable, map
    Link_Kernel_Function: TypeAlias = Callable[["Toolchain", BuildMode, list[Path], list[Path], Path | None, str, Path], tuple[Path, Path]]
    # self, mode, objects, libraries, linker_script, name, out_dir -> executable, map
    Link_Executable_Function: TypeAlias = Callable[["Toolchain", BuildMode, list[Path], list[Path], Path | None, str, Path], tuple[Path, Path]]
    # self, mode, objects, libraries, linker_script, name, out_dir -> dylib, map
    Link_DynamicLibrary_Function: TypeAlias = Callable[["Toolchain", BuildMode, list[Path], list[Path], Path | None, str, Path], tuple[Path, Path]]

    # self, mode, executable, name, out_dir -> binary
    Extract_Binary_Function: TypeAlias = Callable[["Toolchain", BuildMode, Path, str, Path], Path]

    _Compile_C_Source: Compile_Function
    _Compile_CPP_Source: Compile_Function
    _Compile_Assembly_Source: Compile_Function

    _Archive_Objects: Archive_Function
    _Link_Objects_Partially: Link_Objects_Partially_Function

    _Link_Kernel: Link_Kernel_Function
    _Link_Executable: Link_Executable_Function
    _Link_DynamicLibrary: Link_DynamicLibrary_Function

    _Extract_Binary: Extract_Binary_Function

    def __init__(self, context: BuildContext,
                 Compile_C_Source: Compile_Function,
                 Compile_CPP_Source: Compile_Function,
                 Compile_Assembly_Source: Compile_Function,
                 Archive_Objects: Archive_Function,
                 Link_Objects_Partially: Link_Objects_Partially_Function,
                 Link_Kernel: Link_Kernel_Function,
                 Link_Executable: Link_Executable_Function,
                 Link_DynamicLibrary: Link_DynamicLibrary_Function,
                 Extract_Binary: Extract_Binary_Function):
        self.context = context

        self.defines: list[tuple[str, str]] = []
        self.includeDirectories: list[Path] = []
        self.libraryDirectories: list[Path] = []
        self.libraryNames: list[tuple[str, Path | None]] = []
        self.libraries: list[Path] = []

        self.stdc: STDC = STDC.C99
        self.stdcpp: STDCPP = STDCPP.CPP98

        self._Compile_C_Source = Compile_C_Source
        self._Compile_CPP_Source = Compile_CPP_Source
        self._Compile_Assembly_Source = Compile_Assembly_Source
        self._Archive_Objects = Archive_Objects
        self._Link_Objects_Partially = Link_Objects_Partially
        self._Link_Kernel = Link_Kernel
        self._Link_Executable = Link_Executable
        self._Link_DynamicLibrary = Link_DynamicLibrary
        self._Extract_Binary = Extract_Binary


    def Copy(self) -> "Toolchain":
        new_toolchain = copy.deepcopy(self)
        new_toolchain.context = self.context
        return new_toolchain

    def Log(self, message: str, rebuild: bool):
        if rebuild:
            message_prefix = ""
            log_function = self.context.logger.build
        else:
            message_prefix = "Skipped (Cached): "
            log_function = self.context.logger.debug

        log_function(f"{message_prefix}{message}")


    def Set_STDC(self, stdc: STDC):
        self.stdc = stdc

    def Set_STDCPP(self, stdcpp: STDCPP):
        self.stdcpp = stdcpp


    def Add_Define(self, name: str, value: str | None = None):
        self.defines.append((name, value or ""))

    def Add_Include_Directory(self, dir: Path):
        self.includeDirectories.append(dir)

    def Add_Library_Directory(self, dir: Path):
        self.libraryDirectories.append(dir)

    def Add_Library_Name(self, lib: str, path: Path | None):
        self.libraryNames.append((lib, path))

    def Add_Library(self, lib: Path):
        self.libraries.append(lib)


    # -fno-tree-loop-distribute-patterns
    def Compile_C_Source(self, mode: BuildMode, src: Path, src_rel: Path, out_dir: Path, doCompileCommands: bool, do_not_replace_anything_with_calls: bool) -> Path:
        return self._Compile_C_Source(self, mode, src, src_rel, out_dir, doCompileCommands, do_not_replace_anything_with_calls)

    # -fno-tree-loop-distribute-patterns
    def Compile_CPP_Source(self, mode: BuildMode, src: Path, src_rel: Path, out_dir: Path, doCompileCommands: bool, do_not_replace_anything_with_calls: bool) -> Path:
        return self._Compile_CPP_Source(self, mode, src, src_rel, out_dir, doCompileCommands, do_not_replace_anything_with_calls)

    def Compile_Assembly_Source(self, mode: BuildMode, src: Path, src_rel: Path, out_dir: Path, doCompileCommands: bool) -> Path:
        return self._Compile_Assembly_Source(self, mode, src, src_rel, out_dir, doCompileCommands, False)

    def Archive_Objects(self, mode: BuildMode, objects: list[Path], name: str, out_dir: Path) -> Path:
        return self._Archive_Objects(self, mode, objects, name, out_dir)

    def Link_Objects_Partially(self, mode: BuildMode, objects: list[Path], name: str, out_dir: Path) -> Path:
        return self._Link_Objects_Partially(self, mode, objects, name, out_dir)

    def Link_Kernel(self, mode: BuildMode, objects: list[Path], libraries: list[Path], linker_script: Path | None, name: str, out_dir: Path) -> tuple[Path, Path]:
        return self._Link_Kernel(self, mode, objects, libraries, linker_script, name, out_dir)

    def Link_Executable(self, mode: BuildMode, objects: list[Path], libraries: list[Path], linker_script: Path | None, name: str, out_dir: Path) -> tuple[Path, Path]:
        return self._Link_Executable(self, mode, objects, libraries, linker_script, name, out_dir)
    
    def Link_DynamicLibrary(self, mode: BuildMode, objects: list[Path], libraries: list[Path], linker_script: Path | None, name: str, out_dir: Path) -> tuple[Path, Path]:
        return self._Link_DynamicLibrary(self, mode, objects, libraries, linker_script, name, out_dir)

    def Extract_Binary(self, mode: BuildMode, executable: Path, name: str, out_dir: Path) -> Path:
        return self._Extract_Binary(self, mode, executable, name, out_dir)


class ToolchainError(RuntimeError):
    pass

def Require_Tool(name: str) -> str:
    path = shutil.which(name)
    if not path:
        raise ToolchainError(f"Missing required tool: {name}")
    return path
