# Accessibilité

Menu pause, Options, première page : **Accessibilité**. Rien n'a encore été compilé ni vu en jeu.
Rien à poser dans le niveau, aucun Blueprint ni aucun son à modifier. Tout est coupé au départ : le jeu ne change pas pour
qui n'y touche pas.

## Ce qu'on y règle

| Réglage | Effet |
|---|---|
| Corriger les couleurs | vert, rouge ou bleu mal perçu, avec la force de la correction. C'est le filtre du moteur, sur toute l'image |
| Réduire les flashs | lampes qui grésillent, foudre, gyrophares, voyants des réparations, automates en panne, lampe torche faible, vieux écrans |
| Secousses de la caméra | de 100 % à aucune : chocs, à-coups, ascenseurs |
| Écrire les sons à l'écran | non, dangers et alertes, ou tous ; avec leur taille et un exemple dans le menu |
| Maintenir ou appuyer une fois | au choix pour courir, s'accroupir, retenir son souffle, tourner la dynamo, chalumeau |
| | manette en main, courir et s'accroupir sont déjà en un appui : réglage à part, voir [Manette](../Manette/README.md) |

Déjà ailleurs dans les options, donc pas en double : taille et fond des sous-titres, taille et fond du HUD (page
« Sous-titres et informations », un lien y mène), balancement de la marche, champ de vision, touches. Cette page gagne une
ligne : **Signes à côté des alertes**, qui ajoute « ! » ou « !! » à ce que le HUD ne disait que par sa couleur.

## Les sons écrits

À gauche, à mi-hauteur : « ! Des pas », avec une flèche. Vers le haut, c'est devant ; vers le bas, derrière. « (au-dessus) »
et « (en dessous) » pour un autre pont. Pas de flèche pour ce qui vient de partout ou du joueur lui-même.

- **Danger** : signe « ! » en plus de la couleur. Il passe avant le reste s'il n'y a plus de place (6 lignes).
- Seul ce que le jeu fait entendre est écrit : un bruit trop loin n'apparaît pas.
- **Le texte ne trahit rien.** Un leurre de créature s'écrit « Un appel étouffé », un bruit d'ambiance « Des pas au-dessus ».
- Une créature figée ne fait pas de pas : sa ligne disparaît, comme le son.

La liste est dans `Config/DefaultGame.ini`, `[/Script/Accessibility.AccessibilitySettings]`. `Sound` est un identifiant de
`Content/Python/ship_sounds/table.py`, ou, pour les cris des créatures, le nom du fichier son sans son numéro (à changer ici si
les vrais sons portent d'autres noms). `Event` : un événement qui s'entend. Les mots sont les textes
`SoundCue.<Cue>`, en français et en anglais ([Localisation](../Localisation/README.md)). Un nouveau son important doit y avoir sa ligne.

## À savoir

- **Les flashs réduits ne sont pas une garantie médicale** : il en reste un peu, et une lampe dans un pack d'assets peut
  clignoter d'elle-même. À ne pas présenter comme « sans risque pour l'épilepsie ».
- Les lampes grésillent moins, donc une créature figée par la lumière l'est un peu plus longtemps : un petit avantage au joueur.
- La correction des couleurs touche aussi la fenêtre de l'éditeur pendant le Play. À vérifier : qu'elle agit bien sur l'image
  3D, et dans le jeu empaqueté.
- Courir s'arrête tout seul après une seconde sans bouger. Souffle, dynamo et chalumeau s'arrêtent comme d'habitude quand ils
  sont à bout ; l'appui suivant repart de zéro.
- Portes, klaxons, coups de feu et bruits de métal joués directement par leur plugin ne sont pas écrits, sauf l'interphone,
  les cloisons, les manivelles et les cris des créatures.

## Pour un nouveau système

- Une lumière qui clignote : `PlayerComfort::SoftenFlash(Valeur, ValeurStable)` ou `SoftenBlinkRate` (GameplayCore).
- Un son important joué directement par un plugin : `PlayerComfort::ReportSound(Acteur, Son)` et une ligne `SoundCues`.
- Une action à touche maintenue : une ligne `HoldActions`, et `ForwardedInput::NotifyHoldEnded` si elle s'arrête d'elle-même.
- Une secousse : rien à faire, si c'est un Camera Shake du moteur.

| Console | Effet |
|---|---|
| `access.status` | les réglages en cours |
| `access.cue Steps` | écrit ce son quelque part autour du joueur (option allumée) ; sans nom, la liste |

## Retirer

| Plugin désactivé | Ce qui disparaît |
|---|---|
| `Accessibility` et ses trois ponts | tout, sauf les signes du HUD |
| `AccessibilitySoundBridge` | les sons de `SoundReactions` ; restent ceux des événements |
| `AccessibilityIntercomBridge` | la sonnerie de l'interphone |
| `PauseMenuAccessibilityBridge` | la page du menu ; les choix déjà faits restent appliqués |
