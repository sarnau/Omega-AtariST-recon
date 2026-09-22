#!/usr/bin/env python3
"""Report new or changed source lines wider than 79 columns.

Compares the working tree of recon/ with HEAD (or the revision given as
the first argument) and prints every added line, in a .c, .h or .s file,
that is wider than 79 columns with tabs at 8.  Lines that were already
in the file unchanged are not reported.  Exits 1 when it finds one, so
it can gate a commit.

    python3 tools/widths.py [REV]
"""
import re
import subprocess
import sys

LIMIT = 79


def main():
    rev = sys.argv[1] if len(sys.argv) > 1 else 'HEAD'
    diff = subprocess.run(
        ['git', 'diff', '-U0', rev, '--', '*.c', '*.h', '*.s'],
        capture_output=True, text=True, check=True).stdout
    path = None
    line = 0
    bad = 0
    for text in diff.splitlines():
        if text.startswith('+++ '):
            path = text[6:] if text.startswith('+++ b/') else None
        elif text.startswith('@@'):
            line = int(re.match(r'@@ -\S+ \+(\d+)', text).group(1))
        elif text.startswith('+') and path:
            body = text[1:]
            width = len(body.expandtabs(8))
            if width > LIMIT:
                print('%s:%d: %d %s' % (path, line, width, body))
                bad += 1
            line += 1
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
