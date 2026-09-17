"""Tokenizer regression tests for the CCL source compiler.

Pins the lexical behavior against corner cases we observed while
surveying the 21 ``.CAP`` files shipped on the game disk. The two
most important invariants here are:

* Keyword matching is **case-insensitive** but the emitted text is
  canonicalized back to its uppercase form from :data:`KEYWORDS` —
  the pass-2 compiler does equality checks by keyword *index* so
  the text field is only for error messages.
* Identifiers with dots and question marks (``L.DAMAGE?``,
  ``BL.SCAN``) must survive as a single token. If the tokenizer ever
  splits them at ``.`` or ``?`` the pass-1 symbol collector will
  conjure ghost symbols for the fragments.
* The token rules are the game's (``pfindtok.c``, ``ptokniz.c``,
  ``parsinit.c``): only ``gcmdlst`` words are keywords, every printable
  punctuation character belongs to a name, tabs expand to 4-column stops.

We also smoke-test the tokenizer against ``BEELINEH.CAP`` — the
richest shipped sample — so that any silent lexical regression
surfaces here rather than inside the compiler.
"""

import os
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.tools.ccl.keywords import KEYWORDS, KEYWORDS_BY_NAME  # noqa: E402
from omega_sim.tools.ccl.tokenizer import (  # noqa: E402
    CCLSyntaxError,
    LabelLine,
    StatementLine,
    Token,
    tokenize,
)


DISK = os.path.join(_REPO, 'disk')
USER_DIR = os.path.join(DISK, 'USER')


class TokenizeBasicsTest(unittest.TestCase):

    def test_blank_and_comment_lines_skipped(self):
        src = (
            '\n'
            '* this is a comment\n'
            '    \n'
            '* another\n'
        )
        self.assertEqual(tokenize(src), [])

    def test_label_line_at_column_zero(self):
        lines = tokenize('BL.SCAN\n')
        self.assertEqual(len(lines), 1)
        self.assertIsInstance(lines[0], LabelLine)
        self.assertEqual(lines[0].name, 'BL.SCAN')
        self.assertEqual(lines[0].line, 1)

    def test_statement_line_tab_indented(self):
        lines = tokenize('\tMOVE TANK FORWARD 1\n')
        self.assertEqual(len(lines), 1)
        self.assertIsInstance(lines[0], StatementLine)
        toks = lines[0].tokens
        self.assertEqual([t.text for t in toks], ['MOVE', 'TANK', 'FORWARD', '1'])
        self.assertEqual([t.kind for t in toks],
                         ['keyword', 'keyword', 'keyword', 'number'])
        self.assertEqual(toks[-1].value, 1)

    def test_keyword_case_insensitive_but_canonicalized(self):
        lines = tokenize('\tif move Move iF\n')
        toks = lines[0].tokens
        # All four words should canonicalize to the uppercase form
        # stored in KEYWORDS.
        self.assertEqual([t.text for t in toks], ['IF', 'MOVE', 'MOVE', 'IF'])
        # And their keyword_index fields should agree with the table.
        self.assertEqual(toks[0].keyword_index, KEYWORDS_BY_NAME['if'])
        self.assertEqual(toks[1].keyword_index, KEYWORDS_BY_NAME['move'])

    def test_identifier_with_dot_and_question(self):
        # L.DAMAGE? is a single token — not L + . + DAMAGE + ?.
        lines = tokenize('\tL.DAMAGE? = 0\n')
        toks = lines[0].tokens
        self.assertEqual([t.kind for t in toks], ['ident', 'keyword', 'number'])
        self.assertEqual(toks[0].text, 'L.DAMAGE?')
        self.assertEqual(toks[1].text, '=')
        self.assertEqual(toks[2].value, 0)

    def test_multi_char_operators_greedy(self):
        lines = tokenize('\tIF L.X <= 5 THEN FOO\n\tIF L.X <> 5 THEN FOO\n'
                         '\tIF L.X >= 5 THEN FOO\n')
        # First statement should contain a single '<=' keyword token
        # (not '<' followed by '=') etc.
        ops = [line.tokens[2].text for line in lines]
        self.assertEqual(ops, ['<=', '<>', '>='])
        for line in lines:
            self.assertEqual(line.tokens[2].kind, 'keyword')

    def test_plus_and_minus_are_keyword_tokens(self):
        # '+' and '-' live in KEYWORDS at indices 1 and 2, the SYNTAX.DAT
        # walker consumes them as keyword bytes. The tokenizer must NOT
        # fold a '-' into a following numeric literal.
        lines = tokenize('\tL.X = - 3\n')
        toks = lines[0].tokens
        self.assertEqual([t.text for t in toks], ['L.X', '=', '-', '3'])
        self.assertEqual(toks[2].keyword_index, KEYWORDS_BY_NAME['-'])

    def test_column_and_line_tracking(self):
        lines = tokenize('\tMOVE TANK\n')
        toks = lines[0].tokens
        # edsel.c edcopy expands the tab to the 4-column stop: MOVE
        # starts at col 5, TANK at col 10.
        self.assertEqual(toks[0].line, 1)
        self.assertEqual(toks[0].col, 5)
        self.assertEqual(toks[1].col, 10)

    def test_crlf_line_endings(self):
        src = 'FOO\r\n\tMOVE TANK\r\n'
        lines = tokenize(src)
        self.assertEqual(len(lines), 2)
        self.assertIsInstance(lines[0], LabelLine)
        self.assertIsInstance(lines[1], StatementLine)

    def test_punctuation_is_a_name(self):
        # parsinit.c: every printable character except + - < = > is part
        # of a name; a lone one is a one-character name (plabelb.c).
        toks = tokenize('\tMOVE @ TANK\n')[0].tokens
        self.assertEqual([t.kind for t in toks], ['keyword', 'char', 'keyword'])
        self.assertEqual(toks[1].value, ord('@'))
        toks = tokenize('\tQUACK! = X-1\n')[0].tokens
        self.assertEqual([t.kind for t in toks], ['ident', 'keyword', 'ident'])
        self.assertEqual(toks[2].name, 'X-1')

    def test_game_name_rules(self):
        # Words outside gcmdlst/varword are names (txtres.c); SEARCH is one.
        toks = tokenize('\tSEARCH = TANKX\n')[0].tokens
        self.assertEqual([t.kind for t in toks], ['ident', 'keyword', 'sysvar'])
        # A lone letter is a one-character name, even A (cmdtab entry 9).
        self.assertEqual(tokenize('\tA\n')[0].tokens[0].kind, 'char')
        # pascnum.c: 1..3 digits are a number, stored & 0x7f.
        toks = tokenize('\tX 128 0100 2ND\n')[0].tokens
        self.assertEqual([t.kind for t in toks], ['char', 'number', 'ident', 'ident'])
        self.assertEqual(toks[1].value, 0)

    def test_long_names(self):
        # ptokniz.c: 13 characters at most.
        tokenize('\tABCDEFGHIJKLM = 1\n')
        with self.assertRaises(CCLSyntaxError):
            tokenize('\tABCDEFGHIJKLMN = 1\n')
        with self.assertRaises(CCLSyntaxError):
            tokenize('ABCDEFGHIJKLMN\n')

    def test_label_is_any_column_zero_token(self):
        # ptokinp.c: whatever starts in column 0 is a label definition.
        for text in ('FIRE', '10', 'A'):
            lines = tokenize(text + '\n')
            self.assertIsInstance(lines[0], LabelLine)
            self.assertEqual(lines[0].name, text)

    def test_indented_star_is_not_a_comment(self):
        lines = tokenize('\t* not a comment\n')
        self.assertIsInstance(lines[0], StatementLine)

    def test_label_line_with_trailing_garbage_raises(self):
        with self.assertRaises(CCLSyntaxError):
            tokenize('BL.SCAN extra\n')

    def test_user_ident_vs_keyword_disambiguation(self):
        # 'MOVE' is a keyword; 'MOVEX' should be an identifier because
        # it doesn't match any entry in the KEYWORDS table.
        lines = tokenize('\tMOVEX = 5\n')
        self.assertEqual(lines[0].tokens[0].kind, 'ident')
        self.assertEqual(lines[0].tokens[0].text, 'MOVEX')


class TokenizeBeelineCorpusTest(unittest.TestCase):
    """Tokenize the real BEELINEH.CAP and sanity-check structural counts.

    BEELINEH.CAP is the richest shipped sample — it mixes label
    definitions, comment lines, user-variable assignments, IF / THEN
    conditionals, and BRANCH TO control flow. A successful tokenize
    pass here catches most lexical regressions without needing a
    synthetic corpus.
    """

    @classmethod
    def setUpClass(cls):
        path = os.path.join(USER_DIR, 'BEELINEH.CAP')
        with open(path, 'r') as fh:
            cls.source = fh.read()
        cls.lines = tokenize(cls.source)

    def test_tokenizes_without_error(self):
        self.assertGreater(len(self.lines), 0)

    def test_expected_label_set(self):
        # These eight labels are defined in BEELINEH.CAP at column 0.
        # If the tokenizer ever forgets how to recognize a label this
        # set will shrink and the assertion fires.
        label_names = {
            ln.name for ln in self.lines if isinstance(ln, LabelLine)
        }
        expected = {
            'BEELINE', 'BL.SCAN', 'BL.NOABORT', 'BL.WATER',
            'BL.MOVE', 'BL.RANGE', 'BL.LOST', 'BL.DAMAGE',
            'BL.RESUME',
        }
        self.assertEqual(label_names, expected)

    def test_no_leftover_ident_looks_like_keyword(self):
        # An 'ident' must not be a command word or system variable name
        # (only those are classified as words by ptokniz.c).
        from omega_sim.tools.ccl.keywords import (
            COMMAND_WORDS, SYSTEM_VARIABLE_WORDS)
        for line in self.lines:
            if not isinstance(line, StatementLine):
                continue
            for tok in line.tokens:
                if tok.kind == 'ident':
                    idx = KEYWORDS_BY_NAME.get(tok.text.lower())
                    self.assertFalse(
                        idx in COMMAND_WORDS or idx in SYSTEM_VARIABLE_WORDS,
                        f'ident {tok.text!r} should have been a keyword',
                    )

    def test_every_keyword_token_has_valid_index(self):
        for line in self.lines:
            if not isinstance(line, StatementLine):
                continue
            for tok in line.tokens:
                if tok.kind == 'keyword':
                    self.assertIsNotNone(tok.keyword_index)
                    self.assertEqual(
                        KEYWORDS[tok.keyword_index].lower(),
                        tok.text.lower(),
                    )


class TokenizeAllCapFilesTest(unittest.TestCase):
    """Smoke-test: every .CAP file in disk/USER/ must tokenize cleanly.

    We're not verifying the token stream is semantically correct here —
    the compiler tests will catch that later. We're only asserting that
    no shipped file contains a character or construct the tokenizer
    refuses to handle. If this test ever fails we've found a gap in
    our lexical grammar.
    """

    def test_all_cap_files_tokenize(self):
        import glob
        cap_paths = sorted(glob.glob(os.path.join(USER_DIR, '*.CAP')))
        self.assertGreater(len(cap_paths), 0, 'no .CAP files found to test')
        for path in cap_paths:
            with self.subTest(cap=os.path.basename(path)):
                with open(path, 'r') as fh:
                    src = fh.read()
                lines = tokenize(src)
                # At minimum every shipped file contains *something* —
                # an empty result means the tokenizer silently dropped
                # the whole file.
                self.assertGreater(
                    len(lines), 0,
                    f'{os.path.basename(path)} tokenized to zero lines',
                )


if __name__ == '__main__':
    unittest.main()
