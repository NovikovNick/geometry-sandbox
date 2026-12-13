## C/C++ workflow

Every task involving C or C++ code MUST end with the following steps, in this exact order:

1. **Format all modified C/C++ source files:**
   ```bash
   clang-format -i <changed files>
   ```
   Apply formatting to every modified C/C++ source and header file.

2. **Verify the build:**
   Choose `preset` by platform: linux-debug or windows-debug
   ```bash
  uv run ./scripts/build.py build --preset <preset>
   ```
   The build MUST complete successfully.

### Requirements

- Both steps are mandatory for every task that modifies C/C++ code.
- Do not skip formatting, even for small changes.
- Do not skip the build verification.
- Run the build only after formatting is complete.
- If formatting or building fails, investigate and fix the issue, then repeat the required steps.
- Do not report the task as complete if either step fails.
- If no C/C++ files were modified, these steps are not required.

## Python tooling

- Always use `uv run` to execute Python code.
- **Never invoke `python` or `python3` directly**, including for one-off scripts, debugging, tests, or automation.
- All standalone Python scripts must use [PEP 723](https://peps.python.org/pep-0723/) inline script metadata to declare dependencies.
- Declare all third-party dependencies in the script's inline metadata using the `# /// script` block.
- Do not rely on globally installed Python packages or manually activated virtual environments.
- Do not install dependencies globally with `pip`.

### Example

Every standalone script should follow this structure:

```python
# /// script
# requires-python = ">=3.11"
# dependencies = [
#     "requests>=2.31",
# ]
# ///

import requests

print(requests.get("https://example.com").status_code)
```

Execute it with:

```bash
uv run script.py
```

For one-off scripts with additional dependencies:

```bash
uv run --with requests script.py
```

These rules are mandatory and apply to all Python execution performed by the agent.