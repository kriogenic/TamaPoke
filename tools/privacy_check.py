#!/usr/bin/env python3
"""Looks for personal data before publishing (and from the pre-push hook).

Forbidden words (case-insensitive), all local and outside the repo:
  - the text values of config_private.h (name, user, coordinates...)
  - each line of .privacy_denylist (one word or phrase per line; # = comment)
  - git config user.name and user.email

  python3 tools/privacy_check.py               files that would be pushed now (index + new)
  python3 tools/privacy_check.py --tree REV    all the files of a commit
  python3 tools/privacy_check.py --commits REV commits of REV that no remote has:
                                               files, message, author and time zone (+0000)
  python3 tools/privacy_check.py --hook        what .git/hooks/pre-push calls (reads stdin)

Exits with 1 (and says where) if it finds something. Doesn't print file contents.
"""
import os
import re
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
ZERO = '0' * 40
# /secrets.csv of the Pokemon GO Plus (pgp.cpp): the device's key and blob, never into the repository
SECRETS_RE = re.compile(r'secrets.*\.csv$', re.I)


def git(*args, data=None):
    return subprocess.run(['git', *args], cwd=ROOT, input=data, capture_output=True, check=True).stdout


def terms():
    found = set()
    priv = os.path.join(ROOT, 'config_private.h')
    if os.path.exists(priv):
        with open(priv, encoding='utf-8') as fh:
            for m in re.finditer(r'#define\s+\w+\s+"([^"]+)"', fh.read()):
                found.add(m.group(1))
    deny = os.path.join(ROOT, '.privacy_denylist')
    if os.path.exists(deny):
        with open(deny, encoding='utf-8') as fh:
            for line in fh:
                line = line.strip()
                if line and not line.startswith('#'):
                    found.add(line)
    for key in ('user.name', 'user.email'):
        try:
            v = git('config', key).decode().strip()
        except subprocess.CalledProcessError:
            v = ''
        if v:
            found.add(v)
    if not found:
        sys.exit('privacy_check: no words (config_private.h or .privacy_denylist missing)')
    return sorted({t.lower().encode('utf-8') for t in found if len(t) >= 3})


def hits_in(data, words):
    low = data.lower()
    return [w.decode('utf-8') for w in words if w in low]


def scan_blobs(entries, words, label):
    """entries: [(path, blob sha, or None = read the file from disk)]"""
    bad = []
    for path, sha in entries:
        if SECRETS_RE.search(os.path.basename(path)):  # Pokemon GO Plus keys: only on the SD
            bad.append(f'{label}: {path}: Pokemon GO Plus secrets')
            continue
        if sha:
            data = git('cat-file', 'blob', sha)
        else:
            with open(os.path.join(ROOT, path), 'rb') as fh:
                data = fh.read()
        found = hits_in(data, words) + hits_in(path.encode('utf-8'), words)
        if found:
            bad.append(f'{label}: {path}: {", ".join(sorted(set(found)))}')
    return bad


def tree_entries(rev):
    out = git('ls-tree', '-r', '-z', rev).split(b'\0')
    entries = []
    for rec in out:
        if not rec:
            continue
        meta, path = rec.split(b'\t', 1)
        kind, sha = meta.split()[1:3]
        if kind == b'blob':
            entries.append((path.decode('utf-8'), sha.decode()))
    return entries


def worktree_entries():
    """What would be pushed now: tracked files + new non-ignored ones."""
    files = git('ls-files', '-z', '--cached', '--others', '--exclude-standard').split(b'\0')
    entries = []
    for f in files:
        if not f:
            continue
        path = f.decode('utf-8')
        if os.path.isfile(os.path.join(ROOT, path)):
            entries.append((path, None))
    return entries


def scan_commits(rev, words):
    bad = []
    shas = git('rev-list', rev, '--not', '--remotes').decode().split()
    for sha in shas:
        raw = git('cat-file', 'commit', sha)
        found = hits_in(raw, words)
        if found:
            bad.append(f'commit {sha[:9]}: message/author: {", ".join(sorted(set(found)))}')
        for line in raw.decode('utf-8', 'replace').splitlines():
            if not line:
                break
            m = re.match(r'(author|committer) .* ([+-]\d{4})$', line)
            if m and m.group(2) != '+0000':
                bad.append(f'commit {sha[:9]}: {m.group(1)} with time zone {m.group(2)} (must be +0000)')
        bad += scan_blobs(tree_entries(sha), words, f'commit {sha[:9]}')
    return bad


def report(bad, what):
    if bad:
        print(f'privacy_check: BLOCKED ({what})', file=sys.stderr)
        for b in bad:
            print('  ' + b, file=sys.stderr)
        return 1
    print(f'privacy_check: clean ({what})')
    return 0


USO = 'usage: privacy_check.py [--tree REV | --commits REV | --hook [REMOTE URL]]'


def main(argv):
    # exact arguments: a mistake (e.g. --tree without REV) can't end up as a "clean" for something else
    ok = (not argv or (argv[0] in ('--tree', '--commits') and len(argv) == 2)
          or (argv[0] == '--hook' and len(argv) <= 3))
    if not ok:
        print(f'privacy_check: invalid arguments: {" ".join(argv)}\n{USO}', file=sys.stderr)
        return 2
    words = terms()
    if argv and argv[0] == '--tree':
        return report(scan_blobs(tree_entries(argv[1]), words, argv[1]), f'tree {argv[1]}')
    if argv and argv[0] == '--commits':
        return report(scan_commits(argv[1], words), f'new commits of {argv[1]}')
    if argv and argv[0] == '--hook':
        remote_url = argv[2] if len(argv) > 2 else ''
        if 'socquique' in remote_url.lower():
            print('privacy_check: not pushing to the original repository', file=sys.stderr)
            return 1
        bad = []
        for line in sys.stdin.read().splitlines():
            parts = line.split()
            if len(parts) == 4 and parts[1] != ZERO:
                bad += scan_commits(parts[1], words)
        return report(bad, f'push to {remote_url}')
    return report(scan_blobs(worktree_entries(), words, 'local'), 'files that would be pushed')


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
