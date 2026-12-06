# Relevé des Quarters (2026-12-06)

Fait dans l'éditeur (UE 5.7) par `Saved/ClaudeTools/quarters_survey.py` (non versionné) ; niveaux ouverts sans sauvegarde.

| Fichier | Contenu |
|---|---|
| `L_QuarterHallway1.json`, `L_QuarterRoom1.json` | Chaque acteur : label, classe (+ chemin du Blueprint), transform, bounds, dossier d'Outliner, composants. StaticMesh : mesh, transform relative, matériaux. Lumières : type, intensité, unités, couleur, température, atténuation, ombres, mobilité. Acteurs `LightBase` : `light_base` (ZoneType, bShouldStartOn, LampConfigAsset, bOverrideConfig, OverrideConfig). `count_by_class` en tête. |
| `assets_galaxy.json` | Tous les assets sous `/Game/06-Assets/Galaxy` (3 seulement) et sous `/Game/Galaxy` (le kit, 977 assets). StaticMesh : bbox en cm, triangles LOD0, nombre de LODs, Nanite, slots de matériaux, collision. |
| `assets_used_by_levels.json` | Dépendances récursives `/Game` des deux niveaux (4 819 assets), même détail pour les StaticMesh. |
| `blueprints.json` | Lampes (`BP_QuarterCorridorLight`, `BP_QuarterEmergencyLight`, `BP_EmergencyLight`, `BP_LEDStrip`, `BP_NeonBarLight`, `BP_LightTest`), `BP_Elevator`, `BP_ElevatorMini`, `BP_TransitionDoor`, `BP_TransitionSimpleDoor` et les portes trouvées dans les niveaux : parent (tags de l'asset registry), composants, variables Blueprint et valeurs par défaut (`blueprint_variables_and_components`, tiré de l'export T3D du CDO), timelines. |
| `bp_t3d/*.t3d` | Export T3D brut du CDO de chacun de ces Blueprints. |
| `light_configs.json` | Tous les `LightConfigAsset` du projet avec leur `LightConfig`. |
| `captures/` | 4 vues 1920x1080 par niveau, éclairage du niveau tel quel (exposition fixe du projet). Room1 : vues des CineCameraActors du pack. |
