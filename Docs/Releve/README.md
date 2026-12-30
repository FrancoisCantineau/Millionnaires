# Mourir en mission, passer la relève

Écrit sans compiler dans Unreal, jamais joué. Pas de game over : quelqu'un d'autre y va.

## Ce que vit le joueur

1. **Il tombe pendant une mission.** Écran noir : « MERIDIAN : L'Officier ne répond plus. Relève : Mara Okafor. »
2. **Il est Mara**, au point de relève. Même mission, même horloge : rien n'attend. Si Mara était
   blessée, elle part blessée (jamais sous 40 % de vie).
3. **Le corps est resté là-bas**, lampe allumée, avec ses affaires. La carte le montre.
4. **Interagir avec le corps** : le fouiller, puis le porter. On marche presque deux fois moins vite.
   La carte mène alors au lit le plus proche. Interagir de nouveau : le poser, ou l'allonger sur le lit.
5. **Sur un lit d'infirmerie, il est sauvé** : 20 % de vie, indisponible jusqu'à sa guérison (les
   médicaments du stock l'accélèrent). L'Officier devient alors un équipier comme les autres.
6. **Laissé là-bas**, il est porté disparu dans la zone où il est tombé. Une équipe du Dispatch qui le
   retrouve le ramène, et son corps disparaît du niveau (jamais sous les yeux du joueur).
7. **Plus personne, ou hors mission** : réveil à l'infirmerie, six heures plus tard.

**Tomber sur le chemin du retour, réparation finie.** La réparation tient, mais son relevé est resté sur le
corps : la relève va le chercher (s'approcher suffit), puis rentre, et la mission est réussie. L'objectif et la
carte y mènent. Jamais de blocage : si le corps a disparu, ou après 15 minutes de jeu, MERIDIAN s'en passe.
Pour revenir à la réussite immédiate : Project Settings > Game > Repair Log, décocher **Log Stays On Body**,
ou désactiver `PlayerRecoveryMissionBridge`.

Qui prend la relève : le joueur choisit parmi ceux qui peuvent partir (`CrewRelayChoice`, `Docs/Talents`). S'il ne reste qu'une personne, si
rien n'est choisi en 25 secondes ou sans ce plugin, c'est l'équipier le plus en forme (vie d'abord, calme ensuite).
Tomber en se servant d'un terminal ou de l'établi ferme leur écran (`ExitOnEvents`, `CloseOnEvents`).

## À faire dans l'éditeur

| Quoi | Où |
|---|---|
| `py dispatch_content.py` | crée `DA_Crew_Officer`, la fiche de l'Officier |
| `py player_recovery_setup.py` | rend `BP_MillionnairePlayerBase` mortel (il n'avait ni fiche de santé ni gestion de la mort), ajoute ses composants |
| `Recovery Point`, Accepts Bodies coché | sur chaque lit d'infirmerie |
| `Crew Relay Start` | à la porte de la salle de commandes |

Un équipier peut avoir son propre personnage : `Playable Pawn Class` de sa fiche. Vide, il reprend celui
du joueur.

## Où est quoi

| Morceau | Plugin |
|---|---|
| Relève, corps, portage, réveil | `PlayerRecovery` |
| La mort déclenche la relève, vie de départ | `RecoveryCombat` |
| Équipage du Dispatch, disparu, soins | `DispatchPlayerRecovery` |
| Porter et poser avec la touche d'interaction | `PlayerRecoveryInteractionBridge` |
| Choix de la relève | `CrewRelayChoice` |
| Fouiller | `LootSystem` (Lootable Body) |
| Carte | `DeckMapPlayerRecoveryBridge` |
| Relevé de réparation à récupérer | `PlayerRecoveryMissionBridge` |
| Sous-titres | `PlayerRecoveryDialogueBridge` |
| Sauvegarde des corps et de l'équipier joué | `PlayerRecoverySaveBridge` |
| Sauvegarde des inventaires | `InventorySaveBridge` |

Désactiver un de ces plugins retire son morceau et rien d'autre.

## Limites connues

- Les armes tenues en main ne passent pas par l'inventaire : elles sont fouillées et sauvegardées par `WeaponSystem` et
  `WeaponSaveBridge` (`Docs/Armes`). Ramener un corps sans l'avoir fouillé fait perdre ses armes comme ses poches.
- Le nouvel équipier part avec l'équipement de départ du Blueprint du joueur, à chaque relève.
- Sauvegarder en portant un corps : au chargement, il est posé aux pieds du joueur.
- Pas de corps visible sur l'épaule, pas de voix.
- Des paris à régler en jouant : 6 h perdues au réveil, vitesse 55 % en portant, 20 % de vie au retour.
