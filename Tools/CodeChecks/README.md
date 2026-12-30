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
- `check_uht_rules.py`: other UHT rules clang cannot see: a function parameter named like a property of
  the class, overloaded `UFUNCTION`s, private Blueprint properties, structs used by Blueprint without
  `BlueprintType`, reflected code inside `#if`.
- `check_layers.py`: plugin layering: no cycle, bridges are leaves, reusable plugins never need a
  plugin specific to this game (`GAME_LAYER`) nor the game module, nor name the game in code.
- `check_tags.py`: every gameplay tag named in C++ (`RequestGameplayTag`), config (`TagName=`) or
  content scripts is registered somewhere (native, `Config/DefaultGameplayTags.ini`, `Config/Tags`,
  a plugin's `Config/Tags`). Script hits are warnings (a string may be a suffix or a name).
- `check_markers.py`: merge conflict markers left in a text file.
- `check_unity.py`: unity build clashes: the same file-scope name (anonymous or private namespace,
  `static`, `UE_DEFINE_GAMEPLAY_TAG_STATIC`, `DEFINE_LOG_CATEGORY_STATIC`) in two `.cpp` of one module,
  and `LOCTEXT_NAMESPACE` defined without `#undef`.
- `check_shadow.py`: locals and parameters that hide an inherited member (project classes, main engine
  classes), refused by Unreal's shadowed variable errors.
- `check_delegates.py`: `AddDynamic` / `BindDynamic` handlers are `UFUNCTION`s whose parameters match
  the delegate declaration exactly.
- `check_config.py`: `[/Script/Module.Class]` sections of `Config/*.ini` name a real class, and their
  keys are properties of it (a wrong key is silently ignored by Unreal).
- `check_onboarding.py`: the tutorial (`Content/Python/first_shift`): tags and events, input actions, cues, order, every beat bounded,
  how the texts are written, then the first half hour played by seven kinds of players (`Tools/Onboarding/walkthrough.py`).
- `check_shortcuts.py`: the ship's shortcuts (`Content/Python/shortcuts_content.py`): tags, links of the ship plan, travel
  costs of the Dispatch, and each one quicker than walking around. `-v` prints how far every zone is.
- `check_sounds.py`: the sound table (`Content/Python/ship_sounds/table.py`): files, loops, classes,
  properties and functions it names, and the sound paths of `Config/DefaultGame.ini`.
- `check_crew_voices.py`: the lines of the crew (`Content/Python/crew_voices`): every moment has some, tags, {words}, tu / vous,
  elision, length, duplicates. `-v` counts them.
- `check_story.py`: the story (`Content/Python/ship_story`): ids, tags, dates, lengths, leads, files and terminals, passwords that can
  be found, and every question can be answered without a fragment the player may miss. `-v` lists them by zone.
- `check_endings.py`: the end of the game (`ship_story/endings.py`): ids, tags, lengths, and every game that can lead there, with or
  without the signature. `-v` prints the epilogues.
- `check_texts.py`: every text of the game exists in every language (`Docs/Localisation`): files up to date, translated, same
  {placeholders}, French words for every Game Texts key, no sentence written straight into the C++. Fix with `Tools/Localization/update_texts.py`.
- `check_content_scripts.py`: runs the content scripts and the test gallery against a stand-in for the `unreal`
  module built from the headers: names, value types, tags, class and asset paths (also those of the config
  and of C++). Engine types are accepted as they are. `-v` lists what it could not check.
  It then plays `setup_tools_cases.py`: the launcher (`setup_game.py`), the level checker (`check_level.py`) on
  made-up levels, and the editor menu. New rule in `game_setup/rules.py`: add its broken actor there.
- `check_build_setup.py`: what stops a build before any C++: names in `Build.cs`, one `IMPLEMENT_MODULE` per module, modules and
  plugins (the engine's too) listed in the `.uplugin`, two headers with the same name, types UHT refuses, paths too long for Windows.
- `check_game_tests.py`: the automatic tests (`GameCheck.*`, run by `Tools/GameTests`) and their French titles match.
- `check_all.py`: runs everything.

Run from the repository root:

```
python3 Tools/CodeChecks/check_includes.py
python3 Tools/CodeChecks/check_exports.py
python3 Tools/CodeChecks/check_engine_deps.py
python3 Tools/CodeChecks/check_uht.py
python3 Tools/CodeChecks/check_uht_rules.py
python3 Tools/CodeChecks/check_layers.py
python3 Tools/CodeChecks/check_tags.py
python3 Tools/CodeChecks/check_unity.py
python3 Tools/CodeChecks/check_shadow.py
python3 Tools/CodeChecks/check_delegates.py
python3 Tools/CodeChecks/check_config.py
python3 Tools/CodeChecks/check_onboarding.py
python3 Tools/CodeChecks/check_shortcuts.py
python3 Tools/CodeChecks/check_sounds.py
python3 Tools/CodeChecks/check_story.py
python3 Tools/CodeChecks/check_endings.py
python3 Tools/CodeChecks/check_texts.py
python3 Tools/CodeChecks/check_content_scripts.py
python3 Tools/CodeChecks/check_all.py
```

They do not replace a compile: they only read the files.

The pacing of the game has its own check, on the real rules of its plugin: `python3 Tools/Pacing/run_pacing.py --check`.

## Fake compile

`fake_compile.py` runs clang (18 or later) on every `.cpp` against `FakeEngine/*.stubs`, hand-written
declarations of the part of Unreal 5.7 the project uses, with a small stand-in for UHT. Under a minute:

```
python3 Tools/CodeChecks/fake_compile.py                # everything
python3 Tools/CodeChecks/fake_compile.py Metro Dispatch # these modules only
python3 Tools/CodeChecks/fake_compile.py --link         # also what the linker would refuse
```

It also compiles a stand-in `.gen.cpp` for every reflected header (the header alone, function parameters, copy and destruction of
every struct) and one unity file per module, as UnrealBuildTool does: two files of a module that are fine alone can clash there.

It finds missing declarations and includes, wrong signatures, wrong types, shadowed variables, paths without a
return and variables read before they are set. An
alert on an engine function means either a mistake in the code or a gap in the stubs: check the engine
documentation, then fix the right one. No alert does not prove that the real engine accepts the code:
the stubs are only as right as they were written. Not part of `check_all.py`, since it needs clang.

`--link` also builds the object files and reports functions declared but never defined, and symbols
used by another module without `MODULE_API`.
