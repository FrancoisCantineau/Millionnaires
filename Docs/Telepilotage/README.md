# Télépilotage : drone araignée, voiturette, androïdes

Le joueur pilote des engins réels du vaisseau avec une petite manette à câble branchée sur une prise. Il ne quitte jamais son corps :

- **Vue écran** : on se penche sur l'écran du poste, qui montre la caméra de l'engin comme une vieille image vidéo (basse définition, saccadée, teintée, lignes de balayage, neige quand le signal faiblit). Incrustations : nom, REC et heure, batterie, barres de signal, dégâts, alertes, cibles marquées avec leur distance, ce que l'engin vise (« [Clic G] Ouvrir la grille ») et les touches des capacités. La souris oriente la caméra de l'engin.
- **Lever les yeux** (C, ou Y à la manette) : on regarde la pièce pour de vrai, manette en main (on la voit, avec son câble jusqu'au poste et son stick qui bouge). Les touches de déplacement pilotent toujours l'engin ; gauche/droite le font tourner comme une voiture télécommandée. Un engin sans caméra se pilote uniquement à vue (l'écran affiche « PAS DE VIDÉO »).
- **Le corps reste exposé** : un coup reçu arrache le câble et ramène la vue au corps. En vue écran, on ne voit pas ce qui arrive derrière.

## Plugins

| Plugin | Rôle |
|---|---|
| SurfaceCrawler | Déplacement sur sol, murs et plafonds (ou sol seul avec pentes), coins pris en douceur, chute quand l'engin lâche prise. Pattes d'araignée procédurales. Réutilisable (une créature qui rampe au plafond, plus tard). |
| RemoteOperation | Le télépilotage générique : prise, poste à écran, relais radio, manette tenue, image de la caméra, batterie, signal à travers les murs, dégâts, capacités par engin. N'importe quel pion devient un engin. |
| RemoteDrones (pont) | Le drone araignée et la voiturette prêts à poser. |
| RemoteOperationCombatBridge (pont) | Perte de vie du corps = câble arraché. |
| RemoteOperationCreatureBridge (pont) | Une créature au contact d'un engin piloté l'abîme. |

Désactiver un pont : la fonction correspondante disparaît, le reste marche. Désactiver RemoteOperation (et ses ponts) : plus de télépilotage.

## Le drone araignée

24 cm, six pattes, marche partout (murs, plafonds, conduits de 60 cm). Batterie 5 min, portée radio 35 m en champ libre (chaque mur coûte 30 %), 30 points de structure. Capacités :

| Touche | Capacité | |
|---|---|---|
| Clic gauche | Utiliser | Levier, vanne, grille vue de l'intérieur, petit terminal : tout ce qui porte un composant Remote Access. |
| Clic droit | Saisir / Lâcher | Un petit objet (léger, ou marqué `Remote.Grabbable` : fusible, carte, clé). |
| F | Lampe | Vide la batterie plus vite. La créature sensible à la lumière la voit (LightSense compte toutes les lumières). |
| R | Scanner | En vue écran : marque les créatures et objets `Remote.Scannable` dans le champ pendant 15 s. |
| G | Leurre | Un bip que l'IA entend : attirer une créature loin de son corps… ou sur le drone. |
| Espace | Sauter | Lâche le mur ou le plafond. |

Sans courant (batterie vide, détruit), il lâche prise et tombe. Batterie vide loin de son dock : il faut aller le chercher (interagir : il retourne à son dock et s'y recharge). Détruit : réparer avec un objet de réparation (catégorie à régler sur le composant), plus tard à l'établi (pont Upgrades à faire).

Autres touches en pilotage : C vue écran / vue directe, Tab engin suivant du même poste, E débrancher. À la manette : Y, RB et B ; les capacités sont sur RT, LT, X, A et la croix.

L'engin se conduit avec **les touches de marche du joueur** (Z Q S D sur un clavier français), y compris si elles ont été changées dans le menu : le script les relie en remplissant `Walk Mapping` et `Walk Action` du composant Remote Operator. Vides, l'engin se conduit avec W A S D.

## Mise en place (éditeur)

1. Compiler, puis `py remote_operation_setup.py` : composant Remote Operator sur le joueur, objet `DA_Item_RemoteController`, matériau d'écran `M_RemoteScreen`, Blueprints `BP_RemoteTerminal`, `BP_SpiderDrone`, `BP_RemoteCart` (dossier `20-Blueprints/RemoteOperation`).
2. Poser un `BP_RemoteTerminal` et un `BP_SpiderDrone` là où il doit se ranger (son dock). Dans le poste, `Port > Machines` : choisir le drone (vide = tous les engins à portée).
3. Mettre la manette quelque part (casier, salle de contrôle). Pour tester sans : `remote.IgnoreController 1`.
4. Sur les leviers / grilles que le drone peut actionner : ajouter un composant Remote Access.
5. Relais : un composant Remote Relay sur une antenne prolonge la portée.

Un androïde : n'importe quel personnage avec un composant Remote Operable (son IA est mise en pause pendant qu'on le pilote). Pont avec les automates (ServiceAutomata) à faire une fois la PR 80 fusionnée.

## Console

`remote.list`, `remote.link [id]` (pilote sans poste ni manette), `remote.unlink`, `remote.view`, `remote.battery <id> <0-1>`, `remote.damage <id> <n>`, `remote.recover <id>`, `remote.IgnoreController 1`.

## Événements (bus)

`Event.Remote.Linked`, `Unlinked` (raison dans Name), `BodyHit`, `SignalLost`, `MachineLost`, `MachineDestroyed`, `MachineRecovered`, `Noise`, `Marked`, `Used`. Le corps porte le tag d'acteur `Remote.Operating` pendant le pilotage.

## Pas encore fait

Sauvegarde de l'état des engins, mains qui tiennent la manette (animations), sons (parasites, bips, servos), ponts avec Passages (ouvrir une grille de conduit de l'intérieur), Upgrades (réparer et améliorer le drone à l'établi), ServiceAutomata (piloter un automate), Terminals (ouvrir le télépilotage depuis un terminal rétro), ShipWorld (relais et postes coupés par les pannes de courant).
