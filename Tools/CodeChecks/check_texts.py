#!/usr/bin/env python3
"""Every text of the game exists in every language (Docs/Localisation):
 - Content/Texts/Game.csv and the translation files are up to date with the scripts, the ship plan and the config;
 - every text is translated, with the same {placeholders} and the same number of lines;
 - every Game Texts key of the plugins has its French words in Config/DefaultGame.ini;
 - no sentence is written straight into the C++, no French in its texts;
 - the spoken lines of the tutorial stay short, words typed as passwords stay the same."""
import os, re, sys
ROOT = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'Tools', 'Localization'))
sys.dont_write_bytecode = True
import texts

UPDATE = 'run: python3 Tools/Localization/update_texts.py'
LONGEST_GUIDE_LINE = 150
# Typed by the player, or read to find what to type: the same in every language.
KEPT = re.compile(r'\b(?:ORPHEE-42|CALYPSO2187|EURYDICE0306|PRIMUM|1907|brandt)\b')
# Names shown in the editor only.
NOT_SHOWN = ('Editor', 'TestGallery', 'EnvQuery')
errors = []


def marks(words):
    return sorted(re.findall(r'\{[^{}]*\}', words))


content = texts.content_texts()
with open(texts.TABLE, encoding='utf-8', newline='') as f:
    if f.read() != texts.render(texts.table_rows(content), ['Key', 'SourceString']):
        errors.append(f'Content/Texts/Game.csv is out of date, {UPDATE}')

expected = texts.expected(content)
total = 0
for language in texts.languages():
    folder = os.path.join(texts.TEXTS, language)
    rows = {(r['Namespace'], r['Key']): r for name in sorted(os.listdir(folder)) if name.endswith('.csv') for r in texts.read(os.path.join(folder, name))}
    if language != 'fr':
        wanted = {(r['Namespace'], r['Key']): r for file in expected.values() for r in file}
        for key, row in wanted.items():
            if key not in rows or rows[key]['Source'] != row['Source']:
                errors.append(f'{language}: {row["Where"]}: missing or changed since it was translated, {UPDATE}: {row["Source"][:70]}')
        for key in rows.keys() - wanted.keys():
            errors.append(f'{language}: no longer in the game, {UPDATE}: {rows[key]["Source"][:70]}')
    for (namespace, key), row in rows.items():
        total += 1
        source, words = row['Source'], row['Translation']
        where = f'{language}: {row["Where"]}: {source[:60]!r}'
        if not words.strip():
            errors.append(f'{where}: not translated')
            continue
        if marks(source) != marks(words):
            errors.append(f'{where}: placeholders {marks(source)} became {marks(words)}')
        if source.count('\\n') != words.count('\\n'):
            errors.append(f'{where}: {source.count(chr(92) + "n")} line breaks became {words.count(chr(92) + "n")}')
        if sorted(KEPT.findall(source)) != sorted(KEPT.findall(words)):
            errors.append(f'{where}: a word the player types changed')
        if row['Where'].startswith('onboarding_setup.py') and len(source) <= LONGEST_GUIDE_LINE < len(words):
            errors.append(f'{where}: {len(words)} characters, {LONGEST_GUIDE_LINE} at most')

french = {key for namespace, key, words in texts.config_texts()}
for key in sorted(texts.cpp_defaults().keys() - french):
    errors.append(f'Config/DefaultGame.ini: no French words for the Game Texts key {key}')

LITERAL = re.compile(r'(?:LOCTEXT|INVTEXT|FText::FromString|FText::AsCultureInvariant)\s*\(((?:[^()"]|"(?:[^"\\]|\\.)*"|TEXT\()*?)\)')
for path, code in texts.cpp_sources():
    if any(part in path for part in NOT_SHOWN):
        continue
    for m in LITERAL.finditer(re.sub(r'^\s*//.*$', '', code, flags=re.M)):
        words = texts.decode_cpp(m[1])
        written_there = m[0].startswith(('INVTEXT', 'FText'))
        if re.search('[àâçéèêëîïôùûœÀÂÇÉÈÊ]', words) or (written_there and re.search(r'[A-Za-z]{3}', re.sub(r'\{[^}]*\}', '', words))):
            errors.append(f'{os.path.relpath(path, ROOT)}: use GameText::Get with English words: {m[0][:90]}')

for e in errors:
    print(e)
print(f'{len(content)} words of the content, {total} translations, {len(errors)} problem(s)')
sys.exit(1 if errors else 0)
