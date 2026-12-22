/* ---------- Open Watcom V2, wcc386, Large Memory Model -ml ---------- */
/* SRC\KHINTRO\KHINTRO.C */
/* Copyright (c) Otacon86 / KLUTECH */
/* Retro Intro: Animation + 16-Bit Digital-PCM Audio (waveOut) */

#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <mmsystem.h>
#include <stdlib.h>
#include <string.h>

#include "KDCOMMON.H"
#include "KHINTRO.H"

/* ---------- Audio-Konstanten ---------- */

#define KHINTRO_SAMPLE_RATE    22050      /* 22,05 kHz */
#define KHINTRO_BUF_SIZE       (KHINTRO_SAMPLE_RATE / 10)  /* 22050 Samples ~ 100 ms */
#define KHINTRO_BUF_BYTES      (KHINTRO_BUF_SIZE * 2)      /* 16-Bit PCM Mono = 2 Bytes/Sample */
#define KHINTRO_NOTE_COUNT     8
#define KHINTRO_NOTE_INTERVAL  (KHINTRO_SAMPLE_RATE / 4)   /* Note alle ca. 250 ms */

static const float KHINTRO_FREQ_TAB[KHINTRO_NOTE_COUNT] = {
    41.0f,  /* E1  Sub-Bass */
    55.0f,  /* A1  */
    69.0f,  /* C#2 */
    82.0f,  /* E2  */
    110.0f, /* A2  */
    138.0f, /* C#3 */
    164.0f, /* E3  */
    220.0f  /* A3  */
};

/* ---------- Audio-State ---------- */

typedef struct {
    HWAVEOUT  hWaveOut;
    WAVEHDR   headers[2];
    u16       buffers[2][KHINTRO_BUF_SIZE];
    int       playing;
    u32       ticks;
    u32       note;
    u32       phase;
} KHINTRO_AUDIO;

static KHINTRO_AUDIO g_audio;

/* Vorwaertdeklaration fuer den WaveOut-Callback */
static void KHInt_RenderBuffer(u16 *buf, int count);
static void CALLBACK KHInt_WaveOutProc(HWAVEOUT hwo, UINT uMsg,
    DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2)
{
    KHINTRO_AUDIO *a;
    int idx;
    WAVEHDR *hdr;

    (void)hwo;
    (void)dwParam2;

    a = (KHINTRO_AUDIO *)(dwInstance);
    if (a == NULL || !a->playing) {
        return;
    }
    if (uMsg != WOM_DONE) {
        return;
    }

    hdr = (WAVEHDR *)(dwParam1);
    idx = (int)(hdr - a->headers);
    if (idx < 0 || idx >= 2) {
        return;
    }

    /* Buffer neu rendern und wieder abspielen (endloser Doppel-Buffer) */
    KHInt_RenderBuffer(a->buffers[idx], KHINTRO_BUF_SIZE);

    waveOutUnprepareHeader(a->hWaveOut, &a->headers[idx], sizeof(WAVEHDR));
    memset(&a->headers[idx], 0, sizeof(WAVEHDR));
    a->headers[idx].lpData = (LPSTR)a->buffers[idx];
    a->headers[idx].dwBufferLength = KHINTRO_BUF_BYTES;
    waveOutPrepareHeader(a->hWaveOut, &a->headers[idx], sizeof(WAVEHDR));
    waveOutWrite(a->hWaveOut, &a->headers[idx], sizeof(WAVEHDR));
}

/* ---------- Audio-Rendering (8-Bit-Puls / Sub-Bass-Arpeggio, 16-Bit PCM) ---------- */

static void KHInt_RenderBuffer(u16 *buf, int count)
{
    int i;
    float inc;
    u32 step;

    inc = KHINTRO_FREQ_TAB[g_audio.note] * 4294967296.0f / (float)KHINTRO_SAMPLE_RATE;
    step = (u32)inc;

    for (i = 0; i < count; i++) {
        g_audio.ticks++;
        if (g_audio.ticks >= KHINTRO_NOTE_INTERVAL) {
            g_audio.ticks = 0;
            g_audio.note = (g_audio.note + 1) % KHINTRO_NOTE_COUNT;
            inc = KHINTRO_FREQ_TAB[g_audio.note] * 4294967296.0f / (float)KHINTRO_SAMPLE_RATE;
            step = (u32)inc;
        }

        g_audio.phase += step;

        /* Pulswelle 1:1 Duty, Sub-Bass, 8-Bit-Charakter, um 0 zentriert */
        if (g_audio.phase & 0x80000000UL) {
            buf[i] = (u16)(32768 - 14000);
        } else {
            buf[i] = (u16)(32768 + 14000);
        }
    }
}
void KHIntro_DrawFrame(HDC hdc, const RECT *rcBounds, int step, int paused)
{
    static const int sx0[12] = { 12, 48, 84, 122, 160, 198, 236, 274, 310, 66, 140, 220 };
    static const int sy0[12] = { 14, 30, 12, 46, 20, 56, 16, 38, 26, 68, 82, 74 };
    int w, h, y, i, ry0;
    HDC hdcM, hdcD;
    HBITMAP hBmp;
    HGDIOBJ hOldB, hOldP, hOldF;
    RECT rc;
    HBRUSH hBr;
    HPEN hPen;
    HFONT hF1, hF2, hF3;
    SIZE sz;
    const char *t1 = "KLUTECH DISK COPY";
    const char *t2 = "Win9x GUI Edition";
    const char *t3 = "Version 0.2701 | (c) Otacon86 / KLUTECH";
    /* Update: 0.2701 */

    (void)paused;

    w = rcBounds->right - rcBounds->left;
    h = rcBounds->bottom - rcBounds->top;
    if (w <= 4 || h <= 4) return;

    rc.left = 0;
    rc.top = 0;
    rc.right = w;
    rc.bottom = h;

    hdcM = CreateCompatibleDC(hdc);
    hBmp = hdcM ? CreateCompatibleBitmap(hdc, w, h) : NULL;
    hOldB = (hdcM && hBmp) ? SelectObject(hdcM, hBmp) : NULL;
    hdcD = (hdcM && hBmp) ? hdcM : hdc;

    hBr = CreateSolidBrush(RGB(0, 0, 0));
    FillRect(hdcD, &rc, hBr);
    DeleteObject(hBr);

    for (i = 0; i < 12; i++) {
        int px = (sx0[i] + step * ((i % 3) + 1) * 2) % w;
        int py = sy0[i] % h;
        int br = 95 + ((i * 41 + step * 13) % 150);
        SetPixel(hdcD, px, py, RGB(0, br, br));
    }

    ry0 = 18 + (step * 3) % (h > 70 ? h - 60 : 20);
    for (i = -5; i <= 5; i++) {
        int ry = ry0 + i;
        int lv = 52 - (i < 0 ? -i : i) * 9;
        if (ry > 0 && ry < h - 1 && lv > 0) {
            hPen = CreatePen(PS_SOLID, 1, RGB(0, lv, lv + 18));
            hOldP = SelectObject(hdcD, hPen);
            MoveToEx(hdcD, 1, ry, NULL);
            LineTo(hdcD, w - 1, ry);
            SelectObject(hdcD, hOldP);
            DeleteObject(hPen);
        }
    }

    hPen = CreatePen(PS_SOLID, 1, RGB(6, 20, 10));
    hOldP = SelectObject(hdcD, hPen);
    for (y = 0; y < h; y += 3) {
        MoveToEx(hdcD, 0, y, NULL);
        LineTo(hdcD, w, y);
    }
    SelectObject(hdcD, hOldP);
    DeleteObject(hPen);

    hBr = CreateSolidBrush(RGB(0, 160, 96));
    FrameRect(hdcD, &rc, hBr);
    DeleteObject(hBr);

    SetBkMode(hdcD, TRANSPARENT);

    hF1 = CreateFont(22, 0, 0, 0, FW_BOLD, 0, 0, 0, ANSI_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, FIXED_PITCH, "Courier New");
    hF2 = CreateFont(15, 0, 0, 0, FW_BOLD, 0, 0, 0, ANSI_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, FIXED_PITCH, "Courier New");
    hF3 = CreateFont(12, 0, 0, 0, FW_NORMAL, 0, 0, 0, ANSI_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, FIXED_PITCH, "Courier New");

    hOldF = SelectObject(hdcD, hF1);
    GetTextExtentPoint32(hdcD, t1, lstrlen(t1), &sz);
    SetTextColor(hdcD, RGB(0, 72, 40));
    TextOut(hdcD, (w - sz.cx) / 2 + 1, 19, t1, lstrlen(t1));
    SetTextColor(hdcD, RGB(0, 255, 136));
    TextOut(hdcD, (w - sz.cx) / 2, 18, t1, lstrlen(t1));

    SelectObject(hdcD, hF2);
    GetTextExtentPoint32(hdcD, t2, lstrlen(t2), &sz);
    SetTextColor(hdcD, RGB(230, 248, 255));
    TextOut(hdcD, (w - sz.cx) / 2, 46, t2, lstrlen(t2));

    SelectObject(hdcD, hF3);
    GetTextExtentPoint32(hdcD, t3, lstrlen(t3), &sz);
    SetTextColor(hdcD, RGB(255, 204, 48));
    TextOut(hdcD, (w - sz.cx) / 2, h - 44, t3, lstrlen(t3));

    SelectObject(hdcD, hOldF);
    DeleteObject(hF1);
    DeleteObject(hF2);
    DeleteObject(hF3);

    if (hdcM && hBmp) {
        BitBlt(hdc, rcBounds->left, rcBounds->top, w, h, hdcM, 0, 0, SRCCOPY);
        SelectObject(hdcM, hOldB);
        DeleteObject(hBmp);
        DeleteDC(hdcM);
    }
}

void KHIntro_StartAudio(void)
{
    WAVEFORMATEX wfmt;
    int i;

    memset(&g_audio, 0, sizeof(g_audio));

    wfmt.wFormatTag = WAVE_FORMAT_PCM;
    wfmt.nChannels = 1;
    wfmt.nSamplesPerSec = KHINTRO_SAMPLE_RATE;
    wfmt.nAvgBytesPerSec = KHINTRO_SAMPLE_RATE * 2;
    wfmt.nBlockAlign = 2;
    wfmt.wBitsPerSample = 16;
    wfmt.cbSize = 0;

    if (waveOutOpen(&g_audio.hWaveOut, WAVE_MAPPER, &wfmt,
        (DWORD_PTR)KHInt_WaveOutProc, (DWORD_PTR)&g_audio, CALLBACK_FUNCTION)
        != MMSYSERR_NOERROR)
    {
        g_audio.hWaveOut = NULL;
        return;
    }

    g_audio.playing = 1;
    g_audio.ticks = 0;
    g_audio.note = 0;
    g_audio.phase = 0;

    for (i = 0; i < 2; i++) {
        KHInt_RenderBuffer(g_audio.buffers[i], KHINTRO_BUF_SIZE);
        memset(&g_audio.headers[i], 0, sizeof(WAVEHDR));
        g_audio.headers[i].lpData = (LPSTR)g_audio.buffers[i];
        g_audio.headers[i].dwBufferLength = KHINTRO_BUF_BYTES;
        waveOutPrepareHeader(g_audio.hWaveOut, &g_audio.headers[i], sizeof(WAVEHDR));
        waveOutWrite(g_audio.hWaveOut, &g_audio.headers[i], sizeof(WAVEHDR));
    }
}

void KHIntro_StopAudio(int closeDevice)
{
    int i;

    if (g_audio.hWaveOut == NULL) {
        return;
    }

    g_audio.playing = 0;
    waveOutReset(g_audio.hWaveOut);

    for (i = 0; i < 2; i++) {
        if (g_audio.headers[i].lpData != NULL) {
            waveOutUnprepareHeader(g_audio.hWaveOut, &g_audio.headers[i], sizeof(WAVEHDR));
            g_audio.headers[i].lpData = NULL;
        }
    }

    if (closeDevice != 0) {
        waveOutClose(g_audio.hWaveOut);
        g_audio.hWaveOut = NULL;
    }
}

void KHIntro_CleanupAudio(void)
{
    KHIntro_StopAudio(1);
    memset(&g_audio, 0, sizeof(g_audio));
}