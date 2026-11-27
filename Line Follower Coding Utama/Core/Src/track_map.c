#include "track_map.h"
#include <stddef.h>

/* ============================================================
 * Rute 60-Langkah Arena KIRI (Merah) — TED 2026 SV UGM
 * ============================================================ */
static const TrackStep_t ROUTE_LEFT[60] = {
    /*  0 */ { "START->TED26",   TRACK_CP_START, 0U, 1U, 90U, FM_CENTER,        TRIG_ENTER_INVERT, ACT_NONE,        150U,   0U },
    /*  1 */ { "TED: Lewat 6",   TRACK_CP_START, 1U, 0U, 75U, FM_CENTER,        TRIG_LEFT,         ACT_STRAIGHT,     20U,  65U },
    /*  2 */ { "TED: Masuk 2a",  TRACK_CP_START, 1U, 0U, 75U, FM_CENTER,        TRIG_LEFT,         ACT_TURN_LEFT,     6U,  40U },
    /*  3 */ { "TED: Bawah 2a",  TRACK_CP_START, 1U, 0U, 75U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_RIGHT,   45U,  40U },
    /*  4 */ { "TED: Bawah 0",   TRACK_CP_START, 1U, 0U, 75U, FM_CENTER,        TRIG_RIGHT,        ACT_STRAIGHT,     10U,  65U },
    /*  5 */ { "TED: Atas 0",    TRACK_CP_START, 1U, 0U, 75U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_LEFT,    45U,  35U },
    /*  6 */ { "TED: Masuk 2b",  TRACK_CP_START, 1U, 0U, 70U, FM_CENTER,        TRIG_LEFT,         ACT_TURN_LEFT,     2U,  35U },
    /*  7 */ { "TED: Bawah 2b",  TRACK_CP_START, 1U, 0U, 75U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_RIGHT,   45U,  40U },
    /*  8 */ { "TED: Bawah D",   TRACK_CP_START, 1U, 0U, 75U, FM_CENTER,        TRIG_RIGHT,        ACT_STRAIGHT,     15U,  65U },
    /*  9 */ { "TED: Kiri D-E",  TRACK_CP_START, 1U, 0U, 75U, FM_CENTER,        TRIG_LEFT,         ACT_TURN_LEFT,    25U,  40U },
    /* 10 */ { "TED: Tengah E",  TRACK_CP_START, 1U, 0U, 75U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_RIGHT,   15U,  40U },
    /* 11 */ { "TED: Atas E",    TRACK_CP_START, 1U, 0U, 75U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_LEFT,    12U,  40U },
    /* 12 */ { "TED: Keluar T",  TRACK_CP_START, 1U, 0U, 80U, FM_BIAS_RIGHT,    TRIG_EXIT_INVERT,  ACT_NONE,         20U,   0U },
    /* 13 */ { "V-Tajam->Lp1",   TRACK_CP_START, 0U, 0U, 75U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_STRAIGHT,     50U,  65U },
    /* 14 */ { "Loop1->CP1",     TRACK_CP_START, 0U, 0U, 80U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_STRAIGHT,     55U,  75U },

    /* 15 */ { "CP1->3Lingkar",  TRACK_CP_1,     0U, 0U, 85U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_RIGHT,  120U,  40U },
    /* 16 */ { "CYAN->Loli 1",   TRACK_CP_1,     0U, 0U, 75U, FM_CENTER,        TRIG_RIGHT,        ACT_TURN_RIGHT,   15U,  40U },
    /* 17 */ { "U-Turn Loli1",   TRACK_CP_1,     0U, 0U, 65U, FM_CENTER,        TRIG_LINE_LOST,    ACT_UTURN_LEFT,   10U,  90U },
    /* 18 */ { "Loli1->CYAN",    TRACK_CP_1,     0U, 0U, 75U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_LEFT,     8U,  40U },
    /* 19 */ { "CYAN X GRAY",    TRACK_CP_1,     0U, 0U, 80U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_STRAIGHT,     18U,  65U },
    /* 20 */ { "CYAN->GREEN",    TRACK_CP_1,     0U, 0U, 75U, FM_CENTER,        TRIG_LEFT_OR_T,    ACT_TURN_LEFT,    15U,  35U },
    /* 21 */ { "GREEN X GRAY",   TRACK_CP_1,     0U, 0U, 80U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_STRAIGHT,      4U,  65U },
    /* 22 */ { "Dash->Btk 1",    TRACK_CP_1,     0U, 1U, 80U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_RIGHT,   90U,  40U },
    /* 23 */ { "Bentuk 1-2-3",   TRACK_CP_1,     0U, 0U, 75U, FM_BIAS_RIGHT,    TRIG_CLEAN_LINE,   ACT_NONE,        125U,   0U },
    /* 24 */ { "Res+Cap->Rusa",  TRACK_CP_1,     0U, 1U, 75U, FM_CENTER,        TRIG_SOLID_RIGHT,  ACT_NONE,         60U,   0U },
    /* 25 */ { "Tepi Rusa",      TRACK_CP_1,     0U, 0U, 70U, FM_EDGE_BLACK_R,  TRIG_EDGE_EXIT,    ACT_NONE,         45U,   0U },
    /* 26 */ { "Pulley Atas",    TRACK_CP_1,     0U, 0U, 75U, FM_BIAS_RIGHT,    TRIG_SPLIT,        ACT_KEEP_RIGHT,   35U, 140U },
    /* 27 */ { "Pulley->Petir",  TRACK_CP_1,     0U, 0U, 75U, FM_BIAS_LEFT,     TRIG_ENTER_INVERT, ACT_NONE,         40U,   0U },
    /* 28 */ { "Petir (INV)",    TRACK_CP_1,     1U, 0U, 65U, FM_CENTER,        TRIG_EXIT_INVERT,  ACT_NONE,         30U,   0U },

    /* 29 */ { "CP2->Hex->Ob1",  TRACK_CP_2,     0U, 1U, 75U, FM_BIAS_RIGHT,    TRIG_ALL_BLACK,    ACT_NONE,         70U,   0U },
    /* 30 */ { "Obs1+2->+1(S)",  TRACK_CP_2,     0U, 1U, 75U, FM_STRAIGHT_LOCK, TRIG_T_OR_CROSS,   ACT_STRAIGHT,    150U,  75U },
    /* 31 */ { "Obs3->NAND",     TRACK_CP_2,     0U, 0U, 75U, FM_STRAIGHT_LOCK, TRIG_T_OR_CROSS,   ACT_TURN_RIGHT,   65U,  40U },
    /* 32 */ { "NAND->+1->CP3",  TRACK_CP_2,     0U, 0U, 80U, FM_BIAS_RIGHT,    TRIG_T_OR_CROSS,   ACT_STRAIGHT,    130U,  75U },

    /* 33 */ { "CP3->Koil->Sw",  TRACK_CP_3,     0U, 0U, 75U, FM_BIAS_LEFT,     TRIG_T_OR_CROSS,   ACT_TURN_RIGHT,   80U,  40U },
    /* 34 */ { "Switch Box",     TRACK_CP_3,     0U, 0U, 70U, FM_BIAS_RIGHT,    TRIG_T_OR_CROSS,   ACT_TURN_RIGHT,   65U,  40U },
    /* 35 */ { "Bar->Pulley",    TRACK_CP_3,     0U, 0U, 70U, FM_CENTER,        TRIG_T_OR_SPLIT,   ACT_TURN_LEFT,     6U,  35U },
    /* 36 */ { "Pulley->+2(N)",  TRACK_CP_3,     0U, 0U, 80U, FM_BIAS_LEFT,     TRIG_T_OR_CROSS,   ACT_STRAIGHT,    135U,  75U },
    /* 37 */ { "WiFi->Gear",     TRACK_CP_3,     0U, 1U, 75U, FM_STRAIGHT_LOCK, TRIG_T_OR_CROSS,   ACT_TURN_RIGHT,   95U,  40U },
    /* 38 */ { "Gear->Loli 2",   TRACK_CP_3,     0U, 0U, 65U, FM_BIAS_RIGHT,    TRIG_LINE_LOST,    ACT_UTURN_RIGHT,  70U,  90U },
    /* 39 */ { "Loli2->Gear9",   TRACK_CP_3,     0U, 0U, 65U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_RIGHT,   12U,  40U },
    /* 40 */ { "Gear->RbtFace",  TRACK_CP_3,     0U, 0U, 70U, FM_BIAS_RIGHT,    TRIG_T_OR_CROSS,   ACT_TURN_RIGHT,   65U,  40U },
    /* 41 */ { "RbtFace->CP4",   TRACK_CP_3,     0U, 0U, 75U, FM_BIAS_RIGHT,    TRIG_RIGHT,        ACT_TURN_RIGHT,   40U,  40U },

    /* 42 */ { "CP4->+2(E)",     TRACK_CP_4,     0U, 0U, 80U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_STRAIGHT,      4U,  70U },
    /* 43 */ { "Beruang->NOT",   TRACK_CP_4,     0U, 0U, 75U, FM_BIAS_LEFT,     TRIG_T_OR_CROSS,   ACT_TURN_RIGHT,   65U,  40U },
    /* 44 */ { "NOT+Dash->Ob4",  TRACK_CP_4,     0U, 1U, 80U, FM_BIAS_RIGHT,    TRIG_T_OR_CROSS,   ACT_TURN_RIGHT,  100U,  40U },
    /* 45 */ { "Keliling Ob4",   TRACK_CP_4,     0U, 0U, 70U, FM_BIAS_RIGHT,    TRIG_RIGHT,        ACT_TURN_RIGHT,   25U,  40U },
    /* 46 */ { "Dash->D1",       TRACK_CP_4,     0U, 1U, 80U, FM_CENTER,        TRIG_RIGHT,        ACT_STRAIGHT,    110U,  65U },
    /* 47 */ { "DTEDI: Lp D1",   TRACK_CP_4,     0U, 0U, 70U, FM_CENTER,        TRIG_LEFT_OR_T,    ACT_TURN_LEFT,    55U,  45U },
    /* 48 */ { "DTEDI: Lwt T",   TRACK_CP_4,     0U, 0U, 75U, FM_CENTER,        TRIG_LEFT,         ACT_STRAIGHT,     12U,  65U },
    /* 49 */ { "DTEDI: Naik E",  TRACK_CP_4,     0U, 0U, 75U, FM_CENTER,        TRIG_LEFT,         ACT_TURN_LEFT,    12U,  40U },
    /* 50 */ { "DTEDI: Mid E",   TRACK_CP_4,     0U, 0U, 75U, FM_CENTER,        TRIG_RIGHT,        ACT_STRAIGHT,      8U,  60U },
    /* 51 */ { "DTEDI: Trn D2",  TRACK_CP_4,     0U, 0U, 70U, FM_CENTER,        TRIG_RIGHT,        ACT_TURN_RIGHT,   25U,  40U },
    /* 52 */ { "DTEDI: Kel D2",  TRACK_CP_4,     0U, 0U, 70U, FM_CENTER,        TRIG_RIGHT_OR_T,   ACT_TURN_RIGHT,   45U,  40U },
    /* 53 */ { "DTEDI: I->U",    TRACK_CP_4,     0U, 0U, 70U, FM_CENTER,        TRIG_LEFT,         ACT_STRAIGHT,     55U,  65U },
    /* 54 */ { "DTEDI: U->(-)",  TRACK_CP_4,     0U, 0U, 75U, FM_CENTER,        TRIG_RIGHT,        ACT_TURN_RIGHT,   20U,  40U },
    /* 55 */ { "DTEDI: Msk G",   TRACK_CP_4,     0U, 0U, 75U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_RIGHT,    8U,  40U },
    /* 56 */ { "DTEDI: Kel G",   TRACK_CP_4,     0U, 0U, 75U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_RIGHT,   35U,  40U },
    /* 57 */ { "DTEDI: Naik M",  TRACK_CP_4,     0U, 0U, 70U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_LEFT,    10U,  40U },
    /* 58 */ { "M+Pita->Ring",   TRACK_CP_4,     0U, 0U, 70U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_LEFT,   130U,  40U },
    /* 59 */ { "FINISH!",        TRACK_CP_4,     0U, 0U, 70U, FM_CENTER,        TRIG_RIGHT_OR_T,   ACT_FINISH_STOP,  15U, 120U },
};

/* ============================================================
 * Rute 60-Langkah Arena KANAN (Kuning) — Cermin Horizontal Exact
 * ============================================================ */
static const TrackStep_t ROUTE_RIGHT[60] = {
    /*  0 */ { "START->TED26",   TRACK_CP_START, 0U, 1U, 90U, FM_CENTER,        TRIG_ENTER_INVERT, ACT_NONE,        150U,   0U },
    /*  1 */ { "TED: Lewat 6",   TRACK_CP_START, 1U, 0U, 75U, FM_CENTER,        TRIG_RIGHT,        ACT_STRAIGHT,     20U,  65U },
    /*  2 */ { "TED: Masuk 2a",  TRACK_CP_START, 1U, 0U, 75U, FM_CENTER,        TRIG_RIGHT,        ACT_TURN_RIGHT,    6U,  40U },
    /*  3 */ { "TED: Bawah 2a",  TRACK_CP_START, 1U, 0U, 75U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_LEFT,    45U,  40U },
    /*  4 */ { "TED: Bawah 0",   TRACK_CP_START, 1U, 0U, 75U, FM_CENTER,        TRIG_LEFT,         ACT_STRAIGHT,     10U,  65U },
    /*  5 */ { "TED: Atas 0",    TRACK_CP_START, 1U, 0U, 75U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_RIGHT,   45U,  35U },
    /*  6 */ { "TED: Masuk 2b",  TRACK_CP_START, 1U, 0U, 70U, FM_CENTER,        TRIG_RIGHT,        ACT_TURN_RIGHT,    2U,  35U },
    /*  7 */ { "TED: Bawah 2b",  TRACK_CP_START, 1U, 0U, 75U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_LEFT,    45U,  40U },
    /*  8 */ { "TED: Bawah D",   TRACK_CP_START, 1U, 0U, 75U, FM_CENTER,        TRIG_LEFT,         ACT_STRAIGHT,     15U,  65U },
    /*  9 */ { "TED: Kanan D-E", TRACK_CP_START, 1U, 0U, 75U, FM_CENTER,        TRIG_RIGHT,        ACT_TURN_RIGHT,   25U,  40U },
    /* 10 */ { "TED: Tengah E",  TRACK_CP_START, 1U, 0U, 75U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_LEFT,    15U,  40U },
    /* 11 */ { "TED: Atas E",    TRACK_CP_START, 1U, 0U, 75U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_RIGHT,   12U,  40U },
    /* 12 */ { "TED: Keluar T",  TRACK_CP_START, 1U, 0U, 80U, FM_BIAS_LEFT,     TRIG_EXIT_INVERT,  ACT_NONE,         20U,   0U },
    /* 13 */ { "V-Tajam->Lp1",   TRACK_CP_START, 0U, 0U, 75U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_STRAIGHT,     50U,  65U },
    /* 14 */ { "Loop1->CP1",     TRACK_CP_START, 0U, 0U, 80U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_STRAIGHT,     55U,  75U },

    /* 15 */ { "CP1->3Lingkar",  TRACK_CP_1,     0U, 0U, 85U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_LEFT,   120U,  40U },
    /* 16 */ { "CYAN->Loli 1",   TRACK_CP_1,     0U, 0U, 75U, FM_CENTER,        TRIG_LEFT,         ACT_TURN_LEFT,    15U,  40U },
    /* 17 */ { "U-Turn Loli1",   TRACK_CP_1,     0U, 0U, 65U, FM_CENTER,        TRIG_LINE_LOST,    ACT_UTURN_RIGHT,  10U,  90U },
    /* 18 */ { "Loli1->CYAN",    TRACK_CP_1,     0U, 0U, 75U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_RIGHT,    8U,  40U },
    /* 19 */ { "CYAN X GRAY",    TRACK_CP_1,     0U, 0U, 80U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_STRAIGHT,     18U,  65U },
    /* 20 */ { "CYAN->GREEN",    TRACK_CP_1,     0U, 0U, 75U, FM_CENTER,        TRIG_RIGHT_OR_T,   ACT_TURN_RIGHT,   15U,  35U },
    /* 21 */ { "GREEN X GRAY",   TRACK_CP_1,     0U, 0U, 80U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_STRAIGHT,      4U,  65U },
    /* 22 */ { "Dash->Btk 1",    TRACK_CP_1,     0U, 1U, 80U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_LEFT,    90U,  40U },
    /* 23 */ { "Bentuk 1-2-3",   TRACK_CP_1,     0U, 0U, 75U, FM_BIAS_LEFT,     TRIG_CLEAN_LINE,   ACT_NONE,        125U,   0U },
    /* 24 */ { "Res+Cap->Rusa",  TRACK_CP_1,     0U, 1U, 75U, FM_CENTER,        TRIG_SOLID_LEFT,   ACT_NONE,         60U,   0U },
    /* 25 */ { "Tepi Rusa",      TRACK_CP_1,     0U, 0U, 70U, FM_EDGE_BLACK_L,  TRIG_EDGE_EXIT,    ACT_NONE,         45U,   0U },
    /* 26 */ { "Pulley Atas",    TRACK_CP_1,     0U, 0U, 75U, FM_BIAS_LEFT,     TRIG_SPLIT,        ACT_KEEP_LEFT,    35U, 140U },
    /* 27 */ { "Pulley->Petir",  TRACK_CP_1,     0U, 0U, 75U, FM_BIAS_RIGHT,    TRIG_ENTER_INVERT, ACT_NONE,         40U,   0U },
    /* 28 */ { "Petir (INV)",    TRACK_CP_1,     1U, 0U, 65U, FM_CENTER,        TRIG_EXIT_INVERT,  ACT_NONE,         30U,   0U },

    /* 29 */ { "CP2->Hex->Ob1",  TRACK_CP_2,     0U, 1U, 75U, FM_BIAS_LEFT,     TRIG_ALL_BLACK,    ACT_NONE,         70U,   0U },
    /* 30 */ { "Obs1+2->+1(S)",  TRACK_CP_2,     0U, 1U, 75U, FM_STRAIGHT_LOCK, TRIG_T_OR_CROSS,   ACT_STRAIGHT,    150U,  75U },
    /* 31 */ { "Obs3->NAND",     TRACK_CP_2,     0U, 0U, 75U, FM_STRAIGHT_LOCK, TRIG_T_OR_CROSS,   ACT_TURN_LEFT,    65U,  40U },
    /* 32 */ { "NAND->+1->CP3",  TRACK_CP_2,     0U, 0U, 80U, FM_BIAS_LEFT,     TRIG_T_OR_CROSS,   ACT_STRAIGHT,    130U,  75U },

    /* 33 */ { "CP3->Koil->Sw",  TRACK_CP_3,     0U, 0U, 75U, FM_BIAS_RIGHT,    TRIG_T_OR_CROSS,   ACT_TURN_LEFT,    80U,  40U },
    /* 34 */ { "Switch Box",     TRACK_CP_3,     0U, 0U, 70U, FM_BIAS_LEFT,     TRIG_T_OR_CROSS,   ACT_TURN_LEFT,    65U,  40U },
    /* 35 */ { "Bar->Pulley",    TRACK_CP_3,     0U, 0U, 70U, FM_CENTER,        TRIG_T_OR_SPLIT,   ACT_TURN_RIGHT,    6U,  35U },
    /* 36 */ { "Pulley->+2(N)",  TRACK_CP_3,     0U, 0U, 80U, FM_BIAS_RIGHT,    TRIG_T_OR_CROSS,   ACT_STRAIGHT,    135U,  75U },
    /* 37 */ { "WiFi->Gear",     TRACK_CP_3,     0U, 1U, 75U, FM_STRAIGHT_LOCK, TRIG_T_OR_CROSS,   ACT_TURN_LEFT,    95U,  40U },
    /* 38 */ { "Gear->Loli 2",   TRACK_CP_3,     0U, 0U, 65U, FM_BIAS_LEFT,     TRIG_LINE_LOST,    ACT_UTURN_LEFT,   70U,  90U },
    /* 39 */ { "Loli2->Gear9",   TRACK_CP_3,     0U, 0U, 65U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_LEFT,    12U,  40U },
    /* 40 */ { "Gear->RbtFace",  TRACK_CP_3,     0U, 0U, 70U, FM_BIAS_LEFT,     TRIG_T_OR_CROSS,   ACT_TURN_LEFT,    65U,  40U },
    /* 41 */ { "RbtFace->CP4",   TRACK_CP_3,     0U, 0U, 75U, FM_BIAS_LEFT,     TRIG_LEFT,         ACT_TURN_LEFT,    40U,  40U },

    /* 42 */ { "CP4->+2(E)",     TRACK_CP_4,     0U, 0U, 80U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_STRAIGHT,      4U,  70U },
    /* 43 */ { "Beruang->NOT",   TRACK_CP_4,     0U, 0U, 75U, FM_BIAS_RIGHT,    TRIG_T_OR_CROSS,   ACT_TURN_LEFT,    65U,  40U },
    /* 44 */ { "NOT+Dash->Ob4",  TRACK_CP_4,     0U, 1U, 80U, FM_BIAS_LEFT,     TRIG_T_OR_CROSS,   ACT_TURN_LEFT,   100U,  40U },
    /* 45 */ { "Keliling Ob4",   TRACK_CP_4,     0U, 0U, 70U, FM_BIAS_LEFT,     TRIG_LEFT,         ACT_TURN_LEFT,    25U,  40U },
    /* 46 */ { "Dash->D1",       TRACK_CP_4,     0U, 1U, 80U, FM_CENTER,        TRIG_LEFT,         ACT_STRAIGHT,    110U,  65U },
    /* 47 */ { "DTEDI: Lp D1",   TRACK_CP_4,     0U, 0U, 70U, FM_CENTER,        TRIG_RIGHT_OR_T,   ACT_TURN_RIGHT,   55U,  45U },
    /* 48 */ { "DTEDI: Lwt T",   TRACK_CP_4,     0U, 0U, 75U, FM_CENTER,        TRIG_RIGHT,        ACT_STRAIGHT,     12U,  65U },
    /* 49 */ { "DTEDI: Naik E",  TRACK_CP_4,     0U, 0U, 75U, FM_CENTER,        TRIG_RIGHT,        ACT_TURN_RIGHT,   12U,  40U },
    /* 50 */ { "DTEDI: Mid E",   TRACK_CP_4,     0U, 0U, 75U, FM_CENTER,        TRIG_LEFT,         ACT_STRAIGHT,      8U,  60U },
    /* 51 */ { "DTEDI: Trn D2",  TRACK_CP_4,     0U, 0U, 70U, FM_CENTER,        TRIG_LEFT,         ACT_TURN_LEFT,    25U,  40U },
    /* 52 */ { "DTEDI: Kel D2",  TRACK_CP_4,     0U, 0U, 70U, FM_CENTER,        TRIG_LEFT_OR_T,    ACT_TURN_LEFT,    45U,  40U },
    /* 53 */ { "DTEDI: I->U",    TRACK_CP_4,     0U, 0U, 70U, FM_CENTER,        TRIG_RIGHT,        ACT_STRAIGHT,     55U,  65U },
    /* 54 */ { "DTEDI: U->(-)",  TRACK_CP_4,     0U, 0U, 75U, FM_CENTER,        TRIG_LEFT,         ACT_TURN_LEFT,    20U,  40U },
    /* 55 */ { "DTEDI: Msk G",   TRACK_CP_4,     0U, 0U, 75U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_LEFT,     8U,  40U },
    /* 56 */ { "DTEDI: Kel G",   TRACK_CP_4,     0U, 0U, 75U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_LEFT,    35U,  40U },
    /* 57 */ { "DTEDI: Naik M",  TRACK_CP_4,     0U, 0U, 70U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_RIGHT,   10U,  40U },
    /* 58 */ { "M+Pita->Ring",   TRACK_CP_4,     0U, 0U, 70U, FM_CENTER,        TRIG_T_OR_CROSS,   ACT_TURN_RIGHT,  130U,  40U },
    /* 59 */ { "FINISH!",        TRACK_CP_4,     0U, 0U, 70U, FM_CENTER,        TRIG_LEFT_OR_T,    ACT_FINISH_STOP,  15U, 120U },
};

_Static_assert((sizeof(ROUTE_LEFT) / sizeof(ROUTE_LEFT[0])) == (sizeof(ROUTE_RIGHT) / sizeof(ROUTE_RIGHT[0])),
               "ROUTE_LEFT and ROUTE_RIGHT must have identical length");

#define ROUTE_STEP_COUNT ((uint16_t)(sizeof(ROUTE_LEFT) / sizeof(ROUTE_LEFT[0])))

static const uint16_t CP_START_IDX[TRACK_CP_COUNT] = {
    0U,     /* TRACK_CP_START */
    15U,    /* TRACK_CP_1     */
    29U,    /* TRACK_CP_2     */
    33U,    /* TRACK_CP_3     */
    42U     /* TRACK_CP_4     */
};

const TrackStep_t *TrackMap_GetSteps(TrackArena_t arena, uint16_t *out_count)
{
    if (out_count != NULL) {
        *out_count = ROUTE_STEP_COUNT;
    }
    return (arena == TRACK_ARENA_RIGHT) ? ROUTE_RIGHT : ROUTE_LEFT;
}

uint16_t TrackMap_GetCheckpointIndex(TrackArena_t arena, TrackCheckpoint_t cp)
{
    (void)arena;
    if ((uint8_t)cp >= (uint8_t)TRACK_CP_COUNT) {
        return 0U;
    }
    return CP_START_IDX[(uint8_t)cp];
}

const char *TrackMap_ArenaName(TrackArena_t arena)
{
    return (arena == TRACK_ARENA_RIGHT) ? "ARENA KANAN" : "ARENA KIRI";
}

const char *TrackMap_ArenaShort(TrackArena_t arena)
{
    return (arena == TRACK_ARENA_RIGHT) ? "KANAN" : "KIRI";
}

const char *TrackMap_CheckpointName(TrackCheckpoint_t cp)
{
    static const char *const NAMES[TRACK_CP_COUNT] = {
        "START", "CP 1", "CP 2", "CP 3", "CP 4"
    };
    if ((uint8_t)cp >= (uint8_t)TRACK_CP_COUNT) {
        return "START";
    }
    return NAMES[(uint8_t)cp];
}

const char *TrackMap_ActionName(TrackAction_t act)
{
    switch (act) {
    case ACT_STRAIGHT:    return "LURUS";
    case ACT_TURN_LEFT:   return "BLOK KIRI";
    case ACT_TURN_RIGHT:  return "BLOK KNN";
    case ACT_UTURN_LEFT:  return "PUTAR KIR";
    case ACT_UTURN_RIGHT: return "PUTAR KNN";
    case ACT_KEEP_LEFT:   return "JAGA KIRI";
    case ACT_KEEP_RIGHT:  return "JAGA KNN";
    case ACT_FINISH_STOP: return "FINISH!";
    case ACT_NONE:
    default:              return "LANJUT";
    }
}
