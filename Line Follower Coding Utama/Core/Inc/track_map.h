#ifndef TRACK_MAP_H
#define TRACK_MAP_H

#include <stdint.h>

/* ============================================================
 * track_map.h — Peta rute eksplisit 60-langkah Arena TED 2026
 *               (Arena Kiri / Merah & Arena Kanan / Kuning)
 * ============================================================ */

typedef enum {
    TRACK_ARENA_LEFT = 0,
    TRACK_ARENA_RIGHT = 1
} TrackArena_t;

typedef enum {
    TRACK_CP_START = 0,
    TRACK_CP_1     = 1,
    TRACK_CP_2     = 2,
    TRACK_CP_3     = 3,
    TRACK_CP_4     = 4,
    TRACK_CP_COUNT = 5
} TrackCheckpoint_t;

typedef enum {
    FM_CENTER = 0,
    FM_BIAS_LEFT,
    FM_BIAS_RIGHT,
    FM_STRAIGHT_LOCK,
    FM_EDGE_BLACK_R,
    FM_EDGE_BLACK_L
} TrackFollowMode_t;

typedef enum {
    TRIG_NONE = 0,
    TRIG_LEFT,
    TRIG_RIGHT,
    TRIG_T_OR_CROSS,
    TRIG_LEFT_OR_T,
    TRIG_RIGHT_OR_T,
    TRIG_T_OR_SPLIT,
    TRIG_ALL_BLACK,
    TRIG_ENTER_INVERT,
    TRIG_EXIT_INVERT,
    TRIG_LINE_LOST,
    TRIG_SPLIT,
    TRIG_SOLID_RIGHT,
    TRIG_SOLID_LEFT,
    TRIG_EDGE_EXIT,
    TRIG_CLEAN_LINE
} TrackTrigger_t;

typedef enum {
    ACT_NONE = 0,
    ACT_STRAIGHT,
    ACT_TURN_LEFT,
    ACT_TURN_RIGHT,
    ACT_UTURN_LEFT,
    ACT_UTURN_RIGHT,
    ACT_KEEP_LEFT,
    ACT_KEEP_RIGHT,
    ACT_FINISH_STOP
} TrackAction_t;

typedef struct {
    const char       *label;       /* <= 14 karakter untuk OLED */
    TrackCheckpoint_t cp;
    uint8_t           invert;      /* 0=garis hitam, 1=garis putih */
    uint8_t           gap_bridge;  /* 1=jembatani gap putih di tengah */
    uint8_t           speed_pct;   /* 40..100 (% dari params->base_speed) */
    TrackFollowMode_t follow_mode;
    TrackTrigger_t    trigger;
    TrackAction_t     action;
    uint16_t          min_dist;    /* lockout jarak virtual (cm-eq) sebelum trigger aktif */
    uint16_t          action_ms;   /* durasi push/keep/lost (ms) */
} TrackStep_t;

const TrackStep_t *TrackMap_GetSteps(TrackArena_t arena, uint16_t *out_count);
uint16_t           TrackMap_GetCheckpointIndex(TrackArena_t arena, TrackCheckpoint_t cp);
const char        *TrackMap_ArenaName(TrackArena_t arena);
const char        *TrackMap_ArenaShort(TrackArena_t arena);
const char        *TrackMap_CheckpointName(TrackCheckpoint_t cp);
const char        *TrackMap_ActionName(TrackAction_t act);

#endif /* TRACK_MAP_H */
