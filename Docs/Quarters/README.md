# Zone des quartiers d'équipage — L_Quarters

Niveau : `/Game/Millionnaires/Maps/Quarters/L_Quarters`, construit entièrement par script
(kit `/Game/Galaxy` uniquement). Le plan d'origine est dans [plan-zone-quartiers.md](plan-zone-quartiers.md).

## Reconstruire

Le script efface tout ce qu'il a posé (tag `QuartersBuilder`) puis reconstruit et sauvegarde :

```powershell
& "C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "<chemin>\Millionnaires.uproject" -run=pythonscript -script="<chemin>\Content\Python\qb_build.py" -unattended -nosplash -nullrhi
```

Ajouter `--nosave` en argument du script pour un essai sans sauvegarde.

- `Content/Python/quarters_builder/kit.py` : accès au kit, placement, regroupement des murs/sols en HISM.
- `pieces.py` : murs, sols, volées d'escalier, portes (cabine, ascenseur, sas), lampes.
- `configs.py` : configs de lampes `DA_Q_*` dans `/Game/Millionnaires/World/Lights/Configs/Quarters/`.
- `build.py` : plan de la zone, éclairage, PPV / brouillard.
- `tests.py` (lancé par `qb_test.py` dans l'éditeur complet) : captures 1920x1080 + tests PIE, résultats dans `Saved/QuartersTests/results.json`.

```powershell
& "C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor.exe" "<chemin>\Millionnaires.uproject" /Game/Millionnaires/Maps/Quarters/L_Quarters -ExecCmds="py qb_test.py"
```

(`QB_TEST_CAPTURES=0` pour sauter les captures, `QB_TEST_QUIT=0` pour garder l'éditeur ouvert.)

## Contenu

- 3 ponts (z 0 / 450 / 900) autour d'un hub de 16 × 16 m avec un puits central de 10 × 10 m et coursives vitrées.
- 2 ascenseurs (3 arrêts), une cage d'escalier en lacets, 2 ailes de 32 m par pont.
- 72 cabines numérotées 1xx/2xx/3xx, dont 18 ouvertes et meublées, les autres verrouillées.
- Pont 1 : infirmerie, laverie, salle commune. Pont 3 : salon d'observation (planète), local technique verrouillé.
- Sortie sud par un sas vers une porte ingénierie verrouillée.

## Éclairage

- Lampes C++ `AShipSpotLamp` / `AShipPointLamp` (dérivées de `ALightBase`), zones `Zone.Quarter.Deck1..3`, `Hub`, `Stairs`, `Floor` = pont.
- ~12 % des lampes clignotent ; 1 sur 3 projette des ombres.
- Lampes de secours rouges (pulsées), allumées seulement pendant une coupure.
- PPV : exposition manuelle (biais -1.5), brouillard volumétrique léger, pas de SkyLight.

## Commandes de test

- `ship.powercut Zone.Quarter.Deck2` : coupe le pont 2 seulement.
- `ship.powercut Zone.Quarter` : coupe tout, l'ascenseur s'arrête à l'étage avec portes ouvertes.
- `ship.powerrestore` : rétablit tout.
