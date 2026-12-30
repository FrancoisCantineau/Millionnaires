# Sons du vaisseau

Le vaisseau s'entend : les menaces avant qu'on les voie, les trois mondes chacun à sa façon, et le
silence quand le courant tombe. Tout ce qui existait déjà envoyait des événements ou laissait des
emplacements de son vides ; ce chantier branche des sons dessus, presque sans toucher aux autres plugins.

**Les 169 sons (253 fichiers) sont provisoires.** Ils sont fabriqués par calcul (`Tools/Sounds`), donc
sans licence ni droits. Claude ne peut pas les écouter : niveaux, boucles et silences ont été mesurés,
mais leur qualité et leur effet restent à juger à l'oreille. Rien n'est encore compilé.

Tout se retire en désactivant un plugin : `SoundReactions` (le cœur), `SoundReactionsZoneBridge`
(réverbération et sol selon la zone), `AtmosphereZoneBridge` (ambiance selon la zone).

## Ce qu'on entend

| Quoi | Comment |
|---|---|
| Passagers | Grave feutré, tapis. Ce qui cloche est domestique : une chaise traînée, du verre, une boîte à musique au loin, des chuchotements quand la tension monte. |
| Équipage | Ventilation, tuyaux qui claquent, pas au-dessus, portes lointaines. |
| Industriel | Machines qui couvrent tout, coque qui gémit, coups dans le métal. Conduits, soutes, serres, infirmerie et métro ont leur variante. |
| Sans courant | La ventilation s'arrête (`DA_Ambience_Dead`) et les petits bruits reviennent plus souvent. |
| La peur | Un grondement, puis un cœur, puis un souffle s'ajoutent partout selon la tension du plugin Atmosphere. |
| Créatures | Pas à 25 m, claquements à 18 m, souffle à 11 m. Une créature figée ne fait plus de pas : le silence dit qu'elle s'est arrêtée, le souffle dit où. |
| La Veilleuse | Rien d'une créature : le bourdonnement d'une lampe trop forte, à 30 m (`Docs/Veilleuse/README.md`). |
| Nids | Un battement qui devient plus grave, plus fort et plus rapide à mesure que le nid grandit. |
| Végétation | Rampement selon la pousse, cœur qui bat à 22 m, chalumeau. |
| Joueur | Pas selon le sol (tapis, métal, dur, organique) et la vitesse : accroupi, environ trois fois moins fort qu'en courant. Atterrissages, escalade, échelles, lampe, dynamo, souffle dans une cachette, objets lancés. |
| Le reste | Gravité, foudre, métro, portes, ascenseurs, casiers, serrures, terminaux, interphone, automates, armes, établi, incidents, sabotage. |

## Une question ouverte : les nids s'entendent-ils de loin ?

Rien n'est décidé. Par défaut un nid s'entend à 12 m, soit une pièce. Pour essayer autre chose en jeu :
`sounds.distance nest_pulse 4000`. Pour le garder : `VoiceDistances` dans `Config/DefaultGame.ini`,
section `[/Script/SoundReactions.SoundReactionsSettings]`. `0` coupe la voix.

## Remplacer un son provisoire

Ouvrir le son dans `/Game/10-Arts/Audio/Placeholder`, clic droit, **Reimport With New File**, choisir le
vrai fichier. L'atténuation, la boucle et tous les branchements restent. Relancer le script ensuite ne
l'écrase pas (sauf avec `--reimport`). Un son posé à la main dans un Blueprint gagne toujours sur le provisoire.

## Changer ce qui déclenche quoi

`Content/Python/ship_sounds/table.py` contient tout : événements, voix, emplacements, zones, ambiances.
Modifier, puis `py sounds_setup.py --overwrite`. On peut aussi éditer directement `DA_Sounds_Ship` et les
`DA_Ambience_*`, mais `--overwrite` les réécrira.
`python3 Tools/CodeChecks/check_sounds.py` vérifie que tout ce que la table nomme existe.

## Une créature qui ne sonne pas comme les autres

`except_class` sur une voix ou un événement écarte les acteurs qui portent une classe donnée (la Veilleuse : `APEX`).
`CREATURE_OWN_SOUNDS` remplace les cris communs d'un archétype. Ses propres sons s'ajoutent ensuite comme les autres.

## Mise en place

1. Compiler, puis `py creature_setup.py`, `py apex_creature_setup.py` et `py service_setup.py` si ce n'est pas déjà fait.
2. `py sounds_setup.py` : importe les sons, crée les atténuations, réverbérations, ambiances et
   `DA_Sounds_Ship`, et remplit les sons vides des créatures, automates et armes. Lire les lignes `[sounds] !`.
3. Les zones viennent des Zone Volumes déjà posés. Rien à placer.

## Console

| Commande | Effet |
|---|---|
| `sounds.debug` | Affiche les sons qui partent, la zone, le sol et les voix autour. |
| `sounds.list` | Liste tout dans le journal. |
| `sounds.play Id` | Joue un son devant soi (`sounds.play nest_pulse`). |
| `sounds.mute Id` | Coupe un son jusqu'au prochain niveau. |
| `sounds.distance Id Cm` | Portée d'une voix. |

## Limites connues

- Les voix des personnages et la musique ne sont pas faites.
- Les tirs passent par les données d'arme ; le son propre à un Blueprint d'exécuteur n'est pas touché.
- Les surfaces se devinent au nom du matériau ou à la zone. Des surfaces physiques seraient plus sûres (`SurfaceNames`).
- Un acteur avec le tag `NoSoundReactions` est ignoré.
