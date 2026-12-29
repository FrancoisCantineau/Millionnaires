#!/usr/bin/env python3
"""Writes Content/Texts/Game.csv (the words of the content) and brings the translation files up to date.

  python3 Tools/Localization/update_texts.py                 after adding or changing a text of the game
  python3 Tools/Localization/update_texts.py --missing en    prints what is left to translate, as JSON {"key": "words"}
  python3 Tools/Localization/update_texts.py --fill en done.json    fills in translations, same shape

A new or changed text arrives with an empty translation; those already done are kept; those of texts that no longer exist are dropped.
In English, the texts of the interface start from the English words of the plugins.
"""
import json, os, sys
import texts

NATIVE = 'fr'


def main():
    args = sys.argv[1:]
    content = texts.content_texts()
    table = texts.render(texts.table_rows(content), ['Key', 'SourceString'])
    with open(texts.TABLE, 'w', encoding='utf-8', newline='') as f:
        f.write(table)
    fill = {}
    if args[:1] == ['--fill']:
        with open(args[2], encoding='utf-8') as f:
            fill = json.load(f)
    defaults = texts.cpp_defaults()
    files = texts.expected(content)
    for language in texts.languages():
        if language == NATIVE:
            continue            # the few texts written in English, kept by hand
        folder = os.path.join(texts.TEXTS, language)
        done = {(r['Namespace'], r['Key'], r['Source']): r['Translation'] for n in os.listdir(folder) if n.endswith('.csv')
                for r in texts.read(os.path.join(folder, n))}
        left, total, used = {}, 0, set()
        for name, rows in files.items():
            for row in rows:
                words = done.get((row['Namespace'], row['Key'], row['Source']), '')
                if not words and language == 'en' and name == texts.INTERFACE:
                    words = texts.escape(defaults.get(row['Key'], ''))
                if args[:2] == ['--fill', language] and row['Key'] in fill:
                    words = texts.escape(fill[row['Key']])
                    used.add(row['Key'])
                row = dict(row, Translation=words)
                total += 1
                if not words:
                    left[row['Key']] = texts.unescape(row['Source'])
                rows[rows.index({k: v for k, v in row.items() if k != 'Translation'})] = row
            with open(os.path.join(folder, name + '.csv'), 'w', encoding='utf-8', newline='') as f:
                f.write(texts.render(rows, texts.COLUMNS))
        for row in [r for rows in files.values() for r in rows]:
            row.pop('Translation', None)
        if args[:2] == ['--missing', language]:
            print(json.dumps(left, ensure_ascii=False, indent=0))
        elif args[:2] == ['--fill', language] and set(fill) - used:
            print(f'Unknown keys: {sorted(set(fill) - used)[:20]}')
        print(f'{language}: {total} texts, {len(left)} to translate', file=sys.stderr)


if __name__ == '__main__':
    main()
