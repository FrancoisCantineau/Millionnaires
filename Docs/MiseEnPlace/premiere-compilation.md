# Première compilation : points à surveiller

Le code écrit depuis le 6 décembre 2026 n'a jamais été compilé dans Unreal 5.7. Il a été vérifié avec les outils de
`Tools/CodeChecks` et relu contre la documentation d'Epic. Voici où une erreur reste possible, du plus risqué au moins risqué.

| # | Où | Doute | Si ça casse |
|---|---|---|---|
| 1 | Tous les modules | Les déclarations du moteur utilisées par les outils sont écrites à la main : une signature peut différer du vrai 5.7. | Prendre la **première** erreur de chaque fichier, corriger l'appel, puis la même ligne dans `Tools/CodeChecks/FakeEngine`. |
| 2 | `DeckMap`, `Terminals`, `PlayerHUD` (Slate) | Conversions entre `FVector2D` et `FVector2f` (`GetLocalSize`, `GetSize`, `GetScreenSpacePosition`) : le vrai type de retour est particulier. | Convertir explicitement : `FVector2D(...)` ou `FVector2f(...)`. |
| 3 | Modules à beaucoup de fichiers | Unreal colle les `.cpp` d'un module ensemble. Le découpage réel peut différer, et MSVC est plus strict que clang sur certaines ambiguïtés. | « redefinition » ou « ambiguous call » : renommer ou partager la fonction dans un en-tête privé. |
| 4 | `CreatureAI`, `ApexCreature` (perception, EQS, arbres de comportement) | API peu documentée, fonctions surchargées appelées par le moteur. | « did not override » : recopier la signature du header du moteur. |
| 5 | Six `.cpp` avec `TInlineComponentArray` et quelques `UPackage` | L'en-tête n'est pas inclus directement ; il arrive par l'en-tête précompilé. | Ajouter `GameFramework/Actor.h` ou `UObject/Package.h`. |
| 6 | Chemins longs | Le plus long chemin généré approche la limite de 260 caractères de Windows. | Déplacer le projet dans un dossier plus court. |
| 7 | `PauseMenu` | Touches changées en mémoire (`UInputMappingContext::GetMapping`), modificateur ajouté aux actions de regard, réglages vidéo (`UGameUserSettings`) : signatures lues dans la documentation en ligne, parfois celle d'une version voisine de la 5.7. | Corriger l'appel. En attendant, le plugin et ses quatre ponts se désactivent sans rien casser d'autre. |
| 8 | `CrewRelayChoice` | Écran construit en C++ (UMG), touches lues dans `NativeOnKeyDown`, mode d'entrée changé puis rendu : signatures écrites sans le moteur. | Corriger l'appel. En attendant, désactiver ce plugin seul : la relève se fait sans choix, comme avant. |

Les avertissements de fonctions dépréciées n'arrêtent pas la compilation : les noter et les traiter après.

## Dans quel ordre

1. Fermer Unreal, supprimer `Binaries`, `Intermediate` et le `.sln`, puis régénérer les fichiers du projet.
2. Compiler en *Development Editor*. Les erreurs du générateur d'en-têtes (UHT) sortent d'abord, toutes ensemble : les corriger
   avant de regarder le reste.
3. Corriger en partant des plugins de base (`GameplayCore`, `SaveFramework`, `InteractionContracts`...), puis des plugins de
   fonctionnalité, puis des ponts. Une erreur dans un en-tête de base en produit des dizaines plus loin.
4. Après chaque correction : `python3 Tools/CodeChecks/check_all.py` et `python3 Tools/CodeChecks/fake_compile.py`.
