# Tutoriel intégré (plugin Onboarding)

Le jeu s'apprend en jouant, sans écran d'aide. Un plugin réutilisable (**Onboarding**) et quatre ponts
(**OnboardingDialogueBridge**, **OnboardingIntercomBridge**, **OnboardingDeckMapBridge**,
**OnboardingLightSenseBridge**). Désactiver un pont coupe un lien ; désactiver Onboarding retire le
tutoriel, le jeu tourne pareil. Rien n'est compilé à ce jour.

## Le principe

Chaque chose à comprendre est une **leçon** (un data asset) :
- **le bon moment** : un événement du jeu (un appel sonne, la créature est vue), une touche, ou une
  condition tenue quelques secondes (le joueur est dans le noir, il est devant la console) ;
- **la preuve** que c'est compris : la lampe s'allume, l'appel est décroché, la créature est figée ;
- **une échelle d'aide** qui ne monte que si le joueur ne trouve pas : d'abord MERIDIAN (l'IA du
  vaisseau) à la radio, puis un voyant qui clignote sur la bonne console, et seulement en dernier une
  ligne discrète à l'écran (« Lampe : F », la touche vraiment liée) ;
- des **signes de difficulté** (attaqué par la créature, deux fois la même porte fermée) qui font
  monter l'aide d'un cran tout de suite ;
- **le moment est passé** (la lumière est revenue) : la leçon se rendort jusqu'à la prochaine fois.

Un joueur qui fait le geste tout seul n'entend jamais la leçon (la preuve compte même avant le bon
moment). Un joueur qui n'a pas utilisé la lampe depuis 30 minutes et retombe dans le noir a droit à un
rappel discret, une seule fois.

Pendant une frayeur ou une attaque, l'aide se tait 8 secondes (réglable). Deux répliques de MERIDIAN
sont toujours espacées d'au moins 6 secondes.

**Réglage d'aide** (préférence du joueur, gardée dans ses réglages) : *Complet*, *Diégétique* (voix et
voyants, aucun texte à l'écran), *Aucune*. Console : `onboarding.mode full|diegetic|off`.

## La première heure : le scénario « Premier quart »

| Temps | Ce qui se passe | Ce qu'on apprend |
|---|---|---|
| Réveil | MERIDIAN : « Officier ? Vous avez perdu connaissance quatre heures. Le vaisseau aussi, d'une certaine façon. » | Marcher (aide seulement si le joueur ne bouge pas en 10 s). |
| Le noir | Signal `CoupureSalleDeCommandes` : le niveau coupe la lumière de la salle de commandes. | La lampe. |
| Le tableau de bord | MERIDIAN demande qu'on lui « prête » le tableau ; la console principale clignote. | Utiliser une console, lire la carte (cliquer une salle). |
| Le premier appel | Mara appelle de la salle des machines. La console d'interphone sonne et clignote. | Décrocher, poser une question. À la fin de l'appel : « Une voix, ça se copie. Un souvenir, beaucoup moins. » (la Mimique est annoncée sans être nommée). |
| Envoyer l'équipage | Signal `PremieresOffres`. La table de répartition clignote. | Le Dispatch. |
| La sous-station B | MERIDIAN explique la panne. Signal `PremiereMission` : le niveau lance la mission. | Partir (sortir de la zone de départ). |
| Sur le terrain | Rien d'imposé : les leçons arrivent quand le moment se présente. | Fouiller, inventaire, codes, s'accroupir, créature et lumière, celui qui se cache, manger, prendre le relais après une mort, le chemin du retour. |
| Le retour | « Je l'avais calculé à soixante et un pour cent. Je suis content de m'être trompé. » | Le moral (un repas au mess). |

Chaque temps a une durée maximale : si le joueur ne fait pas la chose, le scénario passe quand même au
suivant (la leçon, elle, reste ouverte). Rien ne bloque jamais le jeu. Si un plugin est désactivé (le
Dispatch, la carte), ses leçons sont sautées toutes seules.

Passer le tutoriel (`onboarding.skip`, à brancher sur un bouton « Je connais le jeu ») : les signaux
marqués « même si passé » partent quand même (la mission est lancée), les leçons se taisent ; elles
restent disponibles en rappel discret au bon moment.

## Les 18 leçons

| Leçon | Moment | Preuve |
|---|---|---|
| Marcher | ouverte par le scénario | touche de déplacement |
| Lampe | dans le noir depuis 2 s (se rendort si la lumière revient 4 s) | `Event.Flashlight.On` |
| Consoles | ouverte par le scénario | touche Utiliser |
| Carte | ouverte par le scénario | clic sur une salle ou un repère de la carte |
| Décrocher l'interphone | un appel sonne (se rendort s'il est manqué) | appel décroché |
| Poser une question | après avoir décroché | une question posée |
| Dispatch | une offre de mission apparaît | une mission acceptée |
| Partir en mission | la mission commence | sortie de la zone de départ |
| Fouiller | devant le premier casier (volume) | un contenant ouvert |
| Inventaire | premier objet pris | touche Inventaire |
| Codes | une porte refuse l'accès (deux refus = aide suivante) | une serrure ouverte |
| Passer en dessous | avant le premier passage bas (volume) | touche Accroupi |
| La lumière les fige | la créature est vue (une attaque = aide suivante) | créature figée par la lumière |
| Celui qui se cache | une créature réapparaît dans l'ombre | la créature perd la trace |
| Manger | un besoin change de palier | touche Manger |
| Prendre le relais | relais après une mort en mission | équipier ramené à l'infirmerie |
| Le chemin du retour | la mission passe au retour | mission réussie |
| Le moral | mission réussie | un moment avec l'équipage |

Toutes les répliques sont en français dans `Content/Python/onboarding_setup.py` (facile à relire et
corriger avant de générer les assets).

## Mise en place (après compilation)

1. `py onboarding_setup.py` : crée dans `/Game/30-Game_Settings/Data/Onboarding` les deux voix
   (MERIDIAN, Mara), les 18 leçons et le scénario. Les réglages sont déjà dans `Config/DefaultGame.ini`.
2. `py apply_retouches.py` : ajoute le composant **Onboarding Player** au joueur.
3. Dans la salle de commandes (pas de level design par script, c'est à faire à la main) :
   - un composant **Onboarding Anchor** sur la console principale (`Onboarding.Anchor.Console.Main`), la
     console d'interphone (`…Console.Intercom`), la table de répartition (`…Console.Dispatch`), l'écran de
     la carte (`…Screen.Map`) et la table du mess (`…Mess`). Sur chacun, une petite lampe ou un mesh
     émissif avec le **Component Tag** `OnboardingHighlight` : c'est lui qui clignote ;
   - rien à écrire pour les signaux du scénario : `OnboardingShipBridge` coupe la salle de commandes 45 s
     (`CoupureSalleDeCommandes`) et met la sous-station B en panne, ce qui lance la mission
     (`PremiereMission`) ; `OnboardingDispatchBridge` met une expédition de nourriture au tableau
     (`PremieresOffres`). Réglages dans `Config/DefaultGame.ini`. Le reste de la boucle :
     `Docs/BoucleJouable/README.md`.
4. Sur le chemin de la première mission : un **Onboarding Volume** devant le premier casier
   (`Onboarding.Area.Locker.First`, avec une ancre `Onboarding.Anchor.Locker.First` sur le casier) et
   un avant le premier passage bas (`Onboarding.Area.LowPassage`).
5. Un widget d'aide : Blueprint enfant de **Onboarding Hint Widget** avec un Text Block nommé
   `HintText` (petit, en bas, semi-transparent), à choisir dans Project Settings > Onboarding > Hint
   Widget Class. Sans lui, l'aide s'affiche dans le HUD (`PlayerHUDOnboardingBridge`), et en texte de debug si ce pont est désactivé.
6. Voix : les répliques ne sont pour l'instant que des sous-titres à la radio. Mettre un son dans
   chaque ligne (`Voice`) quand les voix existeront.

## Avis franc

- **Rien n'est jouable tant que la salle de commandes n'existe pas.** Le scénario a besoin des ancres,
  des deux signaux et d'une vraie mission. Les leçons de terrain, elles, marchent dans n'importe quel
  niveau dès que le composant est sur le joueur.
- **MERIDIAN guide le joueur et fait partie des suspects du sabotage.** C'est une bonne tension : le
  joueur s'attache à la voix qui l'aide. Idée pour plus tard : si MERIDIAN est le coupable, certaines
  aides deviennent fausses (une route qui mène vers la créature). Le système le permet déjà (une leçon
  avec une condition « coupable = MERIDIAN »), il faudrait juste un pont Sabotage.
- **Le Dispatch est mis de côté** dans le jeu actuel. Son temps attend au plus 5 minutes puis passe.
  Si le Dispatch reste caché longtemps, retirer ce temps du scénario.
- **La preuve « Consoles » est faible** : n'importe quel appui sur Utiliser compte. Un vrai
  événement « interaction faite » dans InteractionSystem serait plus juste.
- **Manquent des événements** pour deux leçons utiles : batterie faible (la lampe ne le publie pas) et
  échelles / gaines (TraversalSystem ne publie rien). Je ne les ai pas faites plutôt que de les bricoler.
- **La lampe** : si elle doit d'abord être équipée (touche à part), le texte n'indique que la touche
  d'allumage. À vérifier en jeu.
- **Chevauchement** : MERIDIAN parle à la radio, Mara à l'interphone. J'ai mis la remarque de MERIDIAN
  à la fin de l'appel pour éviter qu'ils parlent en même temps, mais d'autres cas restent possibles.
