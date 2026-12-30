"""The terminals that hold the story, as data. story_content.py builds DA_Terminal_<id>; Engineering is built by
terminals_content.py, which takes its files here too. Texts are written with accents and lose them on screen, like
everything these old machines print.

pages: (id, title, text, lock, [(label, kind, target, revealed by knowledge)]). kind: PAGE, DOCUMENT, EXIT, or
ENDING (the choices of endings.py open from the place "target", when the Endings plugin is there; else the label alone).
lock: None or {"code", "knowledge", "hint", "lock_id"}.
"""
import unicodedata

from ship_story import table

TERMINALS = [
    {"id": "Hydroponics", "system": "MERIDIAN OS 4.1 - SERRES", "station": "HYD-02", "zone": "Zone.Food.Hydroponics",
     "pages": [
         ("main", "STATION HYD-02", "Température des bacs : 31 degrés. Consigne : 22.", None, [
             ("Journal de culture, bac 7", "DOCUMENT", "w_oswin1", None),
             ("Journal de culture, bacs 1 à 12", "DOCUMENT", "w_oswin2", None),
             ("Quitter", "EXIT", None, None)]),
     ]},
    {"id": "Infirmary", "system": "MERIDIAN OS 4.1 - INFIRMERIE", "station": "MED-01", "zone": "Zone.Medbay",
     "pages": [
         ("main", "STATION MED-01", "Lits occupés : 0. Patients enregistrés : 14.", None, [
             ("Dossiers du Dr Massa", "PAGE", "massa", None),
             ("Quitter", "EXIT", None, None)]),
         ("massa", "DOSSIERS DU DR MASSA", "Confidentiel. Secret médical.",
          {"code": "PRIMUM", "knowledge": "Knowledge.Code.MassaFiles", "hint": "Le premier mot de ce qu'on a tous juré.", "lock_id": "med01.massa"}, [
              ("Certificat de décès : É. Lenoir", "DOCUMENT", "m_lenoir", None)]),
     ]},
    {"id": "Concierge", "system": "MERIDIAN OS 4.1 - CONCIERGERIE", "station": "CON-01", "zone": "Zone.Passenger.Atrium",
     "pages": [
         ("main", "CONCIERGERIE", "Bonsoir. Le gala du pont 3 commence à 20 h. Nous restons à votre disposition.", None, [
             ("Charte des résidents", "DOCUMENT", "k_charter", None),
             ("Comité des résidents", "DOCUMENT", "v_minutes", None),
             ("Quitter", "EXIT", None, None)]),
     ]},
    {"id": "Security", "system": "MERIDIAN OS 4.1 - POSTE DE SÉCURITÉ", "station": "SEC-03", "zone": "Zone.Security",
     "pages": [
         ("main", "STATION SEC-03", "Agents de service : 0. Prochaine relève : en retard de 4 jours.", None, [
             ("Manifeste d'embarquement", "DOCUMENT", "c_manifest", None),
             ("Effectif calculé", "DOCUMENT", "c_air", None),
             ("Directives reçues", "DOCUMENT", "s_meridian", None),
             ("Journal des automatismes, J+214", "DOCUMENT", "g_minutes", None),
             ("Quitter", "EXIT", None, None)]),
     ]},
    {"id": "Captain", "system": "MERIDIAN OS 4.1 - CABINE DU CAPITAINE", "station": "CMD-00", "zone": "Zone.Command",
     "pages": [
         ("main", "STATION CMD-00", "Bonsoir, capitaine. Dernière session : J+216.", None, [
             ("Messagerie du capitaine", "PAGE", "mail", None),
             ("Quitter", "EXIT", None, None)]),
         ("mail", "MESSAGERIE DU CAPITAINE", "",
          {"code": "EURYDICE0306", "knowledge": "Knowledge.Code.CaptainLog", "hint": "Son nom, et le jour où nous sommes partis. Jour puis mois.",
           "lock_id": "cmd00.captain"}, [
              ("Copie du message de J+214, 22:03", "DOCUMENT", "k_queue", "Knowledge.Story.Queue"),
              ("", "ENDING", "Captain", None),
              ("Re: demande de retour anticipé", "DOCUMENT", "k_company", None),
              ("Rapport quotidien à la compagnie", "DOCUMENT", "c_daily", None),
              ("Journal de bord", "DOCUMENT", "k_log", None)]),
     ]},
    {"id": "Beacon", "system": "BALISE DE SECOURS - COMMANDE LOCALE", "station": "ENG-09", "zone": "Zone.Engine",
     "pages": [
         ("main", "BALISE DE SECOURS", "Alimentation : circuit auxiliaire. Antenne : prête. Signature : non demandée.", None, [
             ("Aucun message à envoyer.", "ENDING", "Beacon", None),
             ("Quitter", "EXIT", None, None)]),
     ]},
]

BOOT = ["MERIDIAN BIOS V2.03 (C) ORION CRUISE LINES", "LIAISON RÉSEAU . STATION {station}", "CHARGEMENT DU SYSTÈME..."]


def plain(text):
    """What an old screen can print."""
    for old, new in (("« ", '"'), (" »", '"'), ("«", '"'), ("»", '"'), ("œ", "oe"), ("Œ", "OE"), ("n° ", "no ")):
        text = text.replace(old, new)
    return "".join(c for c in unicodedata.normalize("NFD", text) if not unicodedata.combining(c))


def document(fragment_id):
    """(id, title, sender, date, body, teaches) of a file, ready for the screen."""
    f = table.BY_ID[fragment_id]
    return (f["id"], plain(f["title"]), plain(f["author"]).upper(), table.day_label(f), plain(f["body"]), tuple(f.get("teaches", ())))


def documents_of(terminal_id):
    return [document(f["id"]) for f in table.FRAGMENTS if f.get("on") == terminal_id]
