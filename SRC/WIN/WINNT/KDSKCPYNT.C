#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "KDCOMMON.H"
#include "KDSKCPYNT_UI.H"
#include "FAT12.H"
#include "FLOPPYNT.H"

static char g_current_file[MAX_PATH] = "";
static u8 *g_image_buffer = NULL;
static u32 g_image_size = 0;
static const GEOMETRY *g_current_geo = NULL;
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
void OnFileSaveAs(HWND hwnd);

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
    if (!UI_GetNewImageResult(&geo, label, sizeof(label))) return;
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
            {
                unsigned int i;
                const GEOMETRY *matched_geo = NULL;
                for (i = 0; i < NUM_GEOS; i++) {
                    if (GEOS[i].total_bytes == img_sz ||
                        (hdr.cylinders == GEOS[i].cylinders &&
                         hdr.heads == GEOS[i].heads &&
                         hdr.sectors == GEOS[i].sectors)) {
                        matched_geo = &GEOS[i];
                        break;
                    }
                }
                if (!matched_geo) matched_geo = &GEOS[6];
                FreeImage();
                g_current_geo = matched_geo;
                g_image_size = img_sz;
                g_image_buffer = buf;
                g_is_mk86 = 1;
                g_computed_crc = ComputeBufferCRC32(g_image_buffer, g_image_size);
                g_crc_status_ok = (g_computed_crc == hdr.data_crc32);
                {
                    char lbl[16];
                    int k;
                    memset(lbl, 0, sizeof(lbl));
                    memcpy(lbl, hdr.label, 11);
                    k = 10;
                    while (k >= 0 && lbl[k] == ' ') { lbl[k] = '\0'; k--; }
                    SetWindowText(UI_GetLabelEditWnd(), lbl);
                }
                lstrcpy(g_current_file, szFile);
                UI_PopulateListView(g_image_buffer, g_image_size, g_current_geo, g_is_mk86, UI_GetCurrentCluster());
                UI_UpdateStatus("Disk-Image (MK86) erfolgreich geoeffnet.");
            }
        } else {
            fseek(f, 0, SEEK_SET);
            buf = (u8 *)malloc(fsize);
            if (!buf || fread(buf, 1, fsize, f) != fsize) {
                free(buf);
                fclose(f);
                MessageBox(hwnd, "Nicht genuegend Speicher oder Lesefehler!", "Fehler", MB_OK | MB_ICONERROR);
                return;
            }
            fclose(f);
            {
                unsigned int i;
                const GEOMETRY *matched_geo = NULL;
                for (i = 0; i < NUM_GEOS; i++) {
                    if (GEOS[i].total_bytes == fsize) {
                        matched_geo = &GEOS[i];
                        break;
                    }
                }
                if (!matched_geo) matched_geo = &GEOS[6];
                FreeImage();
                g_current_geo = matched_geo;
                g_image_size = fsize;
                g_image_buffer = buf;
                g_is_mk86 = 0;
                g_computed_crc = ComputeBufferCRC32(g_image_buffer, g_image_size);
                g_crc_status_ok = 1;
                SetWindowText(UI_GetLabelEditWnd(), "DISKETTE");
                lstrcpy(g_current_file, szFile);
                UI_PopulateListView(g_image_buffer, g_image_size, g_current_geo, g_is_mk86, UI_GetCurrentCluster());
                UI_UpdateStatus("Raw-Image erfolgreich geoeffnet.");
            }
        }
    }
}

void OnFileSave(HWND hwnd)
{
    if (!g_image_buffer || !g_current_geo) {
        MessageBox(hwnd, "Kein Image im Speicher geladen.", "Speichern", MB_OK | MB_ICONWARNING);
        return;
    }
    if (g_current_file[0] == '\0') {
        OnFileSaveAs(hwnd);
        return;
    }
    if (WriteImageFile(g_current_file, hwnd, &g_is_mk86)) {
        UI_UpdateStatus("Image erfolgreich gespeichert.");
    }
}

void OnFileSaveAs(HWND hwnd)
{
    OPENFILENAME ofn;
    char szFile[MAX_PATH];
    if (!g_image_buffer || !g_current_geo) {
        MessageBox(hwnd, "Kein Image im Speicher geladen.", "Speichern unter", MB_OK | MB_ICONWARNING);
        return;
    }
    memset(szFile, 0, sizeof(szFile));
    lstrcpy(szFile, g_current_file);
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = "MK86 Disk-Image (*.m86)\0*.m86\0Raw Disk-Image (*.img;*.ima)\0*.img;*.ima\0Alle Dateien (*.*)\0*.*\0";
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT;
    ofn.lpstrDefExt = "m86";
    if (GetSaveFileName(&ofn)) {
        if (WriteImageFile(szFile, hwnd, &g_is_mk86)) {
            lstrcpy(g_current_file, szFile);
            UI_UpdateStatus("Image erfolgreich unter neuem Namen gespeichert.");
        }
    }
}

void OnImgInfo(HWND hwnd)
{
    char msg[512];
    if (!g_image_buffer || !g_current_geo) {
        MessageBox(hwnd, "Kein Image geladen.", "Image Info", MB_OK | MB_ICONINFORMATION);
        return;
    }
    wsprintf(msg,
        "--- KLUTECH DISK COPY Image Info ---\n\n"
        "Datei: %s\n"
        "Format: %s\n"
        "Groesse: %lu Bytes\n"
        "Geometrie: Cylinders=%u, Heads=%u, Sectors=%u\n"
        "Typ: %s\n"
        "CRC32: %08lX (%s)",
        g_current_file[0] ? g_current_file : "(Unbenannt im Speicher)",
        g_current_geo->name,
        g_image_size,
        g_current_geo->cylinders, g_current_geo->heads, g_current_geo->sectors,
        g_is_mk86 ? "MK86 Container" : "Raw Image",
        g_computed_crc,
        g_crc_status_ok ? "Korrekt / OK" : "Fehler / Mismatch"
    );
    MessageBox(hwnd, msg, "Image Info", MB_OK | MB_ICONINFORMATION);
}

void OnImgLabel(HWND hwnd)
{
    char label[16];
    if (!g_image_buffer || !g_current_geo) {
        MessageBox(hwnd, "Kein Image geladen.", "Label aendern", MB_OK | MB_ICONWARNING);
        return;
    }
    memset(label, 0, sizeof(label));
    GetWindowText(UI_GetLabelEditWnd(), label, sizeof(label));
    if (FAT12_SetLabel(g_image_buffer, g_image_size, g_current_geo, g_is_mk86, label)) {
        UI_PopulateListView(g_image_buffer, g_image_size, g_current_geo, g_is_mk86, UI_GetCurrentCluster());
        UI_UpdateStatus("Disketten-Label aktualisiert.");
    } else {
        MessageBox(hwnd, "Fehler beim Aktualisieren des Labels im FAT12-Bootsektor.", "Fehler", MB_OK | MB_ICONERROR);
    }
}

void OnImgExtract(HWND hwnd)
{
    MessageBox(hwnd, "Dateiextraktion aus FAT12-Image (WinNT)", "Extrahieren", MB_OK | MB_ICONINFORMATION);
}

void OnImgAddFile(HWND hwnd)
{
    OPENFILENAME ofn;
    char szFile[MAX_PATH];
    if (!g_image_buffer || !g_current_geo) {
        MessageBox(hwnd, "Kein Image geladen.", "Datei hinzufuegen", MB_OK | MB_ICONWARNING);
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
        FILE *f = fopen(szFile, "rb");
        if (f) {
            long fsize;
            fseek(f, 0, SEEK_END);
            fsize = ftell(f);
            fseek(f, 0, SEEK_SET);
            if (fsize > 0 && fsize < 100000UL) {
                u8 *fbuf = (u8 *)malloc((size_t)fsize);
                if (fbuf) {
                    char *fname;
                    char *p = szFile;
                    char *last_slash = szFile;
                    while (*p) {
                        if (*p == '\\' || *p == '/') last_slash = p + 1;
                        p++;
                    }
                    fname = last_slash;
                    if (fread(fbuf, 1, (size_t)fsize, f) == (size_t)fsize) {
                        if (FAT12_AddFileInDir(g_image_buffer, g_image_size, g_current_geo, g_is_mk86,
                                               UI_GetCurrentCluster(), szFile, fname)) {
                            UI_PopulateListView(g_image_buffer, g_image_size, g_current_geo, g_is_mk86, UI_GetCurrentCluster());
                            UI_UpdateStatus("Datei erfolgreich zum Image hinzugefuegt.");
                        } else {
                            MessageBox(hwnd, "Fehler beim Hinzufuegen der Datei (FAT12 voll/Fehler).", "Fehler", MB_OK | MB_ICONERROR);
                        }
                    }
                    free(fbuf);
                }
            } else {
                MessageBox(hwnd, "Datei zu gross oder leer.", "Fehler", MB_OK | MB_ICONWARNING);
            }
            fclose(f);
        }
    }
}

void OnImgDelFile(HWND hwnd)
{
    if (!g_image_buffer || !g_current_geo) {
        MessageBox(hwnd, "Kein Image geladen.", "Datei loeschen", MB_OK | MB_ICONWARNING);
        return;
    }
    MessageBox(hwnd, "Bitte waehlen Sie eine Datei in der Ansicht zum Loeschen.", "Datei loeschen", MB_OK | MB_ICONINFORMATION);
}

void OnImgCreateDir(HWND hwnd)
{
    if (!g_image_buffer || !g_current_geo) {
        MessageBox(hwnd, "Kein Image geladen.", "Verzeichnis erstellen", MB_OK | MB_ICONWARNING);
        return;
    }
    MessageBox(hwnd, "Verzeichniserstellung im FAT12-Image", "Verzeichnis", MB_OK | MB_ICONINFORMATION);
}

void OnFloppyRead(HWND hwnd, u8 drive)
{
    const GEOMETRY *geo = &GEOS[6];
    u8 *buf = (u8 *)malloc(geo->total_bytes);
    if (!buf) {
        MessageBox(hwnd, "Nicht genuegend Speicher!", "Laufwerk lesen", MB_OK | MB_ICONERROR);
        return;
    }
    if (FloppyNT_ReadDisk(drive, buf, geo->total_bytes, geo, hwnd)) {
        FreeImage();
        g_current_geo = geo;
        g_image_size = geo->total_bytes;
        g_image_buffer = buf;
        g_is_mk86 = 0;
        g_computed_crc = ComputeBufferCRC32(g_image_buffer, g_image_size);
        g_crc_status_ok = 1;
        SetWindowText(UI_GetLabelEditWnd(), "DISKETTE");
        UI_PopulateListView(g_image_buffer, g_image_size, g_current_geo, g_is_mk86, UI_GetCurrentCluster());
        UI_UpdateStatus("Diskette erfolgreich gelesen.");
    } else {
        free(buf);
    }
}

void OnFloppyWrite(HWND hwnd, u8 drive)
{
    char msg[128];
    if (!g_image_buffer || !g_current_geo) {
        MessageBox(hwnd, "Kein Image im Speicher geladen.", "Laufwerk schreiben", MB_OK | MB_ICONWARNING);
        return;
    }
    wsprintf(msg, "Soll das Image wirklich auf Laufwerk %c: geschrieben werden?", drive);
    if (g_confirm_ops && MessageBox(hwnd, msg, "Diskette schreiben", MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return;
    }
    if (FloppyNT_WriteDisk(drive, g_image_buffer, g_image_size, g_current_geo, hwnd)) {
        UI_UpdateStatus("Image erfolgreich auf Diskette geschrieben.");
    }
}

void OnHelpAbout(HWND hwnd)
{
    UI_ShowAboutDialog(hwnd);
}

void OnOptionsConfirm(HWND hwnd)
{
    g_confirm_ops = !g_confirm_ops;
    {
        char msg[64];
        wsprintf(msg, "Bestaetigungen sind nun %s.", g_confirm_ops ? "aktiviert" : "deaktiviert");
        MessageBox(hwnd, msg, "Optionen", MB_OK | MB_ICONINFORMATION);
    }
}

void OnOptionsDefaultFmt(HWND hwnd)
{
    (void)hwnd;
    MessageBox(hwnd, "Standardformat-Dialog (1.44 MB ist aktiv).", "Optionen", MB_OK | MB_ICONINFORMATION);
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
    MSG msg;
    (void)hPrevInstance;
    (void)lpCmdLine;
    if (!UI_CreateMainWnd(hInstance, nCmdShow)) return 1;
    UI_SetListViewRefreshCallback(RefreshListView);
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}