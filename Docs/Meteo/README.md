# Météo de la planète

Saturne n'est plus un décor : elle a une météo qui se voit depuis les baies et qui pèse sur le vaisseau.
Plugin générique **PlanetWeather** (réutilisable dans un autre jeu, même au sol), plus six ponts.
Rien n'est compilé ni vu en jeu à ce stade : `Docs/Meteo` décrit l'intention, les réglages sont faits
pour être ajustés sur captures.

## Comment ça se voit sur la planète

Le matériau Fab de Saturne n'est pas touché. Le **Planet Weather Rig**, posé dans L_TestProcedural1,
pose une **coque translucide** 1 % au-dessus de la planète (ellipsoïde aplati comme Saturne, les anneaux
restent dehors) avec un matériau animé créé par script (`M_PlanetWeatherShell`, un seul nœud Custom) :

- **tempête** : une tête de nuages blancs qui tourne lentement sur elle-même, et une traîne qui
  s'enroule le long de sa latitude (les vraies « grandes taches blanches » de Saturne font le tour de
  la planète en quelques semaines). Le flux est fait de deux couches qui se relaient : le tourbillon ne
  s'enroule jamais à l'infini ;
- **éclairs** : une tache bleutée qui illumine les nuages de l'intérieur, en 1 à 3 coups rapprochés,
  surtout visible sur la face de nuit ;
- **aurores** : deux anneaux aux pôles, en rideaux qui ondulent, plus vifs côté nuit et sur le bord ;
- **voile** : une teinte sur tout le disque, plus épaisse au bord (la couleur « qui vire »).

Et à travers les baies :
- **passage dans l'ombre** : le soleil s'éteint presque (97 %), le reflet de Saturne baisse ;
- **éruption solaire** : soleil plus fort et plus blanc ;
- **chaque éclair** fait flasher le reflet de Saturne (lumière SaturnShine) : un flash bleuté traverse
  les baies. C'est un choix de jeu (un vrai éclair vu de l'orbite éclairerait à peine).

Aperçu calculé hors Unreal (même formule que le shader, planète simplifiée) :
`/mnt/project-files/millionnaires/meteo/apercu-meteo-calcule.png`. Ce n'est pas un rendu Unreal.

## Les six événements (DA_Weather_*, textes FR)

| Événement | Annonce | Durée | Effets |
|---|---|---|---|
| Tempête magnétique | 1–2 h | 3–6 h | aurores vertes, interférences fortes, créatures agitées, angoisse |
| Grande tempête blanche (dès le jour 2) | 2–4 h | 8–16 h | tempête qui fait le tour, éclairs, parasites radio |
| Orage | 0,5–1 h | 1,5–3 h | tempête locale, éclairs fréquents |
| Passage dans l'ombre | 0,5–1 h | 1–2 h | plus de soleil, créatures plus agressives, angoisse |
| Pluie de débris des anneaux (dès le jour 3) | 1–2 h | 1–2 h | débris, risque de brèche (incident) |
| Éruption solaire (dès le jour 2) | 12–24 min | 30–60 min | soleil cru, interférences en rafales, aurores roses |

Heures de jeu : avec une journée de 30 min, 1 h = 75 s réelles. Un tirage toutes les 8 à 16 h, un seul
événement à la fois, premier tirage 3 h après le début. Tout est dans Project Settings > Game > Planet Weather.

## Ce que ça change à bord

- **Interférences** : rafales de parasites. Les lampes proches du joueur crachotent ou s'éteignent un
  instant, la lampe torche vacille, les écrans et haut-parleurs qui ont un composant *Weather
  Interference* grésillent (paramètre matériau `Interference`, boucle de friture).
- **Incidents** : à son pic, une tempête magnétique peut faire sauter le courant d'une zone (50 %) ;
  une éruption le peut dès son début (70 %) ; les débris peuvent percer la coque du pont 3 (50 %).
  Ce sont de vrais incidents : il faut aller réparer.
- **Créatures** : Agitation et Obscurité augmentent l'agressivité du directeur (jusqu'à +0,45).
- **Dispatch** : la prévision s'écrit dans le journal radio ; une équipe dehors pendant un événement
  entend de la friture (répliques FR), perd jusqu'à 15 % de réussite et prend un peu de stress.
- **Peur** : l'angoisse monte doucement pendant l'événement, un sursaut au début et aux gros éclairs.
- **Carte 3D** : une épingle « ~ » sur la salle de commandes (Zone.Command) avec la prévision, et une
  note + du danger sur les zones vitrées (pont 3, hall) pendant l'événement.
- **Interphone** : chaque événement peut avoir une annonce de prévision, de début et de fin (sons à
  fournir dans les DA_Weather_*).

## Mise en place sur le PC

1. Compiler.
2. Console éditeur : `py planet_weather_setup.py`. Crée le matériau de coque, la collection de
   paramètres globaux, les six événements et deux incidents.
3. Ouvrir L_TestProcedural1, puis `py planet_weather_setup.py --place` : pose le rig, le relie à
   Saturne, au soleil et à SaturnShine, passe ces deux lumières en Movable. Sauver le niveau.
4. Régler le rendu dans l'éditeur, sans lancer le jeu : sélectionner le rig, *Planet Weather |
   Preview* (Preview Storm, Aurora, Haze, Strikes Per Second), et *Shell > Emissive Scale* pour la
   luminosité. Réglages fins : créer une instance de M_PlanetWeatherShell, la mettre dans *Shell
   Material* du rig, jouer sur CloudScale, SwirlTwist, StormBrightness, AuroraLatitude...
5. Écrans et haut-parleurs : ajouter le composant *Weather Interference*. Pour que l'image neige, le
   matériau de l'écran doit avoir un paramètre scalaire `Interference` (ou lire `WeatherInterference`
   dans MPC_PlanetWeather).

## Idées pour la suite

- Écran météo dans la salle de commandes (le texte est prêt : `GetStatusText`, `GetForecasts`).
- Niagara d'éclairs et de débris (champ *Visual Actor Class* des événements).
- Les éclairs figent un instant les créatures Figé (pont LightSense : le flash compte comme lumière).
- Chaîner l'éruption solaire et la tempête magnétique (les particules arrivent après la lumière).
