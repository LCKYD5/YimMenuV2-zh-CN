#!/usr/bin/env python3
"""Audit YimMenuV2 UI strings and merge corrections without changing the input files."""
import argparse
import collections
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
STRING = r'"((?:[^"\\\n]|\\.)*)"'
LITERAL = re.compile(STRING)
LOCALIZED = re.compile(r'(?:I18n::(?:Text|Label|Format|FormatLabel|Choices)|(?<!::)\bText)\(\s*' + STRING)
TITLE = re.compile(r'I18n::Title\s*\{\s*' + STRING + r'\s*,\s*' + STRING + r'\s*\}')
COMMAND = re.compile(r'\b\w+\s+\w+\s*[{(]\s*"[\w$]+"\s*,\s*' + STRING + r'\s*,\s*' + STRING)
WIDGET = re.compile(r'(?:Submenu::Submenu|make_(?:unique|shared)<(?:Group|Category|Button|TabItem|CollapsingHeaderItem)>|InputTextWithHint)\(\s*' + STRING)
RAW = re.compile(r'(?:ImGui::(?:Text\w*|Button|SmallButton|Selectable|BeginCombo|Input\w*|Checkbox|SetTooltip|RadioButton|BulletText|TreeNode|BeginTabItem|SeparatorText|Slider\w*|CollapsingHeader|MenuItem)|Notifications::Show)\(\s*' + STRING)
TOKEN = re.compile(r'\{[^{}]*\}|%\.2f|%[dsXf%]|[{}%|]')
EXCLUDE = {'X', 'Y', 'Z', 'English', 'YimMenuV2', '简体中文', 'XYZ', 'NULL'}

def pairs(items):
    obj = {}
    for k, v in items:
        if k in obj:
            raise ValueError(f'duplicate key: {k}')
        obj[k] = v
    return obj

def read(path):
    data = json.loads(path.read_text(encoding='utf-8-sig'), object_pairs_hook=pairs)
    if not isinstance(data, dict):
        raise ValueError(f'{path}: the root must be an object')
    for k, v in data.items():
        if not k or not isinstance(v, str) or '\x00' in k + v:
            raise ValueError(f'{path}: invalid entry {k!r}')
    return data

def write(path, obj):
    path.write_text(json.dumps(obj, ensure_ascii=False, sort_keys=True, indent=2) + '\n', encoding='utf-8')

def decode(s):
    try:
        return json.loads('"' + s + '"')
    except ValueError:
        return ''

def visible(s):
    return s and not s.startswith(('##', './', 'http')) and s not in EXCLUDE and re.search('[a-zA-Z]{2,}', re.sub(r'%[.0-9]*[a-zA-Z%]', '', s))

def scan(root):
    sites, review = collections.defaultdict(list), collections.defaultdict(list)
    for path in sorted((root / 'src').rglob('*')):
        if path.suffix not in {'.cpp', '.hpp', '.h'} or set(path.parts) & {'fonts', 'widgets', 'types', 'invoker'}:
            continue
        rel = path.relative_to(root).as_posix()
        if '/gta/data/' in rel and path.stem not in {'ModNames', 'IPL', 'RandomEvents', 'Vehicles'}:
            continue
        src = path.read_text(encoding='utf-8-sig', errors='replace')
        for m in TITLE.finditer(src):
            location = rel + ':' + str(src.count('\n', 0, m.start()) + 1)
            for token in m.groups():  # Context key and plain English fallback.
                sites[decode(token)].append(location)
        for m in COMMAND.finditer(src):
            for token in m.groups():
                text = decode(token)
                if text and not text.startswith('##'):
                    sites[text].append(rel + ':' + str(src.count('\n', 0, m.start()) + 1))
        for n, line in enumerate(src.splitlines(), 1):
            if line.lstrip().startswith(('//', '#', 'LOG', '*')) or '"' not in line:
                continue
            location = f'{rel}:{n}'
            if path.name == 'Preferences.cpp' and 'fonts.error =' in line:
                for token in LITERAL.findall(line):
                    if token:
                        sites[token].append(location)
            for regex in (LOCALIZED, WIDGET):
                for m in regex.finditer(line):
                    key = decode(m[1])
                    if key and not key.startswith('##'):
                        sites[key].append(location)
            for m in RAW.finditer(line):
                key = decode(m[1])
                if visible(key):
                    review[key].append(location)
            if 'Notifications::Show("' in line and 'I18n::' not in line:
                for m in LITERAL.finditer(line):
                    key = decode(m[1])
                    if visible(key):
                        review[key].append(location)
            if 'CommandItem>(' in line:
                for token in re.findall(r'_J,\s*' + STRING, line):
                    key = decode(token)
                    if visible(key):
                        sites[key].append(location)
            if '/features/' in rel or '/frontend/' in rel or '/gta/data/' in rel or '/backend/' in rel:
                for m in LITERAL.finditer(line):
                    key = decode(m[1])
                    if not visible(key) or line[m.end():].startswith('_J'):
                        continue
                    if re.search(r'\{(?:\(int\)\w+::\w+|-?\d+),\s*$', line[:m.start()]):
                        sites[key].append(location)
                    if '/gta/data/' in rel and path.stem in ('Vehicles', 'RandomEvents', 'IPL', 'ModNames') and key[0].isupper() and '_' not in key:
                        sites[key].append(location)
                    if path.stem == 'Transactions' and re.search(r',\s*"(?:NET_SHOP_ACTION|CATEGORY)_', line[m.end():]):
                        sites[key].append(location)
    # The dependency's built-in widget labels are wrapped in the CMake copy.
    cmake = root / 'cmake' / 'imgui.cmake'
    if cmake.exists():
        for n, line in enumerate(cmake.read_text(encoding='utf-8').splitlines(), 1):
            clean = line.replace(chr(92) + '"', '"')
            if 'foreach(label IN ITEMS' in clean:
                for token in LITERAL.findall(clean):
                    sites[token].append(f'cmake/imgui.cmake:{n}')
            for m in LOCALIZED.finditer(clean):
                if not m[0].startswith("I18n::"):
                    continue
                if m[1] != '${label}':
                    sites[m[1]].append(f'cmake/imgui.cmake:{n}')
    return sites, review

def hidden_id(text):
    start = text.find('##')
    return '' if start < 0 else text[start:]

def restore_id(key, value):
    # Mirror the runtime loader for comparisons only. Keep the user's spelling on disk.
    if not value or '##' in value:
        return value
    return value + hidden_id(key)

def audit(data, root):
    sites, review = scan(root)
    errors = []
    normalized = {k: restore_id(k, v) for k, v in data.items()}
    for k, v in normalized.items():
        if not v:
            continue
        if (len(v.encode()) > 8192 or not v.strip() or TOKEN.findall(k) != TOKEN.findall(v)
            or hidden_id(k) != hidden_id(v) or ('|' in k and '' in v.split('|'))
            or (k.startswith('##') and k != v)
            or (not k.startswith('##') and not v.partition('##')[0].strip())):
            errors.append(k)
    missing = {k: '' for k in sites if not normalized.get(k) or k == normalized[k]}
    missing.update({k: '' for k, v in normalized.items() if not v or v == k})
    return {'missing': missing, 'invalid': errors, 'review': dict(review),
            'locations': {k: sorted(set(sites.get(k, []))) for k in missing}}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=ROOT, help='project tree to scan')
    parser.add_argument('--pack', type=Path, default=ROOT / 'translations' / 'zh-CN.json')
    parser.add_argument('--merge', type=Path, help='earlier user-edited JSON with corrections to keep')
    parser.add_argument('--baseline', type=Path, help='optional original pack from the earlier version')
    parser.add_argument('--out', type=Path, default=ROOT / 'build' / 'translations')
    parser.add_argument('--strict', action='store_true', help='fail on missing or unwrapped UI strings as well')
    args = parser.parse_args()
    if not (args.root / 'src').is_dir():
        parser.error('source tree not found')
    data = read(args.pack)
    extras = {}
    if args.merge:
        old = read(args.merge)
        original = read(args.baseline) if args.baseline else {}
        for key, value in old.items():
            if value and restore_id(key, value) != restore_id(key, original.get(key)):
                if key in data:
                    data[key] = value
                else:
                    extras[key] = value
    result = audit(data, args.root)
    args.out.mkdir(parents=True, exist_ok=True)
    outputs = {'report.json': result, 'missing.json': result['missing']}
    if args.merge:
        outputs.update({'merged.json': data, 'unmatched.json': extras})
    inputs = {p.resolve() for p in (args.pack, args.merge, args.baseline) if p}
    for name, value in outputs.items():
        path = args.out / name
        if path.resolve() in inputs:
            parser.error('output would overwrite an input: ' + str(path))
        write(path, value)
    print('Translations: %d | missing: %d | review: %d | invalid: %d' %
          (len(data), len(result['missing']), len(result['review']), len(result['invalid'])))
    if result['missing'] or result['invalid'] or result['review']:
        print('See', args.out / 'report.json')
    return int(bool(result['invalid'] or (args.strict and (result['missing'] or result['review']))))

if __name__ == '__main__':
    try:
        sys.exit(main())
    except (OSError, ValueError) as e:
        print(e, file=sys.stderr)
        sys.exit(2)
