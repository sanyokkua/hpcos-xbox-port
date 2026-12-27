/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * devtools.c -- research switches, each off unless set (with none set the game runs as without this file):
 *
 *   HPCOS_WARP=<level>[:start]  once Harry is in play (camera mode 0, his entity exists) for 3 s, load that level with
 *                           the pause menu's debug level selector's call 0x4AD50(level) and set the start point
 *                           ([0x527DFC] word, [0x1EF704]). Levels: the table at 0x1E3DE8 (see docs/PORTING-hpcos.md 3h:
 *                           0 The Burrow, 4 Borgin & Burkes, 5 Diagon Alley, 8 Leaky Cauldron, 12 Whomping Willow,
 *                           30 Gryffindor Common Room). A warp without a start point (-1) can drop Harry outside
 *                           every room. Once per run.
 *   HPCOS_SAVE_NOW=<secs>   that long into play, ask for a save once, as a SAVE GAME scroll does (its handler
 *                           0x54DB0 tail-jumps to 0x4DD30: copy the game state into the slot, push the save mode).
 *   HPCOS_POS_LOG=1         Harry's place ([[0x530408]+0xAC] +0x14/+0x18/+0x1C) twice a second ("[pos]").
 *   HPCOS_TP="x,z;x,z;..."  put Harry at those places (x +0x14, z +0x1C), one per 1.5 s, the first 20 s after a
 *                           warp (3 s into play without one). "[tp]" lines.
 *   HPCOS_DIFF_DIR=<dir> HPCOS_DIFF_AT="n1,n2,..."  differential test of the lifted code (games/hpcos/tools/difftest.py):
 *                           around Harry's n-th update call (0x53710, counted from his first one in a level) write
 *                           <dir>/<n>_pre.bin and <n>_post.bin: the registers, the x87 state and guest memory (main
 *                           RAM from 0x10000, then the 64 MB contiguous window at 0x80000000).
 *   HPCOS_PEEK="addr:f|x|d,..." up to 16 guest words (hex address; float, hex, signed) every 60 passes ("[peek]").
 *   HPCOS_RAND_TRACE=<file> every draw of the Eurocom pair (0x351F0 'a' / 0x35230 'b'): world step, return address,
 *                           thread (0 the first to draw), a after it. Diff two runs' files to find the draw that moved.
 *   HPCOS_MEMSNAP=<dir>     .data 0x18E680..0x54EDB0 to <dir>/s<pass>.bin every 120 passes (diff the snapshots of
 *                           two game states to find a state word). */
#define RECOMP_GENERATED_CODE 1   /* the register names (eax, esp, ...) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "recomp_funcs.h"
#include "devtools.h"
#include "hpcos.h"

#define CAMERA_MODE 0x0050C2E4u
#define WARP_START_W 0x00527DFCu
#define WARP_START_D 0x001EF704u

extern size_t xbox_GetMappedSize(void);

static uint64_t now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000u + (uint64_t)t.tv_nsec / 1000000u;
}

/* In a level and playing: Harry's entity exists and the camera mode is 0. */
static int in_play(void)
{
    uint32_t ent = MEM32(HPCOS_HARRY_LINK);
    return MEM32(CAMERA_MODE) == 0u && ent && MEM32(ent + 0xAC);
}

/* Call a lifted guest function (cdecl, one optional argument) from the pass, keeping the registers. */
static void call_guest(void (*fn)(void), int has_arg, uint32_t arg)
{
    uint32_t s_esp = esp, s_ebx = ebx, s_esi = esi, s_edi = edi, s_ebp = g_ebp;
    if (has_arg) { esp -= 4; MEM32(esp) = arg; }
    esp -= 4; MEM32(esp) = 0;               /* return address */
    fn();
    esp = s_esp; ebx = s_ebx; esi = s_esi; edi = s_edi; g_ebp = s_ebp;
}

extern void sub_0004AD50(void);
extern void sub_0004DD30(void);
static uint64_t s_warp_at;                  /* when the warp ran (0: not yet) */

static void dev_warp(void)
{
    static int done, level = -2, start = -1;
    static uint64_t since;
    if (done) return;
    if (level == -2) {
        const char *e = getenv("HPCOS_WARP");
        level = e && *e ? atoi(e) : -1;
        if (e && strchr(e, ':')) start = atoi(strchr(e, ':') + 1);
        if (level < 0) { done = 1; return; }
    }
    if (!in_play()) { since = 0; return; }
    if (!since) { since = now_ms(); return; }
    if (now_ms() - since < 3000) return;
    done = 1;
    call_guest(sub_0004AD50, 1, (uint32_t)level);
    MEM16(WARP_START_W) = (uint16_t)start;
    MEM32(WARP_START_D) = (uint32_t)start;
    s_warp_at = now_ms();
    fprintf(stderr, "[warp] level %d, start %d\n", level, start);
}

static void dev_save_now(void)
{
    static int done, secs = -2;
    static uint64_t since;
    if (done) return;
    if (secs == -2) {
        const char *e = getenv("HPCOS_SAVE_NOW");
        secs = e && *e ? atoi(e) : -1;
        if (secs < 0) { done = 1; return; }
    }
    if (!in_play()) { since = 0; return; }
    if (!since) { since = now_ms(); return; }
    if (now_ms() - since < (uint64_t)secs * 1000u) return;
    done = 1;
    call_guest(sub_0004DD30, 0, 0);
    fprintf(stderr, "[save] dev: save requested (slot %d)\n", (int)MEM32(HPCOS_SAVE_SLOT));
}

static void memsnap(unsigned pass)
{
    static int on = -1;
    static char dir[512];
    if (on < 0) {
        const char *e = getenv("HPCOS_MEMSNAP");
        on = e && *e;
        if (on) snprintf(dir, sizeof dir, "%s", e);
    }
    if (!on || pass % 120) return;
    {
        char fn[600];
        FILE *f;
        snprintf(fn, sizeof fn, "%s/s%07u.bin", dir, pass);
        if ((f = fopen(fn, "wb"))) {
            fwrite((const void *)XBOX_PTR(0x18E680u), 1, 0x54EDB0u - 0x18E680u, f);
            fclose(f);
        }
    }
}

static void peek(unsigned pass)
{
    static int on = -1, n;
    static uint32_t addr[16];
    static char kind[16];
    int k;
    if (on < 0) {
        const char *e = getenv("HPCOS_PEEK");
        while (e && *e && n < 16) {
            char *end;
            addr[n] = (uint32_t)strtoul(e, &end, 16);
            if (end == e) break;
            kind[n] = (*end == ':' && end[1]) ? end[1] : 'x';
            n++;
            e = strchr(end, ',');
            if (e) e++;
        }
        on = n > 0;
    }
    if (!on || pass % 60) return;
    fprintf(stderr, "[peek] pass %u", pass);
    for (k = 0; k < n; k++) {
        if (kind[k] == 'f') fprintf(stderr, " %06X=%g", addr[k], (double)MEMF(addr[k]));
        else if (kind[k] == 'd') fprintf(stderr, " %06X=%d", addr[k], (int32_t)MEM32(addr[k]));
        else fprintf(stderr, " %06X=%08X", addr[k], MEM32(addr[k]));
    }
    fprintf(stderr, "\n");
}

void hpcos_devtools_pass(void)
{
    static unsigned pass;
    pass++;
    dev_warp();
    dev_save_now();
    peek(pass);
    memsnap(pass);
}

/* ---- Harry's update: position log, teleport, differential capture ---------------------------------------------- */

static uint32_t s_harry;
static int s_diff_now;
static unsigned s_diff_n;

static int diff_capture_due(void)
{
    static int on = -1;
    static unsigned at[64];
    static int nat;
    if (on < 0) {
        const char *e = getenv("HPCOS_DIFF_AT");
        on = getenv("HPCOS_DIFF_DIR") && e;
        while (on && e && *e && nat < 64) {
            at[nat++] = (unsigned)strtoul(e, NULL, 10);
            e = strchr(e, ',');
            if (e) e++;
        }
    }
    if (!on || !s_harry) return 0;
    s_diff_n++;
    for (int i = 0; i < nat; i++)
        if (at[i] == s_diff_n) { s_diff_now = 1; return 1; }
    return 0;
}

static void diff_capture(const char *tag)
{
    char fn[600];
    FILE *f;
    struct {
        char magic[4]; uint32_t ver;
        uint32_t r[8];                      /* eax ecx edx ebx esp ebp esi edi */
        int32_t fp_top; uint32_t fp_cw; double fp[8];
        uint32_t main_lo, main_size, contig_base, contig_size;
    } h;
    memcpy(h.magic, "HDIF", 4); h.ver = 1;
    h.r[0] = eax; h.r[1] = ecx; h.r[2] = edx; h.r[3] = ebx;
    h.r[4] = esp; h.r[5] = g_ebp; h.r[6] = esi; h.r[7] = edi;
    h.fp_top = g_fp_top; h.fp_cw = g_fp_control_word;
    memcpy(h.fp, g_fp_stack, sizeof h.fp);
    h.main_lo = 0x10000u; h.main_size = (uint32_t)xbox_GetMappedSize() - 0x10000u;
    h.contig_base = 0x80000000u; h.contig_size = 64u << 20;
    snprintf(fn, sizeof fn, "%s/%u_%s.bin", getenv("HPCOS_DIFF_DIR"), s_diff_n, tag);
    if (!(f = fopen(fn, "wb"))) return;
    fwrite(&h, sizeof h, 1, f);
    fwrite((const void *)XBOX_PTR(h.main_lo), 1, h.main_size, f);
    fwrite((const void *)XBOX_PTR(h.contig_base), 1, h.contig_size, f);
    fclose(f);
    fprintf(stderr, "[diff] %s (Harry %08X at %.2f %.2f %.2f)\n", fn, s_harry,
            (double)MEMF(s_harry + 0x14), (double)MEMF(s_harry + 0x18), (double)MEMF(s_harry + 0x1C));
}

void hpcos_harry_update_pre(void)
{
    static int log = -1, ntp = -1, itp;
    static float tpv[32][2];
    static uint64_t last, since;
    {
        uint32_t ent = MEM32(HPCOS_HARRY_LINK);
        s_harry = ent ? MEM32(ent + 0xAC) : 0;
    }
    if (log < 0) { const char *e = getenv("HPCOS_POS_LOG"); log = e && *e == '1'; }
    if (ntp < 0) {
        const char *e = getenv("HPCOS_TP");
        ntp = 0;
        while (e && *e && ntp < 32 && sscanf(e, "%f,%f", &tpv[ntp][0], &tpv[ntp][1]) == 2) {
            ntp++;
            e = strchr(e, ';');
            if (e) e++;
        }
    }
    if (s_harry && (log || itp < ntp)) {
        uint32_t o = s_harry;
        uint64_t now = now_ms();
        if (log && now - last >= 500) {
            last = now;
            fprintf(stderr, "[pos] %.2f %.2f %.2f\n", (double)MEMF(o + 0x14), (double)MEMF(o + 0x18), (double)MEMF(o + 0x1C));
        }
        if (itp < ntp) {
            if (!since) {                   /* 20 s after the warp (or 3 s into play), then 1.5 s each */
                if (!getenv("HPCOS_WARP")) since = now + 3000;
                else if (s_warp_at) since = s_warp_at + 20000;
            } else if (now >= since + 1500u * (uint64_t)itp) {
                MEMF(o + 0x14) = tpv[itp][0];
                MEMF(o + 0x1C) = tpv[itp][1];
                fprintf(stderr, "[tp] %d: %.2f %.2f\n", itp, (double)tpv[itp][0], (double)tpv[itp][1]);
                itp++;
            }
        }
    }
    if (diff_capture_due())
        diff_capture("pre");
}

void hpcos_harry_update_post(void)
{
    if (s_diff_now) {
        diff_capture("post");
        s_diff_now = 0;
    }
}

/* ---- HPCOS_RAND_TRACE: the Eurocom pair's draws ---------------------------------------------------------------- */
#include <pthread.h>
void hpcos_rand_trace(int which, uint32_t ret)
{
    static FILE *f;
    static int on = -1;
    static pthread_t main_t;
    static int main_known;
    if (on < 0) {
        const char *e = getenv("HPCOS_RAND_TRACE");
        on = e && *e && (f = fopen(e, "w")) != NULL;
    }
    if (!on) return;
    if (!main_known) { main_t = pthread_self(); main_known = 1; }
    fprintf(f, "w%u %c %06X t%d %08X\n", MEM32(0x0051D12Cu), which ? 'b' : 'a', ret,
            pthread_equal(pthread_self(), main_t) ? 0 : 1, MEM32(0x001E15A8u));
}
