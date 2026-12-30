"""The content scripts, in the order they must run. The only list: setup_game.py runs it and
Tools/CodeChecks/check_content_scripts.py checks it. A new *_content.py / *_setup.py goes here.

No `unreal` import: this file is also read outside the editor.
"""

# (script without .py, what it makes, in French: it is shown to whoever runs it)
SCRIPTS = [
    ("apply_retouches", "Joueur : interaction, lampe, vitesse, faim ; soins, rations, piles"),
    ("incidents_content", "Pannes : courant, incendie, fuite, gravité..."),
    ("dispatch_content", "Équipage, expéditions, réserves des zones"),
    ("crew_talents_content", "Métiers, talents, peurs et affinités de l'équipage"),
    ("creature_setup", "Créatures et leurs Blueprints, bruit des pas du joueur"),
    ("service_setup", "Automates et distributeurs"),
    ("sabotage_content", "Enquête de sabotage, survivants, crédits"),
    ("weapons_content", "Armes, usure, munitions, armes du joueur"),
    ("upgrades_content", "Matériaux, plans et améliorations de l'établi"),
    ("food_content", "Légumes, conserves de luxe, rations avariées"),
    ("dispatch_supplies_content", "Objets qui nourrissent et arment l'équipage"),
    ("crew_moments_setup", "Appels d'interphone, moments d'équipage, disques"),
    ("planet_weather_setup", "Météo de Saturne"),
    ("zero_gravity_setup", "Gravité instable"),
    ("deckmap_setup", "Carte du vaisseau par ponts"),
    ("metro_content", "Réseau de métro"),
    ("creature_nests_content", "Nids de créatures"),
    ("organic_growth_setup", "Végétation organique et chalumeau"),
    ("traversal_moves_setup", "Se hisser, enjamber, glisser, ramper"),
    ("stealth_setup", "Touches de la discrétion : souffle, lancer, lampe tamisée, dynamo"),
    ("onboarding_setup", "Tutoriel et voix de MERIDIAN et de Mara"),
    ("crew_voices_content", "Répliques de l'équipage et noms des sous-titres"),
    ("player_recovery_setup", "Mort, corps et relève d'équipage"),
    ("remote_operation_setup", "Drone et postes de télépilotage"),
    ("terminals_content", "Terminaux et BP_Terminal"),
    ("story_content", "Histoire du vaisseau : fragments, dossier de bord, six terminaux"),
    ("endings_content", "Fins possibles de la partie"),
    ("missions_content", "Mission sous-station B, tableau de bord"),
    ("campaign_content", "Les neuf missions suivantes et leur enchaînement"),
    ("shortcuts_content", "Raccourcis du vaisseau"),
    ("apex_creature_setup", "La Veilleuse"),
    ("sounds_setup", "Sons provisoires (en dernier : il remplit ce que les autres ont créé)"),
]

NAMES = [name for name, _ in SCRIPTS]
GALLERY = "tg_build"
