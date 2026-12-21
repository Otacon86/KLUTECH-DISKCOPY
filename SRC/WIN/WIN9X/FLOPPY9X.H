#ifndef FLOPPY9X_H
#define FLOPPY9X_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "KDCOMMON.H"

int Floppy9X_ReadDisk(u8 drive_letter, u8 *image_buffer, u32 image_size, const GEOMETRY *geo, HWND hwnd_parent);
int Floppy9X_WriteDisk(u8 drive_letter, const u8 *image_buffer, u32 image_size, const GEOMETRY *geo, HWND hwnd_parent);

#endif /* FLOPPY9X_H */
