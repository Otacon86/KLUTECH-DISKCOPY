#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "KDSKCPYNT_UI.H"
#include "KHINTRO.H"

#define KH_MAX_DIR_DEPTH 32

static HINSTANCE g_hInst = NULL;
static HWND g_hWndMain = NULL;
static HWND g_hwndToolbar = NULL;
static HWND g_hwndLabelTxt = NULL;
static HWND g_hwndLabelEdt = NULL;
static HWND g_hwndLabelBtn = NULL;
static HWND g_hwndTree = NULL;
static HWND g_hwndSplitter = NULL;
static HWND g_hwndList = NULL;
static HWND g_hwndStatus = NULL;

static int g_splitterPos = 160;
static int g_splitterDragging = 0;
static int g_splitterDragStartX = 0;
static int g_splitterDragStartPos = 0;

static int g_introAnimStep = 0;
static int g_introPlaying = 1;

/* ---------- Pfad-Navigation + Cluster-Stack ---------- */
char g_current_path[260] = "\\";
u16  g_current_cluster = 0;
static u16 g_cluster_stack[KH_MAX_DIR_DEPTH];
static int g_cluster_depth = 0;

extern const GEOMETRY GEOS[];
static const GEOMETRY *g_dlgResultGeo = NULL;
static char g_dlgResultLabel[12] = "";
static int g_dlgResultOk = 0;

extern void OnFileNew(HWND hwnd);
extern void OnFileOpen(HWND hwnd);
extern void OnFileSave(HWND hwnd);
extern void OnFileSaveAs(HWND hwnd);
extern void OnImgInfo(HWND hwnd);
extern void OnImgLabel(HWND hwnd);
extern void OnImgExtract(HWND hwnd);
extern void OnImgAddFile(HWND hwnd);
extern void OnImgDelFile(HWND hwnd);
extern void OnImgCreateDir(HWND hwnd);
extern void OnFloppyRead(HWND hwnd, u8 drive);
extern void OnFloppyWrite(HWND hwnd, u8 drive);
extern void OnHelpAbout(HWND hwnd);
extern void OnOptionsConfirm(HWND hwnd);
extern void OnOptionsDefaultFmt(HWND hwnd);
extern void FreeImage(void);

HWND UI_GetLabelEditWnd(void) { return g_hwndLabelEdt; }
HWND UI_GetMainWnd(void) { return g_hWndMain; }
HWND UI_GetTreeViewWnd(void) { return g_hwndTree; }
HWND UI_GetToolbarWnd(void) { return g_hwndToolbar; }
void UI_UpdateStatus(const char *msg) { if (g_hwndStatus) SendMessage(g_hwndStatus, SB_SETTEXT, 0, (LPARAM)msg); }

void UI_UpdateStatusBarFull(const GEOMETRY *geo, u32 image_size, int is_mk86, int crc_ok, const char *path)
{
    char szFmt[64]; char szGeom[64]; char szCrc[64]; char szPath[128]; char szBuf[384];
    lstrcpy(szFmt, "Format: Unbekannt");
    lstrcpy(szGeom, "Geometrie: C/H/S");
    lstrcpy(szCrc, "CRC32: --");
    lstrcpy(szPath, "Pfad: \\");

    if (geo) {
        wsprintf(szFmt, "Format: %s", geo->name);
        wsprintf(szGeom, "Geometrie: %u/%u/%u", geo->cylinders, geo->heads, geo->sectors);
    }
    if (image_size > 0) {
        if (is_mk86) wsprintf(szCrc, "CRC32: %s", crc_ok ? "OK" : "FEHLER");
        else lstrcpy(szCrc, "CRC32: Raw/IMG");
    }
    if (path && path[0]) {
        wsprintf(szPath, "Pfad: %s", path);
    }
    wsprintf(szBuf, "%s | %s | %s | %s", szFmt, szGeom, szCrc, szPath);
    if (g_hwndStatus) SendMessage(g_hwndStatus, SB_SETTEXT, 0, (LPARAM)szBuf);
}

void UI_ClearListView(void) { if (g_hwndList) ListView_DeleteAllItems(g_hwndList); }

const char *UI_GetCurrentPath(void) { return g_current_path; }
void UI_SetCurrentPath(const char *path) { if (path) lstrcpyn(g_current_path, path, sizeof(g_current_path)); }
u16 UI_GetCurrentCluster(void) { return g_current_cluster; }
void UI_SetCurrentCluster(u16 cluster) { g_current_cluster = cluster; }

static void UI_SyncTreeLabel(void)
{
    HTREEITEM hRoot;
    TVITEM tvi;
    if (!g_hwndTree) return;
    hRoot = TreeView_GetRoot(g_hwndTree);
    if (!hRoot) return;
    memset(&tvi, 0, sizeof(tvi));
    tvi.hItem = hRoot;
    tvi.mask = TVIF_TEXT;
    tvi.pszText = g_current_path;
    TreeView_SetItem(g_hwndTree, &tvi);
    TreeView_SelectItem(g_hwndTree, hRoot);
}

void UI_ResetNavigation(void)
{
    lstrcpy(g_current_path, "\\");
    g_current_cluster = 0;
    g_cluster_depth = 0;
    UI_SyncTreeLabel();
}

ListViewRefreshFunc g_listview_refresh_callback = NULL;
void UI_SetListViewRefreshCallback(ListViewRefreshFunc cb) { g_listview_refresh_callback = cb; }

static void ListViewCallbackAdapter(const char *name, u32 size, int is_dir, u16 date, u16 time, u8 attr, u16 entry_cluster)
{
    char size_buf[32]; char type_buf[32]; char date_buf[32]; LVITEM lvi; int count;
    (void)time;
    (void)attr;

    if (lstrcmp(name, ".") == 0 || lstrcmp(name, "..") == 0) return;

    if (is_dir) { lstrcpy(type_buf, "Ordner"); lstrcpy(size_buf, "<DIR>"); }
    else { lstrcpy(type_buf, "Datei"); wsprintf(size_buf, "%lu Bytes", size); }
    {
        int yr = ((date >> 9) & 0x7F) + 1980;
        int mo = (date >> 5) & 0x0F;
        int da = date & 0x1F;
        if (yr >= 1980 && mo >= 1 && mo <= 12 && da >= 1 && da <= 31) wsprintf(date_buf, "%02d.%02d.%04d", da, mo, yr);
        else lstrcpy(date_buf, "-");
    }
    count = ListView_GetItemCount(g_hwndList);
    memset(&lvi, 0, sizeof(lvi));
    lvi.mask = LVIF_TEXT | LVIF_PARAM;
    lvi.iItem = count;
    lvi.iSubItem = 0;
    lvi.pszText = (LPSTR)name;
    lvi.lParam = (LPARAM)entry_cluster;
    ListView_InsertItem(g_hwndList, &lvi);
    ListView_SetItemText(g_hwndList, count, 1, size_buf);
    ListView_SetItemText(g_hwndList, count, 2, type_buf);
    ListView_SetItemText(g_hwndList, count, 3, date_buf);
}

void UI_PopulateListView(const u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86, u16 start_cluster)
{
    UI_ClearListView();
    UI_SyncTreeLabel();
    if (!image_buffer || !geo) {
        UI_UpdateStatusBarFull(geo, image_size, is_mk86, 0, g_current_path);
        return;
    }

    if (start_cluster != 0) {
        LVITEM lvi;
        int count = ListView_GetItemCount(g_hwndList);
        memset(&lvi, 0, sizeof(lvi));
        lvi.mask = LVIF_TEXT | LVIF_PARAM;
        lvi.iItem = count;
        lvi.iSubItem = 0;
        lvi.pszText = "..";
        lvi.lParam = 0xFFFF;
        ListView_InsertItem(g_hwndList, &lvi);
        ListView_SetItemText(g_hwndList, count, 1, "<DIR>");
        ListView_SetItemText(g_hwndList, count, 2, "Ordner");
        ListView_SetItemText(g_hwndList, count, 3, "-");
    }

    FAT12_ReadDirectory(image_buffer, image_size, geo, is_mk86, start_cluster, ListViewCallbackAdapter);
    UI_UpdateStatusBarFull(geo, image_size, is_mk86, 1, g_current_path);
}

static void UI_CreateToolbar(HWND hwndParent)
{
    g_hwndToolbar = CreateWindowEx(0, TOOLBARCLASSNAME, NULL,
        WS_CHILD | WS_VISIBLE | TBSTYLE_FLAT | TBSTYLE_TOOLTIPS | CCS_TOP | CCS_NODIVIDER,
        0, 0, 0, 0, hwndParent, (HMENU)IDC_TOOLBAR, g_hInst, NULL);

    if (!g_hwndToolbar) return;

    SendMessage(g_hwndToolbar, TB_BUTTONSTRUCTSIZE, (WPARAM)sizeof(TBBUTTON), 0);

    {
        HIMAGELIST himl = ImageList_Create(16, 16, ILC_COLOR16 | ILC_MASK, 11, 4);
        if (himl) {
            HICON hIcon;
            int loaded_count = 0;
            const UINT icon_ids[11] = {
                IDI_ICON_NEW, IDI_ICON_OPEN, IDI_ICON_SAVE,
                IDI_ICON_ADD, IDI_ICON_EXTRACT, IDI_ICON_DEL,
                IDI_ICON_READA, IDI_ICON_WRITEA, IDI_ICON_READB,
                IDI_ICON_WRITEB, IDI_ICON_INFO
            };
            int i;

            for (i = 0; i < 11; i++) {
                hIcon = (HICON)LoadImage(g_hInst, MAKEINTRESOURCE(icon_ids[i]), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);
                if (hIcon) {
                    ImageList_AddIcon(himl, hIcon);
                    loaded_count++;
                    DestroyIcon(hIcon);
                }
            }

            SendMessage(g_hwndToolbar, TB_SETIMAGELIST, 0, (LPARAM)himl);
            {
                char dbgMsg[64];
                wsprintf(dbgMsg, "KLUTECH DISK COPY: Geladene Toolbar-Icons: %d/11", loaded_count);
                UI_UpdateStatus(dbgMsg);
            }
        }
    }

    {
        TBBUTTON tb[15];
        memset(tb, 0, sizeof(tb));

        tb[0].iBitmap = 0;  tb[0].idCommand = IDM_FILE_NEW;      tb[0].fsState = TBSTATE_ENABLED; tb[0].fsStyle = TBSTYLE_BUTTON;
        tb[1].iBitmap = 1;  tb[1].idCommand = IDM_FILE_OPEN;     tb[1].fsState = TBSTATE_ENABLED; tb[1].fsStyle = TBSTYLE_BUTTON;
        tb[2].iBitmap = 2;  tb[2].idCommand = IDM_FILE_SAVE;     tb[2].fsState = TBSTATE_ENABLED; tb[2].fsStyle = TBSTYLE_BUTTON;
        tb[3].fsStyle = TBSTYLE_SEP;
        tb[4].iBitmap = 3;  tb[4].idCommand = IDM_IMG_ADDFILE;   tb[4].fsState = TBSTATE_ENABLED; tb[4].fsStyle = TBSTYLE_BUTTON;
        tb[5].iBitmap = 4;  tb[5].idCommand = IDM_IMG_EXTRACT;   tb[5].fsState = TBSTATE_ENABLED; tb[5].fsStyle = TBSTYLE_BUTTON;
        tb[6].iBitmap = 5;  tb[6].idCommand = IDM_IMG_DELFILE;   tb[6].fsState = TBSTATE_ENABLED; tb[6].fsStyle = TBSTYLE_BUTTON;
        tb[7].fsStyle = TBSTYLE_SEP;
        tb[8].iBitmap = 6;  tb[8].idCommand = IDM_FLOPPY_READA;  tb[8].fsState = TBSTATE_ENABLED; tb[8].fsStyle = TBSTYLE_BUTTON;
        tb[9].iBitmap = 7;  tb[9].idCommand = IDM_FLOPPY_WRITEA; tb[9].fsState = TBSTATE_ENABLED; tb[9].fsStyle = TBSTYLE_BUTTON;
        tb[10].fsStyle = TBSTYLE_SEP;
        tb[11].iBitmap = 8; tb[11].idCommand = IDM_FLOPPY_READB;  tb[11].fsState = TBSTATE_ENABLED; tb[11].fsStyle = TBSTYLE_BUTTON;
        tb[12].iBitmap = 9; tb[12].idCommand = IDM_FLOPPY_WRITEB; tb[12].fsState = TBSTATE_ENABLED; tb[12].fsStyle = TBSTYLE_BUTTON;
        tb[13].fsStyle = TBSTYLE_SEP;
        tb[14].iBitmap = 10; tb[14].idCommand = IDM_IMG_INFO;     tb[14].fsState = TBSTATE_ENABLED; tb[14].fsStyle = TBSTYLE_BUTTON;

        SendMessage(g_hwndToolbar, TB_ADDBUTTONS, 15, (LPARAM)tb);
        SendMessage(g_hwndToolbar, TB_AUTOSIZE, 0, 0);
    }
}

static void UI_CreateTreeView(HWND hwndParent)
{
    g_hwndTree = CreateWindowEx(WS_EX_CLIENTEDGE, WC_TREEVIEW, "",
        WS_CHILD | WS_VISIBLE | TVS_HASLINES | TVS_LINESATROOT | TVS_SHOWSELALWAYS,
        0, 0, g_splitterPos, 200, hwndParent, (HMENU)IDC_TREEVIEW, g_hInst, NULL);

    if (g_hwndTree) {
        HTREEITEM hRoot = NULL;
        TVINSERTSTRUCT tvis;
        memset(&tvis, 0, sizeof(tvis));
        tvis.item.mask = TVIF_TEXT;
        tvis.item.pszText = "\\";
        tvis.hInsertAfter = TVI_LAST;
        hRoot = TreeView_InsertItem(g_hwndTree, &tvis);
        TreeView_SelectItem(g_hwndTree, hRoot);
    }
}

static void UI_CreateSplitter(HWND hwndParent)
{
    g_hwndSplitter = CreateWindow("STATIC", "",
        WS_CHILD | WS_VISIBLE | SS_SUNKEN | SS_SIMPLE,
        g_splitterPos, 0, 4, 200, hwndParent, (HMENU)IDC_SPLITTER, g_hInst, NULL);
}

void UI_OnSize(HWND hwnd, WPARAM wParam, LPARAM lParam)
{
    int cx = LOWORD(lParam);
    int cy = HIWORD(lParam);
    RECT rcStatus;
    int statusHeight, toolbarHeight, labelBarHeight = 34, contentTop, contentHeight;

    (void)hwnd;
    (void)wParam;
    if (cx <= 0 || cy <= 0) return;

    if (g_hwndToolbar) {
        RECT rc;
        SendMessage(g_hwndToolbar, WM_SIZE, 0, 0);
        GetWindowRect(g_hwndToolbar, &rc);
        toolbarHeight = rc.bottom - rc.top;
    } else {
        toolbarHeight = 0;
    }

    statusHeight = 22;
    if (g_hwndStatus) {
        SendMessage(g_hwndStatus, WM_SIZE, 0, 0);
        GetWindowRect(g_hwndStatus, &rcStatus);
        statusHeight = rcStatus.bottom - rcStatus.top;
    }

    contentTop = toolbarHeight + labelBarHeight;
    contentHeight = cy - contentTop - statusHeight;
    if (contentHeight < 50) contentHeight = 50;

    if (g_hwndLabelTxt) MoveWindow(g_hwndLabelTxt, 10, toolbarHeight + 6, 45, 20, TRUE);
    if (g_hwndLabelEdt) MoveWindow(g_hwndLabelEdt, 60, toolbarHeight + 4, 120, 22, TRUE);
    if (g_hwndLabelBtn) MoveWindow(g_hwndLabelBtn, 190, toolbarHeight + 4, 70, 24, TRUE);

    {
        int minTree = 100, minList = 150, maxTree = cx - 20 - minList;
        if (g_splitterPos < minTree) g_splitterPos = minTree;
        if (g_splitterPos > maxTree) g_splitterPos = maxTree;
    }

    if (g_hwndTree) MoveWindow(g_hwndTree, 10, contentTop, g_splitterPos - 10, contentHeight, TRUE);
    if (g_hwndSplitter) MoveWindow(g_hwndSplitter, g_splitterPos - 2, contentTop, 4, contentHeight, TRUE);
    {
        int listLeft = g_splitterPos + 4;
        int listWidth = cx - listLeft - 10;
        if (listWidth < 150) listWidth = 150;
        if (g_hwndList) MoveWindow(g_hwndList, listLeft, contentTop, listWidth, contentHeight, TRUE);
    }
}

static int UI_IsPointOnSplitter(HWND hwnd, int x, int y)
{
    RECT rc;
    POINT pt;
    if (!g_hwndSplitter || !IsWindowVisible(g_hwndSplitter)) return 0;
    if (!GetWindowRect(g_hwndSplitter, &rc)) return 0;
    pt.x = x;
    pt.y = y;
    ClientToScreen(hwnd, &pt);
    InflateRect(&rc, 3, 0);
    return PtInRect(&rc, pt) ? 1 : 0;
}

static void UI_OnSplitterLButtonDown(HWND hwnd, int x)
{
    g_splitterDragging = 1;
    g_splitterDragStartX = x;
    g_splitterDragStartPos = g_splitterPos;
    SetCapture(hwnd);
    SetCursor(LoadCursor(NULL, IDC_SIZEWE));
}

static void UI_OnSplitterMouseMove(HWND hwnd, int x)
{
    RECT rc, rcToolbar;
    int dx, newPos, cx, cy, toolbarHeight, contentTop, contentHeight, listLeft, listWidth;

    if (!g_splitterDragging) return;
    dx = x - g_splitterDragStartX;
    newPos = g_splitterDragStartPos + dx;

    GetClientRect(hwnd, &rc);
    cx = rc.right - rc.left;
    cy = rc.bottom - rc.top;
    {
        int minTree = 100, minList = 150, maxTree = cx - 20 - minList;
        if (newPos < minTree) newPos = minTree;
        if (newPos > maxTree) newPos = maxTree;
    }

    g_splitterPos = newPos;
    toolbarHeight = 0;
    if (g_hwndToolbar) {
        GetWindowRect(g_hwndToolbar, &rcToolbar);
        toolbarHeight = rcToolbar.bottom - rcToolbar.top;
    }
    contentTop = toolbarHeight + 34;
    contentHeight = cy - contentTop - 22;
    if (contentHeight < 50) contentHeight = 50;

    if (g_hwndSplitter) MoveWindow(g_hwndSplitter, g_splitterPos - 2, contentTop, 4, contentHeight, TRUE);
    if (g_hwndTree) MoveWindow(g_hwndTree, 10, contentTop, g_splitterPos - 10, contentHeight, TRUE);
    listLeft = g_splitterPos + 4;
    listWidth = cx - listLeft - 10;
    if (listWidth < 150) listWidth = 150;
    if (g_hwndList) MoveWindow(g_hwndList, listLeft, contentTop, listWidth, contentHeight, TRUE);
}

static void UI_OnSplitterLButtonUp(void)
{
    if (g_splitterDragging) {
        g_splitterDragging = 0;
        ReleaseCapture();
    }
}

LRESULT UI_OnNotify(HWND hwnd, WPARAM wParam, LPARAM lParam)
{
    LPNMHDR hdr = (LPNMHDR)lParam;
    (void)hwnd;
    (void)wParam;

    if (hdr && hdr->hwndFrom == g_hwndToolbar && hdr->code == TTN_GETDISPINFO) {
        LPTOOLTIPTEXT lpttt = (LPTOOLTIPTEXT)lParam;
        switch (lpttt->hdr.idFrom) {
        case IDM_FILE_NEW:      lstrcpy(lpttt->szText, "Neues Disk-Image erstellen"); break;
        case IDM_FILE_OPEN:     lstrcpy(lpttt->szText, "Disk-Image oeffnen"); break;
        case IDM_FILE_SAVE:     lstrcpy(lpttt->szText, "Disk-Image speichern"); break;
        case IDM_IMG_ADDFILE:   lstrcpy(lpttt->szText, "Datei zum Image hinzufuegen"); break;
        case IDM_IMG_EXTRACT:   lstrcpy(lpttt->szText, "Datei aus Image extrahieren"); break;
        case IDM_IMG_DELFILE:   lstrcpy(lpttt->szText, "Datei aus Image entfernen"); break;
        case IDM_FLOPPY_READA:  lstrcpy(lpttt->szText, "Diskette von Laufwerk A: lesen"); break;
        case IDM_FLOPPY_WRITEA: lstrcpy(lpttt->szText, "Image auf Diskette A: schreiben"); break;
        case IDM_FLOPPY_READB:  lstrcpy(lpttt->szText, "Diskette von Laufwerk B: lesen"); break;
        case IDM_FLOPPY_WRITEB: lstrcpy(lpttt->szText, "Image auf Diskette B: schreiben"); break;
        case IDM_IMG_INFO:      lstrcpy(lpttt->szText, "Image-Info / CRC32 pruefen"); break;
        default:                lstrcpy(lpttt->szText, ""); break;
        }
    }

    if (hdr && hdr->hwndFrom == g_hwndList && hdr->code == NM_DBLCLK) {
        NMITEMACTIVATE *lnma = (NMITEMACTIVATE *)lParam;
        int sel = lnma->iItem;
        if (sel >= 0) {
            LVITEM lvi;
            char type_buf[32];
            memset(&lvi, 0, sizeof(lvi));
            lvi.mask = LVIF_PARAM | LVIF_TEXT;
            lvi.iItem = sel;
            lvi.iSubItem = 0;
            ListView_GetItem(g_hwndList, &lvi);
            ListView_GetItemText(g_hwndList, sel, 2, type_buf, sizeof(type_buf));

            if (lstrcmpi(type_buf, "Ordner") == 0) {
                u16 cluster = (u16)lvi.lParam;
                if (cluster == 0xFFFF) {
                    char *last_backslash = g_current_path + lstrlen(g_current_path) - 1;
                    while (last_backslash > g_current_path && *last_backslash != '\\') last_backslash--;
                    if (last_backslash == g_current_path) {
                        lstrcpy(g_current_path, "\\");
                    } else {
                        *last_backslash = '\0';
                    }
                    if (g_cluster_depth > 0) {
                        g_cluster_depth--;
                        g_current_cluster = g_cluster_stack[g_cluster_depth];
                    } else {
                        g_current_cluster = 0;
                    }
                } else if (cluster >= 2) {
                    char new_path[260];
                    char item_name[32];
                    if (g_cluster_depth < KH_MAX_DIR_DEPTH) {
                        g_cluster_stack[g_cluster_depth++] = g_current_cluster;
                    }
                    ListView_GetItemText(g_hwndList, sel, 0, item_name, sizeof(item_name));
                    if (lstrcmpi(g_current_path, "\\") == 0) {
                        wsprintf(new_path, "\\%s", item_name);
                    } else {
                        wsprintf(new_path, "%s\\%s", g_current_path, item_name);
                    }
                    lstrcpyn(g_current_path, new_path, sizeof(g_current_path));
                    g_current_cluster = cluster;
                }
                if (g_listview_refresh_callback) g_listview_refresh_callback();
            }
        }
    }
    return 0;
}

INT_PTR CALLBACK DlgNewImageProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    (void)lParam;
    switch (msg) {
    case WM_INITDIALOG:
        SendMessage(GetDlgItem(hDlg, IDC_DLG_RADIO_144), BM_SETCHECK, BST_CHECKED, 0);
        SetWindowText(GetDlgItem(hDlg, IDC_DLG_LABEL), "DISKETTE");
        SendMessage(GetDlgItem(hDlg, IDC_DLG_LABEL), EM_LIMITTEXT, 11, 0);
        SetFocus(GetDlgItem(hDlg, IDC_DLG_RADIO_144));
        return FALSE;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_DLG_OK:
            {
                int sel = -1;
                if (SendMessage(GetDlgItem(hDlg, IDC_DLG_RADIO_160), BM_GETCHECK, 0, 0) == BST_CHECKED) sel = 0;
                else if (SendMessage(GetDlgItem(hDlg, IDC_DLG_RADIO_180), BM_GETCHECK, 0, 0) == BST_CHECKED) sel = 1;
                else if (SendMessage(GetDlgItem(hDlg, IDC_DLG_RADIO_320), BM_GETCHECK, 0, 0) == BST_CHECKED) sel = 2;
                else if (SendMessage(GetDlgItem(hDlg, IDC_DLG_RADIO_360), BM_GETCHECK, 0, 0) == BST_CHECKED) sel = 3;
                else if (SendMessage(GetDlgItem(hDlg, IDC_DLG_RADIO_720), BM_GETCHECK, 0, 0) == BST_CHECKED) sel = 4;
                else if (SendMessage(GetDlgItem(hDlg, IDC_DLG_RADIO_12M), BM_GETCHECK, 0, 0) == BST_CHECKED) sel = 5;
                else if (SendMessage(GetDlgItem(hDlg, IDC_DLG_RADIO_144), BM_GETCHECK, 0, 0) == BST_CHECKED) sel = 6;
                else if (SendMessage(GetDlgItem(hDlg, IDC_DLG_RADIO_168), BM_GETCHECK, 0, 0) == BST_CHECKED) sel = 7;

                if (sel < 0) {
                    MessageBox(hDlg, "Bitte waehlen Sie ein Diskettenformat aus.", "Neues Image", MB_OK | MB_ICONWARNING);
                    break;
                }

                g_dlgResultGeo = &GEOS[sel];
                GetWindowText(GetDlgItem(hDlg, IDC_DLG_LABEL), g_dlgResultLabel, sizeof(g_dlgResultLabel));
                if (g_dlgResultLabel[0] == '\0') lstrcpy(g_dlgResultLabel, "DISKETTE");
                g_dlgResultOk = 1;
                EndDialog(hDlg, IDOK);
            }
            break;

        case IDC_DLG_CANCEL:
            g_dlgResultOk = 0;
            EndDialog(hDlg, IDCANCEL);
            break;
        }
        break;

    case WM_CLOSE:
        g_dlgResultOk = 0;
        EndDialog(hDlg, IDCANCEL);
        break;
    }
    return FALSE;
}

static WORD* DlgW(WORD *d, const wchar_t *s) { while (*s) *d++ = (WORD)*s++; *d++ = 0; return d; }
static WORD* DlgA4(WORD *p) { ULONG_PTR a = (ULONG_PTR)p; return (WORD*)((a + 3) & ~3); }

void UI_ShowNewImageDialog(HWND hwndParent)
{
    BYTE dlgBuf[2048];
    g_dlgResultGeo = NULL;
    g_dlgResultLabel[0] = '\0';
    g_dlgResultOk = 0;

    memset(dlgBuf, 0, sizeof(dlgBuf));
    {
        WORD *p = (WORD*)dlgBuf;
        DLGTEMPLATE *pt = (DLGTEMPLATE*)p;
        DLGITEMTEMPLATE *pit;
        int rc;

        pt->style = WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME | WS_MINIMIZEBOX | DS_SETFONT;
        pt->dwExtendedStyle = WS_EX_DLGMODALFRAME | WS_EX_WINDOWEDGE;
        pt->cdit = 12;
        pt->x = 50; pt->y = 50; pt->cx = 300; pt->cy = 310;

        p += sizeof(DLGTEMPLATE) / 2;
        *p++ = 0; *p++ = 0;
        p = DlgW(p, L"Neues Disk-Image erstellen - KLUTECH DISK COPY");
        *p++ = 8;
        p = DlgW(p, L"MS Sans Serif");

        {
            int i, y = 15;
            int ids[] = { IDC_DLG_RADIO_160, IDC_DLG_RADIO_180, IDC_DLG_RADIO_320,
                          IDC_DLG_RADIO_360, IDC_DLG_RADIO_720, IDC_DLG_RADIO_12M,
                          IDC_DLG_RADIO_144, IDC_DLG_RADIO_168 };
            const wchar_t *lbls[] = {
                L"160 KB (5,25 Zoll DD)", L"180 KB (5,25 Zoll DD)",
                L"320 KB (5,25 Zoll HD)", L"360 KB (5,25 Zoll DD)",
                L"720 KB (3,5 Zoll DD)",  L"1,2 MB (5,25 Zoll HD)",
                L"1,44 MB (3,5 Zoll HD)", L"1,68 MB (3,5 Zoll DMF)"
            };

            for (i = 0; i < 8; i++) {
                p = DlgA4(p); pit = (DLGITEMTEMPLATE*)p;
                pit->style = WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | WS_TABSTOP | (i == 0 ? WS_GROUP : 0);
                pit->dwExtendedStyle = 0; pit->x = 15; pit->y = (short)y; pit->cx = 240; pit->cy = 14;
                pit->id = (WORD)ids[i];
                p += sizeof(DLGITEMTEMPLATE) / 2; *p++ = 0xFFFF; *p++ = 0x0080;
                p = DlgW(p, lbls[i]); *p++ = 0;
                y += 20;
            }

            p = DlgA4(p); pit = (DLGITEMTEMPLATE*)p;
            pit->style = WS_CHILD | WS_VISIBLE | SS_LEFT;
            pit->dwExtendedStyle = 0; pit->x = 15; pit->y = 180; pit->cx = 220; pit->cy = 12;
            pit->id = 1000;
            p += sizeof(DLGITEMTEMPLATE) / 2; *p++ = 0xFFFF; *p++ = 0x0082;
            p = DlgW(p, L"Volume-Label (max. 11 Zeichen):"); *p++ = 0;

            p = DlgA4(p); pit = (DLGITEMTEMPLATE*)p;
            pit->style = WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL;
            pit->dwExtendedStyle = WS_EX_CLIENTEDGE; pit->x = 15; pit->y = 196; pit->cx = 220; pit->cy = 22;
            pit->id = (WORD)IDC_DLG_LABEL;
            p += sizeof(DLGITEMTEMPLATE) / 2; *p++ = 0xFFFF; *p++ = 0x0081;
            p = DlgW(p, L""); *p++ = 0;

            p = DlgA4(p); pit = (DLGITEMTEMPLATE*)p;
            pit->style = WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON | WS_TABSTOP;
            pit->dwExtendedStyle = 0; pit->x = 110; pit->y = 238; pit->cx = 80; pit->cy = 26;
            pit->id = (WORD)IDC_DLG_OK;
            p += sizeof(DLGITEMTEMPLATE) / 2; *p++ = 0xFFFF; *p++ = 0x0080;
            p = DlgW(p, L"OK"); *p++ = 0;

            p = DlgA4(p); pit = (DLGITEMTEMPLATE*)p;
            pit->style = WS_CHILD | WS_VISIBLE | WS_TABSTOP;
            pit->dwExtendedStyle = 0; pit->x = 200; pit->y = 238; pit->cx = 80; pit->cy = 26;
            pit->id = (WORD)IDC_DLG_CANCEL;
            p += sizeof(DLGITEMTEMPLATE) / 2; *p++ = 0xFFFF; *p++ = 0x0080;
            p = DlgW(p, L"Abbrechen"); *p++ = 0;
        }

        rc = (int)DialogBoxIndirectParam(g_hInst, pt, hwndParent, DlgNewImageProc, 0);
        if (rc == -1) {
            char errBuf[128];
            wsprintf(errBuf, "Dialog konnte nicht erstellt werden. GetLastError(): %lu", GetLastError());
            MessageBox(hwndParent, errBuf, "Fehler", MB_OK | MB_ICONERROR);
        }
    }
}

int UI_GetNewImageResult(const GEOMETRY **out_geo, char *out_label, int label_max)
{
    if (!g_dlgResultOk) return 0;
    if (out_geo) *out_geo = g_dlgResultGeo;
    if (out_label && label_max > 0) lstrcpyn(out_label, g_dlgResultLabel, label_max);
    return 1;
}

static void About_ToggleIntro(HWND hDlg)
{
    g_introPlaying = !g_introPlaying;
    if (g_introPlaying) {
        SetTimer(hDlg, TIMER_ABOUT_INTRO, 70, NULL);
        KHIntro_StartAudio();
        SetWindowText(GetDlgItem(hDlg, IDC_DLG_ABOUT_INTRO), "Intro pausieren");
    } else {
        KillTimer(hDlg, TIMER_ABOUT_INTRO);
        KHIntro_StopAudio(0);
        SetWindowText(GetDlgItem(hDlg, IDC_DLG_ABOUT_INTRO), "Intro abspielen");
    }
    InvalidateRect(GetDlgItem(hDlg, IDC_DLG_ABOUT_CANVAS), NULL, FALSE);
}

INT_PTR CALLBACK DlgAboutProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_INITDIALOG:
        {
            HICON hBig = (HICON)LoadImage(g_hInst, MAKEINTRESOURCE(IDI_MAINICON), IMAGE_ICON,
                GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR);
            HICON hSm = (HICON)LoadImage(g_hInst, MAKEINTRESOURCE(IDI_MAINICON), IMAGE_ICON,
                GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
            if (hBig) SendMessage(hDlg, WM_SETICON, ICON_BIG, (LPARAM)hBig);
            if (hSm) SendMessage(hDlg, WM_SETICON, ICON_SMALL, (LPARAM)hSm);
            g_introAnimStep = 0;
            g_introPlaying = 1;
            SetTimer(hDlg, TIMER_ABOUT_INTRO, 70, NULL);
            KHIntro_StartAudio();
            SetWindowText(GetDlgItem(hDlg, IDC_DLG_ABOUT_INTRO), "Intro pausieren");
            InvalidateRect(GetDlgItem(hDlg, IDC_DLG_ABOUT_CANVAS), NULL, FALSE);
        }
        return TRUE;

    case WM_TIMER:
        if (wParam == TIMER_ABOUT_INTRO && g_introPlaying) {
            g_introAnimStep = (g_introAnimStep + 1) % 240;
            InvalidateRect(GetDlgItem(hDlg, IDC_DLG_ABOUT_CANVAS), NULL, FALSE);
            return TRUE;
        }
        break;

    case WM_DRAWITEM:
        {
            LPDRAWITEMSTRUCT lpdis = (LPDRAWITEMSTRUCT)lParam;
            if (lpdis && lpdis->CtlID == IDC_DLG_ABOUT_CANVAS) {
                KHIntro_DrawFrame(lpdis->hDC, &lpdis->rcItem, g_introAnimStep, !g_introPlaying);
                return TRUE;
            }
        }
        break;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDC_DLG_ABOUT_INTRO ||
            (LOWORD(wParam) == IDC_DLG_ABOUT_CANVAS && HIWORD(wParam) == STN_CLICKED)) {
            About_ToggleIntro(hDlg);
            return TRUE;
        }
        if (LOWORD(wParam) == IDC_DLG_ABOUT_OK || LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
            KillTimer(hDlg, TIMER_ABOUT_INTRO);
            KHIntro_StopAudio(1);
            EndDialog(hDlg, IDOK);
            return TRUE;
        }
        break;

    case WM_CLOSE:
        KillTimer(hDlg, TIMER_ABOUT_INTRO);
        KHIntro_StopAudio(1);
        EndDialog(hDlg, IDOK);
        return TRUE;

    case WM_DESTROY:
        KillTimer(hDlg, TIMER_ABOUT_INTRO);
        KHIntro_CleanupAudio();
        break;
    }
    return FALSE;
}

void UI_ShowAboutDialog(HWND hwndParent)
{
    BYTE dlgBuf[2048];
    memset(dlgBuf, 0, sizeof(dlgBuf));
    {
        WORD *p = (WORD*)dlgBuf;
        DLGTEMPLATE *pt = (DLGTEMPLATE*)p;
        DLGITEMTEMPLATE *pit;

        pt->style = WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME | DS_SETFONT | DS_CENTER;
        pt->dwExtendedStyle = WS_EX_DLGMODALFRAME | WS_EX_WINDOWEDGE;
        pt->cdit = 5;
        pt->x = 40; pt->y = 40; pt->cx = 280; pt->cy = 212;
        p += sizeof(DLGTEMPLATE) / 2;
        *p++ = 0; *p++ = 0;
        p = DlgW(p, L"Ueber KLUTECH DISK COPY");
        *p++ = 8;
        p = DlgW(p, L"MS Sans Serif");

        p = DlgA4(p); pit = (DLGITEMTEMPLATE*)p;
        pit->style = WS_CHILD | WS_VISIBLE | WS_BORDER | SS_OWNERDRAW | SS_NOTIFY;
        pit->dwExtendedStyle = 0; pit->x = 12; pit->y = 10; pit->cx = 256; pit->cy = 128;
        pit->id = (WORD)IDC_DLG_ABOUT_CANVAS;
        p += sizeof(DLGITEMTEMPLATE) / 2; *p++ = 0xFFFF; *p++ = 0x0082; p = DlgW(p, L""); *p++ = 0;

        p = DlgA4(p); pit = (DLGITEMTEMPLATE*)p;
        pit->style = WS_CHILD | WS_VISIBLE | SS_CENTER;
        pit->dwExtendedStyle = 0; pit->x = 12; pit->y = 144; pit->cx = 256; pit->cy = 12;
        pit->id = 2001;
        p += sizeof(DLGITEMTEMPLATE) / 2; *p++ = 0xFFFF; *p++ = 0x0082;
        p = DlgW(p, L"KLUTECH DISK COPY (WinNT GUI Edition)"); *p++ = 0;

        p = DlgA4(p); pit = (DLGITEMTEMPLATE*)p;
        pit->style = WS_CHILD | WS_VISIBLE | SS_CENTER;
        pit->dwExtendedStyle = 0; pit->x = 12; pit->y = 158; pit->cx = 256; pit->cy = 18;
        pit->id = 2002;
        p += sizeof(DLGITEMTEMPLATE) / 2; *p++ = 0xFFFF; *p++ = 0x0082;
        p = DlgW(p, L"Version 0.2701\n(c) Otacon86 / KLUTECH"); *p++ = 0;

        p = DlgA4(p); pit = (DLGITEMTEMPLATE*)p;
        pit->style = WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP;
        pit->dwExtendedStyle = 0; pit->x = 48; pit->y = 182; pit->cx = 90; pit->cy = 20;
        pit->id = (WORD)IDC_DLG_ABOUT_INTRO;
        p += sizeof(DLGITEMTEMPLATE) / 2; *p++ = 0xFFFF; *p++ = 0x0080;
        p = DlgW(p, L"Intro pausieren"); *p++ = 0;

        p = DlgA4(p); pit = (DLGITEMTEMPLATE*)p;
        pit->style = WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON | WS_TABSTOP;
        pit->dwExtendedStyle = 0; pit->x = 148; pit->y = 182; pit->cx = 84; pit->cy = 20;
        pit->id = (WORD)IDC_DLG_ABOUT_OK;
        p += sizeof(DLGITEMTEMPLATE) / 2; *p++ = 0xFFFF; *p++ = 0x0080;
        p = DlgW(p, L"OK"); *p++ = 0;

        DialogBoxIndirectParam(g_hInst, pt, hwndParent, DlgAboutProc, 0);
    }
}

void UI_PlayRetroIntro(HWND hwndParent)
{
    UI_ShowAboutDialog(hwndParent);
}

static LONG CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_CREATE:
        {
            UI_CreateToolbar(hwnd);

            g_hwndStatus = CreateWindowEx(0, STATUSCLASSNAME, NULL,
                WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
                0, 0, 0, 0, hwnd, (HMENU)IDC_STATUSBAR, g_hInst, NULL);

            g_hwndLabelTxt = CreateWindow("STATIC", "Label:", WS_CHILD | WS_VISIBLE,
                10, 10, 45, 20, hwnd, (HMENU)IDC_LABEL_TXT, g_hInst, NULL);
            g_hwndLabelEdt = CreateWindow("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                60, 8, 120, 22, hwnd, (HMENU)IDC_LABEL_EDT, g_hInst, NULL);
            SendMessage(g_hwndLabelEdt, EM_LIMITTEXT, 11, 0);

            g_hwndLabelBtn = CreateWindow("BUTTON", "Aendern", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                190, 8, 70, 24, hwnd, (HMENU)IDC_LABEL_BTN, g_hInst, NULL);

            UI_CreateTreeView(hwnd);
            UI_CreateSplitter(hwnd);

            g_hwndList = CreateWindowEx(WS_EX_CLIENTEDGE, WC_LISTVIEW, "",
                WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SHOWSELALWAYS,
                0, 0, 400, 300, hwnd, (HMENU)IDC_LISTVIEW, g_hInst, NULL);
            ListView_SetExtendedListViewStyle(g_hwndList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

            {
                LVCOLUMN lvc;
                memset(&lvc, 0, sizeof(lvc));
                lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;

                lvc.iSubItem = 0; lvc.pszText = "Name";    lvc.cx = 160; ListView_InsertColumn(g_hwndList, 0, &lvc);
                lvc.iSubItem = 1; lvc.pszText = "Groesse"; lvc.cx = 90;  ListView_InsertColumn(g_hwndList, 1, &lvc);
                lvc.iSubItem = 2; lvc.pszText = "Typ";     lvc.cx = 90;  ListView_InsertColumn(g_hwndList, 2, &lvc);
                lvc.iSubItem = 3; lvc.pszText = "Datum";   lvc.cx = 120; ListView_InsertColumn(g_hwndList, 3, &lvc);
            }

            UI_UpdateStatusBarFull(NULL, 0, 0, 0, g_current_path);
            {
                RECT rc;
                GetClientRect(hwnd, &rc);
                UI_OnSize(hwnd, 0, MAKELPARAM(rc.right - rc.left, rc.bottom - rc.top));
            }
        }
        break;

    case WM_SIZE:
        UI_OnSize(hwnd, wParam, lParam);
        break;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDM_FILE_NEW:        OnFileNew(hwnd); break;
        case IDM_FILE_OPEN:       OnFileOpen(hwnd); break;
        case IDM_FILE_SAVE:       OnFileSave(hwnd); break;
        case IDM_FILE_SAVEAS:     OnFileSaveAs(hwnd); break;
        case IDM_FILE_EXIT:       PostMessage(hwnd, WM_CLOSE, 0, 0); break;
        case IDM_IMG_INFO:        OnImgInfo(hwnd); break;
        case IDM_IMG_LABEL:       OnImgLabel(hwnd); break;
        case IDM_IMG_EXTRACT:     OnImgExtract(hwnd); break;
        case IDM_IMG_ADDFILE:     OnImgAddFile(hwnd); break;
        case IDM_IMG_DELFILE:     OnImgDelFile(hwnd); break;
        case IDM_IMG_CREATEDIR:   OnImgCreateDir(hwnd); break;
        case IDM_FLOPPY_READA:    OnFloppyRead(hwnd, 'A'); break;
        case IDM_FLOPPY_WRITEA:   OnFloppyWrite(hwnd, 'A'); break;
        case IDM_FLOPPY_READB:    OnFloppyRead(hwnd, 'B'); break;
        case IDM_FLOPPY_WRITEB:   OnFloppyWrite(hwnd, 'B'); break;
        case IDM_OPTIONS_CONFIRM: OnOptionsConfirm(hwnd); break;
        case IDM_OPTIONS_DEFAULT: OnOptionsDefaultFmt(hwnd); break;
        case IDM_HELP_ABOUT:      OnHelpAbout(hwnd); break;
        case IDC_LABEL_BTN:       OnImgLabel(hwnd); break;
        }
        break;

    case WM_NOTIFY:
        return UI_OnNotify(hwnd, wParam, lParam);

    case WM_LBUTTONDOWN:
        if (UI_IsPointOnSplitter(hwnd, (short)LOWORD(lParam), (short)HIWORD(lParam))) {
            UI_OnSplitterLButtonDown(hwnd, (short)LOWORD(lParam));
        }
        break;

    case WM_MOUSEMOVE:
        if (g_splitterDragging) {
            UI_OnSplitterMouseMove(hwnd, (short)LOWORD(lParam));
        }
        break;

    case WM_LBUTTONUP:
        if (g_splitterDragging) {
            UI_OnSplitterLButtonUp();
        }
        break;

    case WM_SETCURSOR:
        if (g_splitterDragging) {
            SetCursor(LoadCursor(NULL, IDC_SIZEWE));
            return TRUE;
        }
        if ((HWND)wParam == hwnd && LOWORD(lParam) == HTCLIENT) {
            POINT pt;
            if (GetCursorPos(&pt)) {
                ScreenToClient(hwnd, &pt);
                if (UI_IsPointOnSplitter(hwnd, pt.x, pt.y)) {
                    SetCursor(LoadCursor(NULL, IDC_SIZEWE));
                    return TRUE;
                }
            }
        }
        return DefWindowProc(hwnd, msg, wParam, lParam);

    case WM_DESTROY:
        KHIntro_CleanupAudio();
        FreeImage();
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

HWND UI_CreateMainWnd(HINSTANCE hInstance, int nCmdShow)
{
    WNDCLASSEX wc;
    HMENU hMenu, hFileMenu, hImgMenu, hFloppyMenu, hOptMenu, hHelpMenu;

    g_hInst = hInstance;
    InitCommonControls();

    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "KDSKCPYW_Class";
    wc.hIcon = (HICON)LoadImage(hInstance, MAKEINTRESOURCE(IDI_MAINICON), IMAGE_ICON,
        GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR);
    if (!wc.hIcon) wc.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MAINICON));
    wc.hIconSm = (HICON)LoadImage(hInstance, MAKEINTRESOURCE(IDI_MAINICON), IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
    if (!wc.hIconSm) wc.hIconSm = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MAINICON));

    if (!RegisterClassEx(&wc)) {
        MessageBox(NULL, "Fensterklasse konnte nicht registriert werden!", "Fehler", MB_OK | MB_ICONERROR);
        return NULL;
    }

    hMenu = CreateMenu();

    hFileMenu = CreateMenu();
    AppendMenu(hFileMenu, MF_STRING, IDM_FILE_NEW, "Neu...\tStrg+N");
    AppendMenu(hFileMenu, MF_STRING, IDM_FILE_OPEN, "Oeffnen...\tStrg+O");
    AppendMenu(hFileMenu, MF_STRING, IDM_FILE_SAVE, "Speichern");
    AppendMenu(hFileMenu, MF_STRING, IDM_FILE_SAVEAS, "Speichern unter...");
    AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
    AppendMenu(hFileMenu, MF_STRING, IDM_FILE_EXIT, "Beenden");
    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFileMenu, "Datei");

    hImgMenu = CreateMenu();
    AppendMenu(hImgMenu, MF_STRING, IDM_IMG_INFO, "Info / CRC32 pruefen");
    AppendMenu(hImgMenu, MF_STRING, IDM_IMG_LABEL, "Label aendern");
    AppendMenu(hImgMenu, MF_SEPARATOR, 0, NULL);
    AppendMenu(hImgMenu, MF_STRING, IDM_IMG_EXTRACT, "Datei extrahieren...");
    AppendMenu(hImgMenu, MF_STRING, IDM_IMG_ADDFILE, "Datei hinzufuegen...");
    AppendMenu(hImgMenu, MF_STRING, IDM_IMG_DELFILE, "Datei entfernen");
    AppendMenu(hImgMenu, MF_STRING, IDM_IMG_CREATEDIR, "Verzeichnis erstellen...");
    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hImgMenu, "Abbildung");

    hFloppyMenu = CreateMenu();
    AppendMenu(hFloppyMenu, MF_STRING, IDM_FLOPPY_READA, "Laufwerk A: lesen...");
    AppendMenu(hFloppyMenu, MF_STRING, IDM_FLOPPY_WRITEA, "Laufwerk A: schreiben...");
    AppendMenu(hFloppyMenu, MF_SEPARATOR, 0, NULL);
    AppendMenu(hFloppyMenu, MF_STRING, IDM_FLOPPY_READB, "Laufwerk B: lesen...");
    AppendMenu(hFloppyMenu, MF_STRING, IDM_FLOPPY_WRITEB, "Laufwerk B: schreiben...");
    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFloppyMenu, "Diskette");

    hOptMenu = CreateMenu();
    AppendMenu(hOptMenu, MF_STRING, IDM_OPTIONS_CONFIRM, "Bestaetigungen ein/aus");
    AppendMenu(hOptMenu, MF_STRING, IDM_OPTIONS_DEFAULT, "Standardformat...");
    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hOptMenu, "Optionen");

    hHelpMenu = CreateMenu();
    AppendMenu(hHelpMenu, MF_STRING, IDM_HELP_ABOUT, "Ueber KLUTECH DISK COPY");
    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hHelpMenu, "Hilfe");

    g_hWndMain = CreateWindowEx(
        0, "KDSKCPYW_Class", "KLUTECH DISK COPY v0.2701 (WinNT Edition)",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 700, 480,
        NULL, hMenu, hInstance, NULL
    );

    if (!g_hWndMain) {
        MessageBox(NULL, "Hauptfenster konnte nicht erstellt werden!", "Fehler", MB_OK | MB_ICONERROR);
        return NULL;
    }

    ShowWindow(g_hWndMain, nCmdShow);
    UpdateWindow(g_hWndMain);
    return g_hWndMain;
}