# Automates de service et distributeurs

Le paquebot tournait avec des automates : ils servent encore, pour des passagers qui ne sont plus là. Plugin générique `ServiceAutomata` (mode d'emploi technique : `Plugins/ServiceAutomata/README.md`), courant via `ServiceShipWorldBridge`, stocks de zone via `ServiceZoneBridge`.

## Ce qui existe (profils créés par `py service_setup.py`)

| Automate | Ce qu'on lui demande | Ce qui le relie au jeu |
|---|---|---|
| Gaston, barman | Un verre (bu sur place, satiété), des nouvelles du bord (rumeurs) | Lore ; une étape *Publish Event* peut lui faire lâcher un code (`Event.Knowledge.Learned`) |
| Robot d'entretien | Nettoyer ici ; seul, il nettoie les taches (sang compris) et patrouille | Sur batterie dans le noir ; peut effacer une piste ; en panne il fonce sur le joueur en faisant du bruit |
| Groom | Déposer ses objets de valeur au casier, les rapporter | Gestion d'inventaire, aller-retour risqué dans le vaisseau |
| Hôtesse | Me guider (elle attend si on traîne) | Accompagne vers une destination, s'arrête dans les zones coupées |
| Room service | Appelé depuis un panneau de cabine, traverse le vaisseau, apporte un plateau | Stocks de nourriture de la zone ; ne vient pas si sa route est coupée |
| Machine à café, distributeur, pharmacie | Café, en-cas, premiers soins | Gratuits (tout compris) mais limités, et puisent dans les stocks de la zone. La pharmacie n'a pas d'autre limite que les médicaments de l'infirmerie |

Sans courant : figés, lumière éteinte, service en cours perdu. Au retour du courant : redémarrage, parfois en panne (voix hachée, refus, mauvaise commande, bruit qui attire les créatures, lumière ambre qui clignote).

## Critique et règles de design

- Pas d'humanoïde sans animations : formes mécaniques (bras sur rail derrière le bar, chariots à roues, drones). Un humanoïde raide casse l'ultra-réalisme.
- Les menus sont physiques (carte du bar, panneau d'appel), pas une UI : plus crédible, et ça marche à la manette.
- Chaque service doit nourrir la boucle (ressources, temps, peur) : jamais un automate qui résout un problème du vaisseau à la place du joueur.
- La panne doit se lire de loin (lumière ambre, voix hachée) pour que la peur reste juste.
- Les automates ne sont pas des ennemis : la menace reste aux créatures. Un automate en panne attire, il n'attaque pas.

## Idées pour la suite

- Pianiste automate au salon : joue sur les haut-parleurs, s'arrête à la coupure, reprend seul la nuit (événement ShipLife).
- Concierge : « Où est l'infirmerie ? » trace le chemin sur la carte 3D (pont vers DeckMap).
- Infirmier automate dans l'infirmerie : soigne un coéquipier ramené (lien avec la relève d'équipage).
- Robot de sécurité désactivé : le réactiver ouvre des portes, mais il peut confondre le joueur avec un intrus.
- Payer certains services avec les crédits du Shop (pont ServiceShop) pour les zones « premium ».
