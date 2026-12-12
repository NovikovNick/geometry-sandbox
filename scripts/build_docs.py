# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///

from script_utils import run


print("Build docs")
run([
    "cmake",
    "-S",
    ".",
    "-B",
    "build",
    "-DGSAND_ENABLE_TESTS=OFF",
    "-DGSAND_ENABLE_BENCHMARKS=OFF",
    "-DGSAND_BUILD_DOCS=ON",
    "-DGSAND_BUILD_SAMPLES=OFF",
    "-DGSAND_USE_CLANG_TIDY=OFF",
])
run(["cmake", "--build", "build", "--target", "docs"])
