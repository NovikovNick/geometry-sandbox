## Final Operations

Every task MUST end with (in order):
1. `clang-format -i <changed files>` — format all modified C/C++ sources
2. `cmake --build build --parallel` — verify the build succeeds