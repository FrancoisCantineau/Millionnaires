# Terminaux rétro

Des terminaux de contrôle au look cathodique (phosphore ambre, vert ou blanc, lignes de balayage, scintillement, halo, bande qui défile, texte tapé à la volée), utilisés au clavier ou à la manette. Inspirés de l'ambiance des vieux ordinateurs de bord, sans copier aucun jeu.

Plugin réutilisable `Terminals` + ponts : `TerminalsShipWorldBridge` (courant, portes, incidents), `TerminalsAccessBridge` (serrures, badges), `TerminalsZeroGravityBridge` (gravité), `TerminalsPassagesBridge` (ascenseurs, cloisons), `TerminalsPlanetWeatherBridge` (brouillage par la tempête). Désactiver un pont retire ses commandes, rien d'autre.

## Ce que le joueur fait sur un terminal

- **Lire** des mails, journaux et fichiers. Lire un fichier peut apprendre un savoir (`Knowledge.*`) : un code, un indice de sabotage.
- **Ouvrir des dossiers et fichiers protégés par mot de passe.** Le mot de passe se trouve en explorant : photo sur un bureau, post-it, journal, conversation avec l'équipage, autre terminal. Dès que le joueur a appris le savoir lié (`Event.Knowledge.Learned`), `Tab` tape le code pour lui. Sans le savoir, il peut quand même deviner grâce à l'indice affiché. Trois erreurs : terminal bloqué 30 s et alarme (bruit entendu par les créatures).
- **Se connecter** avec un compte (utilisateur + mot de passe, lui aussi trouvable dans le monde) ou un **badge** porté sur soi. Les droits du compte ouvrent les pages réservées (énergie, sécurité...).
- **Agir sur le vaisseau** : couper, rétablir ou dériver le courant d'une zone (« payer en courant » : allumer un pont en plongeant un autre dans le noir), couper la gravité d'une soute, ouvrir une porte, déverrouiller une serrure, appeler un ascenseur, sceller des cloisons, voir les caméras. Les pannes réelles ne se réparent pas à distance : il faut aller sur place.
- Le terminal **s'éteint** quand sa zone perd le courant et **se brouille** pendant certains incidents ou une tempête (texte illisible, perte de signal qui efface la saisie).

Touches : Haut/Bas choisir, Entrée ouvrir, 1-9 choix direct, Retour arrière revenir, Échap annuler ou quitter, Tab taper un code connu, O/N répondre. À la manette : croix, A et B, et une grille de lettres pour les mots de passe ([Manette](../Manette/README.md)). En PIE, Échap arrête le jeu : utiliser Retour arrière.

Les mini-jeux ne sont pas prévus. Une entrée peut porter une « étape » (`UTerminalStep`) : c'est l'emplacement réservé pour plus tard (ex. redémarrage manuel sous la menace).

## Écrire un terminal (data asset `UTerminalDefinition`)

- **Pages** : un id, un titre, un texte, des entrées. Une entrée ouvre une page, un document, envoie une commande, montre une caméra, connecte, déconnecte, revient ou quitte. Elle peut demander confirmation et rester cachée tant que le joueur ne connaît pas un savoir (`Revealed By Knowledge`).
- **Verrou** (sur une page, un document ou une entrée) : `Code`, `Code Knowledge` (le savoir qui donne ce code), `Required Rights` (ouvre sans code), `Hint`, `Lock Id` (pour partager un verrou entre terminaux), essais et durée de blocage. Les verrous ouverts sont sauvegardés.
- **Documents** : titre, expéditeur, date, texte, `Teaches` (savoirs appris en le lisant).
- **Comptes** : utilisateur, mot de passe (un verrou, donc avec son savoir), badge, droits, page d'accueil.
- **Commandes** : un tag de commande + cible (`Target`, `Target B`), lien vers un acteur (`Link`, rempli sur l'acteur placé dans `Linked Actors`), étage, valeur, délai.
- **Liste** (`Kind` = List) : l'entrée est remplacée par des lignes vivantes données par la commande (missions en attente...). Son libellé ne s'affiche que quand il n'y a rien.

Commandes disponibles :

| Tag | Effet |
|---|---|
| `Terminal.Command.Lock` / `Unlock` / `ToggleLock` | Serrure (`ILockableInterface`) de l'acteur lié |
| `Terminal.Command.CallFunction` | Appelle une fonction sans paramètre de l'acteur lié |
| `Terminal.Command.PublishEvent` / `Learn` | Publie un événement / apprend un savoir (`Target`) |
| `Terminal.Command.Ship.Power.Cut` / `Restore` / `Toggle` | Courant de la zone `Target` |
| `Terminal.Command.Ship.Power.Reroute` | Alimente `Target` en coupant `Target B` (refusé si un incendie ou la végétation coupe `Target`) |
| `Terminal.Command.Ship.Door.Open` / `Close` | Porte du vaisseau liée |
| `Terminal.Command.Ship.Incidents` | Liste des incidents |
| `Terminal.Command.Mission.List` (entrée **List**) / `Take` / `Report` | Missions en attente et en cours, en prendre une, lire ses objectifs |
| `Terminal.Command.Story.Threads` / `Timeline` (entrées **List**) | Le dossier de bord : questions, pistes, chronologie (`Docs/Histoire`) |
| `Terminal.Command.Dispatch.Offers` / `Teams` / `Request` (entrées **List**) | Expéditions proposées avec la meilleure équipe, équipes dehors, ressources à chercher |
| `Terminal.Command.Dispatch.Crew` / `Stores` | État de l'équipage, réserves |
| `Terminal.Command.Access.Unlock` / `Lock` | Serrure d'accès liée (`UAccessLockComponent`) |
| `Terminal.Command.Gravity.Off` / `Unstable` / `Normal` / `Toggle` | Gravité de la zone `Target` (vide = tout le vaisseau) |
| `Terminal.Command.Passages.Elevator.Call` / `Seal` / `Unseal` / `Bulkhead.Open` / `Open` | Ascenseurs, cloisons, passages |

## Exemple fourni

`py terminals_content.py` crée `DA_Terminal_Engineering` (station ENG-04, pont 2) et `BP_Terminal`. La chaîne :

1. Les mails sont libres. L'un d'eux (rapport de MERIDIAN) révèle une connexion de Brandt à 03:12 : piste de sabotage.
2. Le **dossier personnel de Brandt** est protégé (`CALYPSO2187`, indice « Ce qui compte le plus. Nom + année. »). Le joueur le trouve via une photo de son bateau « Calypso, 2187 » sur son bureau, à placer avec un document lisible ShipLife qui apprend `Knowledge.Code.BrandtFiles`.
3. Dans le dossier, un aide-mémoire donne le mot de passe de son **compte** (`ORPHEE-42`, savoir `Knowledge.Code.BrandtAccount`).
4. Connecté en Brandt (droit `Terminal.Right.Engineering`) : courant du pont 2, dérivation depuis les boutiques, gravité de la soute. Portes et caméras : remplir `Door`, `Armory`, `Cam1`, `Cam2` dans `Linked Actors`.

Les textes de l'exemple sont sans accents, comme sur un vieux terminal ; les textes du système sont en français dans `Config/DefaultGame.ini`.

## Réglages

Project Settings > Game > Terminals : thème (couleur, vitesse de frappe, effets), police, contexte de caméra (`DA_ScreenContext`), `Offer Known Codes` (Tab), sons, seuil de perte de signal, classes de commandes supplémentaires. Console : `terminal.list`, `terminal.learn <tag>`, `terminal.unlock <lock>`, `terminal.power <id> 0|1`, `terminal.signal <id> <0..1>`, `terminal.reset`.
