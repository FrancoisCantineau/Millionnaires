# Étape 0 : quartiers étendus + gare des quartiers (L_TestProcedural1)

Source : plan v3 (éditeur https://claude.ai/artifact/YbKZiVALNjSJLaT2BPojhX), extrait dans `plan-v3-etape0.json`
(ponts `pg` −10 m, `p0` −5 m, `p1` 0 m, `p2` +5 m, `p3` +10 m ; mètres, x = +X UE, y = +Y UE, nord −Y = côté Saturne ;
origine = LevelInstance L_QuarterRoom1 dans L_TestProcedural1, monde (−16790, 8870, 3100) cm).
Formes : rect, round, chamfer, ellipse, ring, arc (rayon, angle, largeur). Liens : porte, passage, raccourci (oneway),
conduit (ramper), verrou, metro, secret, eva. `stage` absent = étape 0 ; `stage` ≥ 1 = fermé à l'étape 0 (porte verrouillée).

## Ce que l'étape 0 doit contenir
- Réveil dans `c_o3` (cabine du joueur, pont 2). PlayerStart déplacé dedans (le spawn actuel est ~61 m à l'est et 6,4 m sous le sol).
- Quartiers p0–p3 jouables, la gare (`pg`) avec quai, voie, poste de la gare, passerelle de secours.
- Métro hors service : ligne ShipWorld (spline + UMetroLineComponent, AMetroStation, BP_Train/AMetroWagon) arrêtée par un
  incident (coupure) ; la réparer au poste de la gare résout l'incident et relance la rame. Pas de nouveau code métro.
- Salles des étapes ≥ 1 : portes verrouillées visibles (promesse), pas encore construites à l'intérieur si coûteux.

## Retours de François à corriger
- Pas de clipping, pas de trous entre meshes (vérifier les tailles réelles des meshes, aligner sur leur grille).
- Aucune porte qu'il faut sauter (seuils au niveau du sol).
- Couloirs courbes là où le plan dit `arc`, pas que du droit.
- Murs mats : roughness ≥ 0,6 via instances de matériaux, plus de métal miroir.
- Lumière : zones vitrées éclairées par le soleil réel (≈ 1/90 de la Terre, ombres dures, léger reflet de Saturne) ;
  zones exiguës (`cramped`) sombres, éclairage de secours minimal, la lampe torche est nécessaire. Toutes les lampes =
  ALightBase/AShipSpotLamp/AShipPointLamp branchées aux incidents ; quelques-unes clignotent.
- Il aime les grandes baies vitrées et l'ambiance de L_QuarterRoom1 : garder ce style (kit Galaxy).
