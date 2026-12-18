/* patches_1_1a.c - patch data for known tourcars.exe builds.
 *
 * TOCA 1.1a (790,016 bytes). Addresses were found by instruction signature against the v1.0 exe
 * and checked by hand against the 1.1a disassembly.
 */
#include "patchtab.h"
#include "widescreen.h"
#include "blitguard.h"
#include "race.h"

/* nocd-argcmp: the CD check at 0x4687d2 answers "CD present" only if the HD path and the CD path
 * (the first two command-line tokens) differ AND GetDriveTypeA("X:\") is a CD-ROM. DisclessMode
 * starts the game with both paths equal, so the equal-paths flag forced "no CD" whatever the drive type.
 * At 0x468812 the strcmp result is turned into "paths are equal":  neg eax / sbb eax,eax / inc eax.
 * We replace that with  xor eax,eax / nop x3  so "paths are equal" is always false. */
static const uint8_t nocd_expect[5] = {0xf7, 0xd8, 0x1b, 0xc0, 0x40};
static const uint8_t nocd_repl[5]   = {0x31, 0xc0, 0x90, 0x90, 0x90};


/* ---- Widescreen=1 (group "widescreen": all applied or none) -------------------------------------------
 * 854x480 instead of 640x480: the mode filter of the EnumDisplayModes callback (upper width bound; the
 * 640x480 slot keeps working for the menus and any width with height 480, so 854x480, passes it), the "High" preset width and the three HUD-layout width checks. See docs/re-notes-1.1a.md. */
static const uint8_t ws_cmp_ebp4_e[7] = {0x81, 0x7d, 0xfc, 0x80, 0x02, 0x00, 0x00};   /* cmp dword [ebp-4],640 */
static const uint8_t ws_cmp_ebp4_r[7] = {0x81, 0x7d, 0xfc, 0x56, 0x03, 0x00, 0x00};   /* cmp dword [ebp-4],854 */
static const uint8_t ws_jne_e[2]      = {0x75, 0x09};                                 /* jne +9 (not the 640 slot: reject) */
static const uint8_t ws_nop2_r[2]     = {0x90, 0x90};                                 /* fall through to the height test */
static const uint8_t ws_scan_e[4]     = {0x83, 0x7d, 0xf8, 0x03};                     /* cmp dword [ebp-8],3 (preset lookup bound) */
static const uint8_t ws_scan_r[4]     = {0x83, 0x7d, 0xf8, 0x14};                     /* cmp dword [ebp-8],20 (whole mode table) */
static const uint8_t ws_mov_ebp4_e[7] = {0xc7, 0x45, 0xfc, 0x80, 0x02, 0x00, 0x00};   /* mov dword [ebp-4],640 */
static const uint8_t ws_mov_ebp4_r[7] = {0xc7, 0x45, 0xfc, 0x56, 0x03, 0x00, 0x00};   /* mov dword [ebp-4],854 */
static const uint8_t ws_cmp_eax_e[5]  = {0x3d, 0x80, 0x02, 0x00, 0x00};               /* cmp eax,640 */
static const uint8_t ws_cmp_eax_r[5]  = {0x3d, 0x56, 0x03, 0x00, 0x00};               /* cmp eax,854 */
/* Hook sites: whole, position-independent instructions moved into the stub. */
static const uint8_t ws_gantry_e[9] = {0x66, 0xc7, 0x05, 0xa8, 0x29, 0x4f, 0x00, 0x0b, 0x00}; /* mov word [0x4f29a8],11 */
static const uint8_t ws_proj1_e[6] = {0x8d, 0x45, 0xa8, 0x50, 0x6a, 0x03};            /* lea eax,[ebp-0x58]; push eax; push 3 */
static const uint8_t ws_proj2_e[6] = {0x8d, 0x4d, 0xc0, 0x51, 0x6a, 0x03};            /* lea ecx,[ebp-0x40]; push ecx; push 3 */
static const uint8_t ws_proj3_e[6] = {0x8d, 0x45, 0x80, 0x50, 0x6a, 0x03};            /* lea eax,[ebp-0x80]; push eax; push 3 */
/* Blit guard (see blitguard.h): two hooks right after the Lock calls of the glyph/sprite blit 0x46f9ac. */
static const uint8_t bg_src_e[10] = {0xc7, 0x85, 0x7c, 0xff, 0xff, 0xff, 0x6c, 0x00, 0x00, 0x00};  /* mov [ebp-0x84],0x6c */
static const uint8_t bg_dst_e[10] = {0x0f, 0xbf, 0x45, 0xfc, 0x8b, 0x8d, 0xec, 0xfe, 0xff, 0xff};  /* movsx eax,[ebp-4]; mov ecx,[ebp-0x114] */
static const uint8_t ws_enum_e[6] = {0x55, 0x8b, 0xec, 0x83, 0xec, 0x0c};             /* push ebp; mov ebp,esp; sub esp,0xc */
static const uint8_t ws_hud_e[7]  = {0x5f, 0x5e, 0x5d, 0x5b, 0x83, 0xc4, 0x10};       /* pop edi/esi/ebp/ebx; add esp,0x10 */

/* The race sets 2/(30+30) seconds. The menu has a separate setup at 0x46371a. */
static const uint8_t race30_e[4] = {0xc6, 0x45, 0xc4, 0x02};
static const uint8_t race60_r[4] = {0xc6, 0x45, 0xc4, 0x01};
static const uint8_t air_e[5] = {0x57, 0x33, 0xff, 0x33, 0xc9}; /* push edi; xor edi,edi; xor ecx,ecx */
/* High preset squares two Q16.16 immediates per distance. */
static const uint8_t lod20[10] = {0xb8,0,0,20,0,0xba,0,0,20,0};
static const uint8_t lod40[10] = {0xb8,0,0,40,0,0xba,0,0,40,0};
static const uint8_t lod80[10] = {0xb8,0,0,80,0,0xba,0,0,80,0};
/* Only the post-selection demotion limits in preset 3. */
static const uint8_t grid_h_e[7] = {0xc6,0x05,0x7c,0x29,0x4f,0,4};
static const uint8_t grid_h_r[7] = {0xc6,0x05,0x7c,0x29,0x4f,0,16};
static const uint8_t grid_m_e[7] = {0xc6,0x05,0x9c,0x29,0x4f,0,5};
static const uint8_t grid_m_r[7] = {0xc6,0x05,0x9c,0x29,0x4f,0,16};
static const uint8_t rain_e[6] = {0x8b,0x0d,0x44,0xbc,0x52,0}; /* mov ecx,[0x52bc44] */
static const uint8_t rain_r[6] = {0x90,0x90,0x90,0x90,0x90,0x90};
static const uint8_t rain_log_e[5] = {0xa1,0x4c,0xbc,0x52,0};
static const uint8_t grid_log_e[7] = {0x0f,0xbe,0x05,0x7c,0x29,0x4f,0};
static const uint8_t flags_e[5] = {0x8d, 0x41, 0xff, 0x3b, 0xc5}; /* lea eax,[ecx-1]; cmp eax,ebp */
static const uint8_t wiper_e[5] = {0xa1, 0x78, 0x53, 0x4d, 0x00}; /* mov eax,[0x4d5378] */
static const uint8_t wiper_r[5] = {0x90, 0x90, 0x90, 0x90, 0x90}; /* hook supplies eax */
static const uint8_t dt_e[5] = {0xb8, 0x00, 0x00, 0x01, 0x00};
static const uint8_t projection_e[9] = {0x55, 0x8b, 0xec, 0x81, 0xec, 0xa8, 0x00, 0x00, 0x00};
static const uint8_t update_e[6] = {0x8b, 0x0d, 0x60, 0x06, 0x4b, 0x00};
static const uint8_t frame_e[6] = {0x55, 0x8b, 0xec, 0x83, 0xec, 0x28};

static const TfPatch patches_1_1a[] = {
    {"nocd-argcmp", "DisclessMode", 0x468812, 5, nocd_expect, nocd_repl, NULL, NULL},
    {"race-limit", "Race60FPS", 0x44fdc0, 4, race30_e, race60_r, "race60", NULL},
    {"race-dt", "Race60FPS", 0x412b96, 5, dt_e, NULL, "race60", race_guard_dt},
    {"race-flags", "Race60FPS", 0x421e6d, 5, flags_e, NULL, "race60", race_flags},
    {"race-wiper", "Race60FPS", 0x42db65, 5, wiper_e, wiper_r, "race60", race_wiper},
    {"race-air", "Race60FPS", 0x43dfca, 5, air_e, NULL, "race60", race_air},
    {"lod-high", "OpponentDetail", 0x452477, 10, lod20, lod40, "opponent-detail", NULL},
    {"lod-medium", "OpponentDetail", 0x45248c, 10, lod40, lod80, "opponent-detail", NULL},
    {"grid-high", "OpponentGrid", 0x4524a1, 7, grid_h_e, grid_h_r, "opponent-grid", NULL},
    {"grid-medium", "OpponentGrid", 0x4524a8, 7, grid_m_e, grid_m_r, "opponent-grid", NULL},
    {"rain-step", "RainTiming", 0x461afa, 6, rain_e, rain_r, NULL, race_rain},
    {"rain-count", "Log", 0x462670, 5, rain_log_e, NULL, "race-log", race_log_rain},
    {"grid-count", "Log", 0x4277a9, 7, grid_log_e, NULL, "race-log", race_log_grid},
    {"race-far", "DrawDistance", 0x48f609, 9, projection_e, NULL, "distance", race_projection},
    {"race-update", "Log", 0x44a322, 6, update_e, NULL, "race-log", race_update},
    {"race-submit", "Log", 0x48269e, 6, frame_e, NULL, "race-log", race_present},
    {"race-sample", "Log", 0x469f9b, 6, frame_e, NULL, "race-log", race_sample},
    {"ws-mode-filter-max",  "Widescreen", 0x49f6a7, 7, ws_cmp_ebp4_e, ws_cmp_ebp4_r, "widescreen", NULL},
    {"ws-mode-filter-slot", "Widescreen", 0x49f6f7, 2, ws_jne_e, ws_nop2_r, "widescreen", NULL},
    {"ws-preset-high",      "Widescreen", 0x46a0b9, 7, ws_mov_ebp4_e, ws_mov_ebp4_r, "widescreen", NULL},
    {"ws-preset-scan",      "Widescreen", 0x46a0e3, 4, ws_scan_e, ws_scan_r, "widescreen", NULL},
    {"ws-layout-1",         "Widescreen", 0x41aebb, 5, ws_cmp_eax_e,  ws_cmp_eax_r,  "widescreen", NULL},
    {"ws-layout-2",         "Widescreen", 0x41b00e, 5, ws_cmp_eax_e,  ws_cmp_eax_r,  "widescreen", NULL},
    {"ws-layout-3",         "Widescreen", 0x41dc1f, 5, ws_cmp_eax_e,  ws_cmp_eax_r,  "widescreen", NULL},
    {"ws-gantry",           "Widescreen", 0x4505b9, 9, ws_gantry_e, NULL, "widescreen", ws_on_gantry},
    {"ws-proj-1",           "Widescreen", 0x48f08b, 6, ws_proj1_e, NULL, "widescreen", ws_on_proj_1},
    {"ws-proj-2",           "Widescreen", 0x48f2cd, 6, ws_proj2_e, NULL, "widescreen", ws_on_proj_2},
    {"ws-proj-3",           "Widescreen", 0x48f5da, 6, ws_proj3_e, NULL, "widescreen", ws_on_proj_3},
    {"ws-hud-exit-1",       "Widescreen", 0x41ddd8, 7, ws_hud_e, NULL, "widescreen", ws_on_hud_layout},
    {"blit-lock-src",       "Widescreen", 0x46fb06, 10, bg_src_e, NULL, "blitguard", bg_on_lock_src},
    {"blit-lock-dst",       "Widescreen", 0x46fb32, 10, bg_dst_e, NULL, "blitguard", bg_on_lock_dst},
    {"ws-enum-8bit",        "Widescreen", 0x49f67d, 6, ws_enum_e, NULL, "widescreen", ws_on_enum_mode},
    {"ws-hud-exit-2",       "Widescreen", 0x41ddfe, 7, ws_hud_e, NULL, "widescreen", ws_on_hud_layout},
};

const TfBuild tf_builds[] = {
    {"8ce25f70a2cb7b24be7235ffd61ed5e1b2306fb6700cec9c9c4691948b1edfba", "TOCA 1.1a (790,016 bytes)",
     patches_1_1a, sizeof patches_1_1a / sizeof patches_1_1a[0]},
};
const size_t tf_nbuilds = sizeof tf_builds / sizeof tf_builds[0];
