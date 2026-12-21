# KLUTECH DISK COPY

**Version:** 0.2701  
**Copyright / Autor:** (c) Otacon86 / KLUTECH  
**Lizenz:** MIT-Lizenz (Open Source – frei nutzbar und veränderbar)

**KLUTECH DISK COPY** ist ein schnelles, hardwarenahes Disketten-Backup-, Image- und Kopierprogramm im Stil von *VGACOPY*. Es unterstützt klassische MS-DOS-Systeme ebenso wie Windows 9x und Windows NT/2000/XP+.

## Unterstützte Plattformen

- **MS-DOS 6.00+** (`BIN\DOS\KDSKCPY.EXE`): 16-Bit Real-Mode-Version mit XMS-RAM-Puffer (`HIMEM.SYS`), hardwarenahem `INT 13h`-BIOS-Zugriff und 80x25 VGA-Textmodus-Oberfläche.
- **Windows 9x (95 / 98 / ME)** (`BIN\WIN9X\KDSKCPYW.EXE`): Klassische 32-Bit Win32-GUI-Version mit FAT12-Unterstützung und Retro-Intro.
- **Windows NT / 2000 / XP und neuer** (`BIN\WINNT\KDSKCPYNT.EXE`): 32-Bit Windows-NT-Version mit direktem Laufwerkszugriff (`\\.\A:` / `\\.\B:`), Admin-Rechte-Prüfung, FAT12-Unterstützung und Retro-Intro.

---

## Ordnerstruktur

| Verzeichnis / Datei | Inhalt |
|---------------------|--------|
| `SRC\DOS\` | MS-DOS-Quelltexte (16-Bit, Open Watcom: `KHDCDOS.C`, `DISKIO.C`, `IMGFMT.C`, `UI.C`, `XMS.C`) |
| `SRC\DOS\INCLUDE\` | MS-DOS-Header-Dateien (`KDSKCPY.H`, `FILEFORMAT.H`, `GEOMETRY.H`, `VGACOPY.H`) |
| `SRC\WIN\WIN9X\` | Windows 9x-Target (`KDSKCPYW.MAK`, UI `KHDCW9X.C` / `KHDCW9X_UI.*`, `FLOPPY9X.*`, `FAT12.*`, `KDSKCPYW.RC`) |
| `SRC\WIN\WINNT\` | Windows NT-Target (`KDSKCPYNT.MAK`, UI `KDSKCPYNT.C` / `KDSKCPYNT_UI.*`, `FLOPPYNT.H` / `FLOPPYNT.C` mit `CreateFile` auf `\\.\A:` / `\\.\B:` & Admin-Rechte-Prüfung, `FAT12.*`, `KDSKCPYNT.RC`) |
| `SRC\KHINTRO\` | Wiederverwendbares Retro-Intro (`KHINTRO.H`, `KHINTRO.C`) mit Animation & 16-Bit-Digital-PCM-Audio über `waveOut` |
| `SRC\COMMON\` | Plattformunabhängiger Core (`CRC.C`, `GEOM.C`, `STRUTIL.C`, `KDCOMMON.H`) |
| `RES\` | Programmressourcen und Icons inkl. `RES\ICONS\WIN9X\MAIN.ICO` |
| `BIN\DOS\` | Build-Ausgabe MS-DOS (`KDSKCPY.EXE`) |
| `BIN\WIN9X\` | Build-Ausgabe Windows 9x (`KDSKCPYW.EXE`) |
| `BIN\WINNT\` | Build-Ausgabe Windows NT (`KDSKCPYNT.EXE`) |
| `OBJ\` | Zwischencodeobjekte (`OBJ\DOS\`, `OBJ\WIN9X\`, `OBJ\WINNT\`) |
| `SCRIPTS\make_releases.py` | Python-Skript zur Erzeugung deterministischer ZIP-Release-Archive |

---

## Funktionen

- **VGACOPY-RAM-Engine (MS-DOS / XMS):** Lädt komplette Disketten in einen 2,0 MB großen XMS-Puffer für schnelle Mehrfach-Kopien.
- **Eigenes `.M86`-Format:** 32-Byte-Header (Magic-Bytes `"MK86"`), Disketten-Geometrie, Volume-Label (bis 11 Zeichen) und automatische **CRC32-Prüfsumme** zum Schutz vor beschädigten Archivdateien – inklusive komplettem Bootsektor ab Track 0, Head 0, Sektor 1.
- **Standard-Image-Support (`.IMG` / `.IMA`):** Liest und schreibt unkomprimierte Roh-Images mit automatischer Formaterkennung anhand der Dateigröße (kompatibel zu WinImage, 86Box, PCem und DOSBox).
- **FAT12- & GUI-Unterstützung (Win9x / WinNT):** Grafische Benutzeroberfläche inkl. FAT12-Verarbeitung und integriertem Retro-Intro (`KHINTRO` mit Animation & 16-Bit-Digital-PCM-Audio über `waveOut`).
- **Laufwerksauswahl `A:` und `B:`:** Unterstützt beide Diskettenlaufwerke direkt über das Menü.
- **Hardwarenaher Zugriff:** Unter MS-DOS spurweises `INT 13h`-Lesen/Schreiben mit DMA-64KB-Boundary-sicherem Puffer, Einzel-Sektor-Fallback, Retry und Verify; unter Windows NT direkter Gerätezugriff via `CreateFile` auf `\\.\A:` / `\\.\B:` mit Sektor-Fallback.

---

## Unterstützte Diskettenformate

| Format | Typ | Zylinder | Köpfe | Sektoren/Spur | Größe (Bytes) |
| :--- | :--- | :---: | :---: | :---: | :---: |
| **360 KB** | 5,25" DD | 40 | 2 | 9 | `368.640` |
| **720 KB** | 3,5" DD | 80 | 2 | 9 | `737.280` |
| **1,2 MB** | 5,25" HD | 80 | 2 | 15 | `1.228.800` |
| **1,44 MB** | 3,5" HD | 80 | 2 | 18 | `1.474.560` |
| **1,68 MB (DMF)** | 3,5" Überformat | 80 | 2 | 21 | `1.720.320` |

---

## Systemvoraussetzungen & Hinweise zu Windows NT

### MS-DOS
- **CPU:** Intel 80386 (i386SX / i386DX) oder kompatibel
- **Arbeitsspeicher:** Mindestens 4 MB RAM (640 KB konventioneller Speicher + min. 2,0 MB freier XMS-Speicher)
- **Betriebssystem:** Ab MS-DOS 6.00, PC DOS 6.1+ oder FreeDOS mit aktivem XMS-Treiber (z. B. `DEVICE=C:\DOS\HIMEM.SYS`)
- **Grafik:** VGA-kompatible Grafikkarte (80x25 Textmodus)

### Windows 9x & Windows NT / 2000 / XP+
- **Windows 9x:** Windows 95, Windows 98 oder Windows ME (32-Bit)
- **Windows NT:** Windows NT, 2000, XP oder neuere Windows-Versionen (32-Bit)
- **Wichtiger Hinweis zu WinNT (`KDSKCPYNT.EXE`):** Der direkte Laufwerkszugriff über `\\.\A:` bzw. `\\.\B:` erfordert unter Windows NT, 2000, XP und neueren Windows-Versionen zwingend **Administrator-Rechte**. Starten Sie das Programm daher per Rechtsklick über **„Als Administrator ausführen“** (eine automatische Admin-Rechte-Prüfung über `FloppyNT_IsAdmin()` weist bei fehlenden Rechten entsprechend darauf hin).

---

## Kompilieren (Open Watcom V2)

Alle Targets werden mit **Open Watcom V2** gebaut. Setzen Sie zunächst das Watcom-Installationsverzeichnis:

```bat
set WATCOM=d:\watcom
```

### Verfügbare Build-Skripte

- **`build_dos.bat`** – Kompiliert die 16-Bit MS-DOS-Version (`KDSKCPY.MAK`) -> **`BIN\DOS\KDSKCPY.EXE`**
- **`build_win9x.bat`** – Kompiliert die Windows 9x-Version (`SRC\WIN\WIN9X\KDSKCPYW.MAK`) -> **`BIN\WIN9X\KDSKCPYW.EXE`**
- **`build_winnt.bat`** – Kompiliert die Windows NT-Version (`SRC\WIN\WINNT\KDSKCPYNT.MAK`) -> **`BIN\WINNT\KDSKCPYNT.EXE`**
- **`build_rel.bat`** – Führt den Gesamt-Build aus und erstellt anschließend die Release-Archive

---

## Release-Archive erstellen (Python)

Mit `SCRIPTS\make_releases.py` können deterministische ZIP-Archive erzeugt werden (fester Zeitstempel `1986-05-28 01:31:00`):

```bat
python SCRIPTS\make_releases.py          # alle vorhandenen Targets
python SCRIPTS\make_releases.py dos      # nur DOS
python SCRIPTS\make_releases.py win9x    # nur Win9x
python SCRIPTS\make_releases.py winnt    # nur WinNT
```

Die ZIP-Dateien werden unter `Releases\` abgelegt (z. B. `Releases\KDSKCPY-0.2701-DOS.zip`).

---

## Lizenz & Credits

- **Copyright / Autor:** (c) Otacon86 / KLUTECH
- **Lizenz:** **MIT-Lizenz** (siehe `LICENSE`). Jeder darf den Quellcode frei verwenden, anpassen und weitergeben.