#!/usr/bin/env python3
"""Turns my_edits/pokemon.csv into src/data/pokemon/species_edits.h.

The game uses the types, abilities, base stats, level-up moves and evolutions
from the CSV instead of the ones in src/data/pokemon/. The formats are explained
in my_edits/HOW_TO_EDIT_POKEMON.txt. Usage: species_csv_to_header.py CSV OUT
"""
import csv
import difflib
import io
import re
import sys

ID = "ID (do not change)"
STATS = [("HP", "baseHP"), ("Attack", "baseAttack"), ("Defense", "baseDefense"),
         ("Sp. Atk", "baseSpAttack"), ("Sp. Def", "baseSpDefense"), ("Speed", "baseSpeed")]
ABILITIES = ["Ability 1", "Ability 2", "Hidden Ability"]
MOVES, EVOS = "Level-up moves", "Evolutions"
REGIONS = "Kanto Johto Hoenn Sinnoh Unova Kalos Alola Galar Hisui Paldea".split()
SIMPLE_CONDITIONS = {
    "male": "IF_GENDER, MON_MALE", "female": "IF_GENDER, MON_FEMALE", "friendship": "IF_MIN_FRIENDSHIP, FRIENDSHIP_EVO_THRESHOLD",
    "morning": "IF_TIME, TIME_MORNING", "day": "IF_TIME, TIME_DAY", "evening": "IF_TIME, TIME_EVENING", "night": "IF_TIME, TIME_NIGHT",
    "notnight": "IF_NOT_TIME, TIME_NIGHT", "attackabovedefense": "IF_ATK_GT_DEF", "attackbelowdefense": "IF_ATK_LT_DEF",
    "attackequalsdefense": "IF_ATK_EQ_DEF",
}
TYPES = "Normal Fighting Flying Poison Ground Rock Bug Ghost Steel Fire Water Grass Electric Psychic Ice Dragon Dark Fairy".split()


def norm(text):
    return re.sub(r"[^a-z0-9]", "", text.lower())


def read_rows(path):
    raw = open(path, "rb").read()
    try:
        text = raw.decode("utf-8-sig")
    except UnicodeDecodeError:  # Excel's plain "CSV" format
        text = raw.decode("cp1252")
    first = text.split("\n", 1)[0]
    delimiter = max(",;\t", key=first.count)
    reader = csv.DictReader(io.StringIO(text, newline=""), delimiter=delimiter)
    wanted = [ID, "Name", "Type 1", "Type 2"] + ABILITIES + [s for s, _ in STATS] + [MOVES, EVOS]
    missing = [c for c in wanted if c not in (reader.fieldnames or [])]
    if missing:
        sys.exit(f"{path}: these columns are missing: {', '.join(missing)}")
    return [(i, {k: (v or "").strip() for k, v in row.items() if k}) for i, row in enumerate(reader, 2)]


def ability_lookup():
    lookup = {norm(c): "ABILITY_" + c for c in re.findall(r"\bABILITY_(\w+)", open("include/constants/abilities.h").read())}
    found = {}
    for const, name in re.findall(r'\[(ABILITY_\w+)\] =\s*\{\s*\.name = _\("([^"]*)"\)', open("src/data/abilities.h").read()):
        found.setdefault(norm(name), []).append(const)
    for name, consts in found.items():
        if name and len(consts) == 1:
            lookup[name] = consts[0]
    lookup[""] = "ABILITY_NONE"
    return lookup


def name_lookup(prefix, constants, data):
    """Accepts both the name shown in the game and the name of the constant."""
    lookup = {norm(c): prefix + c for c in re.findall(rf"\b{prefix}(\w+)", open(constants).read())}
    found = {}
    for const, name in re.findall(rf'\[({prefix}\w+)\] =\s*\{{\s*\.name = \w+\("([^"]*)"\)', open(data).read()):
        found.setdefault(norm(name), []).append(const)
    for name, consts in found.items():
        if name and len(consts) == 1:
            lookup[name] = consts[0]
    return lookup


def species_lookup(rows, known):
    lookup, names = {}, {}
    for _, row in rows:
        names.setdefault(norm(row["Name"]), []).append(row[ID])
    for name, ids in names.items():
        if name and len(ids) == 1:
            lookup[name] = ids[0]
    lookup.update({norm(c[8:]): c for c in known})
    return lookup


class Problem(Exception):
    pass


def find(value, lookup, prefix, kind):
    if not norm(value) or norm(value) not in lookup:
        options = [c[len(prefix):].replace("_", " ").title() for c in lookup.values()]
        raise Problem(f'"{value}" is not {kind}.{hint(value, options)}')
    return lookup[norm(value)]


def parse_moves(text, moves):
    out = []
    for part in filter(None, (p.strip() for p in text.split(","))):
        match = re.fullmatch(r"(\d+|evo)\s+(.+)", part, re.I)
        if not match or not (match[1].lower() == "evo" or 1 <= int(match[1]) <= 100):
            raise Problem(f'"{part}" must be a level from 1 to 100 and a move, like "7 Tackle".')
        level = 0 if match[1].lower() == "evo" else int(match[1])
        out.append((level, find(match[2], moves, "MOVE_", "a move")))
    if not out:
        raise Problem("every Pokemon needs at least one move.")
    out.sort(key=lambda m: m[0])  # The game expects the levels in order
    return ", ".join(f"{{{move}, {level}}}" for level, move in out)


def raw_code(text):
    """Rare methods and conditions are written the way the code spells them, like "IF_CRITICAL_HITS_GE 3"."""
    name, *arguments = text.split()
    if name not in re.findall(r"\b(?:EVO|IF)_\w+", open("include/constants/pokemon.h").read()) or not all(re.fullmatch(r"\w+", a) for a in arguments):
        raise Problem(f'"{text}" is not something the game knows.')
    return ", ".join([name] + arguments)


def parse_evolutions(text, species, items, moves, types):
    out = []
    for entry in filter(None, (e.strip() for e in text.split(";"))):
        if ":" not in entry:
            raise Problem(f'"{entry}" must look like "Ivysaur: Level 16".')
        target, how = entry.split(":", 1)
        target = find(target, species, "SPECIES_", "a Pokemon")
        method, *conditions = [p.strip() for p in how.split("+")]
        key = norm(method)
        if re.fullmatch(r"level\d+", key) and 1 <= int(key[5:]) <= 100:
            how = f"EVO_LEVEL, {int(key[5:])}"
        elif key == "levelup":
            how = "EVO_LEVEL, 0"
        elif key == "trade":
            how = "EVO_TRADE, 0"
        elif key == "breedingonly":
            how = "EVO_NONE, 0"
        elif method.lower().startswith("use "):
            how = "EVO_ITEM, " + find(method[4:], items, "ITEM_", "an item")
        elif method.startswith("EVO_"):
            how = raw_code(method)
        else:
            raise Problem(f'"{method}" is not a way to evolve. Use "Level 16", "Level up", "Use Fire Stone" or "Trade".')
        params = []
        for condition in conditions:
            low, key = condition.lower(), norm(condition)
            regions = {norm(r): "REGION_" + r.upper() for r in REGIONS}
            if key in SIMPLE_CONDITIONS:
                params.append(SIMPLE_CONDITIONS[key])
            elif low.startswith("holding "):
                params.append("IF_HOLD_ITEM, " + find(condition[8:], items, "ITEM_", "an item"))
            elif re.fullmatch(r"knows (\w+) type move", low):
                params.append("IF_KNOWS_MOVE_TYPE, " + find(condition.split()[1], types, "TYPE_", "a type"))
            elif low.startswith("knows "):
                params.append("IF_KNOWS_MOVE, " + find(condition[6:], moves, "MOVE_", "a move"))
            elif re.fullmatch(r"with (\w+) type in party", low):
                params.append("IF_TYPE_IN_PARTY, " + find(condition.split()[1], types, "TYPE_", "a type"))
            elif re.fullmatch(r"with .+ in party", low):
                params.append("IF_SPECIES_IN_PARTY, " + find(condition[5:-9], species, "SPECIES_", "a Pokemon"))
            elif low.startswith("not in "):
                params.append("IF_NOT_REGION, " + find(condition[7:], regions, "REGION_", "a region"))
            elif low.startswith("in "):
                params.append("IF_REGION, " + find(condition[3:], regions, "REGION_", "a region"))
            elif condition.startswith("IF_"):
                params.append(raw_code(condition))
            else:
                raise Problem(f'"{condition}" is not a condition for evolving. HOW_TO_EDIT_POKEMON.txt lists them.')
        extra = f", CONDITIONS({', '.join('{' + p + '}' for p in params)})" if params else ""
        out.append(f"{{{how}, {target}{extra}}}")
    return f"EVOLUTION({', '.join(out)})" if out else "NULL"


def hint(value, options):
    close = difflib.get_close_matches(norm(value), [norm(o) for o in options], 1)
    match = [o for o in options if close and norm(o) == close[0]]
    return f' Did you mean "{match[0]}"?' if match else ""


def main(csv_path, out_path):
    abilities = ability_lookup()
    ability_names = [c[8:].replace("_", " ").title() for c in abilities.values() if c.startswith("ABILITY_")]
    types = {norm(t): "TYPE_" + t.upper() for t in TYPES}
    moves = name_lookup("MOVE_", "include/constants/moves.h", "src/data/moves_info.h")
    items = name_lookup("ITEM_", "include/constants/items.h", "src/data/items.h")
    known = set(re.findall(r"\bSPECIES_\w+", open("include/constants/species.h").read()))
    errors, out, seen = [], [], set()

    rows = read_rows(csv_path)
    species_names = species_lookup(rows, known)
    for line, row in rows:
        species = row[ID]
        if not any(row.values()):
            continue
        where = f"line {line} ({row['Name'] or species})"
        if species not in known:
            errors.append(f'{where}: "{species}" is not a known ID. The first column must not be changed.')
            continue
        if species in seen:
            errors.append(f"{where}: {species} is in the list twice.")
        seen.add(species)

        for column, field in STATS:
            if not row[column].isdigit() or not 1 <= int(row[column]) <= 255:
                errors.append(f'{where}: {column} is "{row[column]}", but it must be a whole number from 1 to 255.')
            else:
                out.append(f"    [{species}].{field} = {int(row[column])},")
        pair = [row["Type 1"], row["Type 2"] or row["Type 1"]]
        for value in pair:
            if norm(value) not in types:
                errors.append(f'{where}: "{value}" is not a type.{hint(value, TYPES)}')
                break
        else:
            out.append(f"    [{species}].types = {{ {types[norm(pair[0])]}, {types[norm(pair[1])]} }},")
        for slot, column in enumerate(ABILITIES):
            value = "" if row[column] in ("-", "None") else row[column]
            if norm(value) not in abilities or (slot == 0 and not value):
                errors.append(f'{where}: {column} is "{value}", which is not an ability.{hint(value, ability_names)}')
            else:
                out.append(f"    [{species}].abilities[{slot}] = {abilities[norm(value)]},")

        try:
            out.append(f"    [{species}].levelUpLearnset = (const struct LevelUpMove[]) {{ {parse_moves(row[MOVES], moves)}, {{LEVEL_UP_MOVE_END, 0}} }},")
        except Problem as problem:
            errors.append(f"{where}: {MOVES}: {problem}")
        try:
            out.append(f"    [{species}].evolutions = {parse_evolutions(row[EVOS], species_names, items, moves, types)},")
        except Problem as problem:
            errors.append(f"{where}: {EVOS}: {problem}")

    if errors:
        print(f"\nThere are {len(errors)} problem(s) in {csv_path}. Fix them and build again:", file=sys.stderr)
        for error in errors[:30]:
            print("  - " + error, file=sys.stderr)
        sys.exit(1)

    with open(out_path, "w") as file:
        file.write("// Generated from my_edits/pokemon.csv by tools/species_csv. Do not edit this file, edit the CSV.\n")
        file.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
