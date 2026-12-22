#ifndef KHDCW9X_UI_H
#define KHDCW9X_UI_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include "KDCOMMON.H"
#include "FAT12.H"
#include "FLOPPY9X.H"

/* Menue-IDs */
#define IDM_FILE_NEW        101
#define IDM_FILE_OPEN       102
#define IDM_FILE_SAVE       110
#define IDM_FILE_SAVEAS     103
#define IDM_FILE_EXIT       104

#define IDM_IMG_INFO        201
#define IDM_IMG_LABEL       202
#define IDM_IMG_EXTRACT     203
#define IDM_IMG_ADDFILE     204
#define IDM_IMG_DELFILE     205
#define IDM_IMG_CREATEDIR   206

#define IDM_FLOPPY_READA    401
#define IDM_FLOPPY_WRITEA   402
#define IDM_FLOPPY_READB    403
#define IDM_FLOPPY_WRITEB   404

#define IDM_OPTIONS_CONFIRM 301
#define IDM_OPTIONS_DEFAULT 302

#define IDM_HELP_ABOUT      501

/* Steuerkreis-Kennungen */
#define IDC_TOOLBAR         600
#define IDC_LABEL_TXT       601
#define IDC_LABEL_EDT       602
#define IDC_LABEL_BTN       603
#define IDC_LISTVIEW        605
#define IDC_STATUSBAR       606
#define IDC_TREEVIEW        610
#define IDC_SPLITTER        611

/* Dialog "Neu..." (Disketten-Format) */
#define IDD_DLG_NEWIMAGE    800
#define IDC_DLG_RADIO_160   801
#define IDC_DLG_RADIO_180   802
#define IDC_DLG_RADIO_320   803
#define IDC_DLG_RADIO_360   804
#define IDC_DLG_RADIO_720   805
#define IDC_DLG_RADIO_12M   806
#define IDC_DLG_RADIO_144   807
#define IDC_DLG_RADIO_168   808
#define IDC_DLG_LABEL       809
#define IDC_DLG_OK          810
#define IDC_DLG_CANCEL      811

/* Dialog "Ueber" */
#define IDD_DLG_ABOUT        850
#define IDC_DLG_ABOUT_INTRO  851
#define IDC_DLG_ABOUT_OK     852
#define IDC_DLG_ABOUT_CANVAS 853
#define TIMER_ABOUT_INTRO    900

/* Icon Resource IDs */
#define IDI_MAINICON        1
#define IDI_ICON_NEW        3001
#define IDI_ICON_OPEN       3002
#define IDI_ICON_SAVE       3003
#define IDI_ICON_ADD        3004
#define IDI_ICON_EXTRACT    3005
#define IDI_ICON_DEL        3006
#define IDI_ICON_READA      3007
#define IDI_ICON_WRITEA     3008
#define IDI_ICON_READB      3009
#define IDI_ICON_WRITEB     3010
#define IDI_ICON_INFO       3011

/* UI-Export-Funktionen */
HWND    UI_CreateMainWnd(HINSTANCE hInstance, int nCmdShow);
void    UI_UpdateStatus(const char *msg);
void    UI_UpdateStatusBarFull(const GEOMETRY *geo, u32 image_size, int is_mk86, int crc_ok, const char *path);
void    UI_PopulateListView(const u8 *image_buffer, u32 image_size, const GEOMETRY *geo, int is_mk86, u16 start_cluster);
void    UI_ClearListView(void);
HWND    UI_GetLabelEditWnd(void);
HWND    UI_GetMainWnd(void);
HWND    UI_GetTreeViewWnd(void);
HWND    UI_GetToolbarWnd(void);

/* Pfad-Navigation */
extern char g_current_path[260];
extern u16  g_current_cluster;
const char *UI_GetCurrentPath(void);
void    UI_SetCurrentPath(const char *path);
u16     UI_GetCurrentCluster(void);
void    UI_SetCurrentCluster(u16 cluster);
void    UI_ResetNavigation(void);

/* ListView-Refresh-Callback (wird bei Ordnerwechsel vom Hauptfenster gesetzt) */
typedef void (*ListViewRefreshFunc)(void);
void    UI_SetListViewRefreshCallback(ListViewRefreshFunc cb);
extern ListViewRefreshFunc g_listview_refresh_callback;

/* Groessenänderung und Benachrichtigungen */
void    UI_OnSize(HWND hwnd, WPARAM wParam, LPARAM lParam);
LRESULT UI_OnNotify(HWND hwnd, WPARAM wParam, LPARAM lParam);

/* Dialog "Neu..." */
INT_PTR CALLBACK DlgNewImageProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
void    UI_ShowNewImageDialog(HWND hwndParent);
int     UI_GetNewImageResult(const GEOMETRY **out_geo, char *out_label, int label_max);

/* Retro-Intro Splash */
void    UI_PlayRetroIntro(HWND hwndParent);
void    UI_ShowAboutDialog(HWND hwndParent);

#endif /* KHDCW9X_UI_H */