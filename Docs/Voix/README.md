# La voix de l'équipage

L'équipage réagit à ce que fait le joueur, à la radio, en français et en sous-titres. Aucun son pour l'instant : chaque
réplique a déjà sa place pour une voix enregistrée. Rien n'a encore été compilé ni entendu en jeu ; le ton est à juger.

## Ce qu'on entend

| Moment | Exemple |
|---|---|
| Mission : départ, étapes, temps qui presse, retour, réussite, échec | des répliques pour tous, et d'autres propres à chacune des 10 missions |
| Équipes du Dispatch | chacun parle à sa façon, au départ, sur place, blessé, paniqué |
| Relève | l'équipage encourage celui qui part ; il parle quand sa lampe tombe sur le corps, puis en le portant |
| Raccourcis | repéré, ouvert, barré de l'autre côté |
| Créatures, nids, végétation | vue, perdue, tuée, bruit imité |
| La lumière (la Veilleuse) | les premières répliques apprennent quoi faire : éteindre la lampe. Personne ne lui donne de nom |
| Silence | après 2 min 30 à 4 min 30 sans un mot, quelqu'un parle, ou deux personnes discutent entre elles |

## Qui parle

| Personnage | Façon de parler |
|---|---|
| Mara | Sèche, précise. Le vaisseau est un animal |
| Ilya | Bref, militaire, humour noir |
| Sofia | Douce, pense aux corps et au souffle. Une fille, Lina |
| Théo | Bavard et drôle parce qu'il a peur |
| Nadia | Ironique, vocabulaire de vol, ne supporte plus le silence |
| Bram | Politesse de croisière au pire moment |
| MERIDIAN | Neutre et exact. Ce sont les faits qui inquiètent |
| L'Officier | Muet tant que le joueur le contrôle |

On vouvoie l'Officier, on tutoie les autres. **Le moral change les mots** : calme, tendu, à bout. Quelqu'un à bout se tait
parfois. Un mort, un absent ou quelqu'un qui dort ne parle pas : un autre prend sa place.

## Contre la répétition

- Ce qui n'a jamais été dit passe d'abord ; rien ne revient avant 45 minutes de jeu. Tout a été dit : silence.
- Chaque moment a sa chance d'être commenté et son délai. Pas de bavardage pendant une chasse ni juste après une réplique.
- La deuxième fois qu'on joue une mission, l'équipage trouve d'autres mots, et parfois s'en souvient.
- Moins bavard : `Talkativeness` dans Project Settings > Game > Crew Voices (0 = seulement l'important).

## Mise en place

Après compilation, `py setup_game.py` crée les répliques avec le reste (`Docs/MiseEnPlace/README.md`). Pour elles seules :
`py setup_game.py --only crew_voices_content`.

Les voix ont besoin du volume de la salle de commandes pour savoir que le joueur est dehors. Rien d'autre à poser dans les niveaux. Essayer : `voices.say Apex.Near`, `voices.say Agent.Dead Ilya`, `voices.status`, `voices.reset`.

## Changer ou ajouter une réplique

Les textes sont dans `Content/Python/crew_voices/lines_*.py`, la façon de les écrire en tête de `book.py`, les moments et les
personnages dans `table.py`. Une réplique qui dit « vous » au joueur est réservée à l'Officier : sa version « tu », pour les autres,
s'écrit dans `lines_tu.py` (le vérificateur la réclame). Ensuite `python3 Tools/CodeChecks/check_crew_voices.py`, puis dans Unreal
`py crew_voices_content.py --overwrite`. **Cela remplace les retouches faites à la main dans le livre.**

## Enregistrer des voix plus tard

`python3 Tools/Voices/make_script.py` fabrique dans `Docs/Voix/Textes` un texte par personnage, avec le jeu voulu et le nom de
fichier de chaque réplique. Importer les sons sous ces noms dans `/Game/30-Game_Settings/Data/Crew/Voices`, puis relancer
`py crew_voices_content.py --overwrite`. Changer une réplique change son nom de fichier : enregistrer quand le texte est
arrêté. Les répliques avec un nom ou un lieu variable restent en sous-titres.

## Retirer

Désactiver `CrewVoices` et ses quatre ponts (`CrewVoices*Bridge`) : les missions et le Dispatch reprennent leurs répliques
d'origine. Un pont peut aussi être retiré seul.
