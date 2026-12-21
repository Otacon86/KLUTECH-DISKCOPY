#ifndef FLOPPYNT_H
#define FLOPPYNT_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "KDCOMMON.H"

/* ---------- Laufwerks-/Image-Zugriff fuer Windows NT (32-Bit) ----------
 * Kapselt CreateFile auf \\.\A: / \\.\B: mit sauberem Fehler-Handling.
 * Bei ERROR_ACCESS_DENIED (fehlende Admin-Rechte) wird ein Hinweis angezeigt.
 * Credits: Otacon86 / KLUTECH
 */

int FloppyNT_ReadDisk(u8 drive_letter, u8 *image_buffer, u32 image_size,
                      const GEOMETRY *geo, HWND hwnd_parent);
int FloppyNT_WriteDisk(u8 drive_letter, const u8 *image_buffer, u32 image_size,
                       const GEOMETRY *geo, HWND hwnd_parent);

/* Prueft, ob der Prozess mit Admin-Rechten laeuft (Tokenizer/ elevation). */
int FloppyNT_IsAdmin(void);

#endif /* FLOPPYNT_H */