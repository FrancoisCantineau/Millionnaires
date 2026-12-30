# La fin de la partie

**Cette page dévoile la fin.** C'est une proposition : rien n'est validé tant que François n'a pas dit oui. Jamais compilé, jamais joué.

Le principe : le jeu ne finit jamais tout seul. Quand le joueur a compris que personne n'a été prévenu, il peut décider quoi faire de
l'appel de détresse du capitaine. Il peut aussi ne rien décider, et continuer à jouer.

## Ce qui se passe

1. **Comprendre.** Le joueur conclut la question « Le message en attente » du dossier de bord (`Docs/Histoire`). MERIDIAN lui dit d'où
   l'appel peut partir.
2. **Décider**, depuis un de ces deux terminaux :
   - la messagerie du capitaine, qui exige la signature d'Isadora Lenoir. Elle la donne quand on a sa confiance ;
   - la balise de secours, aux machines, qui ne demande rien. Isadora n'est donc jamais indispensable.
3. **Attendre.** Le remorqueur *Orphée* met 24 h du vaisseau, soit 30 minutes de jeu.
4. **Ouvrir, ou pas.** Il est à quai et attend sans limite. Le joueur ouvre le sas, ou dit que tout va bien et le remorqueur repart.
5. **L'épilogue.** Sept ou huit pages de texte sur fond noir. Ensuite : « Rester à bord » reprend la partie là où elle en était,
   « Nouvelle partie » recommence. Il ferme le terminal ou l'établi en cours, et si le joueur vient de tomber, il attend la relève.

| Choix | Ce qu'il faut | Fin |
|---|---|---|
| Envoyer l'appel tel quel, puis ouvrir | la signature, ou la balise | **La porte ouverte.** Tout le monde part, et ce qui respire à bord aussi. Trois semaines plus tard, un port d'Europe illumine ses quais. |
| Envoyer l'appel avec une phrase de plus, puis ouvrir | en plus, avoir conclu « Les nuits de la sous-station B » et « Ce qui pousse » | **Tous feux éteints.** On évacue dans le noir, un par un, en disant son nom. La meilleure fin, et elle a un prix. |
| Effacer l'appel (chez le capitaine seulement), ou renvoyer l'*Orphée* | rien | **État nominal.** Personne n'est venu. La nuit continue. |

Après « La porte ouverte » ou « Tous feux éteints », le sas est encore fermé : on peut choisir autrement et voir l'autre issue. L'envoi de
l'appel, l'effacement et le renvoi ne se reprennent pas (sauf en chargeant une sauvegarde).

L'épilogue ne raconte que ce qui s'est passé dans cette partie : survivants des suites rencontrés ou non, morts dans l'équipage ou non,
saboteur trouvé ou non. Il ne dit jamais qui était le saboteur, ni ce que sont les créatures et la lumière, ni ce qu'est devenu le capitaine.

## À valider par François

1. **Trois fins**, et aucune n'est tout à fait bonne.
2. **Le remorqueur *Orphée*** (c'était aussi le mot de passe de Brandt, `ORPHEE-42`).
3. **La signature d'Isadora**, contre de la confiance (40), sans objet à apporter.
4. **La balise sans signature** : c'est l'explication du trajet du capitaine.
5. **24 h d'attente**, pour que la partie continue entre l'appel et la porte.
6. **Une fin en texte**, sans cinématique. Une image ou un son peuvent venir plus tard sans toucher au reste.

## À poser à la main

Un `BP_Terminal` dans la zone des machines (`Zone.Engine`), `Definition` = `DA_Terminal_Beacon`, `Terminal Id` = `Beacon`, `Needs Power`
décoché (la balise a son propre courant). À côté de l'enregistreur `k_last`. Sans lui, il reste la messagerie du capitaine.

## Changer

Tout est dans `Content/Python/ship_story/endings.py` : étapes, choix, conditions, heures d'attente, pages.

1. Modifier le fichier. Un identifiant ne change plus une fois publié : il est dans les sauvegardes.
2. `python3 Tools/CodeChecks/check_endings.py . -v` : fins impossibles à atteindre, textes trop longs. Il affiche aussi les épilogues à relire.
3. `python3 Tools/Localization/update_texts.py`, puis traduire (`Docs/Localisation`).
4. Dans Unreal : `py endings_content.py --overwrite`.

Les répliques de l'équipage sont dans `crew_voices/lines_story.py` (`Ending.Stage`, `Ending.Chosen`), les messages de MERIDIAN et de l'*Orphée*
dans `ship_story/table.py` (fragments `e_...`), le marché d'Isadora dans `sabotage_content.py` (`Signature`).
Taille du texte, durée des fondus : Project Settings > Game > Endings.

## Essayer

`ending.status`, `ending.learn start`, `ending.choose <choix> [Captain|Beacon]`, `ending.arrive`, `ending.show <Door|Dark|Nominal>`,
`ending.reset`. Baie « Histoire du vaisseau » de `L_TestGallery`. Tests automatiques : `GameCheck.Endings`.

## Retirer

| Faire | Ce qui part |
|---|---|
| Vider `Script` dans Project Settings > Game > Endings | Le jeu ne finit plus. La balise répond « Aucun message à envoyer ». |
| Désactiver `Endings` et ses deux ponts | La même chose. Relancer `py story_content.py --overwrite`. |
| Désactiver `EndingsTerminalsBridge` | Les choix sur les terminaux. |
| Désactiver `EndingsShipWorldBridge` | La ligne « Nouvelle partie » de l'épilogue. |
