#!/usr/bin/env python3
"""The release notes for GitHub's releases page, from CHANGELOG.md and a template.

  tools/release_notes.py TEMPLATE [--version 2.0] [--out FILE]

The template is the notes' text with a line of its own for each part of the
changelog:

  <!-- changelog: New games -->

That line becomes the changelog's "### New games" for the version, as it is.
Put it inside <details><summary>...</summary> ... </details>, so a long part is
one line on the releases page until it's opened. `{count: New games}` anywhere
is the number of entries in that part.

Checks, and stops on a failure:
- every part of the changelog's section is in the template once, and the
  template names no part the changelog doesn't have;
- every <details> is closed;
- nothing is foldable before "## Install". The app's updater (update.c,
  notes_text) shows the notes as plain text up to that heading, in released
  versions too, and an HTML tag would show as it is written;
- the notes fit GitHub's limit for a release (125,000 characters).
"""
import argparse
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LIMIT = 125000


def changelog_parts(text, version):
    m = re.search(r'^## v' + re.escape(version) + r' \(.*\n', text, re.M)
    if not m:
        sys.exit(f'CHANGELOG.md has no "## v{version} (...)" section')
    rest = text[m.end():]
    end = re.search(r'^## ', rest, re.M)
    bits = re.split(r'^### (.+)\n', rest[:end.start()] if end else rest, flags=re.M)
    return {bits[i].strip(): bits[i + 1].strip('\n') for i in range(1, len(bits), 2)}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('template')
    ap.add_argument('--version')
    ap.add_argument('--out')
    a = ap.parse_args()
    version = a.version or open(os.path.join(ROOT, 'VERSION')).read().strip().replace('-dev', '')
    parts = changelog_parts(open(os.path.join(ROOT, 'CHANGELOG.md'), encoding='utf-8').read(), version)
    text = open(a.template, encoding='utf-8').read()

    bad = []
    named = re.findall(r'^<!-- changelog: (.+?) -->$', text, re.M)
    for p in parts:
        if named.count(p) != 1:
            bad.append(f'"{p}" is in the template {named.count(p)} times, not once')
    for p in named:
        if p not in parts:
            bad.append(f'"{p}" is in the template but not in the changelog')
    if bad:
        sys.exit('\n'.join(bad))

    text = re.sub(r'\{count: (.+?)\}', lambda m: str(len(re.findall(r'^- ', parts[m.group(1)], re.M))), text)
    text = re.sub(r'^<!-- changelog: (.+?) -->$', lambda m: parts[m.group(1)], text, flags=re.M)

    if text.count('<details>') != text.count('</details>'):
        bad.append('a <details> isn\'t closed')
    install = text.find('\n## Install')
    fold = text.find('<details>')
    if install < 0 or 0 <= fold < install:
        bad.append('"## Install" has to come before the first <details> (the updater shows what\'s above it as plain text)')
    if len(text) > LIMIT:
        bad.append(f'{len(text)} characters: GitHub takes {LIMIT}')
    if bad:
        sys.exit('\n'.join(bad))

    if a.out:
        with open(a.out, 'w', encoding='utf-8') as f:
            f.write(text)
        print(f'{a.out}: v{version}, {len(text)} characters, {text.count("<details>")} parts to open')
    else:
        sys.stdout.write(text)
    return 0


if __name__ == '__main__':
    sys.exit(main())
