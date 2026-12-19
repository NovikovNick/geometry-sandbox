# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///

from pathlib import Path
import argparse

DEFAULT_EXTENSIONS = {
    ".cpp", ".c", ".cc", ".cxx",
    ".h", ".hpp", ".hh", ".hxx", ".inl"    
}

DEFAULT_EXCLUDED_DIRS = {
    ".git",
    ".vs",
    ".idea",
    "__pycache__",
    "node_modules",
    "build",
    "dist",
    "cmake-build-debug",
    "cmake-build-release",
    "out",
    "external",
    "third_party",
    "vendor",
    "packages",
}


def print_tree(
    root: Path,
    prefix: str = "",
    exclude: set[str] | None = None,
    include: set[str] | None = None,
    base: Path | None = None,
):
    exclude = exclude or set()
    include = include or set()
    base = base or root
    base = base.resolve()
    root = root.resolve()

    entries = sorted(
        (
            path for path in root.iterdir()
            if path.name not in exclude
            and (
                not include
                or any(
                    included == path.relative_to(base).as_posix()
                    or included.startswith(path.relative_to(base).as_posix() + "/")
                    or path.relative_to(base).as_posix().startswith(included + "/")
                    for included in include
                )
            )
        ),
        key=lambda path: (path.is_file(), path.name.lower())
    )

    lines = []

    for index, path in enumerate(entries):
        is_last = index == len(entries) - 1

        connector = "`-- " if is_last else "|-- "
        lines.append(prefix + connector + path.name)

        if path.is_dir():
            extension = "    " if is_last else "|   "

            lines.extend(
                print_tree(
                    path,
                    prefix + extension,
                    exclude,
                    include,
                    base
                )
            )

    return lines


def collect_files(
    root: Path,
    extensions: set[str],
    excluded_dirs: set[str],
    include: set[str] | None = None,
):
    files = []
    include = include or set()

    for path in root.rglob("*"):
        if not path.is_file():
            continue

        relative_path = path.relative_to(root)
        relative = relative_path.as_posix()

        if any(
            part in excluded_dirs
            for part in relative_path.parts
        ):
            continue

        if include and not any(
            relative == included
            or relative.startswith(included.rstrip("/") + "/")
            for included in include
        ):
            continue

        if path.suffix.lower() not in extensions:
            continue

        files.append(path)

    return sorted(files)


def read_file(path: Path) -> str | None:
    try:
        return path.read_text(encoding="utf-8")
    except (UnicodeDecodeError, OSError):
        return None


def concat(args):
    root = args.path.resolve()

    if not root.is_dir():
        raise SystemExit(f"Directory not found: {root}")

    extensions = {
        ext.lower() if ext.startswith(".") else f".{ext.lower()}"
        for ext in args.extensions
    }

    excluded_dirs = set(args.exclude)
    include = set()
    for path in args.include:
        candidate = Path(path)
        if candidate.is_absolute():
            try:
                candidate = candidate.resolve().relative_to(root)
            except ValueError:
                continue
        normalized = candidate.as_posix().strip("/")
        if normalized and normalized != ".":
            include.add(normalized)

    output_file = (
        args.output.resolve()
        if args.output
        else root / "all_sources.txt"
    )

    tree_lines = [root.name + "/"]
    tree_lines.extend(
        print_tree(
            root,
            exclude=excluded_dirs,
            include=include
        )
    )

    files = collect_files(
        root,
        extensions,
        excluded_dirs,
        include
    )

    source_lines = []
    collected_count = 0

    for path in files:
        content = read_file(path)

        if content is None:
            continue

        relative_path = path.relative_to(root)

        source_lines.append("=" * 80)
        source_lines.append("File: " + str(relative_path))
        source_lines.append("=" * 80)
        source_lines.append(content)

        collected_count += 1

    result = [
        "PROJECT STRUCTURE",
        "=" * 80,
        *tree_lines,
        "",
        "",
        "SOURCE FILES",
        "=" * 80,
        *source_lines,
    ]

    output_file.parent.mkdir(
        parents=True,
        exist_ok=True
    )

    output_file.write_text(
        "\n".join(result),
        encoding="utf-8"
    )

    print(f"Done: {collected_count} files")
    print(f"Extensions: {', '.join(sorted(extensions))}")
    print(f"Output: {output_file}")


def add_concat_arguments(parser):
    parser.add_argument(
        "path",
        type=Path,
        help="Project root directory"
    )

    parser.add_argument(
        "--extensions",
        "-e",
        nargs="+",
        default=sorted(DEFAULT_EXTENSIONS),
        help="File extensions to collect, e.g. .cpp .h .hpp"
    )

    parser.add_argument(
        "--exclude",
        nargs="*",
        default=sorted(DEFAULT_EXCLUDED_DIRS),
        help="Directories or files to exclude"
    )

    parser.add_argument(
        "--include",
        nargs="+",
        default=[],
        help="Only include these directories or files"
    )

    parser.add_argument(
        "--output",
        "-o",
        type=Path,
        default=None,
        help="Output file path"
    )


def main():
    parser = argparse.ArgumentParser(
        description="Collect project structure and source files"
    )
    add_concat_arguments(parser)
    concat(parser.parse_args())


if __name__ == "__main__":
    main()
