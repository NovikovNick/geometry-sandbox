import os
import subprocess
import sys
from pathlib import Path

from script_utils import ROOT, run


def emsdk_env() -> dict[str, str]:
    emsdk_dir = ROOT / "external" / "emsdk"
    env = os.environ.copy()

    if sys.platform == "win32":
        env_script = emsdk_dir / "emsdk_env.bat"
        if not env_script.is_file():
            raise FileNotFoundError(f"Emscripten environment script not found: {env_script}")

        result = subprocess.run(
            ["cmd.exe", "/d", "/s", "/c", f'call "{env_script}" >nul && set'],
            cwd=emsdk_dir,
            capture_output=True,
            text=True,
            check=True,
        )
        for line in result.stdout.splitlines():
            if "=" in line:
                key, value = line.split("=", 1)
                env[key.upper()] = value
        return env

    env_script = emsdk_dir / "emsdk_env.sh"
    if not env_script.is_file():
        raise FileNotFoundError(f"Emscripten environment script not found: {env_script}")

    result = subprocess.run(
        ["bash", "-c", f'. "$1" >/dev/null 2>&1 && env -0', "bash", os.fspath(env_script)],
        cwd=emsdk_dir,
        capture_output=True,
        check=True,
    )
    for entry in result.stdout.decode().split("\0"):
        if "=" in entry:
            key, value = entry.split("=", 1)
            env[key] = value
    return env


def emsdk_command(name: str) -> str:
    emsdk_dir = ROOT / "external" / "emsdk"
    executable = emsdk_dir / (f"{name}.bat" if sys.platform == "win32" else name)
    if not executable.is_file():
        raise FileNotFoundError(f"Emscripten SDK command not found: {executable}")
    return str(executable)


def setup_emscripten() -> None:
    print("Setup emscripten")
    run(["git", "submodule", "update", "--init", "--recursive"])

    emsdk = emsdk_command("emsdk")
    emsdk_cwd = Path(emsdk).parent
    run([emsdk, "install", "latest"], cwd=emsdk_cwd)
    run([emsdk, "activate", "latest"], cwd=emsdk_cwd)


