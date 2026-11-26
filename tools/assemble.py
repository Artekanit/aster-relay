#!/usr/bin/env python3
"""Translate Aster Relay assembly into a C bytecode array and public symbols."""

import argparse
from pathlib import Path
import re
import struct
import sys


# The opcode names in the generated C refer to the enum in vm.h.
OPERANDS = {
    "HALT": "",
    "SET": "ri",
    "MOV": "rr",
    "ADD": "rr",
    "ADDI": "ri",
    "MULI": "ri",
    "GET": "ri",
    "PUT": "ri",
    "LOAD": "rr",
    "STORE": "rr",
    "READ": "rr",
    "JEQ": "rit",
    "JLT": "rit",
    "JMP": "t",
}
TILES = {
    ".": "TILE_FLOOR",
    "@": "TILE_FLOOR",
    "#": "TILE_WALL",
    "*": "TILE_SIGNAL",
    "^": "TILE_HAZARD",
    ">": "TILE_GATE",
}


def identifier(name):
    if not re.fullmatch(r"[A-Za-z_][A-Za-z_0-9]*", name):
        raise ValueError(f"invalid name {name}")
    return name


def register(token):
    if not re.fullmatch(r"r[0-7]", token):
        raise ValueError(f"invalid register {token}")
    return int(token[1:])


def define(symbols, name, value):
    identifier(name)
    if name in symbols:
        raise ValueError(f"duplicate name {name}")
    symbols[name] = value


def assemble(source):
    constants, labels, entries = {}, {}, {}
    instructions, rom = [], []
    map_name, rows = None, []

    for line_number, raw in enumerate(source.splitlines(), 1):
        line = raw.partition(";")[0].strip()
        if not line:
            continue
        tokens = line.split()
        try:
            if map_name is not None:
                if line != ".end":
                    rows.append(line)
                    continue
                if len(rows) != constants["ROWS"] or any(
                    len(row) != constants["COLS"] for row in rows
                ):
                    raise ValueError(f"wrong dimensions for {map_name}")
                cells = "".join(rows)
                if cells.count("@") != 1 or cells.count(">") != 1 or "*" not in cells:
                    raise ValueError(f"{map_name} needs one spawn, one uplink and signals")
                define(constants, map_name, len(rom))
                spawn = cells.index("@")
                define(constants, f"{map_name}_X", spawn % constants["COLS"])
                define(constants, f"{map_name}_Y", spawn // constants["COLS"])
                rom.extend(constants[TILES[cell]] for cell in cells)
                map_name = None
                rows = []
            elif tokens[0] == ".const" and len(tokens) == 3:
                define(constants, tokens[1], int(tokens[2], 0))
            elif tokens[0] == ".entry" and len(tokens) == 3:
                define(entries, tokens[1], identifier(tokens[2]))
            elif tokens[0] == ".map" and len(tokens) == 2:
                map_name = identifier(tokens[1])
            elif line.endswith(":"):
                define(labels, line[:-1], len(instructions))
            elif tokens[0] in OPERANDS:
                instructions.append((line_number, tokens))
            else:
                raise ValueError(f"unknown instruction or directive: {line}")
        except (ValueError, KeyError) as error:
            raise ValueError(f"line {line_number}: {error}") from error

    if map_name is not None:
        raise ValueError(f"unterminated map {map_name}")
    if not instructions or len(instructions) > 65535:
        raise ValueError("the program needs 1–65535 instructions")
    for name, label in entries.items():
        define(constants, f"ENTRY_{name}", labels[label])
    code = [encode(tokens, labels, constants, line) for line, tokens in instructions]
    return constants, code, rom


def encode(tokens, labels, constants, line):
    opcode, *args = tokens
    try:
        if len(args) != len(OPERANDS[opcode]):
            raise ValueError(f"wrong number of operands for {opcode}")
        a, b, c, word = 0, 0, 0, 0
        if args and OPERANDS[opcode].startswith("r"):
            a = register(args[0])
        if OPERANDS[opcode] == "rr":
            b = register(args[1])
        if "i" in OPERANDS[opcode]:
            word = constants[args[1]] if args[1] in constants else int(args[1], 0)
        if OPERANDS[opcode] == "rit":
            target = labels[args[2]]
            b, c = target & 255, target >> 8
        if opcode == "JMP":
            word = labels[args[0]]
        octets = struct.pack("<BBBi", a, b, c, word)
        operands = ", ".join(map(str, octets))
        return f"    VM_{opcode}, {operands},"
    except (ValueError, KeyError, struct.error) as error:
        raise ValueError(f"line {line}: {error}") from error


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("header", type=Path)
    parser.add_argument("module", type=Path)
    args = parser.parse_args()
    try:
        constants, code, rom = assemble(args.source.read_text(encoding="utf-8"))
    except (ValueError, KeyError) as error:
        sys.exit(f"{args.source}: {error}")

    symbols = "".join(f"#define ASTER_{name} ({value})\n" for name, value in constants.items())
    args.header.write_text(
        "/* Generated from logic/relay.asm. */\n"
        "#ifndef ASTER_RULES_H\n#define ASTER_RULES_H\n\n"
        '#include "vm.h"\n\n' + symbols +
        "\nextern const VmProgram aster_program;\n\n#endif\n",
        encoding="utf-8",
    )
    rom_rows = [
        "    " + ", ".join(map(str, rom[i:i + constants["COLS"]])) + ","
        for i in range(0, len(rom), constants["COLS"])
    ]
    args.module.write_text(
        "/* Generated from logic/relay.asm. */\n"
        '#include "relay_rules.h"\n\n'
        "static const uint8_t code[] = {\n" + "\n".join(code) + "\n};\n\n"
        "static const int32_t rom[] = {\n" + "\n".join(rom_rows) + "\n};\n\n"
        f"const VmProgram aster_program = {{code, {len(code)}, rom, {len(rom)}}};\n",
        encoding="utf-8",
    )


if __name__ == "__main__":
    main()
