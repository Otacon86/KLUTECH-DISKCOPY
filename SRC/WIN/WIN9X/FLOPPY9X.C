#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "FLOPPY9X.H"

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

int Floppy9X_ReadDisk(u8 drive_letter, u8 *image_buffer, u32 image_size, const GEOMETRY *geo, HWND hwnd_parent)
{
    char dev_name[32];
    HANDLE hDevice;
    DWORD bytes_read = 0;
    int success = 0;

    if (!image_buffer || !geo || image_size == 0) return 0;

    wsprintf(dev_name, "\\\\.\\%c:", drive_letter);
    hDevice = CreateFile(dev_name, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                         OPEN_EXISTING, FILE_FLAG_NO_BUFFERING | FILE_FLAG_WRITE_THROUGH, NULL);

    if (hDevice == INVALID_HANDLE_VALUE) {
        hDevice = CreateFile(dev_name, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                             OPEN_EXISTING, 0, NULL);
    }

    if (hDevice == INVALID_HANDLE_VALUE) {
        char msg[256];
        DWORD err = GetLastError();
        if (err == 2) {
            wsprintf(msg, "Zugriff auf Diskettenlaufwerk %c: fehlgeschlagen (Fehler %lu).\n\n"
                          "Mögliche Ursachen:\n"
                          "- Kein Disketten-Image in der VM/Emulation eingelegt\n"
                          "- Laufwerk %c: existiert nicht oder ist nicht bereit\n"
                          "- Direkter Laufwerkszugriff von der Umgebung blockiert",
                     drive_letter, err, drive_letter);
        } else {
            wsprintf(msg, "Zugriff auf Diskettenlaufwerk %c: fehlgeschlagen (Fehler %lu).\nMedium eingelegt oder Rechte pruefen.",
                     drive_letter, err);
        }
        MessageBox(hwnd_parent, msg, "Windows Floppy I/O Fehler", MB_OK | MB_ICONERROR);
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
        char msg[256];
        DWORD err = GetLastError();
        if (err == 2) {
            wsprintf(msg, "Fehler beim Lesen der Diskette (Fehler %lu).\n\n"
                          "Mögliche Ursachen:\n"
                          "- Kein Disketten-Image in der VM/Emulation eingelegt\n"
                          "- Laufwerk %c: nicht bereit oder nicht vorhanden",
                     err, drive_letter);
        } else {
            wsprintf(msg, "Fehler beim Lesen der Diskette (Fehler %lu).", err);
        }
        MessageBox(hwnd_parent, msg, "Floppy I/O", MB_OK | MB_ICONERROR);
    }
    return success;
}

int Floppy9X_WriteDisk(u8 drive_letter, const u8 *image_buffer, u32 image_size, const GEOMETRY *geo, HWND hwnd_parent)
{
    char dev_name[32];
    HANDLE hDevice;
    DWORD bytes_written = 0;
    int success = 0;

    if (!image_buffer || !geo || image_size == 0) return 0;

    wsprintf(dev_name, "\\\\.\\%c:", drive_letter);
    hDevice = CreateFile(dev_name, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                         OPEN_EXISTING, FILE_FLAG_NO_BUFFERING | FILE_FLAG_WRITE_THROUGH, NULL);

    if (hDevice == INVALID_HANDLE_VALUE) {
        hDevice = CreateFile(dev_name, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                             OPEN_EXISTING, 0, NULL);
    }

    if (hDevice == INVALID_HANDLE_VALUE) {
        char msg[256];
        DWORD err = GetLastError();
        if (err == 2) {
            wsprintf(msg, "Schreibzugriff auf Diskettenlaufwerk %c: fehlgeschlagen (Fehler %lu).\n\n"
                          "Mögliche Ursachen:\n"
                          "- Kein Disketten-Image in der VM/Emulation eingelegt\n"
                          "- Laufwerk %c: existiert nicht oder ist nicht bereit\n"
                          "- Direkter Laufwerkszugriff von der Umgebung blockiert",
                     drive_letter, err, drive_letter);
        } else {
            wsprintf(msg, "Schreibzugriff auf Diskettenlaufwerk %c: fehlgeschlagen (Fehler %lu).\nSchreibschutz aktiv oder kein Medium eingelegt?",
                     drive_letter, err);
        }
        MessageBox(hwnd_parent, msg, "Windows Floppy I/O Fehler", MB_OK | MB_ICONERROR);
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
        char msg[256];
        DWORD err = GetLastError();
        if (err == 2) {
            wsprintf(msg, "Fehler beim Schreiben der Diskette (Fehler %lu).\n\n"
                          "Mögliche Ursachen:\n"
                          "- Kein Disketten-Image in der VM/Emulation eingelegt\n"
                          "- Laufwerk %c: nicht bereit oder nicht vorhanden",
                     err, drive_letter);
        } else {
            wsprintf(msg, "Fehler beim Schreiben der Diskette (Fehler %lu).", err);
        }
        MessageBox(hwnd_parent, msg, "Floppy I/O", MB_OK | MB_ICONERROR);
    }
    return success;
}
