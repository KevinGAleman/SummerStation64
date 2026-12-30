#!/usr/bin/env python3
"""Pictures of Cover Flow from the real menu running in the ares emulator.

    python3 tests/cover_flow_shots/shots.py prepare --pack path/to/menu/art.pak
    FLAGS=-DCOVER_FLOW_SHOTS make BUILD_DIR=build/flow/obj OUTPUT_DIR=build/flow/out \\
        N64_MKDFS_ROOT=build/flow/fs build/flow/out/N64FlashcartMenu.n64
    python3 tests/cover_flow_shots/shots.py run --ares path/to/ares

The pictures land in build/flow/png. Nothing here is committed: the covers
belong to the games' owners.
"""

import argparse
import base64
import os
import shutil
import struct
import subprocess
import time
import zlib

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(REPO, "build", "flow")
FS = os.path.join(OUT, "fs")
ROM = os.path.join(OUT, "out", "N64FlashcartMenu.n64")

GAMES = """NABE Aero Fighters Assault|NBKE Banjo-Kazooie|NB7E Banjo-Tooie|NBCE Blast Corps|NBME Bomberman 64|NBDE Bomberman Hero
NCUE Cruis'n USA|NDYE Diddy Kong Racing|NDOE Donkey Kong 64|NDME Doom 64|NFUE Conker's Bad Fur Day|CFZE F-Zero X|NGEE GoldenEye 007
NJFE Jet Force Gemini|NKIE Killer Instinct Gold|NK4E Kirby 64 - The Crystal Shards|NZSE The Legend of Zelda - Majora's Mask
CZLE The Legend of Zelda - Ocarina of Time|NKTE Mario Kart 64|CLBE Mario Party|NMWE Mario Party 2|NMVE Mario Party 3|NM8E Mario Tennis
NMFE Mario Golf|NMQE Paper Mario|NPDE Perfect Dark|NPWE Pilotwings 64|NPFE Pokemon Snap|NPOE Pokemon Stadium|NQKE Quake 64
NRZE Ridge Racer 64|NREE Resident Evil 2|NSME Super Mario 64|NALE Super Smash Bros.|NSWE Star Wars - Shadows of the Empire
NFXE Star Fox 64|NTEE 1080 Snowboarding|NTRE Top Gear Rally|NTUE Turok - Dinosaur Hunter|NWRE Wave Race 64|NWLE Waialae Country Club
NYSE Yoshi's Story|NZZZ A Homebrew Game Without a Cover""".replace("\n", "|").split("|")


def stub(title, code):
    header = bytearray(0x1000)
    header[0x00:0x10] = bytes.fromhex("80371240 0000000F 80000400 0000144B")
    header[0x20:0x34] = title.upper().encode("ascii", "replace")[:20].ljust(20)
    header[0x3B:0x3F] = code.encode("ascii")
    return bytes(header)


def pack_index(pack):
    with open(pack, "rb") as f:
        assert f.read(8) == b"SS64ART\0", "not an art pack"
        _, count, at, record = struct.unpack(">4I", f.read(16))
        f.seek(at)
        rows = [struct.unpack(">8s2I", f.read(record)[:16]) for _ in range(count)]
    return {key: (offset, size) for key, offset, size in rows}


def prepare(args):
    index = pack_index(args.pack)
    if os.path.isdir(FS):
        shutil.rmtree(FS)
    shutil.copytree(os.path.join(REPO, "filesystem"), FS)
    os.makedirs(os.path.join(FS, "roms"))
    os.makedirs(os.path.join(FS, "art"))
    covers = 0
    with open(args.pack, "rb") as pack:
        for game in GAMES:
            code, title = game.split(" ", 1)
            with open(os.path.join(FS, "roms", title + ".z64"), "wb") as f:
                f.write(stub(title, code))
            for key in (code, code[:3]):
                found = index.get(key.encode().ljust(4, b"\0") + b"c\0\0\0")
                if found:
                    pack.seek(found[0])
                    with open(os.path.join(FS, "art", code + "_c.sprite"), "wb") as f:
                        f.write(pack.read(found[1]))
                    covers += 1
                    break
            else:
                print("no cover:", code, title)
    dfs = os.path.join(OUT, "obj", "N64FlashcartMenu.dfs")
    if os.path.exists(dfs):
        os.remove(dfs)
    print(f"{len(GAMES)} games, {covers} covers")


def png(path, w, h, data):
    rows = bytearray()
    for y in range(h):
        rows.append(0)
        for (v,) in struct.iter_unpack(">H", data[y * w * 2:(y + 1) * w * 2]):
            for shift in (11, 6, 1):
                c = (v >> shift) & 31
                rows.append((c << 3) | (c >> 2))
    chunk = lambda kind, body: struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">2I5B", w, h, 8, 2, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(bytes(rows), 6)) + chunk(b"IEND", b""))


def run(args):
    name = "4mb" if args.no_pak else "8mb"
    LOG = os.path.join(OUT, f"ares-{name}.log")
    with open(LOG, "wb") as log:
        ares = subprocess.Popen([args.ares, "--system", "Nintendo 64", "--no-file-prompt",
                                 "--setting", "Input/Defocus=Allow", "--setting", "Audio/Mute=true",
                                 "--setting", f"Nintendo64/ExpansionPak={'false' if args.no_pak else 'true'}", ROM],
                                stdout=log, stderr=subprocess.STDOUT)
    began = time.time()
    try:
        while ares.poll() is None and time.time() - began < args.limit:
            time.sleep(1)
            with open(LOG, "rb") as f:
                if b"@@DONE" in f.read():
                    break
    finally:
        if ares.poll() is None:
            ares.terminate()
            ares.wait(20)
    folder = os.path.join(OUT, "png", name)
    os.makedirs(folder, exist_ok=True)
    shot, parts = None, []
    with open(LOG, encoding="latin-1") as f:
        for line in f:
            line = line.strip()
            if line.startswith("@@SHOT "):
                _, _, w, h, name = line.split(" ", 4)
                shot, parts = (int(w), int(h), name), []
            elif line.startswith("@@END") and shot:
                data = b"".join(parts)
                w, h, name = shot
                print(name, "ok" if len(data) == w * h * 2 else f"{len(data)} bytes")
                if len(data) == w * h * 2:
                    png(os.path.join(folder, name + ".png"), w, h, data)
                shot = None
            elif shot:
                try:
                    parts.append(base64.b64decode(line, validate=True))
                except ValueError:
                    pass
            elif line.startswith("@@"):
                print(line)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="step", required=True)
    s = sub.add_parser("prepare")
    s.add_argument("--pack", required=True)
    s = sub.add_parser("run")
    s.add_argument("--ares", required=True)
    s.add_argument("--limit", type=int, default=100)
    s.add_argument("--no-pak", action="store_true")
    args = p.parse_args()
    (prepare if args.step == "prepare" else run)(args)


if __name__ == "__main__":
    main()
