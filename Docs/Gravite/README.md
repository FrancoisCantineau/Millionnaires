# Gravité instable

Une zone du vaisseau perd sa gravité artificielle. On flotte, les objets dérivent, et quand la gravité revient, tout retombe d'un coup.

## Ce que vit le joueur

- **Perte** : la gravité s'efface en 2,5 s. Les sauts deviennent flottants, puis on décolle doucement. Les objets se soulèvent et tournent lentement.
- **Se déplacer** : on avance vers où l'on regarde, haut et bas compris.
  - Près d'une paroi, on se tire le long d'elle avec un bon contrôle.
  - **Saut** : élan dans la direction du regard. Face à un mur, on s'en éloigne en miroir.
  - **Accroupi maintenu** près d'une paroi : on s'agrippe et on s'arrête.
  - **Sprint maintenu** : petits propulseurs de combinaison, 5 s de réserve qui se recharge au contact d'une paroi. Sprint sans direction : on se stabilise.
  - Loin de tout et sans propulseurs, on dérive presque sans contrôle.
- **Chocs** : un choc léger fait rebondir. Un choc violent (7 m/s et plus) fait mal.
- **Retour** : instantané. Tout ce qui flotte retombe, joueur compris, et une chute de plus de 2,5 m blesse.
- **Instable** : la gravité coupe 4 à 10 s, revient brutalement 2 à 6 s, et recommence. Un signal (Event.Gravity.Warning) part 1,2 s avant chaque retour, à brancher sur un son pour que le joueur ait le temps de s'accrocher.
- **Armes** : tirer en flottant pousse en arrière. Le fusil à pompe sert de propulseur de secours.
- **Créatures** : chacune est soit *Cling* (elle reste accrochée et bondit à travers la salle : le Rôdeur, la Chose), soit *Float* (elle flotte, maladroite).

## Choix de conception

- **Pas de roulis de caméra.** Le corps reste droit, seule la vue tourne. Faire tourner l'horizon donne le mal des transports à beaucoup de joueurs.
- **Toujours une sortie** : les propulseurs et le petit contrôle résiduel évitent de rester coincé au milieu d'une salle.
- **Lisibilité** : la perte se voit (objets qui montent) et doit s'entendre (son à brancher). Le retour en mode instable est annoncé.
- **Un moment fort, pas un état permanent** : l'incident se répare au générateur de gravité de la zone.

## Mise en place dans l'éditeur

1. `py zero_gravity_setup.py` dans la console de l'éditeur (composants sur le joueur et les créatures, bond du Rôdeur, incident DA_Incident_GravityFailure).
2. Poser un **Zero Gravity Volume** autour des salles concernées. *Area Tag* = le tag de zone (Zone.Quarter.Deck2…). *Default State* = Off pour les lieux toujours sans gravité (gaine d'ascenseur, extérieur de la coque).
3. Ajouter **Zero Gravity Prop** aux objets décoratifs qui doivent s'envoler (en Movable, avec une collision simple). Les objets déjà en physique n'ont besoin de rien.
4. Poser un **Gravity Generator Panel** (Zones = la zone) là où le joueur doit aller réparer, de préférence dans la zone sans gravité elle-même.

## Pilotage

- Incident : `ship.gravityfail <zone> [minor|major]`, `ship.gravityrestore [zone]`. Mineur = instable, majeur = plus de gravité.
- Direct : `gravity.set <zone|all> <off|unstable|normal>`, `gravity.clear`, `gravity.list`.
- Code et Blueprint : `UZeroGravitySubsystem::SetAreaState(Zone, État, Source)`.

## Réglages principaux

- Joueur (composant Zero Gravity Movement) : Surface Acceleration, Free Acceleration (0 = réaliste et dur), Push Off Speed, Thruster Capacity, Hard Impact Speed.
- Volume : Loss Ramp Seconds, Restore Ramp Seconds (0 = brutal), durées du mode instable, dérive des objets.
- Dégâts des chocs : DefaultGame.ini, section ZeroGravityCombatBridge.

## À faire plus tard

- Sons : grondement à la perte, bourdonnement montant avant le retour, chocs sourds.
- Animations de nage pour les créatures qui flottent et pour les bras du joueur.
- Dispatch : rendre les missions plus longues et plus risquées dans une zone sans gravité, une fois que le Dispatch lira les incidents.
