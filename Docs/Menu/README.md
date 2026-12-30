# Menu pause et options

**Échap** (ou Start) met le jeu en pause : Reprendre, Sauvegarder, Charger, Options, Quitter. Souris, clavier ou manette.
Rien n'a encore été compilé ni vu en jeu.

Il n'y a rien à poser dans le niveau ni à modifier dans un Blueprint. Dans l'éditeur, Échap arrête le Play : utiliser **F10**.

## Ce qu'on y règle

| Page | Réglages | Plugin à désactiver pour la retirer |
|---|---|---|
| Accessibilité | couleurs, flashs, secousses, sons écrits, appuyer une fois au lieu de maintenir : [Accessibilité](../Accessibilite/README.md) | `PauseMenuAccessibilityBridge` |
| Souris et manette | sensibilité, inversion haut/bas, séparément pour la souris et le stick | `PauseMenu` |
| | manette : nom des boutons, vibrations, courir et s'accroupir en un appui : [Manette](../Manette/README.md) | `PauseMenuGamepadBridge` |
| Touches | toutes les touches de `IMC_Default`, clavier et manette ; une touche déjà prise est échangée | `PauseMenu` |
| Affichage | champ de vision (70 à 110°), luminosité, fenêtre, résolution, synchronisation, limite d'images | `PauseMenu` |
| | balancement de la caméra | `PauseMenuCameraFeelBridge` |
| Qualité graphique | tout d'un coup ou élément par élément, résolution de rendu | `PauseMenu` |
| Son | volume général, bruits et ambiance, voix | `PauseMenu` |
| Sous-titres et informations | sous-titres : affichés, taille, fond, avec un exemple à l'écran | `PauseMenuDialogueBridge` |
| | HUD : affiché, taille, opacité, fond, signes à côté des alertes | `PauseMenuPlayerHUDBridge` |
| | aide de MERIDIAN (voix et textes, voix seule, aucune), passer l'introduction, réentendre les conseils | `PauseMenuOnboardingBridge` |
| Langue | français, anglais | `PauseMenu` |

Sauvegarder et Charger viennent de `PauseMenuShipWorldBridge`. Désactiver `PauseMenu` et ses sept ponts retire tout.

Chaque page a sa ligne « Revenir aux réglages d'origine ». Les choix sont gardés dans `GameUserSettings.ini` : ils suivent le
joueur, pas la partie.

## Comment ça se comporte

- La pause arrête vraiment le vaisseau : horloge, incidents, créatures. C'est la seule façon d'arrêter le temps.
- Un terminal, l'établi ou le sac gardent Échap pour eux : le premier appui les ferme, le suivant ouvre le menu.
- Fermer le menu rend la souris et le clavier à ce qui les avait avant.
- Charger demande confirmation. Quitter propose de sauvegarder d'abord, si le moment le permet.
- Une nouvelle résolution revient toute seule en arrière au bout de 15 secondes si on ne la garde pas.
- Le champ de vision, la luminosité et la qualité se voient tout de suite, à droite du menu.

## À savoir

- **Qualité basse et moyenne** : à ces niveaux, Unreal coupe d'habitude Lumen (les rebonds de la lumière). Comme aucune
  lumière du vaisseau n'est précalculée, les salles pourraient devenir bien plus noires. À regarder avant de les laisser.
- **Voix** : aucun son n'utilise encore `SC_Voices`. Le curseur ne fera rien d'audible avant les premières voix, et il
  n'apparaît pas dans le jeu empaqueté tant qu'aucun son ne s'en sert.
- **Langue** : au premier lancement, celle du système si le jeu la parle. Tout le jeu est traduit : voir
  [Localisation](../Localisation/README.md), y compris pour retirer l'anglais.
- Les touches des machines télépilotées (drone, voiturette) et celles des terminaux ne sont pas dans la liste.
- Dans l'éditeur, changer la qualité change aussi celle de la fenêtre de l'éditeur.

## Régler

Project Settings > Game > **Pause Menu** : touches d'ouverture, actions de regard, contextes dont les touches se changent,
limites du champ de vision, classes de sons de chaque volume, langues. Les mots français sont dans `Config/DefaultGame.ini`,
clés `PauseMenu.*`. Une nouvelle action se nomme avec `PauseMenu.Key.<nom de l'action>`, sinon son nom technique s'affiche.

| Console | Effet |
|---|---|
| `menu.open`, `menu.close` | ouvre, ferme |
| `menu.options` | les options seules, comme le ferait un écran titre |
| `menu.status` | les réglages en cours et la liste des touches |
| `menu.reset` | tout revient aux réglages d'origine |

## Ajouter une option

Un pont s'abonne à `UPauseMenuSubsystem::OnGatherOptions` et ajoute ses lignes (`AddToggle`, `AddSlider`, `AddChoice`) à une
page existante ou nouvelle. `PauseMenuCameraFeelBridge` est le plus court exemple.
Un écran titre n'a qu'à appeler `UPauseMenuSubsystem::OpenOptions`.
