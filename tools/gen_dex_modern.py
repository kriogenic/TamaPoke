#!/usr/bin/env python3
"""Generates tools/dex_data_modern.py (Pokedex 387-1025) from PokeAPI's CSVs.

  python3 tools/gen_dex_modern.py

Gens 1-3 (1-386) are still the ones in dex_data.py, curated by hand. From here
come gens 4-9 in the same format, plus what these change in the old ones:
new evolutions of old species (Magneton -> Magnezone, Eevee ->
Leafeon...) and new pre-evolutions (Budew -> Roselia...).

Rules, the same ones dex_data.py already used:
- level evolutions: their real level; by stone/item ~30; by
  trade ~40; friendship, time, move and other conditions ~25.
- several evolutions from the same species: the lowest-numbered one is the
  main one and the rest go to BRANCHES (the game picks at random).
- type: the primary one of the default form.
- species without an animated sprite in tools/sdcard/mons: they don't hatch from eggs nor are
  evolution targets (SIN_SPRITE). If an intermediate stage is missing, the previous one
  evolves directly into the next (Pidove -> Unfezant).

The CSVs are downloaded once to tools/downloads/pokeapi/ (ignored by git).
"""
import csv
import os
import subprocess
import sys
import unicodedata

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from dex_data import DEX_GEN3 as DEX_OLD  # noqa: E402  (1-386, curated by hand)

CSV_DIR = os.path.join(HERE, 'downloads', 'pokeapi')
CSV_URL = 'https://raw.githubusercontent.com/PokeAPI/pokeapi/master/data/v2/csv/{}.csv'
MONS = os.path.join(HERE, 'sdcard', 'mons')
OUT = os.path.join(HERE, 'dex_data_modern.py')

FIRST, LAST = 387, 1025
OLD_MAX = FIRST - 1

TIPOS = {
    'normal': 'normal', 'fire': 'fuego', 'water': 'agua', 'grass': 'planta',
    'electric': 'electrico', 'ice': 'hielo', 'fighting': 'lucha',
    'poison': 'veneno', 'ground': 'tierra', 'flying': 'volador',
    'psychic': 'psiquico', 'bug': 'bicho', 'rock': 'roca', 'ghost': 'fantasma',
    'dragon': 'dragon', 'dark': 'siniestro', 'steel': 'acero', 'fairy': 'hada',
}
NIVEL_OBJETO = 30
NIVEL_INTERCAMBIO = 40
NIVEL_OTRO = 25
# a line is rare if its final form reaches this base stat total
UMBRAL_RARO = 510


def tabla(nombre):
    path = os.path.join(CSV_DIR, f'{nombre}.csv')
    if not os.path.exists(path):
        os.makedirs(CSV_DIR, exist_ok=True)
        subprocess.run(['curl', '-s', '-L', '--max-time', '120', '-o', path,
                        CSV_URL.format(nombre)], check=True)
    with open(path, encoding='utf-8') as fh:
        return list(csv.DictReader(fh))


def ascii_up(s):
    s = s.replace('♀', 'F').replace('♂', 'M').replace('’', "'")  # Sirfetch’d
    s = unicodedata.normalize('NFD', s)
    s = ''.join(c for c in s if unicodedata.category(c) != 'Mn')
    return s.upper()


def nivel(fila, triggers):
    t = triggers[fila['evolution_trigger_id']]
    if t == 'level-up' and fila['minimum_level']:
        return int(fila['minimum_level'])
    if t == 'use-item':
        return NIVEL_OBJETO
    if t == 'trade':
        return NIVEL_INTERCAMBIO
    return NIVEL_OTRO


def main():
    species = {int(r['id']): r for r in tabla('pokemon_species') if int(r['id']) <= LAST}
    langs = {r['id']: r['identifier'] for r in tabla('languages')}
    en = {int(r['pokemon_species_id']): r['name'] for r in tabla('pokemon_species_names')
          if langs.get(r['local_language_id']) == 'en'}
    types = {r['id']: r['identifier'] for r in tabla('types')}
    tipo = {int(r['pokemon_id']): TIPOS[types[r['type_id']]] for r in tabla('pokemon_types')
            if r['slot'] == '1'}
    stats = {}
    for r in tabla('pokemon_stats'):
        stats.setdefault(int(r['pokemon_id']), {})[int(r['stat_id'])] = int(r['base_stat'])
    triggers = {r['id']: r['identifier'] for r in tabla('evolution_triggers')}
    evo_fila = {}  # species -> first evolution row (the oldest)
    for r in tabla('pokemon_evolution'):
        n = int(r['evolved_species_id'])
        if n not in evo_fila or int(r['id']) < int(evo_fila[n]['id']):
            evo_fila[n] = r

    def con_sprite(n):
        return n <= OLD_MAX or os.path.exists(os.path.join(MONS, f'p{n:03d}.bin'))

    # parent -> [(child, level)] edges of the whole 1-1025 tree. The approximate
    # levels (item, friendship...) stay at least 5 above the level
    # at which the parent is reached: Magneton comes at 30, Magnezone can't be at 25.
    entrada_old = {d[4]: d[5] for d in DEX_OLD if d[4]}
    real = {}
    for n, r in species.items():
        if r['evolves_from_species_id']:
            f = evo_fila.get(n)
            real[n] = (nivel(f, triggers) if f else NIVEL_OTRO,
                       bool(f and triggers[f['evolution_trigger_id']] == 'level-up' and f['minimum_level']))

    def entrada(n, depth=0):
        if n <= OLD_MAX and n in entrada_old:
            return entrada_old[n]
        if n not in real or depth > 8:
            return 0
        lvl, exacto = real[n]
        padre = int(species[n]['evolves_from_species_id'])
        return lvl if exacto else max(lvl, entrada(padre, depth + 1) + 5)

    hijos = {}
    for n in real:
        hijos.setdefault(int(species[n]['evolves_from_species_id']), []).append((n, entrada(n)))

    def destinos(n):
        """Playable children of n: skips the stages without a sprite (Pidove -> Unfezant)."""
        out = []
        for h, lvl in sorted(hijos.get(n, [])):
            if con_sprite(h):
                out.append((h, lvl))
            else:
                out += [(nieto, max(lvl, l2)) for nieto, l2 in destinos(h)]
        return out

    old_evo = {d[0]: d[4] for d in DEX_OLD}
    dex, branches, old_evos, sin_sprite = [], {}, [], set()
    for n in range(1, LAST + 1):
        ds = destinos(n)
        if n <= OLD_MAX:
            # old species: only what points to new species
            nuevos = [(h, lvl) for h, lvl in ds if h >= FIRST]
            for h, lvl in nuevos:
                if old_evo[n] == 0 and not any(o[0] == n for o in old_evos):
                    old_evos.append((n, h, lvl))
                else:
                    branches.setdefault(n, []).append(h)
            continue
        r = species[n]
        evo, lvl = (ds[0] if ds else (0, 0))
        for h, _ in ds[1:]:
            branches.setdefault(n, []).append(h)
        if not con_sprite(n):
            # without a sprite: it doesn't hatch from eggs, so it doesn't evolve either. If its
            # evolution does have a sprite (Frillish -> Jellicent) it stays as a base
            # and hatches from eggs itself.
            sin_sprite.add(n)
            evo, lvl = 0, 0
            branches.pop(n, None)
        dex.append((n, r['identifier'], ascii_up(en[n]), tipo[n], evo, lvl))

    destino_de = {h for _, _, _, _, h, _ in dex if h} | {h for _, h, _ in old_evos}
    destino_de |= {h for v in branches.values() for h in v}
    destino_de |= {d[4] for d in DEX_OLD if d[4]}

    def bst(n):
        s = stats[n]
        return sum(s.values())

    def final_bst(n, depth=0):
        hs = [h for h, _ in destinos(n)]
        if not hs or depth > 6:
            return bst(n)
        return max(final_bst(h, depth + 1) for h in hs)

    legendary, rare = set(), set()
    for n, *_ in dex:
        if n in sin_sprite or n in destino_de:
            continue
        r = species[n]
        if r['is_legendary'] == '1' or r['is_mythical'] == '1':
            legendary.add(n)
        elif final_bst(n) >= UMBRAL_RARO:
            rare.add(n)

    base_stats = {n: (stats[n][1], stats[n][2], stats[n][3], stats[n][6]) for n, *_ in dex}

    with open(OUT, 'w', encoding='utf-8') as f:
        f.write('# -*- coding: utf-8 -*-\n')
        f.write('"""GENERATED by tools/gen_dex_modern.py from PokeAPI - do not edit by hand.\n\n')
        f.write('Pokedex 387-1025 in dex_data.py\'s format, plus what these\n')
        f.write('generations change in species 1-386.\n"""\n\n')
        f.write('# num, slug, display, type, evolvesTo, level\n')
        f.write('DEX_MODERN = [\n')
        for row in dex:
            f.write(f'    {row!r},\n')
        f.write(']\n\n')
        f.write('# new evolutions of species 1-386 that didn\'t evolve: (from, to, level)\n')
        f.write(f'OLD_EVOS = {old_evos!r}\n\n')
        f.write('# extra targets (added to dex_data.py\'s BRANCHES)\n')
        f.write('BRANCHES_MODERN = {\n')
        for k in sorted(branches):
            f.write(f'    {k}: {branches[k]!r},\n')
        f.write('}\n\n')
        f.write(f'RARE_MODERN = {sorted(rare)!r}\n\n')
        f.write(f'LEGENDARY_MODERN = {sorted(legendary)!r}\n\n')
        f.write('# without an animated sprite (or unreachable): neither egg nor evolution\n')
        f.write(f'SIN_SPRITE = {sorted(sin_sprite)!r}\n\n')
        f.write('# base stats (hp, atk, def, spe)\n')
        f.write('STATS_MODERN = {\n')
        for k in sorted(base_stats):
            f.write(f'    {k}: {base_stats[k]!r},\n')
        f.write('}\n')
    print(f'saved {os.path.normpath(OUT)}: {len(dex)} species, {len(old_evos)} new '
          f'evolutions of 1-386, {sum(map(len, branches.values()))} branches, {len(rare)} rare, '
          f'{len(legendary)} legendary, {len(sin_sprite)} without a sprite')


if __name__ == '__main__':
    main()
