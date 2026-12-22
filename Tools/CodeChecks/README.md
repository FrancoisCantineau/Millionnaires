# Code checks (no Unreal needed)

Small Python scripts that catch, before compiling, the mistakes that most often break the build
when code is written without the editor (cloud sessions):

- `check_includes.py`: every `#include` of another project module's header is allowed by
  `Build.cs` (a public header needs a *public* dependency), every module dependency on another
  project plugin is listed in the `.uplugin`, every project plugin is enabled in the `.uproject`.
- `check_exports.py`: types of public headers used by another module without `MODULE_API`
  (link errors). Header-only types are harmless: check each hit.

- `check_engine_deps.py`: engine headers (UMG, AIModule, GameplayAbilities, Niagara, EnhancedInput...)
  used without their module in `Build.cs`. Add a line to its table when a new engine header appears.
- `check_uht.py`: reflection mistakes UHT or the linker would stop on: missing or misplaced
  `.generated.h`, missing `GENERATED_BODY`, another module's `_API` macro, two reflected types with
  the same name, non-`uint8` Blueprint enums, nested containers in `UPROPERTY`, integer types
  Blueprint does not support, `BlueprintNativeEvent` without `_Implementation`.
- `check_layers.py`: plugin layering: no cycle, bridges are leaves, reusable plugins never need a
  plugin specific to this game (`GAME_LAYER`) nor the game module, nor name the game in code.
- `check_tags.py`: every gameplay tag named in C++ (`RequestGameplayTag`), config (`TagName=`) or
  content scripts is registered somewhere (native, `Config/DefaultGameplayTags.ini`, `Config/Tags`,
  a plugin's `Config/Tags`). Script hits are warnings (a string may be a suffix or a name).
- `check_markers.py`: merge conflict markers left in a text file.
- `check_unity.py`: unity build clashes: the same file-scope name (anonymous or private namespace,
  `static`, `UE_DEFINE_GAMEPLAY_TAG_STATIC`, `DEFINE_LOG_CATEGORY_STATIC`) in two `.cpp` of one module,
  and `LOCTEXT_NAMESPACE` defined without `#undef`.
- `check_delegates.py`: `AddDynamic` / `BindDynamic` handlers are `UFUNCTION`s whose parameters match
  the delegate declaration exactly.
- `check_config.py`: `[/Script/Module.Class]` sections of `Config/*.ini` name a real class, and their
  keys are properties of it (a wrong key is silently ignored by Unreal).
- `check_all.py`: runs everything.

Run from the repository root:

```
python3 Tools/CodeChecks/check_includes.py
python3 Tools/CodeChecks/check_exports.py
python3 Tools/CodeChecks/check_engine_deps.py
python3 Tools/CodeChecks/check_uht.py
python3 Tools/CodeChecks/check_layers.py
python3 Tools/CodeChecks/check_tags.py
python3 Tools/CodeChecks/check_unity.py
python3 Tools/CodeChecks/check_delegates.py
python3 Tools/CodeChecks/check_config.py
python3 Tools/CodeChecks/check_all.py
```

They do not replace a compile: they only read the files.
