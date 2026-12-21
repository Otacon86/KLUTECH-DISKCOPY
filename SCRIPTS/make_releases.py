#!/usr/bin/env python3
r"""make_releases.py - Erstellt ZIP-Release-Archive für KLUTECH-DISK-COPY.

Zielorte:
  Releases\KDSKCPY-0.2701-DOS.zip     aus BIN\DOS\
  Releases\KDSKCPY-0.2701-WIN9X.zip   aus BIN\WIN9X\
  Releases\KDSKCPY-0.2701-WINNT.zip   aus BIN\WINNT\

Alle ZipInfo-Einträge (Dateien und Verzeichnisse) erhalten den festen
Zeitstempel 1986-05-28 01:31:00 (date_time = (1986, 5, 28, 1, 31, 0)).
Einträge werden deterministisch sortiert.

Optional werden README.TXT und LICENSE aus dem Projekt-Root mit ins ZIP
aufgenommen, falls vorhanden.

Leere Target-Ordner werden mit einer Konsolenmeldung uebersprungen,
es sei denn --allow-empty wird angegeben.

Verwendung:
  python SCRIPTS\make_releases.py              # alle vorhandenen Targets
  python SCRIPTS\make_releases.py dos           # nur DOS
  python SCRIPTS\make_releases.py dos win9x     # gezielte Targets
  python SCRIPTS\make_releases.py --allow-empty # leere Ordner nicht ueberspringen
"""

import argparse
import os
import sys
import zipfile

VERSION = "0.2701"
PROJECT = "KDSKCPY"
FIXED_TIMESTAMP = (1986, 5, 28, 1, 31, 0)

TARGETS = {
    "dos": ("BIN/DOS", f"{PROJECT}-{VERSION}-DOS.zip"),
    "win9x": ("BIN/WIN9X", f"{PROJECT}-{VERSION}-WIN9X.zip"),
    "winnt": ("BIN/WINNT", f"{PROJECT}-{VERSION}-WINNT.zip"),
}

ROOT_FILES = ["README.TXT", "LICENSE"]


def add_file_with_fixed_ts(zf, arcname, local_path):
    """Fügt eine Datei mit festem Zeitstempel zum ZIP hinzu."""
    info = zipfile.ZipInfo(arcname, date_time=FIXED_TIMESTAMP)
    info.compress_type = zipfile.ZIP_DEFLATED
    with open(local_path, "rb") as f:
        zf.writestr(info, f.read())


def add_dir_with_fixed_ts(zf, source_dir, arc_prefix=""):
    """Fügt ein Verzeichnis rekursiv mit festen Zeitstempeln hinzu."""
    entries = []
    for dirpath, dirnames, filenames in os.walk(source_dir):
        dirnames.sort()
        filenames.sort()
        rel_dir = os.path.relpath(dirpath, source_dir)
        arc_dir = rel_dir if rel_dir != "." else ""
        # Verzeichnis-Eintrag (mit abschließendem Slash)
        if arc_dir:
            arcname = arc_prefix + arc_dir.replace("\\", "/") + "/"
            entries.append((arcname, None, True))  # directory marker
        for fn in filenames:
            local = os.path.join(dirpath, fn)
            arc = (arc_prefix + arc_dir.replace("\\", "/") + "/" + fn) if arc_dir else (arc_prefix + fn)
            entries.append((arc, local, False))

    # Deterministische Sortierung nach Arcname
    entries.sort(key=lambda e: e[0])

    for arcname, local_path, is_dir in entries:
        if is_dir:
            info = zipfile.ZipInfo(arcname, date_time=FIXED_TIMESTAMP)
            info.external_attr = (0o040755 << 16)  # Verzeichnis-Attributes
            zf.writestr(info, "")
        else:
            add_file_with_fixed_ts(zf, arcname, local_path)


def main():
    parser = argparse.ArgumentParser(
        description="Erstellt ZIP-Release-Archive für KLUTECH-DISK-COPY."
    )
    parser.add_argument(
        "targets",
        nargs="*",
        choices=list(TARGETS.keys()),
        help="Ziel-Targets (dos, win9x, winnt). Default: alle vorhandenen.",
    )
    parser.add_argument(
        "--allow-empty",
        action="store_true",
        help="Leere Target-Ordner nicht ueberspringen (ZIP wird trotzdem erstellt).",
    )
    args = parser.parse_args()

    script_dir = os.path.dirname(os.path.abspath(__file__))
    project_root = os.path.dirname(script_dir)
    releases_dir = os.path.join(project_root, "Releases")
    os.makedirs(releases_dir, exist_ok=True)

    selected = args.targets if args.targets else list(TARGETS.keys())

    for target in selected:
        source_dir, zip_name = TARGETS[target]
        source_path = os.path.join(project_root, source_dir)
        zip_path = os.path.join(releases_dir, zip_name)

        if not os.path.isdir(source_path):
            print("[SKIP] {}: Verzeichnis nicht gefunden: {}".format(target, source_path))
            continue

        # Prüfe ob Ordner leer ist (nur .gitkeep zählt als leer)
        files = []
        for dirpath, dirnames, filenames in os.walk(source_path):
            for fn in filenames:
                if fn != ".gitkeep":
                    files.append(os.path.join(dirpath, fn))

        if not files and not args.allow_empty:
            print("[SKIP] {}: Ordner ist leer (nur .gitkeep): {}".format(target, source_path))
            continue

        print("[BUILD] {}: erstelle {}".format(target, zip_path))

        with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED) as zf:
            # Root-Dateien hinzufügen
            for root_file in ROOT_FILES:
                root_path = os.path.join(project_root, root_file)
                if os.path.isfile(root_path):
                    add_file_with_fixed_ts(zf, root_file, root_path)

            # Target-Verzeichnis hinzufügen
            arc_prefix = target.upper() + "/"
            add_dir_with_fixed_ts(zf, source_path, arc_prefix=arc_prefix)

        print("[DONE] {}: {} erstellt".format(target, zip_path))


if __name__ == "__main__":
    main()