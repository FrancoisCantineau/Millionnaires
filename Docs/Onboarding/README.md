# Le tutoriel : apprendre en jouant

Aucune fenêtre, aucun écran d'aide. MERIDIAN et l'équipage guident le joueur, chaque chose au moment où elle sert, et
seulement s'il ne trouve pas tout seul. **Rien n'est compilé ni joué** : les durées viennent d'une simulation.

## La première demi-heure : « Premier quart »

Le pitch, une fois en entier. Les minutes sont celles d'un joueur simulé qui suit les conseils.

| Minute | Temps | Ce qui se passe | Attend au plus |
|---|---|---|---|
| 0:00 | Réveil | « Officier ? Ici MERIDIAN. Vous avez perdu connaissance quatre heures. » | 40 s |
| 0:12 | Le noir | La salle de commandes s'éteint 45 secondes : la lampe. | 60 s |
| 0:23 | Le premier appel | Mara appelle : la sous-station B va lâcher. Elle dit « vous », et on peut l'interroger. | 90 s |
| 0:58 | Le tableau de bord | Elle lâche. Le terminal clignote : la panne y est. | 2 min |
| 1:13 | La sous-station B | Il faut quelqu'un sur place. | 10 min |
| 1:34 | Sur le terrain | Rien d'imposé. Fouille, armes, créatures, réparation : chaque conseil vient quand la chose arrive. | la mission |
| 8:45 | Le retour | L'équipage parle, MERIDIAN lui laisse la place. | 1 min |
| 9:20 | Envoyer l'équipage | Les vivres baissent : première expédition, sur le terminal. | 4 min |
| 10:00 | Y aller, ou envoyer | La deuxième panne arrive d'elle-même. Cette fois, il y a deux façons de la régler. | 15 min |

Ensuite MERIDIAN se tait, sauf quand quelque chose de nouveau arrive.

**Rien ne bloque.** Chaque temps cesse d'attendre au bout de sa durée. Partir plus tôt, ne pas décrocher, rater la
mission, mourir et passer la relève : le scénario suit. Un joueur qui ne touche à rien a quand même la panne au tableau
au bout de 2 min 20. Un plugin désactivé ou un interphone pas encore posé : ce morceau est sauté.

## Comment une leçon vient

1. **Rien**, si le joueur fait le geste tout seul : il n'en entendra jamais parler.
2. **Une voix**, à la radio.
3. **Un voyant** qui clignote sur la bonne console.
4. **Une ligne discrète** dans le HUD, avec la vraie touche du joueur, clavier ou manette.

Et elle sait se taire :
- pendant une attaque, une poursuite ou une frayeur, et 8 secondes après ;
- loin de la salle de commandes, pour tout ce qui se fait au terminal ou à l'établi : elle attend le retour ;
- près de la Veilleuse, plus aucun conseil d'allumer la lampe. Un seul reste : l'éteindre ;
- 20 secondes au moins entre deux leçons qui viennent d'elles-mêmes ;
- quand l'équipage commente déjà (raccourcis, nids, Veilleuse) : MERIDIAN n'ajoute rien, ou plus tard.

## Tout peut être coupé

Options, page « Sous-titres et informations » :
- **Aide de MERIDIAN** : voix et textes, voix seule, aucune. Le choix suit le joueur, pas la partie.
- **Passer l'introduction** : la première panne et la première expédition arrivent tout de suite.
- **Réentendre les conseils** : tout sera expliqué de nouveau, chaque chose à son moment.

Sur « Aucune », les événements du scénario (coupure, appel de Mara, panne) ont quand même lieu : c'est le jeu, pas une aide.

## Les consignes

Ce que MERIDIAN a expliqué reste au terminal de la salle de commandes, page **Consignes**. On n'y voit que ce qu'on a déjà rencontré.

| Leçon | Ce que dit la page |
|---|---|
| Marcher | Pas de page : on ne le dit que si le joueur ne bouge pas. |
| La lampe | Lampe : {Key}. Elle éclaire, elle tient certaines choses à distance, et elle use ses piles. Dans une salle éclairée, éteignez-la. |
| L'interphone | La console d'interphone clignote quand quelqu'un appelle d'une salle du vaisseau. Le bouton vert décroche. |
| Poser une question | On peut questionner qui appelle. Une voix, ça se copie. Un souvenir, beaucoup moins. |
| Le tableau de bord | Le terminal montre ce qui lâche, où, et depuis combien de temps. Rien n'attend : une panne laissée là s'aggrave. |
| La carte du vaisseau | L'écran de la carte montre le vaisseau pont par pont : pannes en rouge, équipes, raccourcis, et la route de la mission en cours. |
| Partir réparer | Une panne grave se répare sur place. L'horloge du vaisseau tourne pendant le trajet. On peut rentrer sans avoir réparé. |
| Se vérifier | Ce qui compte apparaît quand ça change, puis s'efface. Tout revoir, vie, piles, munitions et objectif : {HudKey}. |
| Fouiller | Casiers, armoires et corps cachent piles, vivres, pièces et codes. Une salle fouillée le reste. |
| Ce qu'on porte | Sac : {Key}. On y utilise, on y équipe, on y pose. La place est comptée. Ce qui nourrit ou arme l'équipage se dépose au terminal. |
| Les codes | Un code s'apprend : documents, équipage, interphone, poches des morts. Forcer une porte s'entend de loin. |
| Passer en dessous | S'accroupir : {Key}. Pour les gaines et les conduites, et pour qu'on vous entende moins. |
| Les échelles | Les échelles et les puits relient les ponts quand les ascenseurs sont morts. |
| Réparer | Une réparation prend du temps et s'entend. On peut lâcher, se cacher, reprendre : le travail fait est gardé. Sans pièces, on bricole parfois. |
| Rentrer | Une réparation compte une fois de retour en salle de commandes. C'est là que la prime tombe et que l'équipage vous attend. |
| Courir | Courir : {Key}. Ça fatigue, et ça s'entend. |
| Sauvegarder | Sauvegarder, changer les touches ou couper ces conseils : {MenuKey}. Une panne en cours ne vous attendra pas pour autant. |
| Envoyer l'équipage | Page « Équipage et expéditions » : ouvrir une fiche, choisir qui part et avec quoi. Les réserves baissent chaque jour. Ceux qui partent risquent leur peau. |
| Y aller, ou envoyer | Chaque panne se règle de deux façons : y aller soi-même, ou envoyer une équipe. Deux pannes à la fois, et il faut choisir. |
| Les comptes rendus | Une équipe rentrée laisse un compte rendu au terminal : ce qu'elle rapporte, et dans quel état elle est. |
| Les réserves | Ce que vous rapportez ne nourrit et n'arme l'équipage qu'une fois déposé : terminal, Équipage et expéditions, Déposer. |
| Les rations | Page « Vivres et serres » : rations pleines, réduites ou de survie. Moins manger fait durer, et use le moral et les gestes. |
| La serre | La serre est à l'arrêt, pas morte. Relancée, elle nourrit le bord. Il lui faut du courant, de l'eau et de l'engrais. |
| Le moral | Un repas partagé, un disque, un souvenir rendu : le moral se soigne aussi, et une équipe qui va bien revient plus souvent. |
| L'établi | L'établi change la ferraille en lampe qui dure, en chargeur plus gros, en arme qui tire encore. Une arme de trop s'y démonte. |
| Le dossier de bord | Ce qu'on trouve s'écrit au dossier de bord. Deux fragments qui se répondent, et l'on comprend quelque chose. |
| Ceux que la lumière fige | Certains se figent tant que la lumière les touche. Reculez sans les quitter des yeux. La lampe, elle, se vide. |
| Celui qui se cache | L'un d'eux se cache quand on le regarde, et revient dans l'ombre, derrière. Dos au mur. |
| Celui qui écoute | Un autre n'a pas d'yeux et chasse au bruit. Accroupi, on passe. Immobile aussi. Un objet lancé ailleurs, {Key}, l'attire. |
| Se cacher | Casier, dessous de lit : {Key} pour entrer et sortir. Ce qui vous a vu entrer ouvrira. Le reste écoute devant la porte. |
| Retenir son souffle | Caché, on vous entend encore respirer. Retenir son souffle : {Key} maintenue. Neuf secondes au mieux, moins après une course. |
| Quand les lampes brillent trop | Des lampes qui montent toutes seules annoncent quelque chose qui suit la lumière. Éteignez, attendez dans le noir. Une zone sans courant abrite. |
| Les nids | Un nid grossit, essaime et mange les réserves. Feu, explosif ou lumière tenue dessus en viennent à bout. Une équipe aussi. |
| Ce qui pousse | Le vaisseau est envahi zone après zone. La lame coupe, mais ça repousse. Le chalumeau, {Key} maintenue, tient plus longtemps. |
| Les piles | Changer la pile : {Key}. Une lampe qui faiblit prévient avant de s'éteindre. |
| La dynamo | Sans piles, la lampe a une dynamo : {Key} maintenue. Elle rend peu de charge, et son cliquet s'entend. |
| Se soigner | Se soigner : {Key}, avec ce qu'on a sur soi. Une blessure ne se referme pas toute seule. |
| Manger | Manger : {Key}. La faim affaiblit, et un ventre qui gronde s'entend. |
| Prendre la relève | Qui tombe en mission est remplacé. Le corps garde ses affaires : on le fouille, on le porte. Un lit d'infirmerie peut encore le sauver. |
| Les armes | Une arme trouvée est déjà usée et presque vide. Deux au plus sur soi. Attaquer : {Key}. Tout ce qui vit autour l'entendra. |
| Recharger | Recharger, ou débloquer une arme enrayée : {Key}. |
| Une arme enrayée | Pas de page : la touche seulement, sur le moment. |
| Une arme fatiguée | Une arme usée disperse et s'enraye, puis casse. L'établi la rafistole, un peu moins bien à chaque fois. |
| Les raccourcis | Une porte barrée, une échelle repliée, un conduit encombré : ouverts une fois, ils le restent. La carte et le terminal disent comment. |
| Les cloisons | Une alerte scelle les cloisons. La manivelle de secours les rouvre, et s'entend de loin. |
| Sans gravité | Sans gravité, on flotte. Se pousser contre une paroi : {Key}. Quand elle revient, elle revient d'un coup. |
| Les survivants | Des passagers barricadés marchandent, contre de l'argent ou des informations. Ils mentent parfois. |
| Ce n'est pas un accident | Certaines pannes sont des sabotages. Les indices disent des choses de leur auteur, à reporter au tableau d'enquête. |

## Mise en place (après compilation)

1. `py setup_game.py`. Si le tutoriel ou le terminal existaient déjà : `py setup_game.py --overwrite --only onboarding_setup missions_content`.
   Les retouches faites à la main sur ces assets sont perdues.
2. Rien d'autre n'est obligatoire. Pour que les bonnes choses clignotent, poser à la main un composant **Onboarding Anchor** et une
   petite lampe avec le Component Tag `OnboardingHighlight` sur :

| Objet | Anchor Tag |
|---|---|
| Terminal de la salle de commandes | `Onboarding.Anchor.Console.Main` |
| Console d'interphone | `Onboarding.Anchor.Console.Intercom` |
| Écran de la carte | `Onboarding.Anchor.Screen.Map` |
| Établi | `Onboarding.Anchor.Workbench` |
| Table du mess | `Onboarding.Anchor.Mess` |
| Premier casier du trajet | `Onboarding.Anchor.Locker.First` |

3. Trois leçons ont besoin d'un **Onboarding Volume** : devant le premier casier (`Onboarding.Area.Locker.First`), avant le premier
   passage bas (`Onboarding.Area.LowPassage`), avant la première échelle (`Onboarding.Area.Ladder`).

Le signal `CoupureSalleDeCommandes` coupe la salle, `PremiereMission` met la sous-station B en panne, `PremieresOffres` ajoute
une expédition de vivres. Réglages dans `Config/DefaultGame.ini`.

## Changer un texte, un délai, une leçon

Tout est dans `Content/Python/first_shift` : `lessons.py`, `scenario.py`, et le vocabulaire dans `words.py`. Puis :

```
python3 Tools/CodeChecks/check_onboarding.py       # étiquettes, touches, longueurs, et sept joueurs simulés
python3 Tools/Onboarding/walkthrough.py suit       # ce qu'entend un joueur, à la seconde
py onboarding_setup.py --overwrite                 # dans Unreal
```

Console : `onboarding.list`, `onboarding.open <Leçon>`, `onboarding.next`, `onboarding.skip`, `onboarding.reset`, `onboarding.mode full|diegetic|off`.

## Où est quoi

| Morceau | Plugin |
|---|---|
| Leçons, scénario, moment à éviter, sauvegarde | `Onboarding` |
| Options et touche du menu | `PauseMenuOnboardingBridge` |
| Page Consignes | `TerminalsOnboardingBridge` |
| Se soigner quand on est blessé | `OnboardingCombatBridge` |
| Lignes à l'écran, noms des touches, touche du HUD | `PlayerHUDOnboardingBridge` |
| Radio, interphone, carte, noir | `OnboardingDialogueBridge`, `OnboardingIntercomBridge`, `OnboardingDeckMapBridge`, `OnboardingLightSenseBridge` |
| Pannes et expédition du scénario | `OnboardingShipBridge`, `OnboardingDispatchBridge` |

Désactiver un pont retire son morceau. Désactiver `Onboarding` et ses ponts retire le tutoriel, et le jeu tourne pareil.

## À juger en jeu

- Les délais et le ton des répliques : ce sont des choix de rédaction, à écouter.
- MERIDIAN et l'équipage passent par la même radio, qui met les répliques en file. La première minute reste la plus bavarde.
- L'interphone est décrit par son « bouton vert » : à adapter à la console posée.
- La serre et le chalumeau sont expliqués même si le niveau n'en contient pas encore.
- MERIDIAN guide le joueur et fait partie des suspects du sabotage. Une voix fiable qui se met à mentir est possible un jour, pas prévue ici.
