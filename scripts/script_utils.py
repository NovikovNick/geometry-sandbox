import os
import subprocess
import sys
from pathlib import Path
from typing import Mapping, Sequence


ROOT = Path(__file__).resolve().parent.parent


def run(
    args: Sequence[str | os.PathLike[str]],
    *,
    cwd: Path = ROOT,
    env: Mapping[str, str] | None = None,
) -> None:
    command = [os.fspath(arg) for arg in args]
    if sys.platform == "win32" and command[0].lower().endswith(".bat"):
        command = ["cmd.exe", "/d", "/s", "/c", *command]

    subprocess.run(
        command,
        cwd=cwd,
        env=dict(env) if env is not None else None,
        check=True,
    )


def emsdk_env() -> dict[str, str]:
    emsdk_dir = ROOT / "third_party" / "emsdk"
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
