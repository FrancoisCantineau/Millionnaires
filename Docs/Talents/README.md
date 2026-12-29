# Chaque membre d'équipage est différent

Un métier, un talent, un point faible, de l'expérience, des blessures et des affinités. Le choix de qui envoyer, et de qui
incarner après une mort, change ce qui se passe. **Pas encore compilé, jamais joué.**

## Les sept fiches

| Qui | Métier | Talent | Point faible |
|---|---|---|---|
| Mara | Mécanicienne : répare un tiers plus vite | Fille des machines : zones industrielles, +8 % de chances, plus calme | Doigts gelés : dans le froid, -12 % et répare lentement |
| Ilya | Agent de sécurité : vise mieux, recharge plus vite, encaisse | Sang-froid : zones infestées, +10 %, deux fois plus calme | Vieille blessure : trajets plus longs, porte un peu moins |
| Sofia | Infirmière : ses soins rendent moitié plus, les autres sont moins blessés avec elle | Ne laisse personne : missions de secours, +6 % | Peur du noir : -12 %, stress, vise mal |
| Théo | Commis de cuisine : porte 30 % de plus | Connaît les réserves : ravitaillement, +6 %, trajets plus courts | Claustrophobe : endroits exigus ou scellés, -14 %, stress |
| Nadia | Pilote : trajets plus courts, vise un peu mieux | Électronique de bord : réparations et zones industrielles, +6 % | Ne supporte plus d'être seule : -12 % sans équipier |
| Bram | Steward : ceux qui partent avec lui stressent moins | Connaît chaque suite : zones passagers et équipage, +8 % | Froussard : noir ou créatures, -14 %, plus de blessures |
| L'Officier | Officier de quart : un peu de tout, +2 % | Meneur d'équipe : +4 % à plusieurs, les autres travaillent plus vite | Des années au bureau : porte moins |

**Affinités au départ** (elles suivent leurs répliques) : Mara et Théo, Ilya et Sofia, Nadia et Bram s'entendent bien, Sofia et
Théo un peu. Ilya et Théo, Mara et Nadia sont en froid. Deux amis dans une équipe ajoutent jusqu'à 8 % de chances, deux
personnes en froid en retirent autant. Réussir ensemble rapproche, échouer ensemble éloigne.

Ces caractères et ces affinités sont une proposition, à juger et à changer dans `Content/Python/crew_talents_content.py`.

## Ce que ça change

| | Mission déléguée (Dispatch) | À pied, quand on incarne la personne |
|---|---|---|
| Travail | durée du travail sur place | durée des réparations |
| Trajet | durée de l'aller et du retour | rien (la vitesse de marche ne change pas) |
| Charge | ce que l'équipe rapporte | places dans l'inventaire, vitesse en portant un corps |
| Visée, rechargement | rien | dispersion et temps de rechargement |
| Soins | rien | ce que rend une trousse ou une injection |
| Dégâts, stress | blessures et stress reçus | dégâts reçus |
| Peur | chances, stress | un mot à l'écran en entrant dans la zone, puis ses effets |

À pied, la fatigue et le stress de la fiche ralentissent aussi un peu (jusqu'à 20 % et 15 %).

- **Expérience** : une mission donne 1 point (0,7 à moitié réussie, 0,4 ratée), un point de réparation fait à la main 0,35.
  Un niveau tous les 8 points, cinq niveaux. Chaque niveau renforce métier et talent de 10 % et allège les points faibles d'autant.
- **Blessures** : perdre 40 % de vie dans une mission laisse un bras, une jambe ou une commotion pour un jour et demi à deux.
  Quelqu'un ramené sur un lit d'infirmerie en garde une aussi.
- **Pertes** : quand quelqu'un disparaît, ses amis stressent plus que les autres.

## Où ça se voit

- **Fiche d'expédition** : sous l'équipe, le métier, le niveau et la fatigue de la personne sous le curseur, puis ce qui compte pour cette
  mission (`+ FILLE DES MACHINES  - PEUR DU NOIR`). Les mêmes noms apparaissent dans le détail des chances. À droite (matériel) : sa fiche entière.
- **Rapport d'équipage** du terminal : une ligne de plus par personne.
- **Après une mort en mission** : l'écran « Qui prend la relève ? » montre chacun, son état et ses points forts et faibles. Le temps
  continue. Sans réponse en 25 secondes, la personne la plus en forme part, comme avant.
- **À l'écran** : qui on est en prenant la relève, et une peur quand elle se réveille.

## Mettre en place

`py crew_talents_content.py` (déjà dans `setup_game.py`) crée `DA_CrewTalents`. Rien à poser dans le niveau.
Après un changement dans les tables : `py crew_talents_content.py --overwrite`.

Console : `crew.talents [Id]` (niveau, talents, blessures ; sans Id, la personne incarnée), `crew.xp <Id> <points>`, `crew.hurt <Id>`.

## Où est quoi

| Morceau | Plugin |
|---|---|
| Fiches, expérience, blessures, affinités, sauvegarde | `CrewTalents` |
| Chances, durées, charge, blessures du Dispatch, expérience des missions | `CrewTalentsDispatchBridge` |
| Savoir qui le joueur incarne, porter un corps, lien créé par un sauvetage | `CrewTalentsPlayerRecoveryBridge` |
| Lieu où se trouve le joueur (froid, noir, exigu...) | `CrewTalentsZoneBridge` |
| Vitesse de réparation | `CrewTalentsRepairBridge` |
| Visée et rechargement | `CrewTalentsWeaponsBridge` |
| Dégâts et soins | `CrewTalentsCombatBridge` |
| Places dans l'inventaire | `CrewTalentsInventoryBridge` |
| Messages à l'écran | `PlayerHUDCrewTalentsBridge` |
| Choix de la relève | `CrewRelayChoice` |

Désactiver un pont retire son morceau et rien d'autre. Sans `CrewTalents` ni ses ponts, tout le monde redevient pareil.

## Limites

- La vitesse de marche ne dépend pas de la personne : le corps du joueur ne doit pas changer de réflexes d'une relève à l'autre.
- « Seul » et « à plusieurs » ne comptent que dans les missions déléguées.
- Deux mesures viennent d'une simulation, pas de vraies parties : voir `Docs/Equilibrage`.
- Les anciens traits du Dispatch (`Dispatch.Trait.*`) restent : ils décident des événements, comme la panique de Théo dans un conduit.
