# Tests automatiques du jeu

Une commande lance Unreal sans fenêtre, essaie les systèmes clés et dit en français ce qui marche. Le projet doit être compilé, l'éditeur fermé.

```
Tools\GameTests\lancer_tests.bat                   tout (ou un double-clic)
Tools\GameTests\lancer_tests.bat Dispatch Loop     ces systèmes seulement
Tools\GameTests\lancer_tests.bat --liste           ce qui est vérifié, sans rien lancer
Tools\GameTests\lancer_tests.bat --lire            relire le dernier résultat
```

Résultat : à l'écran et dans `Saved/TestsAuto/rapport.txt`. À côté, un dossier par lancement avec `unreal.log` et `index.json`, le rapport
complet d'Unreal. Code de sortie : 0 tout va bien, 1 un test a échoué, 2 les tests n'ont pas pu tourner.

Si Unreal plante pendant un test, ce test est noté en échec et les suivants sont relancés sans lui.

Dans l'éditeur, sans la commande : `Automation RunTests GameCheck` dans la console, ou *Tools > Session Frontend > Automation*, filtre `GameCheck`.

**Jamais compilés ni lancés à ce jour** (29 décembre 2026). Le lanceur a été essayé avec de faux résultats, pas avec Unreal. Au premier passage, un échec peut
venir du test lui-même.

## Ce que ça ne dit pas

Les tests jouent dans un petit monde vide, fait par le code. Ils ne disent rien du niveau (`check_level.py`), de l'image, du son, des Blueprints,
des commandes au clavier, des créatures, ni du plaisir de jeu. L'équilibre se mesure dans `Tools/Balance`, les règles du rythme dans `Tools/Pacing`.

Ils n'écrivent jamais dans la sauvegarde du joueur : leurs fichiers commencent par `AutoTest_` (`USaveFrameworkSubsystem::GetFileSlot`).

## Ajouter un test

- Dans le plugin qu'il vérifie : `Plugins/<X>/Source/<X>/Private/Tests/<X>Tests.cpp`. Il part avec le plugin. Un test qui a besoin de plusieurs
  systèmes va dans leur pont, ou dans `Plugins/GameLoopChecks`.
- Tout le fichier sous `#if WITH_DEV_AUTOMATION_TESTS`, le nom `GameCheck.<Système>.<Cas>`, et son titre français dans `titles.py`.
  `Tools/CodeChecks/check_game_tests.py` compare les deux.
- Le banc d'essai est `Testing/GameTestWorld.h` (GameplayCore) : `Begin`, `Tick`, `PassTime`, `Spawn`, `AddPlayer`, `FGameTestEvent`.
- Les réglages du projet se remplacent le temps du test avec `TGuardValue`, **déclaré avant** le `FGameTestWorld`.
- Les autres plugins vivent aussi dans ce monde : ne vérifier que ce que le test a causé.
- Une erreur dans le journal d'Unreal fait échouer le test en cours. C'est voulu.
