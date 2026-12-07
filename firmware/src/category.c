/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Sound categories (1.2, Discussion #90): every sound in the PRESETS list belongs to one, so KNOB 4 (LIST) can show
 * only the basses, the pads, .. (ui.c list_mode). Factory presets: a static table here (a letter per preset, in the
 * engine's preset order); user presets: a byte of their record (upreset.c up_cat, set on the NAME screen when saving
 * or renaming, ui_name.c). Included by ui.c and upreset.c (the host build of the user presets needs the numbers only).
 * The numbers are stored (a user preset's record, the editor's UP_LIST / UP_GET / UP_PUT): append-only. CAT_NONE is a
 * record of before (or the editor's without one): its category follows from its engine (cat_of_engine) */
#ifndef FELUCCA_CATEGORY
#define FELUCCA_CATEGORY 1
#if FELUCCA_UNLEASHED
enum { CAT_NONE, CAT_BASS, CAT_LEAD, CAT_PAD, CAT_PLUCK, CAT_KEYS, CAT_DRUM, CAT_FX, CAT_OTHER, CAT_INIT, CAT_N };
static const char *const CAT_NAME[CAT_N] = {"-", "BASS", "LEAD", "PAD", "PLUCK", "KEYS", "DRUM", "FX", "OTHER", "INIT"};
static uint32_t cat_of_engine(uint32_t e) {
    return (e == 10u || e == 13u || e == 34u || e == 40u) ? CAT_DRUM : CAT_OTHER;
}
#else
enum { CAT_NONE, CAT_BASS, CAT_LEAD, CAT_PAD, CAT_PLUCK, CAT_KEYS, CAT_DRUM, CAT_FX, CAT_OTHER, CAT_N };
static const char *const CAT_NAME[CAT_N] = {"-", "BASS", "LEAD", "PAD", "PLUCK", "KEYS", "DRUM", "FX", "OTHER"};
/* the category a sound without one is listed under: a kit (DRUM, SLICE: engines 10, 13) DRUM, any other OTHER */
static uint32_t cat_of_engine(uint32_t e) { return e == 10u || e == 13u ? CAT_DRUM : CAT_OTHER; }
#endif

#ifndef UP_HOST
/* the factory presets' categories: per engine number (engines.c ENGINES[]), a letter per preset in its order (B BASS,
 * L LEAD, P PAD, U PLUCK, K KEYS, D DRUM, F FX, O OTHER); a preset past its string (DIGITAL's, FELUCCA_FM4 builds
 * only; SAMPLE's retired PERC, past SMP_NPRESETS): its engine's (cat_of_engine). tests/ui_test.c checks every string
 * against its engine's preset count. A preset's category is a hint for browsing: nothing else reads it */
static const char *const PRESET_CAT[] = {
#if FELUCCA_UNLEASHED
    "LPBPBKLBULLP"
    "LLLLLLLL"
    "BBBBBBBB"
    "PPPPPPP"
    "LLKKKKK"
    "UUUUUU",                    /* 0 ANALOG: 12 stock + 36 Lote 3C (48 total) */
#else
    "LPBPBKLBULLP",              /* 0 ANALOG: SAW LEAD, SOFT PAD, SQR BASS, PWM STR, ACID, SINE KEY, RAVE, SUB BASS,
                                  * PLUCK, BRASS, WIND, STRINGS */
#endif
    "",                          /* 1 DIGITAL (retired) */
    "LKPLUU",                    /* 2 PHASE: BRASS, ORGAN, STRING, RESO, BELL, WIRE */
    "LBLLL",                     /* 3 LOFI: PULSE LD, WAVE BASS, ARP 8BIT, WAVE LEAD, STEP LEAD */
#if FELUCCA_UNLEASHED
    "KKLLKBKKPFKB",              /* 4 SAMPLE: PIANO, (alias), FLUTE, SAX, (PERC alias), UP BASS, VIBES, HORN STAB,
                                  * STRING STB, SCRATCH, DUSTY PNO, DEEP BASS */
#else
    "KKLL",                      /* 4 SAMPLE: PIANO, (PIANO: the retired TRANH's alias), FLUTE, SAX */
#endif
#if FELUCCA_UNLEASHED
    "PLBF"                       /* 5 VOICE (4 + 28 Stallion + 6 Lote B = 38) */
    "PPPPPPPPPPPPPPPPPPPLLLLLLLLLPPPPFF",
#else
    "PLBF",                      /* 5 VOICE: CHOIR AAH, VOX LEAD, WOW BASS, WHISPER */
#endif
    "BLLUP",                     /* 6 TRIO: FAT BASS, ARP LEAD, SYNC LEAD, RING BELL, CHIP CHOIR */
#if FELUCCA_UNLEASHED
    "KKKKKKKKKKKKKKKKKKKKBKKKKKKKKKKK", /* 7 WHEEL: OrganVave 32 B3 registrations */
#else
    "KKKKK",                     /* 7 WHEEL: the organs */
#endif
#if FELUCCA_UNLEASHED
    "PFPP"                       /* 8 GRAIN (4 + 30 Stallion = 34) */
    "PPPPPPPKLPPPKPPPPPPPPKLPPPPPPL",
    "UUUPUDDPU"                  /* 9 PHYS (9 + 31 Stallion = 40) */
    "UUUUUUUKKKKKPUBBLLPPPPPPPPBBLLU",
#else
    "PFPP",                      /* 8 GRAIN: CLOUD PAD, GLITCH, FROZEN, SHIMMER */
    "UUUPUDDPU",                 /* 9 PHYS: BELL TREE, MARIMBA, PLUCK, BOWED METAL, KALIMBA, HAND DRUM, TOMS, DRONE
                                  * STRING, HARP */
#endif
#if FELUCCA_UNLEASHED
    "DDDDDDDDDDDDDDDDDD",        /* 10 DRUM: 4 stock + 14 Unleashed kits */
#else
    "DDDD",                      /* 10 DRUM: DRUM KIT; 1.5.6: DEEP KIT, TIGHT KIT, PERC KIT */
#endif
#if FELUCCA_UNLEASHED
    "FFFFPFFPFFFPPUFD",          /* 11 NOISE: 4 stock + 12 expanded (16 total) */
#else
    "FFFF",                      /* 11 NOISE: WIND, RAIN, ARCADE, METAL */
#endif
#if FELUCCA_UNLEASHED
    "KUBLPUKU"                   /* 12 FM6: 8 stock + 80 pack + 21 FuMi-1 + 9 ZEN-1 (118 total) */
    "KKKKKKKKKKKKKKKK"
    "BBBBBBBBBBBBBBBB"
    "UUUUUUUUUUUUUUDU"
    "PPPPPLLLLLLLFFFF"
    "KBULULLKUPPLLBKK"
    "UUUUUUUUUULLLLLLPPDDD"
    "PPPFUUUUU",
#else
    "KUBLPUKU",                  /* 12 FM6: TINE EP, BELL, FM BASS, BRASS, PAD, MARIMBA, ORGAN, PLUCK */
#endif
#if FELUCCA_UNLEASHED
    "DDDDDDDDDDKKKKPB",          /* 13 SLICE (16 presets on BREAK & PIANO ROM) */
#else
    "DD",                        /* 13 SLICE: CHOP, STUTTER */
#endif
    "LLBBKKPD",                  /* 14 ADPCM: SQUARE LEAD, PULSE LEAD, SAW BASS, SUB BASS, SOFT SINE, ORGAN, ECHO PAD,
                                  * NOISE HAT */
#if FELUCCA_UNLEASHED
    "LPBLUKKUBP"                 /* 15 VPS (10 + 22 Stallion = 32) */
    "LLLLBBBBKKKLLPPPPPPUUU",
    "PPPPPPPPPPUPPPPP"           /* 16 STRINGS (16 + 19 Stallion = 35) */
    "PPPPPPPPPPPPPPPPPLL",
    "LLPULLBPULPLFBLP"           /* 17 WSEQ (16 + 13 Stallion = 29) */
    "LLLLLUKBBPPPP",
    "KPPPUFBLKFKPPP",            /* 18 CS80 (14 + 2 UL) */
    "PPPPPPPPPPPPPPPUPFFP",      /* 19 DRONE (9 + 11 Caravel CELL = 20) */
    "LPKULLP",                   /* 20 SUPER (7) */
    "PPUBLPLFKU"                 /* 21 TERRAIN (10 + 25 Stallion = 35) */
    "PPPPPPPPBBBLLLLKKKKUULLLK",
    "PPLKPUBLKPFKLPLP"           /* 22 VECTOR (16 + 25 Stallion = 41) */
    "PPPPPPPPKKLLLBBBBLLLKUPPL",
    "LBLLUDPBBBLLPKLLULPLUBDFLL",/* 23 SID (26) */
    "OLPLUBPKBFLKPP",            /* 24 PROPHET (12 + 2 UL, 0=INIT) */
    "BLUKPULPLFFF",              /* 25 PLAITS (12) */
    "OPPLBLPKPP",                /* 26 JUNO (8 + 2 UL, 0=INIT) */
    "OBLULPPK",                  /* 27 CZ (8, 0=INIT) */
    "BBBB"                       /* 28 ACID (4 + 26 Stallion = 30) */
    "BBBBBBBBBBBBBBBBBBBBBBBBBB",
    "LPPPBBULPBPPL"              /* 29 WAVE (13 + 22 Stallion = 35) */
    "PPPPLKUKKKKKKBBBLLLLLL",
    "PPPPPPPF",                  /* 30 STRETCH (8) */
    "KUBPKB",                    /* 31 TONE (6) */
    "OLLLLLLLPPPPPPPPKKKUUUUKBBBBFFFP", /* 32 P5 REV4 (32, 0=INIT) */
    "KUUPKFKFLPKPLUBP",          /* 33 ADDTV (16) */
    "DDDDDDDDDDDD",              /* 34 DRUM-X (12) */
    "LLPKPLBKUUKKPPPPULFFFDDDPPL", /* 35 PRISM (24 + 2 UL + 1 SX) */
    "UUUUUUPPPLLUPUPFPP",          /* 36 ELEM (16 + 2 UL) */
    "UUUPUUUBPUPPPP",              /* 37 RINGS (12 + 2 UL) */
    "LPLLFBPPLKKLUPPLUDPPPUPFLP",  /* 38 MACRO (24 + 2 UL) */
    "PPKFUUUPPFPFPPUPPP",          /* 39 BEADS (16 + 2 UL) */
    "DDDDDDDD",                    /* 40 HEX (8) */
    "LPPBPLPKPL",                  /* 41 SEM (8 + 2 UL) */
    "BBBBBBULBB",                  /* 42 HADES (8 + 2 UL) */
    "PPPPPPPPPPPPPP",              /* 43 ENSEMB (14) */
    "OPLLPLLPPPKPPPPLLKKPLPBLLLBBBUUUPPL", /* 44 RODEO (32 + 2 UL + 1 SX, 0=INIT) */
    "OLLLPPPLPPPLLLLLLBBBBBBPLPPKKPUPP",   /* 45 MARE (32 + 1 SX, 0=INIT) */
    "OKKKKKKKKBBBBBBLLPLPPPPPKUUKLLLLPPK", /* 46 FMX (32 + 2 UL + 1 SX, 0=INIT) */
    "OPPBLKKBBPPPUKLBLPLBLUKLBLPPBLPL",   /* 47 HYBRID (32, 0=INIT) */
    /* 48 P600 (Guru-600): 1-100 Prophet-600 factory, 101-200 2022 collection, 201-255 Guru-600 */
    "KLPPFLLLPFKLPKKLKLKKKLPKUULBPFKLPLKULBFLKLPLKLPLUFKLPPUUKBUFKLBFFFLBKUKLLKUPLLUFKKPFULPLFFKBUKPFLLFF"
    "KKKKKKKKKKPPPPPPPPPPLLLLLLPLLLLLLLLLLLLLBBBBBBBBBBLKLKLFKKLLFFPFFFFFFFUUUUUUUUUUUUUUUUUUUUPPPPPPPPPP"
    "BBBBBUUFFKLLLLLLLPPPFUUUPPPPBUUULFFFFFFPPLBUFFUFPPLLUPB",
    "OBBLPUBULULPPLLKPPP",            /* 49 DWAVE (16 + 2 UL + 1 SX, 0=INIT) */
    "OPPPPUKPBBPUKPPPPP",             /* 50 GRNSM (16 + 2 UL, 0=INIT) */
    "OLPPPUUUPPPPUKUUUPPPUPPUPP",     /* 51 PHYS 2 (24 + 2 UL, 0=INIT) */
    "OPPPPKLLPLBPPKPPLPPPKPPLPPLPPPBLPPPFF", /* 52 VOX PRO (26 + 11 Lote B = 37, 0=INIT) */
    "OBLPUKBLLBPUKPLPPPUBKBFPPLPP"
    "LLLLLLLLLLLLBBBBBBBBBBBBPPPPPPPPPPPPUUUUUUUUUUUUPPPPPPPPPPPPKKKKKKKKPPPPPPPPPPPPPFFFPPPLLLDD",   /* 53 SURGE (24 + 4 SX + 92 Surge Factory) */
    "OPPPPOOPPPPPPPFF",              /* 54 VOX SING (10 + 6 Lote B = 16, 0=INIT) */
    "OPLPKPBUKKPB"
    "KKBBBUULLUPP",              /* 55 HYPER8 (24 presets, 0=INIT) */
    "OBBBBBLLLLPPPPKKUUFBLBKB"
    "BKLPFLBPBPKU",              /* 56 VA PRO (36 presets: 24 + 12 Tri-VCO) */
    "PUBLKFPLUBKFPLUBKFPLUBKF",  /* 57 SEEDS (24 presets) */
    "KKKKKKKKKKKKKKKUUUUUUUUK",  /* 58 FRODHES (24 presets) */
    "BBBBBBBBBBBBBBBBBBBBLBLB",  /* 59 BS-MONO (24 presets) */
    "PPPPPFPPPFBPPKPFKPPBUFPP",  /* 60 GRIMM (24 presets) */
    "KLPLFPUBKPLUPBBFLUKLFBLP",  /* 61 VITALIS (24 presets) */
    "FLFLFUFKFBFPFBFLFLFFKFLFBFPFKFUF", /* 62 FAUNA (32 presets) */
    "KLPLBUPFKLUBPFOK",          /* 63 USER DSP (16 presets) */
    "PFFUFFFPDPPUFFFPDPLFPDLP",  /* 64 NOISE PRO (24 presets) */
    "PPPPKLFUPPKBPLKUPPKPFUBP",  /* 65 PULSAR (24 presets) */
    "KLPBFPKLPBFPKLPBFPUKKPLB",  /* 66 SCANNED (24 presets) */
    "KKLPBFPKUPBFPKLPBFPUKLLB",  /* 67 NEURAL (24 presets) */
    "KLLPBPFKUPBFPKLPBFPUKLLB",  /* 68 MOSAIC (24 presets) */
    "PKLPBFUPPKBPLKLPBFUPPLKB",  /* 69 ATTRACTOR (24 presets) */
    "KLPUBPFKKLUPBFOKLPBFPUKB",  /* 70 SPECTRA (24 presets) */
#endif
};
#if FELUCCA_UNLEASHED
_Static_assert(sizeof(PRESET_CAT) / sizeof(PRESET_CAT[0]) == NENGINES, "PRESET_CAT matches NENGINES");
_Static_assert(sizeof("PPPPKLFUPPKBPLKUPPKPFUBP") - 1u == 24u, "PULSAR category string == 24 presets");
_Static_assert(sizeof("KLPBFPKLPBFPKLPBFPUKKPLB") - 1u == 24u, "SCANNED category string == 24 presets");
_Static_assert(sizeof("KKLPBFPKUPBFPKLPBFPUKLLB") - 1u == 24u, "NEURAL category string == 24 presets");
_Static_assert(sizeof("KLLPBPFKUPBFPKLPBFPUKLLB") - 1u == 24u, "MOSAIC category string == 24 presets");
_Static_assert(sizeof("PKLPBFUPPKBPLKLPBFUPPLKB") - 1u == 24u, "ATTRACTOR category string == 24 presets");
_Static_assert(sizeof("KLPUBPFKKLUPBFOKLPBFPUKB") - 1u == 24u, "SPECTRA category string == 24 presets");
_Static_assert(sizeof("PUBLKFPLUBKFPLUBKFPLUBKF") - 1u == 24u, "SEEDS category string == 24 presets");
_Static_assert(sizeof("KKKKKKKKKKKKKKKKKKKKBKKKKKKKKKKK") - 1u == 32u, "WHEEL B3 category string == 32 presets");
_Static_assert(sizeof("KKKKKKKKKKKKKKKUUUUUUUUK") - 1u == 24u, "FRODHES category string == 24 presets");
_Static_assert(sizeof("BBBBBBBBBBBBBBBBBBBBLBLB") - 1u == 24u, "BS-MONO category string == 24 presets");
_Static_assert(sizeof("PPPPPFPPPFBPPKPFKPPBUFPP") - 1u == 24u, "GRIMM category string == 24 presets");
_Static_assert(sizeof("KLPLFPUBKPLUPBBFLUKLFBLP") - 1u == 24u, "VITALIS category string == 24 presets");
_Static_assert(sizeof("FLFLFUFKFBFPFBFLFLFFKFLFBFPFKFUF") - 1u == 32u, "FAUNA category string == 32 presets");
_Static_assert(sizeof("KLPLBUPFKLUBPFOK") - 1u == 16u, "USER DSP category string == 16 presets");
_Static_assert(sizeof("FFFFPFFPFFFPPUFD") - 1u == 16u, "NOISE category string == 16 presets");
_Static_assert(sizeof("PFFUFFFPDPPUFFFPDPLFPDLP") - 1u == 24u, "NOISE PRO category string == 24 presets");
_Static_assert(sizeof("PLBFPPPPPPPPPPPPPPPPPPPLLLLLLLLLPPPPFF") - 1u == 38u, "VOICE category string == 38 presets");
_Static_assert(sizeof("OPPPPKLLPLBPPKPPLPPPKPPLPPLPPPBLPPPFF") - 1u == 37u, "VOX PRO category string == 37 presets");
_Static_assert(sizeof("OPPPPOOPPPPPPPFF") - 1u == 16u, "VOX SING category string == 16 presets");
_Static_assert(sizeof("OBBBBBLLLLPPPPKKUUFBLBKBBKLPFLBPBPKU") - 1u == 36u, "VA PRO category string == 36 presets");
#endif
static uint32_t preset_cat(uint32_t e, uint32_t k)    /* factory preset k of engine e */
{
    static const char L[] = "?BLPUKDFO";               /* (a letter's index is its CAT_*) */
    const char *s = e < NELEM(PRESET_CAT) && PRESET_CAT[e] ? PRESET_CAT[e] : "";
    uint32_t i, c;
    for (i = 0; i < k && s[i]; i++)
        ;
    for (c = 1; s[i] && L[c] && L[c] != s[i]; c++)
        ;
    return s[i] && L[c] ? c : cat_of_engine(e);
}
#endif
#endif
