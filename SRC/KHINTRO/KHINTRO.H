#ifndef KHINTRO_H
#define KHINTRO_H

/* ---------- KLUTECH DISK COPY - Retro Intro (KHINTRO) ----------
 * Animation + 16-Bit Digital-PCM Audio (waveOutOpen / waveOutWrite)
 * Credits: Otacon86 / KLUTECH
 */

#include <windows.h>

/* ---------- Intro Animation ---------- */
void KHIntro_DrawFrame(HDC hdc, const RECT *rcBounds, int step, int paused);

/* ---------- Audio (16-Bit Digital PCM, 22050 Hz, Mono, Doppel-Buffer,
 *                 8-Bit-Puls / Sub-Bass-Arpeggio) ---------- */
void KHIntro_StartAudio(void);
void KHIntro_StopAudio(int closeDevice);
void KHIntro_CleanupAudio(void);

#endif /* KHINTRO_H */
