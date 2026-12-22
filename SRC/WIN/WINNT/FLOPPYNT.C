#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "FLOPPYNT.H"

#ifndef TOKEN_ELEVATION_TYPE_DEFINED
#define TOKEN_ELEVATION_TYPE_DEFINED
typedef enum _KH_TOKEN_INFORMATION_CLASS {
    KhTokenElevation = 20
} KH_TOKEN_INFORMATION_CLASS;

typedef struct _KH_TOKEN_ELEVATION {
    DWORD TokenIsElevated;
} KH_TOKEN_ELEVATION;
#endif

#ifndef INVALID_SET_FILE_POINTER
#define INVALID_SET_FILE_POINTER ((DWORD)-1)
#endif

#ifndef ERROR_PRIVILEGE_NOT_HELD
#define ERROR_PRIVILEGE_NOT_HELD 1314L
#endif

#ifndef FSCTL_LOCK_VOLUME
#define FSCTL_LOCK_VOLUME    0x00090018UL
#endif
#ifndef FSCTL_UNLOCK_VOLUME
#define FSCTL_UNLOCK_VOLUME  0x0009001CUL
#endif
#ifndef FSCTL_DISMOUNT_VOLUME
#define FSCTL_DISMOUNT_VOLUME 0x00090020UL
#endif

/* ---------- Hilfsfunktion: Admin-Rechte pruefen ---------- */
int FloppyNT_IsAdmin(void)
{
    BOOL is_admin = FALSE;
    SID_IDENTIFIER_AUTHORITY nt_auth = SECURITY_NT_AUTHORITY;
    PSID admin_group = NULL;

    if (AllocateAndInitializeSid(&nt_auth, 2,
                                 SECURITY_BUILTIN_DOMAIN_RID,
                                 DOMAIN_ALIAS_RID_ADMINS,
                                 0, 0, 0, 0, 0, 0,
                                 &admin_group))
    {
        CheckTokenMembership(NULL, admin_group, &is_admin);
        FreeSid(admin_group);
    }

    if (!is_admin) {
        HANDLE hToken = NULL;
        KH_TOKEN_ELEVATION elev;
        DWORD dwSize = 0;
        if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hToken)) {
            if (GetTokenInformation(hToken, (TOKEN_INFORMATION_CLASS)KhTokenElevation,
                                    &elev, sizeof(elev), &dwSize))
            {
                is_admin = elev.TokenIsElevated ? TRUE : FALSE;
            }
            CloseHandle(hToken);
        }
    }

    return is_admin ? 1 : 0;
}

static char NormalizeDriveLetter(u8 drive_letter)
{
    char c = (char)drive_letter;
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    if (c < 'A' || c > 'Z') c = 'A';
    return c;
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

static void ShowOpenError(HWND hwnd_parent, char drv, DWORD err, int is_admin, int is_write)
{
    char msg[512];
    if (!is_admin && (err == ERROR_ACCESS_DENIED || err == ERROR_PRIVILEGE_NOT_HELD)) {
        wsprintf(msg,
                 "%s auf Diskettenlaufwerk %c: verweigert (Fehler %lu).\n\n"
                 "Dieses Programm benoetigt Administrator-Rechte fuer \\\\.\\%c:.\n"
                 "Bitte KLUTECH DISK COPY als Administrator starten "
                 "(Rechtsklick -> Als Administrator ausfuehren).",
                 is_write ? "Schreibzugriff" : "Zugriff",
                 drv, err, drv);
        MessageBox(hwnd_parent, msg, "Windows NT Floppy I/O - Admin-Rechte",
                   MB_OK | MB_ICONERROR);
    } else {
        wsprintf(msg,
                 "%s auf Diskettenlaufwerk %c: fehlgeschlagen (Fehler %lu).\n"
                 "Medium eingelegt, Schreibschutz pruefen oder Laufwerk %c: vorhanden?",
                 is_write ? "Schreibzugriff" : "Zugriff",
                 drv, err, drv);
        MessageBox(hwnd_parent, msg, "Windows NT Floppy I/O Fehler",
                   MB_OK | MB_ICONERROR);
    }
}

/* ---------- FloppyNT_ReadDisk ---------- */
int FloppyNT_ReadDisk(u8 drive_letter, u8 *image_buffer, u32 image_size,
                      const GEOMETRY *geo, HWND hwnd_parent)
{
    char drv;
    char dev_name[16];
    HANDLE hDevice;
    DWORD bytes_read = 0;
    DWORD err = 0;
    int success = 0;
    int is_admin;

    (void)geo;

    if (!image_buffer || image_size == 0) return 0;

    drv = NormalizeDriveLetter(drive_letter);
    is_admin = FloppyNT_IsAdmin();
    wsprintf(dev_name, "\\\\.\\%c:", drv);

    hDevice = CreateFile(dev_name, GENERIC_READ,
                         FILE_SHARE_READ | FILE_SHARE_WRITE,
                         NULL, OPEN_EXISTING, 0, NULL);

    if (hDevice == INVALID_HANDLE_VALUE) {
        err = GetLastError();
        ShowOpenError(hwnd_parent, drv, err, is_admin, 0);
        return 0;
    }

    if (ReadFile(hDevice, image_buffer, image_size, &bytes_read, NULL) && bytes_read == image_size) {
        success = 1;
    } else {
        DWORD sector_size = 512;
        DWORD total_sectors = image_size / sector_size;
        DWORD i;
        success = (total_sectors > 0) ? 1 : 0;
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

    err = success ? 0 : GetLastError();
    CloseHandle(hDevice);

    if (!success) {
        char msg[200];
        wsprintf(msg, "Fehler beim Lesen der Diskette %c: (Fehler %lu).", drv, err);
        MessageBox(hwnd_parent, msg, "Floppy I/O", MB_OK | MB_ICONERROR);
    }
    return success;
}

/* ---------- FloppyNT_WriteDisk ---------- */
int FloppyNT_WriteDisk(u8 drive_letter, const u8 *image_buffer, u32 image_size,
                       const GEOMETRY *geo, HWND hwnd_parent)
{
    char drv;
    char dev_name[16];
    HANDLE hDevice;
    DWORD bytes_written = 0;
    DWORD dummy = 0;
    DWORD err = 0;
    int success = 0;
    int locked = 0;
    int is_admin;

    (void)geo;

    if (!image_buffer || image_size == 0) return 0;

    drv = NormalizeDriveLetter(drive_letter);
    is_admin = FloppyNT_IsAdmin();
    wsprintf(dev_name, "\\\\.\\%c:", drv);

    hDevice = CreateFile(dev_name, GENERIC_READ | GENERIC_WRITE,
                         FILE_SHARE_READ | FILE_SHARE_WRITE,
                         NULL, OPEN_EXISTING, 0, NULL);

    if (hDevice == INVALID_HANDLE_VALUE) {
        err = GetLastError();
        ShowOpenError(hwnd_parent, drv, err, is_admin, 1);
        return 0;
    }

    if (DeviceIoControl(hDevice, FSCTL_LOCK_VOLUME, NULL, 0, NULL, 0, &dummy, NULL)) {
        locked = 1;
        DeviceIoControl(hDevice, FSCTL_DISMOUNT_VOLUME, NULL, 0, NULL, 0, &dummy, NULL);
    }

    if (WriteFile(hDevice, image_buffer, image_size, &bytes_written, NULL) && bytes_written == image_size) {
        success = 1;
    } else {
        DWORD sector_size = 512;
        DWORD total_sectors = image_size / sector_size;
        DWORD i;
        success = (total_sectors > 0) ? 1 : 0;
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

    err = success ? 0 : GetLastError();

    if (success) {
        if (!FlushFileBuffers(hDevice)) {
            err = GetLastError();
            success = 0;
        }
    }

    if (locked) {
        DeviceIoControl(hDevice, FSCTL_UNLOCK_VOLUME, NULL, 0, NULL, 0, &dummy, NULL);
    }

    CloseHandle(hDevice);

    if (!success) {
        char msg[200];
        wsprintf(msg, "Fehler beim Schreiben der Diskette %c: (Fehler %lu).", drv, err);
        MessageBox(hwnd_parent, msg, "Floppy I/O", MB_OK | MB_ICONERROR);
    }
    return success;
}