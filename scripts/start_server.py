# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///

import sys

from script_utils import ROOT, emsdk_env, run


print("Deploy on localhost:8000")
docs_dir = ROOT / "docs" / "html"
if not docs_dir.is_dir():
    raise FileNotFoundError(f"Documentation directory not found: {docs_dir}")

env = emsdk_env()
emrun = "emrun.bat" if sys.platform == "win32" else "emrun"
run([emrun, "--port", "8000", str(docs_dir)], cwd=ROOT, env=env)
