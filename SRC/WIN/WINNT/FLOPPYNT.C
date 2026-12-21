#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "FLOPPYNT.H"

/* ---------- Hilfsfunktion: Admin-Rechte pruefen ---------- */
int FloppyNT_IsAdmin(void)
{
    HANDLE hToken = NULL;
    TOKEN_ELEVATION elevation;
    DWORD dwSize = 0;
    int is_admin = 0;

    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hToken)) {
        if (GetTokenInformation(hToken, TokenElevation, &elevation,
                                sizeof(elevation), &dwSize))
        {
            is_admin = elevation.TokenIsElevated ? 1 : 0;
        }
        CloseHandle(hToken);
    }
    return is_admin;
}

/* ---------- Hilfsfunktion: Dateizeiger setzen (64-Bit offset) ---------- */
static int SeekDeviceOffset(HANDLE hDevice, u32 offset)
{
    LARGE_INTEGER li;
    li.QuadPart = (LONGLONG)offset;
    li.LowPart = SetFilePointer(hDevice, li.LowPart, &li.HighPart, FILE_BEGIN);
    if (li.LowPart == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR) {
        return 0;
    }
    return 1;
}

/* ---------- FloppyNT_ReadDisk ---------- */
int FloppyNT_ReadDisk(u8 drive_letter, u8 *image_buffer, u32 image_size,
                      const GEOMETRY *geo, HWND hwnd_parent)
{
    char dev_name[32];
    HANDLE hDevice;
    DWORD bytes_read = 0;
    int success = 0;
    DWORD err = 0;
    int is_admin;

    (void)geo;

    if (!image_buffer || image_size == 0) return 0;

    is_admin = FloppyNT_IsAdmin();

    wsprintf(dev_name, "\\\\\\.\\%c:", drive_letter);

    hDevice = CreateFile(dev_name, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                         NULL, OPEN_EXISTING,
                         FILE_FLAG_NO_BUFFERING | FILE_FLAG_WRITE_THROUGH, NULL);

    if (hDevice == INVALID_HANDLE_VALUE) {
        hDevice = CreateFile(dev_name, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                             NULL, OPEN_EXISTING, 0, NULL);
    }

    if (hDevice == INVALID_HANDLE_VALUE) {
        err = GetLastError();
        if (!is_admin && (err == ERROR_ACCESS_DENIED || err == ERROR_PRIVILEGE_NOT_HELD)) {
            char msg[320];
            wsprintf(msg,
                     "Zugriff auf Diskettenlaufwerk %c: verweigert (Fehler %lu).\n\n"
                     "Dieses Programm benötigt Administrator-Rechte, um direkt auf "
                     "das Laufwerk \\\\.\\%c: zuzugreifen.\n"
                     "Bitte starten Sie KLUTECH DISK COPY als Administrator "
                     "(Rechtsklick -> Als Administrator ausführen).",
                     drive_letter, err, drive_letter);
            MessageBox(hwnd_parent, msg, "Windows NT Floppy I/O - Admin-Rechte erforderlich",
                       MB_OK | MB_ICONERROR);
        } else {
            char msg[256];
            wsprintf(msg, "Zugriff auf Diskettenlaufwerk %c: fehlgeschlagen (Fehler %lu).\nMedium eingelegt oder Rechte prüfen.",
                     drive_letter, err);
            MessageBox(hwnd_parent, msg, "Windows NT Floppy I/O Fehler", MB_OK | MB_ICONERROR);
        }
        return 0;
    }

    if (ReadFile(hDevice, image_buffer, image_size, &bytes_read, NULL) && bytes_read == image_size) {
        success = 1;
    } else {
        DWORD sector_size = 512;
        DWORD total_sectors = image_size / sector_size;
        DWORD i;
        success = 1;
        for (i = 0; i < total_sectors; i++) {
            DWORD br = 0;
            if (!SeekDeviceOffset(hDevice, i * sector_size) ||
                !ReadFile(hDevice, image_buffer + (i * sector_size), sector_size, &br, NULL) ||
                br != sector_size) {
                success = 0;
                break;
            }
        }
    }

    CloseHandle(hDevice);

    if (!success) {
        char msg[160];
        wsprintf(msg, "Fehler beim Lesen der Diskette (Fehler %lu).", GetLastError());
        MessageBox(hwnd_parent, msg, "Floppy I/O", MB_OK | MB_ICONERROR);
    }
    return success;
}

/* ---------- FloppyNT_WriteDisk ---------- */
int FloppyNT_WriteDisk(u8 drive_letter, const u8 *image_buffer, u32 image_size,
                       const GEOMETRY *geo, HWND hwnd_parent)
{
    char dev_name[32];
    HANDLE hDevice;
    DWORD bytes_written = 0;
    int success = 0;
    DWORD err = 0;
    int is_admin;

    (void)geo;

    if (!image_buffer || image_size == 0) return 0;

    is_admin = FloppyNT_IsAdmin();

    wsprintf(dev_name, "\\\\\\.\\%c:", drive_letter);

    hDevice = CreateFile(dev_name, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                         NULL, OPEN_EXISTING,
                         FILE_FLAG_NO_BUFFERING | FILE_FLAG_WRITE_THROUGH, NULL);

    if (hDevice == INVALID_HANDLE_VALUE) {
        hDevice = CreateFile(dev_name, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                             NULL, OPEN_EXISTING, 0, NULL);
    }

    if (hDevice == INVALID_HANDLE_VALUE) {
        err = GetLastError();
        if (!is_admin && (err == ERROR_ACCESS_DENIED || err == ERROR_PRIVILEGE_NOT_HELD)) {
            char msg[320];
            wsprintf(msg,
                     "Schreibzugriff auf Diskettenlaufwerk %c: verweigert (Fehler %lu).\n\n"
                     "Dieses Programm benötigt Administrator-Rechte, um direkt auf "
                     "das Laufwerk \\\\.\\%c: zuzugreifen.\n"
                     "Bitte starten Sie KLUTECH DISK COPY als Administrator "
                     "(Rechtsklick -> Als Administrator ausführen).",
                     drive_letter, err, drive_letter);
            MessageBox(hwnd_parent, msg, "Windows NT Floppy I/O - Admin-Rechte erforderlich",
                       MB_OK | MB_ICONERROR);
        } else {
            char msg[256];
            wsprintf(msg, "Schreibzugriff auf Diskettenlaufwerk %c: fehlgeschlagen (Fehler %lu).\nSchreibschutz aktiv oder kein Medium eingelegt?",
                     drive_letter, err);
            MessageBox(hwnd_parent, msg, "Windows NT Floppy I/O Fehler", MB_OK | MB_ICONERROR);
        }
        return 0;
    }

    if (WriteFile(hDevice, image_buffer, image_size, &bytes_written, NULL) && bytes_written == image_size) {
        success = 1;
    } else {
        DWORD sector_size = 512;
        DWORD total_sectors = image_size / sector_size;
        DWORD i;
        success = 1;
        for (i = 0; i < total_sectors; i++) {
            DWORD bw = 0;
            if (!SeekDeviceOffset(hDevice, i * sector_size) ||
                !WriteFile(hDevice, image_buffer + (i * sector_size), sector_size, &bw, NULL) ||
                bw != sector_size) {
                success = 0;
                break;
            }
        }
    }

    FlushFileBuffers(hDevice);
    CloseHandle(hDevice);

    if (!success) {
        char msg[160];
        wsprintf(msg, "Fehler beim Schreiben der Diskette (Fehler %lu).", GetLastError());
        MessageBox(hwnd_parent, msg, "Floppy I/O", MB_OK | MB_ICONERROR);
    }
    return success;
}