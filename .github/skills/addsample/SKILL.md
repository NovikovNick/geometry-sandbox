---
name: addsample
description: Add a geometry-sandbox sample using the shared CMake add_sample helper.
---

# Add a geometry-sandbox sample

Use this skill when creating a new sample

## Repository convention

- Create the sample in `samples/<name>/`.
- Keep the implementation in `src/sample.h` and `src/sample.cpp`.
- implement methods from `samples/templates/sample.h` for application entry points.
- Register the sample from `samples/CMakeLists.txt` with `add_subdirectory("<name>").`
- Use one CMake file at `samples/<name>/CMakeLists.txt`:

  ```cmake
  add_sample(<name>)
  ```

Pass additional source or header files after the name when the sample needs them:

```cmake
add_sample(<name> src/extra.cpp src/extra.h)
```

## Desktop build

The `add_sample` helper provides the desktop entry point and adds `src/sample.cpp` automatically.

Do not add a sample-specific desktop entry point unless the sample has requirements that the template cannot express.

## Web build

The helper provides the web executable setup and demo publication. Do not duplicate the resource-copy or demo-post-build commands in the sample CMake file.

Additional web-only files can be passed after the sample name.

## Validation

Configure and build the sample with its target:

```bash
cmake -S . -B build
cmake --build build --target geometry-sandbox-<name> --parallel
```
