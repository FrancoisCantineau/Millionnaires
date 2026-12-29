# Nourrir le vaisseau

L'équipage mange tous les jours, les réserves baissent, le frais pourrit. Trois façons de tenir : aller chercher
plus loin, rationner, ou remettre la serre en route. Chacune coûte autre chose que de la nourriture.

**Rien n'est compilé ni joué.** Les chiffres viennent de parties simulées (`Docs/Equilibrage`).

## Ce que vit le joueur

### La serre
- Elle est **à l'arrêt** au début de la partie : pompes et rampes éteintes, réservoir presque vide.
- Au pupitre, **20 secondes** pour la relancer, et les pompes s'entendent : les créatures aussi. Sans courant dans la
  zone, rien ne démarre.
- **Six bacs.** Une récolte met de 32 à 62 h de jeu (40 min à 1 h 20 en vrai). Mûre, elle attend, puis elle meurt.
- Ce qui l'arrête :

| Problème | Effet | Remède |
|---|---|---|
| Coupure de courant | Plus de lumière ni de pompes : plants morts en 40 h de jeu, ou en 18 h une fois à sec | Rétablir le courant |
| Fuite, panne d'eau | Le réservoir se vide en 16 h | Réparer la fuite |
| Plus d'engrais | Trois fois plus lent | Verser du compost au pupitre |
| Végétation organique | Ralentit, puis rend malade et tue au-dessus de 50 % | Arracher, brûler, entretenir |
| Feu, brèche de coque | Abîme les bacs d'un coup | Aucun : replanter |

- **Trois cultures**, choisies au pupitre ou sur le terminal : salades (rapides, 3 rations par bac), pommes de terre
  (4 rations, se gardent cinq jours sur pied), soja (6 rations, lent, vide l'engrais).
- L'équipage peut tout faire à la place du joueur : **Relancer**, **Entretenir** et **Récolter la serre** arrivent dans
  le Dispatch quand il y a de quoi faire. L'entretien emporte le compost des réserves.

### Les réserves
- Le frais tient au froid. Une coupure dans la chambre froide, et il en part **12 % par jour**. Pareil pour ce
  qui traîne encore dans les autres zones.
- L'avarié n'est pas perdu : la moitié devient du **compost**, qui nourrit la serre.
- **Rations** au choix sur le terminal : pleines, réduites (60 %), de survie (30 %).

### La faim
- **Équipage** : en dessous d'une ration pleine, la faim monte chaque jour. Affamés, ils stressent et ratent plus souvent
  (jusqu'à -20 % de réussite). Un jour de rations pleines en efface plus qu'un jour sans manger n'en ajoute. Le frais remonte un peu le moral.
- **Joueur** : la faim ne change pas, mais affamé, **son ventre gronde** de temps en temps, et les créatures l'entendent.
- **Ration avariée** : elle cale un peu, puis la faim descend 2,5 fois plus vite pendant 5 h de jeu. Mieux vaut
  la verser à la serre.
- Nouveaux objets à trouver : légumes, barre énergétique, conserve de luxe, ration avariée.

### Au tableau de bord
La page principale prévient (vivres pour peu de jours, chambre froide à l'arrêt, équipage affamé). La page **Vivres et serres**
donne le stock, les jours restants et la faim, règle les rations, montre l'état de la serre et choisit la prochaine culture.

## Mettre en place

1. `py setup_game.py` crée les objets, les missions et les pages du terminal. Si ce contenu existait déjà :
   `py setup_game.py --overwrite --only dispatch_content missions_content` (les retouches à la main sur ces assets sont perdues).
2. Sans rien poser, tout marche déjà par l'équipage et le terminal.
3. Pour y aller soi-même, poser à la main dans la zone `Zone.Food.Hydroponics` :
   - un `Hydroponic Control Panel` : Zone, et un mesh ;
   - six `Hydroponic Bed` : Zone, **Bed Index** de 0 à 5, un mesh sur `Tray` (le bac) et un sur `Plants` (à sa taille mûre, le jeu le
     réduit pendant la pousse). `Crop Meshes` donne une plante par culture (`Salad`, `Potato`, `Soy`). Le pack Sci-Fi Hydro Lab convient.
   - `py check_level.py --step 7` vérifie.
4. Essayer sans niveau : baie **Serre et vivres** de `L_TestGallery`.

## Régler

- *Project Settings > Hydroponics* : cultures, fermes, eau, engrais, pertes. *Provisions* : avarie, portions, faim. Les ponts ont leurs pages.
- Après un changement : `python3 Tools/Balance/run_balance.py --check`.

| Console | Effet |
|---|---|
| `hydro.list` | État de la serre |
| `hydro.start`, `hydro.advance <heures>`, `hydro.ripen` | Relancer, laisser pousser, tout mûrir |
| `hydro.feed <compost>`, `hydro.crop <Salad, Potato ou Soy>` | Engrais, prochaine culture |
| `food.status`, `food.rations <0, 1 ou 2>` | Réserves et faim, portions |
| `food.hunger <0 à 1>`, `food.spoil <jours>` | Faim de l'équipage, vieillir le frais |

## Retirer un morceau

| Désactiver | Ce qui part |
|---|---|
| `NeedsNoise` | Le ventre qui gronde |
| `ProvisionsDispatchBridge` | Rations, faim de l'équipage, avarie des réserves |
| `ProvisionsZoneBridge` | Avarie dans les zones |
| `ProvisionsShipWorldBridge` | La chambre froide se moque du courant |
| `HydroponicsGrowthBridge`, `HydroponicsShipWorldBridge` | La serre ne craint plus la végétation, ou les pannes |
| `HydroponicsDispatchBridge` | L'équipage ne s'occupe plus de la serre |
| `HydroponicsInventoryBridge` | Le joueur ne reçoit plus sa récolte |
| `HydroponicsZoneBridge` | La réserve de la zone repousse toute seule, comme avant |
| `TerminalsProvisionsBridge`, `TerminalsHydroponicsBridge` | Leurs lignes sur le terminal |
| `Hydroponics` ou `Provisions`, avec leurs ponts | Tout le système (ôter d'abord les bacs et le pupitre posés) |

## À savoir

- **Sauvegardé** : serre, rations, faim de l'équipage. Pas la maladie de la ration avariée, ni un pupitre en train de relancer.
- La réserve de la zone et les bacs mûrs sont la même nourriture : rien ne se mange deux fois.
- Le gargouillis et les autres sons nouveaux sont provisoires, et **personne ne les a écoutés**.
