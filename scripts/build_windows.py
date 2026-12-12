# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///

from script_utils import ROOT, run


print("Prepare cmake for build")
build_dir = ROOT / "build" / "native"
run(["cmake", "-S", ".", "-B", str(build_dir.relative_to(ROOT))])

print("Build project")
run(["cmake", "--build", str(build_dir.relative_to(ROOT)), "--config", "Release"])
