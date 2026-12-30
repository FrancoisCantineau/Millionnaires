# Ce que le joueur voit à l'écran

Un affichage sobre : chaque élément apparaît quand il change, reste quelques secondes, puis s'efface. Seul ce
qui est urgent reste. Pas de chrono. Rien n'a encore été compilé ni vu en jeu.

Il n'y a rien à poser dans le niveau ni à modifier dans un Blueprint : tout est en C++ et démarre tout seul.

## Les éléments

| Élément | Nom | Où | Quand il apparaît | Plugin à désactiver pour le retirer |
|---|---|---|---|---|
| Santé | `Health` | bas gauche | à chaque coup ou soin ; reste sous 30 % | `PlayerHUDCombatBridge` |
| Coup reçu | `Hurt` | bords de l'écran | assombrissement bref, selon la force du coup | `PlayerHUDCombatBridge` |
| Faim | `Hunger` | bas gauche | en mangeant, à chaque palier ; reste sous 20 % | `PlayerHUDNeedsBridge` |
| Lampe | `Flashlight` | bas droite | en l'allumant, tous les quarts de batterie ; reste si elle faiblit | `PlayerHUDFlashlightBridge` |
| Visible, Bruit | `Exposure`, `Noise` | bas gauche | seulement accroupi ou caché, quand ils changent | `PlayerHUDStealthBridge` |
| Souffle retenu | `Breath` | sous le centre | tant qu'on retient son souffle | `PlayerHUDStealthBridge` |
| Objet à lancer | `Throwable` | bas droite | en en ramassant un ; sinon avec V | `PlayerHUDStealthBridge` |
| Arme tenue | `Weapon` | bas droite | en tirant, en changeant d'arme ; reste si elle est vide, enrayée ou cassée | `PlayerHUDWeaponsBridge` |
| Mission | `Objective` | haut gauche | nouvelle mission, étape finie, pièce trouvée, situation qui empire | `PlayerHUDMissionBridge` |
| Interaction | `Prompt` | sous le centre | quand on regarde un objet utilisable, avec la touche (ou le bouton de la manette, en image) | `PlayerHUDInteractionBridge` |
| Réparation | `Prompt` | sous le centre | pendant le travail, et tant qu'un point « tient » | `PlayerHUDRepairBridge` |
| Derniers messages radio | `Radio` | haut droite | seulement avec la touche V | `PlayerHUDDialogueBridge` |
| Conseils du tutoriel | `Notices` | haut centre | tant que le conseil est utile | `PlayerHUDOnboardingBridge` |
| Plus de place dans le sac | `Notices` | haut centre | quand un objet ramassé ne rentre pas, ou pas en entier | `PlayerHUDItemsBridge` |
| Arme trouvée mise dans le dos | `Notices` | haut centre | quand une autre est déjà en main | `PlayerHUDWeaponsBridge` |

Désactiver `PlayerHUD` et ses ponts retire tout : l'ancienne invite d'interaction revient, l'arme
retrouve sa ligne d'état.

**V** (ou croix directionnelle haut) montre tout pendant 5 secondes. Le HUD disparaît devant un terminal, avec le
curseur de la souris, pendant une perte de connaissance et quand la vue quitte le corps du joueur.

Le temps restant d'une mission reprend les mots du tableau de bord (« moins de 10 min », « ça tient »), parce que
le jeu n'a pas de chrono.

## Les sous-titres

Les survivants, les équipiers perdus et les scènes de vie à bord n'écrivaient qu'un texte de debug, invisible dans
le jeu final. Ils ont maintenant de vrais sous-titres, comme la radio : `SurvivorsDialogueBridge`,
`CrewRescueDialogueBridge`, `CrewMomentsDialogueBridge`. Au-delà de 18 mètres, on n'entend rien.

## Régler

- Pour le jeu : Project Settings > Game > **Player HUD** (touches, durées, couleurs, tailles, marges).
- Pour le joueur, gardé dans ses préférences : fonctions `SetHUDShown`, `SetElementMode`, `SetHUDScale`,
  `SetHUDOpacity`, `SetTextBackground` de `UPlayerHUDSubsystem`. Le menu pause les propose (Options > Sous-titres et
  informations), sauf le réglage élément par élément.
- Les mots français : `Config/DefaultGame.ini`, clés `HUD.*`.

## Console

| Commande | Effet |
|---|---|
| `hud.demo` | remplit tout avec des valeurs d'exemple, sans mission ni arme (relancer pour arrêter) |
| `hud.show 0` / `1` | tout cacher, tout remontrer |
| `hud.element Weapon never` | `auto`, `always` ou `never`, par élément |
| `hud.scale 1.3`, `hud.opacity 0.8`, `hud.plates 1` | taille, transparence, fond sombre sous les textes |
| `hud.hurt 0.3` | simule un coup |
| `hud.status` | qui alimente quoi, et pourquoi le HUD est caché |
| `hud.reset` | remet les préférences d'origine |

## Pas fait

- Le pistolet, la lampe et la santé ne se lisent pas sur les objets eux-mêmes (cadran, bracelet) : ce serait
  plus immersif, mais il faut des modèles.
