import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

def run(command: list[str], cwd: Path = ROOT, env=None):
    print("\n>", " ".join(map(str, command)), flush=True)

    subprocess.run(
        command,
        cwd=cwd,
        env=env,
        check=True,
    )
