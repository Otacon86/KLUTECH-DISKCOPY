#define WIN32_LEAN_AND_MEAN

/* Open Watcom V2, wcc386, Large Memory Model -ml */
/* Copyright (c) Otacon86 / KLUTECH */

#include <windows.h>
#include <commdlg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "KDCOMMON.H"
#include "KHDCW9X_UI.H"
#include "FAT12.H"
#include "FLOPPY9X.H"

static char g_current_file[MAX_PATH] = "";
static u8 *g_image_buffer = NULL;
static u32 g_image_size = 0;
static const GEOMETRY *g_current_geo = NULL;
static MK86_HEADER g_mk86_header;
static int g_is_mk86 = 0;
static u32 g_computed_crc = 0;
static int g_crc_status_ok = 0;

const GEOMETRY GEOS[] = {
    { "160 KB (5.25 DD)",  40, 1,  8,  163840UL },
    { "180 KB (5.25 DD)",  40, 2,  9,  184320UL },
    { "320 KB (5.25 HD)",  80, 1,  8,  327680UL },
    { "360 KB (5.25 DD)",  40, 2,  9,  368640UL },
    { "720 KB (3.5 DD)",   80, 2,  9,  737280UL },
    { "1.2 MB (5.25 HD)",  80, 2, 15, 1228800UL },
    { "1.44 MB (3.5 HD)",  80, 2, 18, 1474560UL },
    { "1.68 MB (DMF)",     80, 2, 21, 1720320UL }
};

#define NUM_GEOS (sizeof(GEOS) / sizeof(GEOS[0]))

static int g_confirm_ops = 1;
static int g_default_geo_idx = 6; /* 1.44 MB */

static u32 ComputeBufferCRC32(const u8 *buf, u32 size)
{
    u32 crc = 0xFFFFFFFFUL;
    u32 off = 0;

    if (!buf || size == 0) return 0;
    Common_InitCRC32();
    while (off < size) {
        u32 chunk = size - off;
        if (chunk > 32768UL) chunk = 32768UL;
        crc = Common_UpdateCRC32(crc, buf + off, (u16)chunk);
        off += chunk;
    }
    return crc ^ 0xFFFFFFFFUL;
}

static int WriteImageFile(const char *path, HWND hwnd, int *out_is_mk86)
{
    FILE *f = fopen(path, "wb");
    char label_buf[16];

    if (!f) {
        MessageBox(hwnd, "Fehler beim Speichern der Datei.", "Fehler", MB_OK | MB_ICONERROR);
        return 0;
    }

    memset(label_buf, 0, sizeof(label_buf));
    GetWindowText(UI_GetLabelEditWnd(), label_buf, sizeof(label_buf));

    g_computed_crc = ComputeBufferCRC32(g_image_buffer, g_image_size);

    if (Common_EndsWithICase(path, ".m86")) {
        MK86_HEADER hdr;
        size_t llen = strlen(label_buf);

        memset(&hdr, 0, sizeof(hdr));
        memcpy(hdr.magic, "MK86", 4);
        hdr.version = 0x0100;
        hdr.media_type = 0xF0;
        hdr.cylinders = (u8)(g_current_geo ? g_current_geo->cylinders : 80);
        hdr.heads = (u8)(g_current_geo ? g_current_geo->heads : 2);
        hdr.sectors = (u8)(g_current_geo ? g_current_geo->sectors : 18);
        hdr.sector_size = 512;
        hdr.data_crc32 = g_computed_crc;

        memset(hdr.label, ' ', sizeof(hdr.label));
        if (llen > 11) llen = 11;
        memcpy(hdr.label, label_buf, llen);

        fwrite(&hdr, 1, sizeof(hdr), f);
        fwrite(g_image_buffer, 1, g_image_size, f);
        memcpy(&g_mk86_header, &hdr, sizeof(hdr));
        *out_is_mk86 = 1;
    } else {
        fwrite(g_image_buffer, 1, g_image_size, f);
        *out_is_mk86 = 0;
    }

    fclose(f);
    return 1;
}

void FreeImage(void)
{
    if (g_image_buffer) {
        free(g_image_buffer);
        g_image_buffer = NULL;
    }
    g_image_size = 0;
    g_current_geo = NULL;
    memset(&g_mk86_header, 0, sizeof(g_mk86_header));
    g_is_mk86 = 0;
    g_computed_crc = 0;
    g_crc_status_ok = 0;
    g_current_file[0] = '\0';
    UI_ResetNavigation();
    SetWindowText(UI_GetLabelEditWnd(), "");
    UI_ClearListView();
    UI_UpdateStatusBarFull(NULL, 0, 0, 0, "\\");
}

void OnFileNew(HWND hwnd)
{
    const GEOMETRY *geo = NULL;
    char label[32] = "";
    u8 *new_buf;

    UI_ShowNewImageDialog(hwnd);
    if (!UI_GetNewImageResult(&geo, label, sizeof(label))) {
        return;
    }

    new_buf = (u8 *)malloc(geo->total_bytes);
    if (!new_buf) {
        MessageBox(hwnd, "Nicht genuegend Speicher!", "Fehler", MB_OK | MB_ICONERROR);
        return;
    }

    FreeImage();
    g_current_geo = geo;
    g_image_size = geo->total_bytes;
    g_image_buffer = new_buf;
    g_is_mk86 = 0;

    FAT12_FormatImage(g_image_buffer, g_current_geo, label);
    g_computed_crc = ComputeBufferCRC32(g_image_buffer, g_image_size);
    g_crc_status_ok = 1;

    SetWindowText(UI_GetLabelEditWnd(), label);
    UI_UpdateStatus("Neues Disk-Image formatiert.");
    UI_PopulateListView(g_image_buffer, g_image_size, g_current_geo, g_is_mk86, UI_GetCurrentCluster());
    UI_UpdateStatusBarFull(g_current_geo, g_image_size, g_is_mk86, 1, UI_GetCurrentPath());
}

void OnFileOpen(HWND hwnd)
{
    OPENFILENAME ofn;
    char szFile[MAX_PATH];

    memset(szFile, 0, sizeof(szFile));
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = "Disk-Images (*.m86;*.img;*.ima)\0*.m86;*.img;*.ima\0Alle Dateien (*.*)\0*.*\0";
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (GetOpenFileName(&ofn)) {
        FILE *f = fopen(szFile, "rb");
        long fsize_l;
        u32 fsize;
        MK86_HEADER hdr;
        u8 *buf = NULL;
        int is_mk86 = 0;

        if (!f) {
            MessageBox(hwnd, "Fehler beim Oeffnen der Datei.", "Fehler", MB_OK | MB_ICONERROR);
            return;
        }

        fseek(f, 0, SEEK_END);
        fsize_l = ftell(f);
        fseek(f, 0, SEEK_SET);

        if (fsize_l <= (long)sizeof(MK86_HEADER)) {
            fclose(f);
            MessageBox(hwnd, "Datei zu klein oder ungueltig.", "Fehler", MB_OK | MB_ICONERROR);
            return;
        }
        fsize = (u32)fsize_l;

        if (fread(&hdr, 1, sizeof(hdr), f) == sizeof(hdr) && memcmp(hdr.magic, "MK86", 4) == 0) {
            u32 img_sz = fsize - (u32)sizeof(MK86_HEADER);
            buf = (u8 *)malloc(img_sz);
            if (!buf || fread(buf, 1, img_sz, f) != img_sz) {
                free(buf);
                fclose(f);
                MessageBox(hwnd, "Nicht genuegend Speicher oder Lesefehler!", "Fehler", MB_OK | MB_ICONERROR);
                return;
            }
            fclose(f);

            FreeImage();
            lstrcpyn(g_current_file, szFile, MAX_PATH);
            g_is_mk86 = 1;
            memcpy(&g_mk86_header, &hdr, sizeof(hdr));
            g_image_size = img_sz;
            g_image_buffer = buf;
            g_current_geo = Common_Img_DetectBySize(g_image_size);
            if (!g_current_geo) g_current_geo = Common_Geo_GetDefault();

            g_computed_crc = ComputeBufferCRC32(g_image_buffer, g_image_size);
            g_crc_status_ok = (g_computed_crc == g_mk86_header.data_crc32);
            {
                char lbl[16];
                int k;
                memset(lbl, 0, sizeof(lbl));
                memcpy(lbl, g_mk86_header.label, 11);
                k = 10;
                while (k >= 0 && lbl[k] == ' ') { lbl[k] = '\0'; k--; }
                SetWindowText(UI_GetLabelEditWnd(), lbl);
            }
        } else {
            rewind(f);
            buf = (u8 *)malloc(fsize);
            if (!buf || fread(buf, 1, fsize, f) != fsize) {
                free(buf);
                fclose(f);
                MessageBox(hwnd, "Nicht genuegend Speicher oder Lesefehler!", "Fehler", MB_OK | MB_ICONERROR);
                return;
            }
            fclose(f);

            FreeImage();
            lstrcpyn(g_current_file, szFile, MAX_PATH);
            is_mk86 = 0;
            g_is_mk86 = is_mk86;
            g_image_size = fsize;
            g_image_buffer = buf;
            g_current_geo = Common_Img_DetectBySize(g_image_size);
            if (!g_current_geo) g_current_geo = Common_Geo_GetDefault();

            g_computed_crc = ComputeBufferCRC32(g_image_buffer, g_image_size);
            g_crc_status_ok = 1;
            SetWindowText(UI_GetLabelEditWnd(), "NO-LABEL");
        }

        UI_UpdateStatus("Image geladen.");
        UI_PopulateListView(g_image_buffer, g_image_size, g_current_geo, g_is_mk86, UI_GetCurrentCluster());
        UI_UpdateStatusBarFull(g_current_geo, g_image_size, g_is_mk86, g_crc_status_ok, UI_GetCurrentPath());
    }
}

void OnFileSaveAs(HWND hwnd)
{
    OPENFILENAME ofn;
    char szFile[MAX_PATH];
    int is_mk86 = 0;

    if (!g_image_buffer) {
        MessageBox(hwnd, "Kein Image im Speicher geladen.", "Hinweis", MB_OK | MB_ICONWARNING);
        return;
    }

    memset(szFile, 0, sizeof(szFile));
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = "KLUTECH Disk Image (*.m86)\0*.m86\0Raw Disk Image (*.img)\0*.img\0Alle Dateien (*.*)\0*.*\0";
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT;
    ofn.lpstrDefExt = "m86";

    if (GetSaveFileName(&ofn)) {
        if (WriteImageFile(szFile, hwnd, &is_mk86)) {
            g_is_mk86 = is_mk86;
            g_crc_status_ok = 1;
            lstrcpyn(g_current_file, szFile, MAX_PATH);
            UI_UpdateStatus("Image gespeichert.");
            UI_UpdateStatusBarFull(g_current_geo, g_image_size, g_is_mk86, g_crc_status_ok, UI_GetCurrentPath());
        }
    }
}

void OnFileSave(HWND hwnd)
{
    int is_mk86 = 0;

    if (!g_image_buffer) {
        MessageBox(hwnd, "Kein Image im Speicher geladen.", "Hinweis", MB_OK | MB_ICONWARNING);
        return;
    }
    if (g_current_file[0] == '\0') {
        OnFileSaveAs(hwnd);
        return;
    }
    if (WriteImageFile(g_current_file, hwnd, &is_mk86)) {
        g_is_mk86 = is_mk86;
        g_crc_status_ok = 1;
        UI_UpdateStatus("Image gespeichert.");
        UI_UpdateStatusBarFull(g_current_geo, g_image_size, g_is_mk86, g_crc_status_ok, UI_GetCurrentPath());
    }
}

void OnImgExtract(HWND hwnd)
{
    HWND hwndList = GetDlgItem(hwnd, IDC_LISTVIEW);
    int sel = ListView_GetNextItem(hwndList, -1, LVNI_SELECTED);
    char filename[32];

    if (!g_image_buffer) {
        MessageBox(hwnd, "Kein Image geladen.", "Fehler", MB_OK | MB_ICONWARNING);
        return;
    }
    if (sel == -1) {
        MessageBox(hwnd, "Bitte waehlen Sie eine Datei aus der Liste aus.", "Extrahieren", MB_OK | MB_ICONINFORMATION);
        return;
    }

    ListView_GetItemText(hwndList, sel, 0, filename, sizeof(filename));

    {
        OPENFILENAME ofn;
        char szFile[MAX_PATH];
        lstrcpyn(szFile, filename, MAX_PATH);

        memset(&ofn, 0, sizeof(ofn));
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hwnd;
        ofn.lpstrFilter = "Alle Dateien (*.*)\0*.*\0";
        ofn.lpstrFile = szFile;
        ofn.nMaxFile = sizeof(szFile);
        ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT;

        if (GetSaveFileName(&ofn)) {
            if (FAT12_ExtractFileInDir(g_image_buffer, g_image_size, g_current_geo, g_is_mk86,
                                       UI_GetCurrentCluster(), filename, szFile)) {
                UI_UpdateStatus("Datei erfolgreich extrahiert.");
                MessageBox(hwnd, "Datei erfolgreich extrahiert.", "Extrahieren", MB_OK | MB_ICONINFORMATION);
            } else {
                MessageBox(hwnd, "Fehler beim Extrahieren der Datei.", "Fehler", MB_OK | MB_ICONERROR);
            }
        }
    }
}

void OnImgAddFile(HWND hwnd)
{
    OPENFILENAME ofn;
    char szFile[MAX_PATH];

    if (!g_image_buffer) {
        MessageBox(hwnd, "Kein Image im Speicher geladen.", "Fehler", MB_OK | MB_ICONWARNING);
        return;
    }

    memset(szFile, 0, sizeof(szFile));
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = "Alle Dateien (*.*)\0*.*\0";
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (GetOpenFileName(&ofn)) {
        char *fname = strrchr(szFile, '\\');
        if (fname) fname++;
        else fname = szFile;

        if (FAT12_AddFileInDir(g_image_buffer, g_image_size, g_current_geo, g_is_mk86,
                               UI_GetCurrentCluster(), szFile, fname)) {
            g_computed_crc = ComputeBufferCRC32(g_image_buffer, g_image_size);
            UI_PopulateListView(g_image_buffer, g_image_size, g_current_geo, g_is_mk86, UI_GetCurrentCluster());
            UI_UpdateStatus("Datei zum Image hinzugefuegt.");
            MessageBox(hwnd, "Datei erfolgreich zum Image hinzugefuegt.", "Hinzufuegen", MB_OK | MB_ICONINFORMATION);
        } else {
            MessageBox(hwnd, "Fehler beim Hinzufuegen (Image voll oder Verzeichnis voll).", "Fehler", MB_OK | MB_ICONERROR);
        }
    }
}

void OnImgDelFile(HWND hwnd)
{
    HWND hwndList = GetDlgItem(hwnd, IDC_LISTVIEW);
    int sel = ListView_GetNextItem(hwndList, -1, LVNI_SELECTED);
    char filename[32];

    if (!g_image_buffer || sel == -1) return;

    ListView_GetItemText(hwndList, sel, 0, filename, sizeof(filename));

    if (!g_confirm_ops ||
        MessageBox(hwnd, "Moechten Sie diese Datei wirklich aus dem Image entfernen?", "Datei entfernen", MB_YESNO | MB_ICONQUESTION) == IDYES) {
        if (FAT12_RemoveFileInDir(g_image_buffer, g_image_size, g_current_geo, g_is_mk86,
                                  UI_GetCurrentCluster(), filename)) {
            g_computed_crc = ComputeBufferCRC32(g_image_buffer, g_image_size);
            UI_PopulateListView(g_image_buffer, g_image_size, g_current_geo, g_is_mk86, UI_GetCurrentCluster());
            UI_UpdateStatus("Datei aus Image entfernt.");
        } else {
            MessageBox(hwnd, "Fehler beim Entfernen der Datei.", "Fehler", MB_OK | MB_ICONERROR);
        }
    }
}

void OnImgCreateDir(HWND hwnd)
{
    if (!g_image_buffer) {
        MessageBox(hwnd, "Kein Image geladen.", "Fehler", MB_OK | MB_ICONWARNING);
        return;
    }
    MessageBox(hwnd, "Verzeichnis-Erstellung wird in einer zukuenftigen Version unterstuetzt.", "Verzeichnis erstellen", MB_OK | MB_ICONINFORMATION);
}

void OnFloppyRead(HWND hwnd, u8 drive)
{
    char msg[128];
    wsprintf(msg, "Diskette von Laufwerk %c: einlesen?", drive);
    if (!g_confirm_ops || MessageBox(hwnd, msg, "Diskette lesen", MB_YESNO | MB_ICONQUESTION) == IDYES) {
        if (!g_image_buffer) {
            int idx = (g_default_geo_idx >= 0 && g_default_geo_idx < (int)NUM_GEOS) ? g_default_geo_idx : 6;
            g_current_geo = &GEOS[idx];
            g_image_size = g_current_geo->total_bytes;
            g_image_buffer = (u8 *)malloc(g_image_size);
            if (!g_image_buffer) {
                g_image_size = 0;
                g_current_geo = NULL;
                MessageBox(hwnd, "Nicht genuegend Speicher!", "Fehler", MB_OK | MB_ICONERROR);
                return;
            }
        }
        UI_ResetNavigation();
        if (Floppy9X_ReadDisk(drive, g_image_buffer, g_image_size, g_current_geo, hwnd)) {
            char lbl[16];
            g_is_mk86 = 0;
            g_computed_crc = ComputeBufferCRC32(g_image_buffer, g_image_size);
            g_crc_status_ok = 1;
            if (FAT12_GetLabel(g_image_buffer, g_image_size, g_current_geo, g_is_mk86, lbl, sizeof(lbl))) {
                SetWindowText(UI_GetLabelEditWnd(), lbl);
            }
            UI_PopulateListView(g_image_buffer, g_image_size, g_current_geo, g_is_mk86, UI_GetCurrentCluster());
            UI_UpdateStatus("Diskette erfolgreich eingelesen.");
        }
    }
}

void OnFloppyWrite(HWND hwnd, u8 drive)
{
    char msg[160];
    if (!g_image_buffer) {
        MessageBox(hwnd, "Kein Image im Speicher geladen.", "Fehler", MB_OK | MB_ICONWARNING);
        return;
    }
    wsprintf(msg, "Achtung: Image auf Diskette %c: schreiben? Alle vorhandenen Daten auf der Diskette werden ueberschrieben!", drive);
    if (!g_confirm_ops || MessageBox(hwnd, msg, "Diskette schreiben / Wiederherstellen", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES) {
        if (Floppy9X_WriteDisk(drive, g_image_buffer, g_image_size, g_current_geo, hwnd)) {
            UI_UpdateStatus("Image erfolgreich auf Diskette geschrieben.");
            MessageBox(hwnd, "Image erfolgreich auf Diskette geschrieben.", "Diskette schreiben", MB_OK | MB_ICONINFORMATION);
        }
    }
}

void OnImgLabel(HWND hwnd)
{
    char label_buf[16];
    if (!g_image_buffer) {
        MessageBox(hwnd, "Kein Image geladen.", "Fehler", MB_OK | MB_ICONWARNING);
        return;
    }
    GetWindowText(UI_GetLabelEditWnd(), label_buf, sizeof(label_buf));
    FAT12_SetLabel(g_image_buffer, g_image_size, g_current_geo, g_is_mk86, label_buf);
    g_computed_crc = ComputeBufferCRC32(g_image_buffer, g_image_size);
    UI_UpdateStatus("Volume-Label aktualisiert.");
    MessageBox(hwnd, "Volume-Label erfolgreich geaendert.", "Label", MB_OK | MB_ICONINFORMATION);
}

void OnImgInfo(HWND hwnd)
{
    char msg[512];
    if (!g_image_buffer) {
        MessageBox(hwnd, "Kein Image geladen.", "Info", MB_OK | MB_ICONINFORMATION);
        return;
    }
    wsprintf(msg, "KLUTECH DISK COPY v0.2701 - Info\n\nDatei: %s\nGroesse: %lu Bytes\nFormat: %s\nTyp: %s\nCRC32: 0x%08lX (%s)",
             g_current_file[0] ? g_current_file : "(Unbenannt)",
             g_image_size,
             g_current_geo ? g_current_geo->name : "Unbekannt",
             g_is_mk86 ? "MK86 Image" : "Raw Image",
             g_computed_crc,
             g_is_mk86 ? (g_crc_status_ok ? "Korrekt (OK)" : "Fehlerhaft") : "N/A (Raw)");
    MessageBox(hwnd, msg, "Info / CRC32 pruefen", MB_OK | MB_ICONINFORMATION);
}

void OnHelpAbout(HWND hwnd)
{
    UI_ShowAboutDialog(hwnd);
}

void OnOptionsConfirm(HWND hwnd)
{
    g_confirm_ops = !g_confirm_ops;
    MessageBox(hwnd, g_confirm_ops ? "Bestaetigungen sind jetzt EIN." : "Bestaetigungen sind jetzt AUS.", "Optionen", MB_OK | MB_ICONINFORMATION);
}

void OnOptionsDefaultFmt(HWND hwnd)
{
    char msg[128];
    if (g_default_geo_idx >= 0 && g_default_geo_idx < (int)NUM_GEOS) {
        wsprintf(msg, "Aktuelles Standardformat: %s", GEOS[g_default_geo_idx].name);
    } else {
        lstrcpy(msg, "Standardformat unbekannt.");
    }
    MessageBox(hwnd, msg, "Standardformat", MB_OK | MB_ICONINFORMATION);
}

static void RefreshListView(void)
{
    if (g_image_buffer) {
        UI_PopulateListView(g_image_buffer, g_image_size, g_current_geo, g_is_mk86, UI_GetCurrentCluster());
        UI_UpdateStatus("Ordner gewechselt.");
    }
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    HWND hwnd;
    MSG msg;

    (void)hPrevInstance;
    (void)lpCmdLine;

    hwnd = UI_CreateMainWnd(hInstance, nCmdShow);
    if (!hwnd) {
        return 1;
    }
    UI_SetListViewRefreshCallback(RefreshListView);

    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}