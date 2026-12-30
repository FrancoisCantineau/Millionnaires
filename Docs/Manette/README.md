# Jouer à la manette

Tout le jeu se joue à la manette : marcher, réparer, se battre, les terminaux, le Dispatch, l'établi, la carte, les menus.
Le jeu passe tout seul d'un appareil à l'autre : dès qu'un bouton ou un stick bouge, l'écran montre les boutons ; dès que la
souris ou le clavier sert, il montre les touches. Rien n'a encore été compilé ni joué.

Rien à poser dans le niveau, rien à modifier dans les Blueprints. Les boutons des armes, de la discrétion, du chalumeau, de la
carte et du « ramper » n'existent qu'une fois leurs scripts lancés (`py setup_game.py`). Il faut aussi relancer
`py apply_retouches.py` : il relie soigner, manger, changer de pile et ouvrir le sac.

## Les boutons

| Bouton | Seul | Avec LB tenu |
|---|---|---|
| Stick gauche | marcher | |
| Stick droit | regarder | |
| A | sauter, enjamber, se hisser | |
| B | s'accroupir | ramper |
| X | interagir | tourner la dynamo de la lampe |
| Y | arme suivante | ranger l'arme |
| RB | recharger | lâcher l'arme |
| RT | attaquer | lancer un objet |
| LT | retenir son souffle | chalumeau |
| Clic stick gauche | courir | |
| Clic stick droit | lampe | tamiser la lampe |
| Croix haut | revoir santé, arme et mission | |
| Croix bas | se soigner | |
| Croix gauche | changer la pile | |
| Croix droite | manger | |
| View | ouvrir le sac | |
| Menu | pause | |

C'est LB qui compte **au moment où l'on appuie** : on peut le lâcher ensuite. Courir et s'accroupir se font en un appui,
manette en main ; cela se change dans les options.

| Écran | Commandes |
|---|---|
| Menu pause | croix ou stick, A choisir, B retour |
| Terminal | croix, A ouvrir, B retour. Un mot de passe s'écrit sur une grille de lettres : A taper, X effacer. Y tape un code déjà trouvé |
| Fiche d'expédition du Dispatch | croix, A choisir ou donner, B retour |
| Caméras du Dispatch | LB, RB caméra ; LT zoom ; le stick gauche déplace le pointeur, A clique |
| Établi | haut, bas, A lancer, B partir |
| Épilogue | A page suivante ; croix, A choisir |
| Choix de la relève | haut, bas, A |
| Carte du vaisseau | croix tourner et zoomer, LT et RT zoomer, LB et RB changer de pont, Y tous les ponts, X cible suivante, A valider, B retour |
| Drone et engins | [Télépilotage](../Telepilotage/README.md) |

Sur un écran fait pour la souris qui ne connaît pas la manette, le stick gauche déplace le pointeur et A clique.

## Les options du joueur

Page « Souris et manette » : nom des boutons (Xbox ou PlayStation), vibrations, un seul appui pour courir et s'accroupir,
et comme avant la sensibilité et l'inversion du stick. Page « Touches » : chaque bouton se change ; LB est réservé.

**Manette PlayStation sous Windows** : Unreal ne la reconnaît pas d'office. Il faut passer par Steam (Steam Input) ou ajouter
un plugin de pilote. Le jeu ne devine pas la marque de la manette : le joueur choisit les noms dans les options.

## Désactiver

| Plugin | Sans lui |
|---|---|
| `GamepadSupport` | plus de boutons ajoutés, de vibrations ni de pointeur ; clavier et souris inchangés |
| `PauseMenuGamepadBridge` | les réglages de la manette quittent le menu, la manette marche toujours |
| `PlayerHUDConsumablesBridge` | plus de ligne « Rien pour se soigner » |

## Régler

Project Settings > Game > **Gamepad** : le bouton à tenir, chaque bouton (contexte, action, touche), vitesse et courbe du
regard, images des boutons, vibrations par événement, pointeur. Les images viennent du pack SuperInputPrompts, série 3D.
Un nouveau bouton : une ligne `+Buttons=` dans `Config/DefaultGame.ini`. Une action absente est ignorée sans erreur.

Un plugin qui écrit une touche à l'écran passe par `PlayerDevice` (GameplayCore) ; un écran qui lit la manette lui-même
appelle `PlayerDevice::SetScreenReadsGamepad`, sinon le pointeur vient par-dessus.

| Console | Effet |
|---|---|
| `pad.status` | appareil en main, boutons, actions absentes |
| `pad.style xbox` ou `ps` | nom des boutons |
| `pad.vibrate [force]` | essaie une vibration |
| `pad.use 0` ou `1` | fait croire que le joueur tient le clavier ou la manette |

## À vérifier en jeu

- La vitesse du regard : si la vue tourne deux fois et demie trop vite ou trop lentement, `Degrees Per Unit` vaut 1 au lieu de 2,5.
- Le sac : le bouton et la touche envoient bien l'ordre, mais **aucun écran de sac n'existe encore** pour l'afficher.
