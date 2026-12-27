# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///

import argparse
import os
import subprocess
import sys

from script_utils import ROOT, run
from emscripten import setup_emscripten, emsdk_env
from concat import add_concat_arguments, concat


def configure(args):
    build_brep_samples = getattr(args, "brep", False)

    if args.preset.startswith("wasm"):
        setup_emscripten()

    command = [
        "cmake",
        "--preset", args.preset,
        f"-DGSAND_BUILD_BREP_SAMPLES={'ON' if build_brep_samples else 'OFF'}",
    ]
    if build_brep_samples:
        run(["git", "submodule", "update", "--init", "--recursive", "external/OCCT"])

    if getattr(args, "clang_tidy", False):
        command.append("-DGSAND_USE_CLANG_TIDY=ON")

    run(command)


def docs(args):
    command = [
        "cmake",
        "--build",
        "--preset", args.preset,
        "--target", "docs"
    ]

    run(command)


def server(args):
    docs_dir = ROOT / "docs" / "html"
    if not docs_dir.is_dir():
        raise FileNotFoundError(f"Documentation directory not found: {docs_dir}")

    env = emsdk_env()
    emrun = "emrun.bat" if sys.platform == "win32" else "emrun"
    run([emrun, "--port", "8000", str(docs_dir)], cwd=ROOT, env=env)


def build(args):
    command = [
        "cmake",
        "--build",
        "--preset", args.preset,
        "--parallel", str(os.cpu_count() or 1),
    ]

    run(command)


def codestyle(args):
    build(args)


def test(args):
    command = [
        "ctest",
        "--test-dir", str(ROOT / f"build/{args.preset}"),
        "--output-on-failure",
    ]

    run(command)


def add_common_arguments(parser):
    parser.add_argument("--preset", required=True, help="CMake preset from the project's CMakePresets.json file.")


STEPS = {
    "configure": configure,
    "build": build,
    "test": test,
    "docs": docs,
    "server": server,
    "codestyle": codestyle,
}

DEPENDENCIES = {
    "configure": [],
    "build": ["configure"],
    "test": ["build"],
    "docs": ["configure"],
    "server": ["build"],
    "codestyle": ["configure"],
}

def execute_step(name, args, executed=None):
    if executed is None:
        executed = set()

    if name in executed:
        return

    for dependency in DEPENDENCIES[name]:
        execute_step(dependency, args, executed)

    print(f"\n==> {name}")
    STEPS[name](args)

    executed.add(name)


def main():
    parser = argparse.ArgumentParser(
        description="Project build automation.",
        epilog=(
            "Examples:\n"
            "  %(prog)s configure --preset linux-debug\n"
            "  %(prog)s build --preset linux-debug\n"
            "  %(prog)s test --preset linux-debug\n"
            "  %(prog)s codestyle --preset linux-debug\n"
            "  %(prog)s docs\n"
            "  %(prog)s server\n"
            "  %(prog)s concat ."
        ),
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )

    subparsers = parser.add_subparsers(
        dest="command",
        required=True,
    )

    # Configure
    p = subparsers.add_parser("configure", 
                                help="Configure the project using a CMake preset.",
                                description=("For WASM presets, Emscripten SDK is initialized automatically."))
    add_common_arguments(p)
    p.add_argument("--brep", action="store_true", help="Build BRep samples using OCCT.")
    p.set_defaults(func=lambda args: execute_step("configure", args))

    # Build
    p = subparsers.add_parser("build", 
                                help="Build the project using a CMake preset.",
                                description=("For WASM presets, Emscripten SDK is initialized automatically. Use --brep to build BRep samples using OCCT."))
    add_common_arguments(p)
    p.add_argument("--brep", action="store_true", help="Build BRep samples using OCCT.")
    p.set_defaults(func=lambda args: execute_step("build", args))

    # Code style
    p = subparsers.add_parser(
        "codestyle",
        help="Run clang-tidy while building the project.",
        description="Configure the selected CMake preset with clang-tidy enabled and build the project.",
    )
    add_common_arguments(p)
    p.set_defaults(clang_tidy=True,
                   func=lambda args: execute_step("codestyle", args))

    # Test
    p = subparsers.add_parser("test", 
                                help="Run tests for the project.",
                                description=("For WASM presets, Emscripten SDK is initialized automatically."))
    add_common_arguments(p)
    p.set_defaults(func=lambda args: execute_step("test", args))

    # Server
    p = subparsers.add_parser("server", 
                                help="Start the development server.",
                                description=("Build the wasm-release preset and start the development server."))
    p.set_defaults(preset="wasm-release",
                   func=lambda args: execute_step("server", args))

    # Docs
    p = subparsers.add_parser("docs", 
                                help="Generate documentation for the project.",
                                description=("Build documentation using the wasm-release preset."))
    p.set_defaults(preset="wasm-release",
                   func=lambda args: execute_step("docs", args))

    # Concat
    p = subparsers.add_parser(
        "concat",
        help="Collect project structure and source files.",
        description="Collect project structure and source files into one text file.",
    )
    add_concat_arguments(p)
    p.set_defaults(func=concat)

    args = parser.parse_args()

    try:
        args.func(args)
    except subprocess.CalledProcessError as error:
        print(
            f"\nBuild failed (exit code {error.returncode})",
            file=sys.stderr,
        )
        sys.exit(error.returncode)


if __name__ == "__main__":
    main()