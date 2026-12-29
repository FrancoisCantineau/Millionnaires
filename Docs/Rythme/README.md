# Rythme : doser la tension d'une partie

Le jeu a beaucoup de systèmes qui frappent seuls : pannes, missions, créatures, nids, Veilleuse, appels, sons. Chacun avait sa minuterie et
ignorait les autres : trois choses dans la même minute, puis rien pendant dix. Le **directeur de rythme** (plugin `PacingDirector`) les
espace. Rien n'a encore été compilé dans Unreal ni joué : les chiffres sont des paris.

## Ce que vit le joueur

| Phase | Durée | Ce qui peut arriver tout seul |
|---|---|---|
| **Calme** | 45 s après un moment ordinaire, jusqu'à 2 min après un long combat ou si le joueur est blessé | Un appel, un petit événement du vaisseau. Rien de lourd. |
| **Montée** | jusqu'à 8 min | De plus en plus de choses. Au début, une seule menace à la fois ; après 3 min, même la Veilleuse. |
| **Sommet** | le temps de la crise | Rien d'autre ne s'ajoute à ce qui se passe. |

- **Trop de silence.** Après 100 s de montée sans rien, le directeur réclame quelque chose : un petit événement du vaisseau ou un son
  dans le noir. Au deuxième silence de suite, les créatures s'enhardissent 45 s. Il ne crée jamais de panne ni de créature.
- **Fausse alerte.** Une montée qui ne mène à rien retombe d'elle-même.
- **Après un succès** (réparation, mission, nid détruit, équipier trouvé), la montée s'arrête : un court calme.
- **Après une mort ou un évanouissement**, un long calme.
- **Salle de commandes** : refuge. Un silence n'y amène ni frayeur ni créature plus hardie.

## Ce qu'il ne fait pas

- Il **déplace**, il n'annule pas. Une panne, une mission, une créature de nid ou la Veilleuse attend 3 à 4 min au plus, un appel 2 min, puis passe (sauf
  dans les 45 premières secondes d'un calme). Les pannes au hasard rattrapent leur retard sur les suivantes.
- Il ne touche pas à ce que le joueur a provoqué ou laissé traîner : aggravations, propagations, sabotages, délais des missions, attaques, défenseurs d'un nid.
  Le temps du vaisseau avance toujours.
- Il ne retient pas l'appel du tutoriel, que le scénario attend (`bRingsNow` sur la demande d'appel).
- Il n'affiche rien et ne compte rien à l'écran.

## Comment ça marche

Avant de frapper, un système demande : `UGameplayBeatSubsystem::GetWait(this, Genre, Qui)` (GameplayCore). 0 = vas-y, sinon le nombre de secondes à
attendre. Quand c'est fait : `Report`. Sans le directeur, la réponse est toujours 0 : le jeu marche comme avant.

| Genre | Qui demande | Poids | Au calme | Attente au plus |
|---|---|---|---|---|
| Problem | pannes au hasard, mission suivante | 0,30 | non | 240 s |
| Reveal | créature en embuscade qui veut se montrer | 0,30 | non | sans limite |
| Spawn | nid qui lâche une créature | 0,35 | non | 180 s |
| Apex | la Veilleuse, au moment de prendre corps (ses présages continuent) | 0,60 | non | 240 s |
| Call | interphone (ne sonne pas, n'use pas de tentative) | 0,10 | oui | 120 s |
| Omen | frayeurs sonores | 0,08 | les plus discrètes (`Allowed While Relaxing`) | sans limite |
| Life | petits événements du vaisseau | 0,05 | oui | sans limite |

L'**intensité** est le poids de ce qui vient d'arriver (il diminue de moitié en 30 s) ou la peur mesurée par `Atmosphere`, la plus forte des deux.
En montée, une chose passe si intensité + poids tient sous un plafond qui grimpe de 0,4 à 1,2 en 3 min. À 0,7, c'est le sommet.

Ce qui frappe sans demander (attaque, aggravation, équipier emporté...) est entendu sur le bus d'événements et pèse aussi : liste `Events` des réglages.

| Pont | Rôle | Sans lui |
|---|---|---|
| `PacingAtmosphereBridge` | La peur mesure l'intensité ; les phases d'Atmosphere suivent le directeur ; malaise léger en montée ; frayeur contre le silence. | Atmosphere garde son propre rythme court, l'intensité vient des seuls événements. |
| `PacingCreatureBridge` | Créatures plus hardies en montée, plus timides quand le joueur va mal. | Agressivité inchangée. |
| `PacingShipLifeBridge` | Un petit événement du vaisseau contre le silence. | Seulement les sons. |
| `PacingZoneBridge` | La salle de commandes est un refuge (`RefugeZones`, `DefaultGame.ini`). | Pas de refuge pour le directeur. |
| `PacingCombatBridge` | Sous 60 % de vie : calmes plus longs, moins de choses à la fois. | La santé ne compte pas. |

Désactiver `PacingDirector` et ses cinq ponts retire tout.

## Un défaut corrigé au passage

Après le premier moment fort d'une partie, le directeur des créatures restait en « répit » jusqu'au suivant : les créatures en embuscade ne se
montraient plus, et toutes étaient 40 % moins agressives. Il entend maintenant la fin du répit.

## Régler

Project Settings > Game > Pacing Director. Rien à poser dans le niveau, aucun script à lancer. Une partie chargée commence par une minute de calme.

| Impression | Toucher |
|---|---|
| Je n'ai jamais le temps de souffler | `Calm Seconds` plus long |
| Il ne se passe rien | `Nudge After Seconds` plus court, `Rise Seconds` plus court |
| Tout arrive encore en même temps | `Ceiling Start` plus bas, `Load` du genre en cause plus haut |
| Un système n'arrive jamais | son `Max Wait Seconds` plus court |

Console : `pacing.debug 1` (à l'écran), `pacing.status`, `pacing.history` (ce qui est arrivé, ce qui a attendu), `pacing.phase calm|rising|crest`,
`pacing.nudge 2`, `pacing.on 0|1` pour comparer avec et sans. Il est coupé dans `L_TestGallery`, où tout doit arriver sur demande : y taper `pacing.on 1`.
Tant qu'il tourne, `atmo.tension.phase` est aussitôt corrigé : utiliser `pacing.phase`.

## Vérifier sans Unreal

`python3 Tools/Pacing/run_pacing.py --check` compile les vrais fichiers de règles du plugin et joue 200 parties de 3 h avec et sans directeur.
Le vaisseau et le joueur y sont des hypothèses : cela montre ce que font les règles, pas que le jeu fait peur.

| Sur ces parties simulées, par heure | Sans | Avec |
|---|---|---|
| Deux menaces différentes à moins de 20 s | 6,7 | 2,4 |
| Pannes | 16,4 | 15,7 |
| Sommets | 11,6 | 8,4 |
| Plus long silence en sortie | 4,9 min | 4,3 min |

## Ajouter un système qui frappe

Demander juste avant (`GetWait`), prévenir juste après (`Report`), avec un genre du tableau ou un nouveau à ajouter dans `Kinds`. Un genre inconnu
n'est jamais retenu. Seulement pour ce qui vient tout seul.
