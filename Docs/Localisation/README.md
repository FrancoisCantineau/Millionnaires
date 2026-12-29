# Langues du jeu : français et anglais

Tout ce que le joueur peut lire existe en français et en anglais : HUD, sous-titres, répliques de l'équipage, terminaux, tableau
de bord, missions, tutoriel, histoire, menus, objets, carte. **Rien n'a été compilé ni vu à l'écran.** L'anglais est une première
traduction faite par Claude : elle n'a pas été relue par un anglophone.

Le joueur choisit dans Options > Langue. Au premier lancement, le jeu empaqueté prend la langue du système si elle existe,
sinon le français. Le choix est gardé dans ses préférences, pas dans la partie.

## Où sont les mots

| Quoi | Le français | L'anglais |
|---|---|---|
| Contenu : missions, équipage, objets, tutoriel, histoire, répliques | dans les scripts `Content/Python` (rien n'a changé pour écrire) | `Content/Texts/en/*.csv` |
| Interface : HUD, menus, messages, écrans | `Config/DefaultGame.ini`, `GameTextSettings` | `Content/Texts/en/interface.csv` |
| Noms des salles et des ponts | `Docs/ShipMap/ship-plan.json` | `Content/Texts/en/map.csv` |
| Quelques mots des anciens écrans faits à la main, écrits en anglais | `Content/Texts/fr/widgets.csv` | dans le widget |

`Content/Texts/Game.csv` est la table des mots du contenu. Un outil l'écrit : ne pas la modifier à la main.

Les fichiers de traduction ont une ligne par texte : `Source` (le français), `Translation`, `Where` (le script d'où il vient).
Seule la colonne `Translation` se modifie. `\n` est un retour à la ligne. Ce qui est entre accolades (`{Key}`, `{0}`) se garde tel quel.

## Changer ou ajouter un texte

1. L'écrire en français à sa place habituelle. Dans un script : `game_text.text("Fouiller la caisse")`, jamais `unreal.Text(...)`.
   Dans le C++ : `GameText::Get(TEXT("Cle"), LOCTEXT(...))` en anglais, et le français dans `DefaultGame.ini`.
2. `python3 Tools/Localization/update_texts.py` : la nouvelle ligne arrive, sans traduction (ou avec l'anglais du C++).
3. Remplir `Translation`.
4. `python3 Tools/CodeChecks/check_texts.py` : dit ce qui manque.
5. Relancer le script du contenu avec `--overwrite`, comme avant.

Changer un seul mot d'un texte en fait un nouveau texte : sa traduction est à refaire. C'est voulu, pour qu'une vieille traduction ne
reste jamais sur une phrase qui dit autre chose.

Deux sens pour les mêmes mots français : `game_text.text("Livre", context="poids")`.

## Ajouter une langue

1. Créer le dossier `Content/Texts/de`, puis lancer `update_texts.py` : il le remplit de lignes à traduire.
   `update_texts.py --missing de` les donne en une fois, `--fill de fichier.json` les remet.
2. Dans `DefaultGame.ini` : `+CulturesToStage=de`, et une ligne `Languages` dans la section du menu pause.
3. Vérifier que les polices ont les caractères. `EFIGS` (anglais, français, italien, allemand, espagnol) ne couvre pas le russe
   ou le japonais : changer `InternationalizationPreset`.

## La première fois

Les contenus déjà créés dans l'éditeur gardent leur texte français, sans lien avec la table. Après la compilation :
`py setup_game.py --overwrite --force`. Attention, cette commande perd les réglages faits à la main dans ces contenus. S'il n'y en a pas encore eu,
elle ne coûte rien. La carte du vaisseau est refaite en même temps.

## Dans l'éditeur

- Pendant Play, Options > Langue traduit les textes du jeu sans traduire l'éditeur. Tout revient en français à l'arrêt.
- `loc.status` : la langue et le nombre de traductions lues. `loc.reload` : relit les fichiers après une correction, sans redémarrer.
- `text.list` : les textes de l'interface.

## Ce qui reste comme avant

- Les textes tapés à la main dans le niveau (Repair Prompt d'un `Repair Point`, nom d'une porte) sont en français dans les deux
  langues. Pour les traduire : dans le champ du texte, menu déroulant de droite, choisir la table `Game` et la clé.
  Si le texte n'y est pas, l'ajouter au contenu d'un script.
- Certains textes déjà à l'écran ne changent qu'à leur prochain affichage : journal, sous-titre en cours. Une ligne écrite dans une partie
  sauvegardée peut rester dans la langue où elle a été écrite.
- Les mots de passe sont les mêmes dans les deux langues, et leurs indices marchent dans les deux.
- Les sons n'ont pas de paroles pour l'instant : rien à doubler.
- La galerie de test et les messages de console ne sont pas traduits.

## Choix de traduction, à juger

- La Veilleuse devient « The Nightlight ». Les noms propres ne changent pas (Le Zénith, la Pétrel, MERIDIAN).
- « Vous » et « tu » donnent tous deux « you » : la distance passe par le ton. MERIDIAN parle sans contraction, l'équipage avec.
- Le jour 214 s'écrit « D+214 ». Orthographe américaine.
- L'Officier reste sans genre en anglais.

## Retirer l'anglais

Désactiver le plugin `GameLocalization` et enlever la ligne `en` de `Languages` dans `DefaultGame.ini`. Le jeu reste entier, en français.
Sans enlever la ligne, choisir « English » afficherait du français.
