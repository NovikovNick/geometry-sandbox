# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///

import shutil
import sys
from pathlib import Path

from script_utils import ROOT, emsdk_env, run


def emsdk_command(name: str) -> str:
    emsdk_dir = ROOT / "third_party" / "emsdk"
    executable = emsdk_dir / (f"{name}.bat" if sys.platform == "win32" else name)
    if not executable.is_file():
        raise FileNotFoundError(f"Emscripten SDK command not found: {executable}")
    return str(executable)


print("Setup emscripten")
run(["git", "submodule", "update", "--init", "--recursive"])

emsdk = emsdk_command("emsdk")
emsdk_cwd = Path(emsdk).parent
run([emsdk, "install", "latest"], cwd=emsdk_cwd)
run([emsdk, "activate", "latest"], cwd=emsdk_cwd)

print("Build project")
build_dir = ROOT / "build"
if build_dir.exists():
    shutil.rmtree(build_dir)

wasm_dir = build_dir / "wasm"
wasm_dir.mkdir(parents=True)
env = emsdk_env()

emcmake = "emcmake.bat" if sys.platform == "win32" else "emcmake"
print("Prepare cmake for build")
run(
    [
        emcmake,
        "cmake",
        "-S",
        "../..",
        "-B",
        ".",
        "-DPLATFORM=Web",
        "-DCMAKE_BUILD_TYPE=Release",
        "-DCMAKE_SYSTEM_NAME=Emscripten",
        "-DGSAND_ENABLE_TESTS=OFF",
        "-DGSAND_BUILD_DOCS=OFF",
        "-DGSAND_BUILD_SAMPLES=ON",
    ],
    cwd=wasm_dir,
    env=env,
)

print("Build project")
run(["cmake", "--build", ".", "--config", "Release"], cwd=wasm_dir, env=env)
