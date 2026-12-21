# SRC\COMMON – Plattformunabhängiger Core

Dieser Ordner enthält Code, der sowohl von der MS-DOS-Version als auch von den geplanten Windows-Versionen (Win9x / WinNT) gemeinsam genutzt wird:

- **CRC32** (`CRC.C`) – Prüfsummenberechnung für `.M86`-Image-Dateien
- **Geometrie** (`GEOM.C`) – Disketten-Geometrie-Tabelle und `Img_DetectBySize()`
- **String-Helfer** (`STRUTIL.C`) – `ToUpperCh`, `EndsWithICase`, `EnsureM86Extension`
- **Gemeinsamer Header** (`KDCOMMON.H`) – Schnittstellen-Deklarationen für den Core

Die hier enthaltene Logik ist absichtlich frei von plattformspezifischen Aufrufen (kein XMS, kein INT 13h, kein VGA, keine Win32-API).

Autor: Otacon86 / KLUTECH