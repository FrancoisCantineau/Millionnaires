# GameLocalization

Translations of the game read from CSV files, one folder per language: no localization pass, no asset to touch. Without it the game speaks the language it was written in.

- `Content/Texts/<culture>/*.csv`, columns `Namespace,Key,Source,Translation` (others are ignored). An empty translation leaves the text as written.
- A text is translated when it has a namespace and a key: `LOCTEXT`, `NSLOCTEXT` in a config file, a string table entry (namespace = table). `INVTEXT` and `FText::FromString` never are.
- Several languages at once, changed at any time with the usual culture functions. `loc.reload` reads the files again while playing.
- Settings: the folder, the language the game is written in, and the one of the few texts translated into it.
- Packaging: add the folder to *Additional Non-Asset Directories to Package* and the languages to *Localizations to Package*.
- `Source` must be the exact text of the game: the engine drops a translation made from other words.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/GameLocalization`  
**Engine plugins:** none  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Project Settings pages

| Class | |
|---|---|
| `UGameLocalizationSettings` | Project Settings > Game > Game Localization. |

### Console commands

`loc.reload`, `loc.status`

<!-- END GENERATED -->
