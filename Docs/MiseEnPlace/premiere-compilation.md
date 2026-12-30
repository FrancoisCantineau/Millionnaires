# Première compilation : points à surveiller

Le code écrit depuis le 6 décembre 2026 n'a jamais été compilé dans Unreal 5.7. Il a été vérifié avec les outils de
`Tools/CodeChecks` et relu contre la documentation d'Epic. Voici où une erreur reste possible, du plus risqué au moins risqué.

| # | Où | Doute | Si ça casse |
|---|---|---|---|
| 1 | Tous les modules | Les déclarations du moteur utilisées par les outils sont écrites à la main : une signature peut différer du vrai 5.7. | Prendre la **première** erreur de chaque fichier, corriger l'appel, puis la même ligne dans `Tools/CodeChecks/FakeEngine`. |
| 2 | `DeckMap`, `Terminals`, `PlayerHUD` (Slate) | Conversions entre `FVector2D` et `FVector2f` (`GetLocalSize`, `GetSize`, `GetScreenSpacePosition`) : le vrai type de retour est particulier. | Convertir explicitement : `FVector2D(...)` ou `FVector2f(...)`. |
| 3 | Modules à beaucoup de fichiers | Unreal colle les `.cpp` d'un module ensemble. Le découpage réel peut différer, et MSVC est plus strict que clang sur certaines ambiguïtés. | « redefinition » ou « ambiguous call » : renommer ou partager la fonction dans un en-tête privé. |
| 4 | `CreatureAI`, `ApexCreature` (perception, EQS, arbres de comportement) | API peu documentée, fonctions surchargées appelées par le moteur. | « did not override » : recopier la signature du header du moteur. |
| 5 | `PauseMenu` | Touches changées en mémoire, réglages vidéo : les fonctions les plus douteuses ont été retrouvées dans la documentation d'Epic, mais celle-ci décrit maintenant une version plus récente que la 5.7. | Corriger l'appel. En attendant, le plugin et ses sept ponts se désactivent sans rien casser d'autre. |
| 6 | `CrewRelayChoice` | Écran construit en C++ (UMG), touches lues dans `NativeOnKeyDown`, mode d'entrée changé puis rendu : signatures écrites sans le moteur. | Corriger l'appel. En attendant, désactiver ce plugin seul : la relève se fait sans choix, comme avant. |
| 7 | Chemins longs | Le plus long chemin généré approche la limite de 260 caractères de Windows. | Déplacer le projet dans un dossier plus court. |
| 8 | `GameLocalization`, `GameplayCore` (tables de textes) | `FPolyglotTextData`, `RegisterPolyglotTextData`, `EnableGameLocalizationPreview` et `Internal_LocTableFromFile` (fonction interne d'Epic, qui peut changer d'une version à l'autre), relus dans la documentation en ligne. Et `unreal.LOCTABLE` dans les scripts. | Le plugin se désactive : le jeu reste en français. Si `LOCTABLE` manque, `game_text.py` est le seul fichier à corriger. |
| 9 | `GameplayCore/Private/Testing/GameTestWorld.cpp` (banc d'essai des tests automatiques) | Créer et détruire un monde de jeu à la main : ordre des appels (`CreateWorld`, `InitWorld`, `UpdateWorldComponents`, `SetGameMode`, puis `BeginTearingDown`, `DestroyWorldContext`, `DestroyWorld`). | S'il ne compile pas, corriger ce fichier seul. S'il compile mais que `GameCheck.Core.World` échoue ou plante, le banc est en faute, pas le jeu : ne pas lire les autres échecs avant. |
| 10 | `Accessibility` | `UCameraModifier` (ordre des priorités, `ModifyCamera`) écrit de mémoire ; correction des couleurs (`SetColorVisionDeficiencyType`) lue dans la documentation en ligne. | Le plugin et ses trois ponts se désactivent sans rien casser d'autre. |
| 11 | `GamepadSupport`, `GameplayCore/Input` | Écoute des entrées avant Slate (`IInputProcessor`, clic de souris simulé), déclencheur et modificateur Enhanced Input écrits sans le moteur, `PlayDynamicForceFeedback`. | `GamepadSupport` et `PauseMenuGamepadBridge` se désactivent : clavier et souris inchangés. |
| 12 | `BagScreen` | Écran construit en C++ (UMG) sur le modèle du menu pause : mêmes doutes que la ligne 5, sans les réglages vidéo. | Le plugin et ses quatre ponts se désactivent : la touche du sac ne fait plus rien. |

Les avertissements de fonctions dépréciées n'arrêtent pas la compilation : les noter et les traiter après.

## Dans quel ordre

1. Fermer Unreal, supprimer `Binaries`, `Intermediate` et le `.sln`, puis régénérer les fichiers du projet.
2. Compiler en *Development Editor*. Les erreurs du générateur d'en-têtes (UHT) sortent d'abord, toutes ensemble : les corriger
   avant de regarder le reste.
3. Corriger en partant des plugins de base (`GameplayCore`, `SaveFramework`, `InteractionContracts`...), puis des plugins de
   fonctionnalité, puis des ponts. Une erreur dans un en-tête de base en produit des dizaines plus loin.
4. Après chaque correction : `python3 Tools/CodeChecks/check_all.py` et `python3 Tools/CodeChecks/fake_compile.py`.
5. Une fois tout compilé : `Tools\GameTests\lancer_tests.bat`, éditeur fermé. Corriger dans cet ordre : `GameCheck.Core`, les systèmes seuls, les ponts,
   puis `GameCheck.Loop`. Ces tests n'ont jamais tourné : un échec peut venir du test lui-même.
