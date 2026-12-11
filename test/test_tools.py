#!/usr/bin/env python3
"""Tests of the workshop tools (tools/) and of the generated files.

  python3 test/test_tools.py
"""
import importlib.util
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TOOLS = os.path.join(ROOT, 'tools')
sys.path.insert(0, TOOLS)


def nombres_gyms():
    """The gyms.h names per language: {'EN': {'leader', 'city', 'badge', 'league'}, 'ZH': ...},
    each the literal as is (with quotes), or None if that language falls back to English."""
    import test_i18n_formats as fmt
    with open(os.path.join(ROOT, 'gyms.h'), encoding='utf-8') as fh:
        gh = fh.read()
    cad = r'"(?:[^"\\]|\\.)*"'
    personas = re.findall(r'\{ (' + cad + r'), (?:TY_\w+|0xFF),', gh)  # the 72 leaders and the 45 of the league
    ciudades = re.findall(r'\}, (' + cad + '), (' + cad + r') \},', gh)
    assert len(personas) == 72 + 45 and len(ciudades) == 72, 'gyms.h without 72 gyms and 45 league members'
    en = {'leader': personas[:72], 'city': [c for c, _ in ciudades], 'badge': [b for _, b in ciudades],
          'league': personas[72:]}
    out = {'EN': en}
    for lang in fmt.LANGS[1:]:
        m = re.search(r'\bGYM_NAMES_' + lang + r'\b[^{]*\{(.*?)\n\};', gh, re.S)
        if not m:  # no table: all in English
            out[lang] = {k: [None] * len(v) for k, v in en.items()}
            continue
        todos = [None if t == 'nullptr' else t for t in fmt.ENTRY_RE.findall(m.group(1)) if not t.startswith('//')]
        assert len(todos) == 3 * 72 + 45, f'GYM_NAMES_{lang} has {len(todos)} names'
        out[lang] = {'leader': todos[:72], 'city': todos[72:144], 'badge': todos[144:216], 'league': todos[216:]}
    return out


@unittest.skipUnless(shutil.which('ffmpeg'), 'no ffmpeg')
class TestVoice(unittest.TestCase):
    """tools/voice.py leaves the recordings in the only format the board plays (voice.h)."""

    def test_convierte_a_wav_16k_mono_16_bits(self):
        import struct
        with tempfile.TemporaryDirectory() as tmp:
            src = os.path.join(tmp, 'grab.m4a')  # like the phone's: 44.1 kHz stereo, with silence in front
            subprocess.run(['ffmpeg', '-v', 'error', '-f', 'lavfi', '-i', 'anullsrc=r=44100:cl=stereo:d=1',
                            '-f', 'lavfi', '-i', 'sine=frequency=440:duration=1:sample_rate=44100',
                            '-filter_complex', '[1]aformat=channel_layouts=stereo[s];[0][s]concat=n=2:v=0:a=1',
                            src], check=True)
            out = os.path.join(tmp, 'voces')
            r = subprocess.run([sys.executable, os.path.join(TOOLS, 'voice.py'), out, '--desde', '13', src],
                               capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, r.stderr)
            with open(os.path.join(out, '13.wav'), 'rb') as fh:
                h = fh.read()
            self.assertEqual(h[:4], b'RIFF')
            fmt, ch, rate = struct.unpack('<HHI', h[20:28])
            bits = struct.unpack('<H', h[34:36])[0]
            self.assertEqual((fmt, ch, rate, bits), (1, 1, 16000, 16))
            self.assertEqual(h[36:40], b'data')  # minimal header: no LIST
            segundos = (len(h) - 44) / 32000
            self.assertLess(segundos, 1.4)  # the second of silence in front is removed
            self.assertGreater(segundos, 0.7)

    def test_una_grabacion_en_silencio_es_un_error(self):
        with tempfile.TemporaryDirectory() as tmp:
            src = os.path.join(tmp, 'mudo.m4a')
            subprocess.run(['ffmpeg', '-v', 'error', '-f', 'lavfi', '-i', 'anullsrc=r=44100:cl=mono:d=2', src],
                           check=True)
            out = os.path.join(tmp, 'voces')
            r = subprocess.run([sys.executable, os.path.join(TOOLS, 'voice.py'), out, src],
                               capture_output=True, text=True)
            self.assertNotEqual(r.returncode, 0)
            self.assertFalse(os.path.exists(os.path.join(out, '00.wav')))  # neither broken nor empty
            self.assertEqual([f for f in os.listdir(out) if f.endswith('.wav')], [])

    def test_no_pasa_de_14(self):
        r = subprocess.run([sys.executable, os.path.join(TOOLS, 'voice.py'), '/tmp/x', '--desde', '13', 'a', 'b'],
                           capture_output=True, text=True)
        self.assertNotEqual(r.returncode, 0)


@unittest.skipUnless(importlib.util.find_spec('serial'), 'no pyserial')  # send_sd.py imports it at startup
class TestSendSd(unittest.TestCase):
    def test_dir_sin_ficheros_no_sube_los_sprites(self):
        # without *.wav, "--dir voice/<friend>" uploaded all the sprites to that folder: now it stops before opening the port
        r = subprocess.run([sys.executable, os.path.join(TOOLS, 'send_sd.py'), '--port', '/dev/no-existe',
                            '--dir', 'voice/1a2b3c4d'], capture_output=True, text=True, timeout=30)
        self.assertNotEqual(r.returncode, 0)
        self.assertIn('voice/1a2b3c4d', r.stderr)
        self.assertNotIn('port /dev/no-existe', r.stdout)


class TestPrivacyCheck(unittest.TestCase):
    """It's the safety net before publishing: a misplaced argument can't end up as "clean"
    about something else (before, --tree without REV silently scanned the local files)."""

    def correr(self, *args):
        return subprocess.run([sys.executable, os.path.join(TOOLS, 'privacy_check.py'), *args],
                              capture_output=True, text=True, cwd=ROOT, stdin=subprocess.DEVNULL, timeout=60)

    def test_tree_y_commits_sin_rev_fallan(self):
        for opt in ('--tree', '--commits'):
            with self.subTest(opt=opt):
                r = self.correr(opt)
                self.assertNotEqual(r.returncode, 0, r.stdout)
                self.assertNotIn('clean', r.stdout)

    def test_argumentos_de_mas_o_desconocidos_fallan(self):
        for args in (('--tree', 'HEAD', 'otro'), ('--commits', 'HEAD', 'otro'), ('--arbol', 'HEAD'),
                     ('HEAD',), ('--hook', 'a', 'b', 'c')):
            with self.subTest(args=args):
                r = self.correr(*args)
                self.assertNotEqual(r.returncode, 0, r.stdout)
                self.assertNotIn('clean', r.stdout)


class TestToolsCompile(unittest.TestCase):
    def test_todos_los_scripts_compilan(self):
        scripts = sorted(f for f in os.listdir(TOOLS) if f.endswith('.py'))
        self.assertTrue(scripts, 'no script found in tools/')
        for name in scripts:
            with self.subTest(script=name):
                with open(os.path.join(TOOLS, name), encoding='utf-8') as fh:
                    src = fh.read()
                try:
                    compile(src, name, 'exec')
                except SyntaxError as e:
                    self.fail(f'{name} does not compile: {e}')

    def test_los_scripts_ejecutables_declaran_shebang(self):
        for name in sorted(f for f in os.listdir(TOOLS) if f.endswith('.py')):
            path = os.path.join(TOOLS, name)
            if not os.access(path, os.X_OK):
                continue
            with open(path) as fh:
                self.assertTrue(fh.readline().startswith('#!'),
                                f'{name} is executable but has no shebang')


class TestDexData(unittest.TestCase):
    """Invariants of the Pokedex data source."""

    @classmethod
    def setUpClass(cls):
        from dex_data import DEX, TYPE_ACCENTS, CLASSIC, RARE, LEGENDARY, SLUGS
        from dex_stats import BASE_STATS
        from dex_names import LOCAL_NAMES
        cls.DEX, cls.ACCENTS, cls.CLASSIC = DEX, TYPE_ACCENTS, CLASSIC
        cls.RARE, cls.LEGENDARY, cls.SLUGS = RARE, LEGENDARY, SLUGS
        cls.STATS, cls.NAMES = BASE_STATS, LOCAL_NAMES
        cls.byNum = {row[0]: row for row in DEX}

    def test_estan_las_1025_especies_sin_huecos_ni_repetidos(self):
        nums = [row[0] for row in self.DEX]
        self.assertEqual(len(nums), 1025)
        self.assertEqual(sorted(nums), list(range(1, 1026)))

    def test_los_slugs_son_unicos_y_en_minusculas(self):
        slugs = [row[1] for row in self.DEX]
        self.assertEqual(len(set(slugs)), len(slugs), 'repeated slugs')
        for s in slugs:
            self.assertEqual(s, s.lower(), f'slug with uppercase: {s}')
            self.assertTrue(s.isascii(), f'non-ASCII slug: {s}')

    def test_los_nombres_de_pantalla_son_ascii_en_mayusculas(self):
        # the firmware's GFX font has no accents or lowercase
        for num, slug, display, *_ in self.DEX:
            self.assertTrue(display.isascii(), f'{num} {display} is not ASCII')
            self.assertEqual(display, display.upper(), f'{num} {display} has lowercase')
            self.assertLessEqual(len(display), 12, f'{num} {display} does not fit on screen')

    def test_las_evoluciones_apuntan_a_especies_reales(self):
        for num, slug, display, tipo, evo, lvl in self.DEX:
            if evo:
                self.assertIn(evo, self.byNum, f'{display} evolves into {evo}, which does not exist')
                self.assertNotEqual(evo, num, f'{display} evolves into itself')
                self.assertGreater(lvl, 0, f'{display} evolves without a level')
            else:
                self.assertEqual(lvl, 0, f'{display} is a final form but has level {lvl}')

    def test_ninguna_cadena_evolutiva_hace_bucle(self):
        for num in self.byNum:
            seen, cur = set(), num
            while cur and self.byNum[cur][4]:
                self.assertNotIn(cur, seen, f'evolution loop from {num}')
                seen.add(cur)
                cur = self.byNum[cur][4]
                self.assertLessEqual(len(seen), 5, f'chain too long from {num}')

    def test_todos_los_tipos_tienen_color(self):
        for num, slug, display, tipo, *_ in self.DEX:
            self.assertIn(tipo, self.ACCENTS, f'{display}: type "{tipo}" without a colour')

    def test_los_colores_son_hex_de_6_digitos(self):
        for tipo, col in self.ACCENTS.items():
            self.assertRegex(col, r'^#[0-9a-fA-F]{6}$', f'odd colour in {tipo}: {col}')

    def test_las_rarezas_apuntan_a_formas_base(self):
        evolucionadas = {row[4] for row in self.DEX if row[4]}
        for num in sorted(self.RARE | self.LEGENDARY):
            self.assertIn(num, self.byNum, f'rarity for a nonexistent species: {num}')
            self.assertNotIn(num, evolucionadas,
                             f'{self.byNum[num][2]} only comes from evolution: the rarity is useless')
        self.assertFalse(self.RARE & self.LEGENDARY, 'a species cannot be rare and legendary')

    def test_los_iniciales_clasicos_existen(self):
        from dex_data import BRANCHES
        evolucionadas = {row[4] for row in self.DEX if row[4]} | {t for v in BRANCHES.values() for t in v}
        for num in self.CLASSIC:
            self.assertIn(num, self.byNum, f'inicial inexistente: {num}')
            self.assertNotIn(num, evolucionadas, f'{self.byNum[num][2]} cannot be a starter')

    def test_hay_stats_base_de_todas(self):
        for num in self.byNum:
            self.assertIn(num, self.STATS, f'missing stats for {self.byNum[num][2]}')
            hp, atk, dfn, spe = self.STATS[num]
            for v in (hp, atk, dfn, spe):
                self.assertTrue(0 < v <= 255, f'stat out of range in {self.byNum[num][2]}: {v}')

    def test_los_nombres_traducidos_cuadran_con_su_fuente(self):
        # zh, ja and ko go in UTF-8 with a U8g2 font, so the useful limit is
        # CHARACTERS, not bytes (each hanzi, kana or hangul takes 3). es, fr, de and it
        # go with the GFX font like the English ones: uppercase ASCII, and only if
        # they aren't like the English (the equal ones fall back to DEX_TBL's).
        for num, langs in self.NAMES.items():
            self.assertIn(num, self.byNum, f'translated name of a nonexistent species: {num}')
            for lang, name in langs.items():
                self.assertIn(lang, ('zh', 'es', 'fr', 'de', 'it', 'ja', 'ko'), f'unexpected language: {lang}')
                self.assertTrue(name, f'{num} {lang} vacio')
                if lang in ('zh', 'ja', 'ko'):
                    self.assertLessEqual(len(name), 8, f'{num} {lang} does not fit on screen: {name}')
                    self.assertFalse(name.isascii(), f'{num} {lang} without its own characters: {name}')
                    continue
                self.assertTrue(name.isascii(), f'{num} {lang} is not ASCII: {name}')
                self.assertEqual(name, name.upper(), f'{num} {lang} has lowercase: {name}')
                self.assertLessEqual(len(name), 12, f'{num} {lang} does not fit on screen: {name}')
                self.assertNotEqual(name, self.byNum[num][2], f'{num} {lang} is like the English: redundant')
        # the Japanese and Korean are all there; French and German almost
        for lang, minimo in (('zh', 1025), ('ja', 1025), ('ko', 1025), ('fr', 800), ('de', 800)):
            self.assertGreaterEqual(sum(lang in v for v in self.NAMES.values()), minimo, lang)


class TestGeneratedFiles(unittest.TestCase):
    """dex.h is generated: if it doesn't match its generator, someone edited it by hand."""

    def test_gen_dex_reproduce_dex_h(self):
        tmp = tempfile.mkdtemp(prefix='tamapoke-gen-')
        try:
            shutil.copytree(TOOLS, os.path.join(tmp, 'tools'))
            r = subprocess.run([sys.executable, os.path.join(tmp, 'tools', 'gen_dex.py')],
                               capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, f'gen_dex.py failed:\n{r.stderr}')
            generated = os.path.join(tmp, 'dex.h')
            self.assertTrue(os.path.exists(generated), 'gen_dex.py did not write dex.h')
            with open(generated) as a, open(os.path.join(ROOT, 'dex.h')) as b:
                self.assertEqual(a.read(), b.read(),
                                 'dex.h does not match what tools/gen_dex.py generates '
                                 '(regenerate it instead of editing it by hand)')
        finally:
            shutil.rmtree(tmp, ignore_errors=True)

    def test_gen_mega_list_reproduce_megas_ts(self):
        archivo = 'website/lib/megas.ts'
        with tempfile.TemporaryDirectory(prefix='tamapoke-gen-') as tmp:
            shutil.copytree(TOOLS, os.path.join(tmp, 'tools'))
            mega_h = shutil.copy(os.path.join(ROOT, 'mega.h'), tmp)
            r = subprocess.run([sys.executable, os.path.join(tmp, 'tools', 'gen_mega_list.py')],
                               capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, f'gen_mega_list.py failed:\n{r.stderr}')
            with open(os.path.join(tmp, archivo), 'rb') as a, open(os.path.join(ROOT, archivo), 'rb') as b:
                generado = a.read()
                self.assertEqual(generado, b.read(), f'{archivo} does not match tools/gen_mega_list.py '
                                 '(regenerate it instead of editing it by hand)')
            with open(mega_h, encoding='utf-8') as fh:
                tabla = re.search(r'\bMEGA_FORMS\[\]\s*=\s*\{(.*?)\};', fh.read(), re.S)
            self.assertIsNotNone(tabla, 'MEGA_FORMS not found in mega.h')
            formas = sum(linea.lstrip().startswith('{') for linea in tabla.group(1).splitlines())
            entradas = sum(linea.lstrip().startswith(b'{ dex:') for linea in generado.splitlines())
            self.assertEqual(entradas, formas, f'{archivo} must include one entry per MEGA_FORMS form')

    @unittest.skipUnless(shutil.which('c++'), 'sin compilador de C++')
    def test_gen_event_ranks_reproduce_eventRanks_ts(self):
        archivo = 'website/lib/eventRanks.ts'
        with tempfile.TemporaryDirectory(prefix='tamapoke-gen-') as tmp:
            exe = os.path.join(tmp, 'gen_event_ranks')
            r = subprocess.run(['c++', '-std=c++17', '-ffp-contract=off', '-I', os.path.join(ROOT, 'test', 'shim'),
                                '-o', exe, os.path.join(TOOLS, 'gen_event_ranks.cpp')], capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, f'gen_event_ranks.cpp no compila:\n{r.stderr}')
            r = subprocess.run([exe], capture_output=True)
            self.assertEqual(r.returncode, 0, 'gen_event_ranks fallo')
        with open(os.path.join(ROOT, archivo), 'rb') as fh:
            self.assertEqual(r.stdout, fh.read(), f'{archivo} no coincide con tools/gen_event_ranks.cpp '
                             '(vuelve a generarlo en vez de editarlo a mano)')
        # 9 regiones x (sin, con legendarios) x 11 pruebas, 5 cada una, todas con nombre
        texto = r.stdout.decode('utf-8')
        nombres = set(re.findall(r'^  (\d+): \{ en: "[^"]+", zh: "[^"]+" \},$', texto, re.M))
        listas = re.findall(r'^      \[([\d, ]*)\],$', texto, re.M)
        self.assertEqual(len(listas), 9 * 2 * 11)
        for lista in listas:
            numeros = lista.split(', ')
            self.assertEqual(len(numeros), 5)
            self.assertTrue(set(numeros) <= nombres, f'sin nombre en RANK_MONS: {lista}')

    def test_gen_gyms_reproduce_gyms_h(self):
        with tempfile.TemporaryDirectory(prefix='tamapoke-gen-') as tmp:
            os.mkdir(os.path.join(tmp, 'tools'))
            for f in ('gen_gyms.py', 'gyms_data.json'):
                shutil.copy(os.path.join(TOOLS, f), os.path.join(tmp, 'tools'))
            r = subprocess.run([sys.executable, os.path.join(tmp, 'tools', 'gen_gyms.py')],
                               capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, f'gen_gyms.py failed:\n{r.stderr}')
            with open(os.path.join(tmp, 'gyms.h'), 'rb') as a, open(os.path.join(ROOT, 'gyms.h'), 'rb') as b:
                self.assertEqual(a.read(), b.read(), 'gyms.h does not match what tools/gen_gyms.py generates '
                                 '(regenerate it instead of editing it by hand)')

    def test_los_nombres_de_gyms_van_como_los_pinta_su_fuente(self):
        # Latin: the 5x7 (CP437, one byte per letter, accents in octal); Chinese, Japanese and
        # Korean: U8g2 in UTF-8
        import test_i18n_formats as fmt
        for lang, partes in nombres_gyms().items():
            for parte, lits in partes.items():
                for lit in lits:
                    if lit is None:
                        continue
                    data = fmt.literal_bytes(lit)
                    with self.subTest(idioma=lang, parte=parte, nombre=lit):
                        if lang in fmt.CJK:
                            try:
                                data.decode('utf-8')
                            except UnicodeDecodeError as e:
                                self.fail(f'{lang} {lit}: is not UTF-8 ({e})')
                        else:
                            self.assertTrue(lit.isascii(), f'{lang} {lit}: accents go in octal (CP437)')
                            self.assertFalse(fmt.utf8_multibyte(data), f'{lang} {lit}: looks like UTF-8')
                            self.assertTrue(all(b <= 0xA5 for b in data),  # 0x80-0xA5: the accented letters
                                            f'{lang} {lit}: has bytes that are not CP437 letters')

    def test_los_ficheros_generados_avisan_de_que_lo_son(self):
        for name in ('dex.h', 'species.h', 'zhfont.h', 'website/lib/megas.ts', 'website/lib/eventRanks.ts'):
            with open(os.path.join(ROOT, name), encoding='utf-8') as fh:
                head = fh.read(400)
            self.assertIn('GENERATED', head, f'{name} should say it is generated')


class TestSketchSanity(unittest.TestCase):
    """Cheap checks on the .ino that don't need compiling it."""

    @classmethod
    def setUpClass(cls):
        # the sketch is split into tabs: TamaPoke.ino and the other .ino files
        cls.ino = {}
        for nombre in sorted(f for f in os.listdir(ROOT) if f.endswith('.ino')):
            with open(os.path.join(ROOT, nombre), encoding='utf-8') as fh:
                cls.ino[nombre] = fh.read()
        assert 'TamaPoke.ino' in cls.ino

    def test_ningun_numero_de_pokedex_cabe_en_8_bits(self):
        # Since gen 2-3 there are species above 255: a uint8_t truncates them
        # silently (257 loaded the sprite of 1). No 8-bit parameters or
        # variables with a species name in the firmware.
        # (arrays like dexReg[] are byte bitmaps: those are fine)
        patron = re.compile(r'\buint8_t[\s*&]+(dex\w*|species\w*|eggTarget|evolvesTo|galleryDetail)\b(?!\s*\[)')
        fuentes = [f for f in os.listdir(ROOT) if f.endswith(('.ino', '.cpp', '.h'))]
        for nombre in fuentes:
            with open(os.path.join(ROOT, nombre), encoding='utf-8') as fh:
                for lineno, line in enumerate(fh, 1):
                    code = line.split('//')[0]
                    with self.subTest(fichero=nombre, linea=lineno):
                        self.assertIsNone(patron.search(code), f'{nombre}:{lineno}: {code.strip()}')

    def test_el_sketch_no_lleva_caracteres_no_ascii_en_literales_de_pantalla(self):
        # comments can carry whatever they want; literals can't:
        # the GFX font is ASCII and an accent comes out as garbage
        for nombre, texto in self.ino.items():
            for lineno, line in enumerate(texto.splitlines(), 1):
                code = line.split('//')[0]
                for chunk in code.split('"')[1::2]:
                    self.assertTrue(chunk.isascii(),
                                    f'{nombre}:{lineno}: non-ASCII literal: {chunk!r}')

    def test_las_llaves_estan_equilibradas(self):
        for nombre, texto in self.ino.items():
            self.assertEqual(texto.count('{'), texto.count('}'),
                             f'unbalanced braces in {nombre}')



class TestChinoEnLaFuente(unittest.TestCase):
    """All the Chinese, Japanese and Korean that's drawn is in the trimmed font (zhfont.h).

    Arduino_GFX draws nothing if the glyph is missing (nor advances the cursor), so
    a character not in the font would disappear without warning. The font
    carries only what's used: when changing a text or a name it has to be
    regenerated with tools/make_zh_font.py, and this test warns if that's forgotten.
    """

    def test_textos_y_nombres_chinos_estan_en_la_fuente(self):
        import make_zh_font

        with open(os.path.join(ROOT, 'tools', 'zh_font_chars.txt'), encoding='utf-8') as fh:
            en_fuente = set(fh.read().strip())
        usados = {chr(c) for c in make_zh_font.used_chars()}
        self.assertTrue(usados)
        faltan = ''.join(sorted(usados - en_fuente))
        self.assertFalse(faltan, f'missing from the font (python3 tools/make_zh_font.py <bdf>): {faltan}')
        self.assertIn('椪', en_fuente)  # Ogerpon's, which GB2312 didn't have
        for c in 'ピカチュウ피카츄♀':  # kana, hangul and Nidoran's
            self.assertIn(c, en_fuente)

    def test_el_codificador_de_fuentes_lee_lo_que_escribe(self):
        import make_zh_font as m

        # fake glyphs: a square, a cross, an empty one (space) and a unicode one
        cuadro = [[1] * 6 for _ in range(6)]
        cruz = [[1 if r == 3 or c == 3 else 0 for c in range(7)] for r in range(7)]
        glifos = {32: (0, 0, 0, 0, 4, []), 65: (6, 6, 1, 0, 8, cuadro), 103: (7, 7, 0, -2, 8, cruz),
                  0x4E2D: (7, 7, 0, -1, 9, cruz), 0x692A: (6, 6, 2, 1, 10, cuadro)}
        fuente = m.build_font(glifos)
        for c, g in glifos.items():
            self.assertEqual(m.decode_font(fuente, c), g, chr(c))
        self.assertIsNone(m.decode_font(fuente, 0x4E00))


class TestBuffersDeTexto(unittest.TestCase):
    """Each snprintf(buf, sizeof(buf), T(S_x), ...) fits in its buffer in ALL languages.

    The buffers were sized when every string was one byte per
    character. In UTF-8 a kana or a hangul syllable takes 3, and snprintf cuts
    silently: sometimes digits are lost ("きろく 2" for "きろく 219") and
    sometimes it cuts in the middle of a character, which the font can't draw. Neither
    the compiler nor the screen warns about it, so it's checked here with the
    worst case of each argument by its type:

      %u / %d  -> 5 digits (all arguments are 16 bits or less)
      %lu      -> 10 digits
      %s       -> whatever ARGS_S declares; an undeclared %s makes the
                  test fail, so whoever adds it thinks about how much it can take
    """

    ARGS_S = {  # what can arrive for each %s, in order
        'S_NAME_FMT': ('estrella', 'nombre_o_apodo'),
        'S_RELEASE_FMT': ('nombre',),
        'S_FAREWELL_BTN': ('nombre_o_apodo',),
        'S_RUNAWAY_BTN': ('nombre_o_apodo',),
        'S_REGION_DONE_FMT': ('region',),
        'S_VISIT_FMT': ('nombre_o_apodo',),
        'S_HOL_BIRTHDAY': ('dueño',),
        'S_SAY_LOVE': ('dueño',),
        'S_VS_FMT': ('nombre', 'nombre'),  # the two sports day rivals
        'S_GYMS_TITLE_FMT': ('region',),
        'S_ROUND_FMT': ('lider',),        # gym or league leader (gyms.h)
        'S_GOT_BADGE_FMT': ('medalla_gym',),
        'S_ALSO_GOT_FMT': ('objeto',),
        'S_GOOD_AT_FMT': ('prueba', 'prueba'),  # the two tournament events it excels at
        'S_LINK_ASK_FMT': ('nombre_o_dueño',),  # "见面": the companion of another board, or the owner if a friend
        'S_LINK_DONE_FMT': ('dueño',),           # the name the other board sends (LINK_NAME = 16)
        'S_FR_GIFT_IN_FMT': ('dueño',),          # games with a friend (friend_play.ino)
        'S_FR_GIFT_IN2_FMT': ('objeto',),
        'S_FR_GIFT_GOT_FMT': ('objeto',),
        'S_FR_TRADE_IN_FMT': ('dueño',),           # trade (friend_play.ino)
        'S_FR_TRADE_GOT_FMT': ('nombre_o_apodo',),
        'S_FR_TRADE_HAS_FMT': ('dueño',),
        'S_SHINY_NOW_FMT': ('nombre_o_apodo',),      # shiny candy (shop.ino)
        'S_FR_RACE_IN_FMT': ('dueño',),
        'S_FR_GYM_IN_FMT': ('dueño',),
        'S_FR_GO_Q_FMT': ('prueba_o_lider',),    # the race's event or the gym's leader
        'S_ML_CARRIES_FMT': ('nombre_o_apodo',), # far friends (mail_ui.ino): the messenger
        'S_ML_VISIT_Q_FMT': ('dueño',),
        'S_ML_FROM_CARD_FMT': ('dueño',),
        'S_ML_FROM_GIFT_FMT': ('dueño',),
        'S_ML_VISITED_FMT': ('dueño', 'nombre'),
        'S_G_WAIT_FMT': ('dueño',),
        'S_G_LATE_FMT': ('dueño',),
        'S_G_STAYING_FMT': ('nombre',),
        'S_G_DECLINED_FMT': ('dueño',),
        'S_G_TRAVEL_FMT': ('nombre',),
        'S_G_AT_FMT': ('nombre',),
        'S_G_AWAY_FMT': ('nombre', 'dueño'),
        'S_G_ASK_FMT': ('dueño',),
        'S_G_INVITED_FMT': ('dueño',),
        'S_G_GO_FMT': ('nombre_o_apodo', 'dueño'),
        'S_GS_WELCOME': ('dueño', 'nombre'),
        'S_MEGA_NAME_FMT': ('nombre_o_apodo', 'mega_tag'),  # the farm card (farm_ui.ino)
        'S_PGO_ITEM_FMT': ('objeto',),           # Pokemon GO Plus (pgo_ui.ino)
    }
    CIFRAS = {'u': 5, 'd': 5, 'lu': 10}
    ESPEC = re.compile(r'%0?\d*(lu|u|d|s)')

    @classmethod
    def setUpClass(cls):
        import test_i18n_formats as fmt
        from dex_data import DEX
        from dex_names import LOCAL_NAMES

        def leer(nombre):
            with open(os.path.join(ROOT, nombre), encoding='utf-8') as fh:
                return fh.read()

        cls.LANGS = fmt.LANGS
        cuerpo = re.search(r'enum\s+StrId[^{]*\{(.*?)\}', leer('i18n.h'), re.S).group(1)
        ids = re.findall(r'\b(S_[A-Z0-9_]+)\b', cuerpo)
        filas = fmt.extract_table(leer('i18n.cpp'), 'STRINGS', len(cls.LANGS))
        # nullptr (untranslated) is English, which is what T() draws
        en = filas[cls.LANGS.index('EN')]
        cls.LIT = {sid: [fila[k] if fila[k] is not None else en[k] for fila in filas]
                   for k, sid in enumerate(ids)}
        cls.ino = {f: leer(f).splitlines() for f in sorted(os.listdir(ROOT)) if f.endswith('.ino')}
        cls.APODO = int(re.search(r'char\s+nick\[(\d+)\]', leer('pet.h')).group(1)) - 1
        cls.DUENO = int(re.search(r'sizeof\(OWNER_NAME\)\s*<=\s*(\d+)', leer('config.h')).group(1)) - 1
        # gyms.h: names of leaders (and of the league) and of badges in each language; the
        # missing one comes out in English (gymLeaderName...)
        gym = nombres_gyms()

        def mas_largo(lang, *partes):
            return max(len(fmt.literal_bytes(loc or en)) for p in partes
                       for loc, en in zip(gym[lang][p], gym['EN'][p]))

        cls.GYM = {}
        for lang in cls.LANGS:
            cls.GYM[('lider', lang)] = mas_largo(lang, 'leader', 'league')
            cls.GYM[('medalla_gym', lang)] = mas_largo(lang, 'badge')
        cuerpo_items = re.search(r'StrId\s+ITEM_NAME\[\w+\]\s*=\s*\{(.*?)\}', leer('TamaPoke.ino'), re.S).group(1)
        cls.ITEMS = re.findall(r'\b(S_[A-Z0-9_]+)\b', cuerpo_items)
        base = max(len(row[2].encode()) for row in DEX)
        cls.NOMBRE = {}
        for lang in cls.LANGS:
            propios = [n[lang.lower()] for n in LOCAL_NAMES.values() if lang.lower() in n]
            cls.NOMBRE[lang] = max([base] + [len(n.encode('utf-8')) for n in propios])

    @staticmethod
    def bytes_literal(literal):
        """Bytes a C literal written as in the source takes in memory."""
        cuerpo = literal[1:-1].encode('utf-8')
        n = i = 0
        while i < len(cuerpo):
            if cuerpo[i] == 0x5C:  # backslash: \ooo octal, or \n \" \\ ...
                j = i + 1
                while j < len(cuerpo) and j < i + 4 and 0x30 <= cuerpo[j] <= 0x37:
                    j += 1
                i = j if j > i + 1 else i + 2
            else:
                i += 1
            n += 1
        return n

    def peor_caso(self, sid, li):
        lang, lit = self.LANGS[li], self.LIT[sid][li]
        total = self.bytes_literal(lit) + 1  # + terminator
        pendientes = list(self.ARGS_S.get(sid, ()))
        for m in self.ESPEC.finditer(lit):
            total -= len(m.group(0))
            if m.group(1) != 's':
                total += self.CIFRAS[m.group(1)]
                continue
            self.assertTrue(pendientes, f'{sid}: has a %s not declared in ARGS_S')
            arg = pendientes.pop(0)
            if arg == 'estrella':
                total += 1
            elif arg == 'nombre':
                total += self.NOMBRE[lang]
            elif arg == 'nombre_o_apodo':
                total += max(self.NOMBRE[lang], self.APODO)
            elif arg == 'dueño':  # OWNER_NAME (config.h, with its cap)
                total += self.DUENO
            elif arg == 'nombre_o_dueño':
                total += max(self.NOMBRE[lang], self.DUENO)
            elif arg == 'prueba_o_lider':
                total += max(max(self.bytes_literal(v[li]) for k, v in self.LIT.items() if k.startswith('S_EV_')),
                             self.GYM[('lider', lang)])
            elif arg == 'region':
                total += max(self.bytes_literal(self.LIT[f'S_REGION_{k}'][li]) for k in range(1, 10))
            elif arg in ('lider', 'medalla_gym'):
                total += self.GYM[(arg, lang)]
            elif arg == 'prueba':
                total += max(self.bytes_literal(v[li]) for k, v in self.LIT.items() if k.startswith('S_EV_'))
            elif arg == 'objeto':
                total += max(self.bytes_literal(self.LIT[s][li]) for s in self.ITEMS)
            elif arg == 'mega_tag':  # " X" / " Y" (tag[4])
                total += 3
        return total

    def test_cada_texto_formateado_cabe_en_su_buffer_en_todos_los_idiomas(self):
        llamada = re.compile(r'snprintf\((\w+),\s*sizeof\(\1\),\s*T\((S_[A-Z0-9_]+)\)')
        revisadas = 0
        for fichero, lineas in self.ino.items():
            for n, linea in enumerate(lineas, 1):
                m = llamada.search(linea.split('//')[0])
                if not m:
                    continue
                var, sid = m.groups()
                tam = next((int(d.group(1)) for k in range(n - 2, -1, -1)
                            for d in [re.search(r'\bchar\s+(?:\w+\s*\[\d+\]\s*,\s*)*' + var + r'\s*\[(\d+)\]', lineas[k])]
                            if d), None)
                if tam is None:  # global buffer: it's in the main file, which goes first
                    tam = next((int(d.group(1)) for l in self.ino['TamaPoke.ino']
                                for d in [re.match(r'char\s+' + var + r'\s*\[(\d+)\]', l)] if d), None)
                self.assertIsNotNone(tam, f'{fichero}:{n}: can\'t find the declaration of {var}')
                revisadas += 1
                for li, lang in enumerate(self.LANGS):
                    with self.subTest(fichero=fichero, linea=n, id=sid, idioma=lang):
                        peor = self.peor_caso(sid, li)
                        self.assertLessEqual(
                            peor, tam,
                            f'{fichero}:{n}: {var}[{tam}] with {sid} in {lang} needs {peor} bytes')
        self.assertGreater(revisadas, 10, 'the snprintf pattern no longer finds the calls')

if __name__ == '__main__':
    unittest.main(verbosity=2)
