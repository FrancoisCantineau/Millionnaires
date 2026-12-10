# Code checks (no Unreal needed)

Small Python scripts that catch, before compiling, the mistakes that most often break the build
when code is written without the editor (cloud sessions):

- `check_includes.py`: every `#include` of another project module's header is allowed by
  `Build.cs` (a public header needs a *public* dependency), every module dependency on another
  project plugin is listed in the `.uplugin`, every project plugin is enabled in the `.uproject`.
- `check_exports.py`: types of public headers used by another module without `MODULE_API`
  (link errors). Header-only types are harmless: check each hit.

Run from the repository root:

```
python3 Tools/CodeChecks/check_includes.py
python3 Tools/CodeChecks/check_exports.py
```

They do not replace a compile: they only read the files.
