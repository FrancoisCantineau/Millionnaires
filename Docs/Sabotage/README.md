# Sabotage et passagers survivants

Deux plugins réutilisables (Sabotage, Survivors) et trois ponts (SabotageShipWorldBridge,
SurvivorsSabotageBridge, SurvivorsShipWorldBridge). Désactiver un pont coupe le lien, désactiver
un plugin retire la fonctionnalité.

## Comment ça se joue

### L'enquête (Sabotage)
- À chaque partie, un coupable est tiré parmi les suspects du cas (données : `DA_SabotageCase_Gala`).
  Six suspects : quatre passagers barricadés (Vandermeer, Lenoir, Massa, Roux), le chef mécanicien
  disparu (Brandt) et l'IA du vaisseau (MERIDIAN).
- Chaque suspect a des **traits** (fume le cigare, gaucher, badge technique, parfum, électricien,
  agit par le réseau, grand et lourd, gants de cuir). Aucun suspect n'a tous les traits d'un autre :
  l'enquête est toujours soluble.
- Le coupable frappe sur l'horloge du vaisseau. Un acte a deux temps :
  1. **Préparation** (2 min de jeu) sur un **site** posé à la main (armoire électrique, console).
     Le coupable n'est pas chez lui. Une alerte « Accès non autorisé » apparaît parfois au tableau
     de bord (60 %, jamais quand c'est MERIDIAN : l'IA ne se dénonce pas). Arriver sur le site à
     temps = **pris sur le fait** : pas de panne, deux traits révélés d'un coup.
  2. **Passage à l'acte** : une vraie coupure de courant dans la zone du site. Un **indice** reste
     sur place (mégot, câble coupé, odeur de parfum...). L'examiner révèle un trait du coupable.
- Réparer une panne sabotée écrit au tableau « ce n'était pas un accident » : le joueur sait qu'il y
  a un indice à aller chercher.
- Le rythme s'accélère : environ un acte par demi-journée, 15 % plus tôt à chaque fois.
- **Tableau d'enquête** dans la salle de commandes : certitudes, alibis, témoignages (non vérifiés),
  notes, suspects (écartés automatiquement quand un trait ou un alibi les exclut).
- **Accuser** : une carte par suspect sur le tableau, appuyer deux fois. Bonne accusation : les
  sabotages s'arrêtent, le coupable est arrêté (s'il est survivant, il est détenu dans sa cabine).
  Mauvaise accusation : l'accusé devient hostile (plus de marchés), le prochain acte arrive deux fois
  plus vite. Deux erreurs et le coupable s'échappe pour de bon.
- Les documents peuvent aider : un document ou une récompense qui enseigne `Sabotage.Hint` révèle un
  trait (la page du journal du capitaine donnée par Isadora Lenoir).

### Les survivants (Survivors)
- Des millionnaires barricadés. On leur parle par l'**interphone** de leur porte (ou en frappant).
  Pendant une coupure de leur zone, l'interphone est mort : il faut frapper ou rallumer.
- Ils proposent des **marchés**, dans l'ordre : apporter un objet (insuline, rations, piles,
  trousse), attendre un événement (le courant revenu sur leur pont), ou rien (un cadeau). En échange :
  des crédits, un code (pharmacie, coffre du salon Orion), une info sur le saboteur, l'ouverture de
  leur cabine, ou n'importe quel événement du bus (rejoindre l'équipage, plus tard).
- La **confiance** monte à chaque marché et débloque les suivants. Assez de confiance : ils ouvrent.
- Les malhonnêtes **mentent** : Vandermeer paie une fois sur deux en jetons de casino maquillés,
  Massa peut donner un code faux (on ne l'apprend qu'en essayant la porte), Roux vend des infos
  fausses. Moins ils font confiance au joueur, plus ils mentent.
- L'argent est rare : 290 crédits au total chez les quatre survivants, et Roux en reprend 100.

### Le lien entre les deux
- Un survivant peut être le saboteur. Pendant la préparation d'un acte, il **quitte sa cabine** :
  personne ne répond à l'interphone, et c'est noté au tableau. Un survivant qui répond pendant ce
  temps a un **alibi**.
- Les témoignages : chaque survivant vend ce qu'il « sait ». Un honnête dit vrai. Un menteur, et
  toujours le coupable, accuse quelqu'un d'autre (toujours la même personne, avec un trait que le
  coupable n'a pas). Le tableau les affiche comme non vérifiés : à recouper avec les indices.

## Mise en place (éditeur, à la main : pas de level design par script)
1. Compiler, puis dans la console : `py sabotage_content.py`. Crée le cas, l'alerte, les 4 survivants
   et 3 objets (Crédits, Jetons maquillés, Insuline) dans 30-Game_Settings/Data.
2. **Sites** : poser des **Sabotage Site** sur des armoires électriques, consoles, disjoncteurs. Régler
   **Zone** (Zone.Quarter.Deck2...) : c'est la zone qui perd le courant. Placer le point **ClueSpot**
   (là où l'indice apparaîtra). Plusieurs sites par zone, dans des endroits qu'on traverse.
3. **Tableau** : poser un **Sabotage Evidence Board** dans la salle de commandes (mesh au choix,
   régler la position et la taille du texte). À côté, six **Sabotage Suspect Card** avec Suspect Id =
   Vandermeer, Lenoir, Massa, Roux, Brandt, Meridian.
4. **Survivants** : un Blueprint de PNJ (n'importe quel mesh, il reste assis ou debout) avec un
   **Survivor Component** : Survivor Id = Vandermeer (le même id que le suspect), Definition =
   DA_Survivor_Vandermeer, Hideout Door = la porte de sa cabine (une porte verrouillable). Poser un
   **Survivor Intercom** à côté de la porte : Survivor = le PNJ, Zone = la zone de la cabine.
   Pour Lenoir, sa cabine doit être dans Zone.Passenger.Suites (sa demande : y rallumer le courant).
5. Optionnel : un Blueprint enfant de **Sabotage Clue** avec un mesh par trait (champ Clue Mesh du cas)
   pour que les indices soient lisibles.

## Console
- `sabotage.status` : tout le tableau, l'acte en cours et le coupable (spoiler).
- `sabotage.start [Id]` : relance le cas, coupable forcé si on donne un id.
- `sabotage.act` : le prochain acte commence maintenant. `sabotage.hint` : un trait de plus.
- `sabotage.accuse Id`, `sabotage.stop`.
- `survivors.list`, `survivors.trust Id 30`, `survivors.reset`.

## Avis critique
- **Le point fort** : une enquête soluble par déduction, avec des fausses pistes qui viennent des
  menteurs. C'est un vrai jeu dans le jeu, et ça donne une raison de retourner voir les survivants et
  de sortir pendant une alerte.
- **Le risque principal** : le joueur doit comprendre que les témoignages peuvent mentir. Le tableau
  sépare « certitudes » et « témoignages non vérifiés », mais il faudra une vraie interface (widget)
  plutôt que le texte 3D actuel, qui sert de premier jet.
- **Le piège** : si les sites sont trop loin, le joueur ne prend jamais le coupable sur le fait, et
  l'alerte devient du bruit. Placer les sites près des chemins habituels.
- **À surveiller** : avec 6 suspects et 2 traits par indice pris sur le fait, l'enquête se règle en
  3 ou 4 actes. C'est voulu pour un premier jet : allonger avec plus de suspects ou des traits partagés.
- Les PNJ survivants n'ont ni animations ni voix : leurs répliques passent en sous-titres (`SurvivorsDialogueBridge`).

## Idées pour la suite
- **Pont Dispatch** : un équipier en mission ailleurs pendant un acte a un alibi. Si le coupable est
  Brandt et qu'on le retrouve, il refuse certaines missions.
- D'autres actes : portes bloquées, alarme coupée, nourriture empoisonnée, ascenseur saboté.
- Un survivant peut rejoindre l'équipage (récompense « Publier un événement » avec Event.Crew.Arrived
  et un profil Dispatch).
- Les caméras de sécurité : revoir l'enregistrement d'un site donne une silhouette (un trait).
