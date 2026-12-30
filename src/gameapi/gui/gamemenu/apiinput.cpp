// from matohero src/gameapi/gui/gamemenu/apiinput.cpp
#include "gameapi/gui/gamemenu/nuconfig.h"

#include <string.h>
#include <stdio.h>

extern "C" {
#include "gameapi/gui/gamemenu/apimenu.h"
}
#include "gameapi/gui/gamemenu/apilang.h"

/* The control tables the menus show and the text for a control's key (game code between
 * apimenu.c and edsubsys.cpp; no PS2 counterpart, so names are ours). */
extern char **TextInputKeyNames;

/* A joystick's state (dinput's DIJOYSTATE: six axes, two sliders, the hats, the buttons) and
 * the part of its capabilities the controls screen reads (DIDEVCAPS::dwAxes). */
typedef struct PADSTATE_s {
    int axis[8];
    unsigned int pov[4];
    unsigned char buttons[32];
} PADSTATE;

typedef struct PADCAPS_s {
    int size;
    int flags;
    int type;
    unsigned int axes;
} PADCAPS;

/* The pad state and capabilities calls (folded: they return 0 on this platform). */
#include "nu2api/nucore/folded.h"
#include "nu2api/nucore/nustring.h"
extern "C" {
#include "nu2api/nucore/nulang.h"
}
#define PcGetPad ((void *(*)(int))NuPCZeroFolded)
extern "C" const unsigned char *PcInput_GetMouseSample(void);
extern "C" int PcInput_GetKeyboardOverride(void);
extern "C" int NuInputIsKeyboardKey(unsigned int key);

extern "C" {
    /* The PC's menu text (names ours): the controls and display screens' strings in each language
     * (PcLangText), the action names (PcActionNames) and the small tables around them. In the
     * original the languages' tables are laid out one after another, each in its own order, so
     * the text is picked by the address of the slot (apiinput.cpp's LT and LA). The strings are
     * UTF-8; the table values are the exe's. */
    /* The language texts: per language the screens' labels, the key names by scan code and the
     * pad and mouse button names. */
    static char *PcLangText[2402] = {
        "Keep this display",
        "Restore previous display",
        "ANTIALIAS",
        "Press ENTER to change controller settings",
        "DISABLED",
        "PLAYER 1",
        "PLAYER 2",
        "ON",
        "OFF",
        "mouse",
        "Back",
        "Apply",
        "MOUSE X",
        "MOUSE Y",
        "MOUSE Z",
        "LEFT MOUSE",
        "RIGHT MOUSE",
        "MIDDLE MOUSE",
        "(empty)",
        "ESC",
        "1",
        "2",
        "3",
        "4",
        "5",
        "6",
        "7",
        "8",
        "9",
        "0",
        "MINUS",
        "EQUALS",
        "BACK",
        "TAB",
        "Q",
        "W",
        "E",
        "R",
        "T",
        "Y",
        "U",
        "I",
        "O",
        "P",
        "LBRACKET",
        "RBRACKET",
        "ENTER",
        "L CTRL",
        "A",
        "S",
        "D",
        "F",
        "G",
        "H",
        "J",
        "K",
        "L",
        "SEMICOLON",
        "APOSTROPHE",
        "GRAVE",
        "L SHIFT",
        "#",
        "Z",
        "X",
        "C",
        "V",
        "B",
        "N",
        "M",
        "COMMA",
        "STOP",
        "FORE SLASH",
        "R SHIFT",
        "MULT",
        "L ALT",
        "SPACE",
        "CAPLOCK",
        "F1",
        "F2",
        "F3",
        "F4",
        "F5",
        "F6",
        "F7",
        "F8",
        "F9",
        "F10",
        "NUMLOCK",
        "SCROLL LOCK",
        "NUM 7",
        "NUM 8",
        "NUM 9",
        "NUM MINUS",
        "NUM 4",
        "NUM 5",
        "NUM 6",
        "NUM ADD",
        "NUM 1",
        "NUM 2",
        "NUM 3",
        "NUM 0",
        "NUM POINT",
        "",
        "",
        "BACKSLASH",
        "F11",
        "F12",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "F13",
        "F14",
        "F15",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "KANA",
        "",
        "",
        "ABNT_C1",
        "",
        "",
        "",
        "",
        "",
        "CONVERT",
        "",
        "NOCONVERT",
        "",
        "YEN",
        "ABNT_C2",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "NUM EQUAL",
        "",
        "",
        "PREVTRACK",
        "AT",
        "COLON",
        "UNDERLINE",
        "KANJI",
        "STOP",
        "AX",
        "UNLABELED",
        "",
        "NEXTTRACK",
        "",
        "",
        "NUM ENT",
        "RGT CTRL",
        "",
        "",
        "MUTE",
        "CALC",
        "PLAY",
        "",
        "MEDIASTOP",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "VOLDOWN",
        "",
        "VOLUP",
        "",
        "WEBHOME",
        "NUM COMMA",
        "",
        "NUM DIV",
        "",
        "SYSRQ",
        "RGT ALT",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "PAUSE",
        "",
        "HOME",
        "UP ARROW",
        "PG UP",
        "",
        "LEFT ARROW",
        "",
        "RIGHT ARROW",
        "",
        "END",
        "DOWN ARROW",
        "PG DOWN",
        "INSERT",
        "DELETE",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "LT WIN",
        "RT WIN",
        "APPS",
        "POWER",
        "SLEEP",
        "",
        "",
        "",
        "WAKE",
        "",
        "WEBSEARCH",
        "WEBFAVORITES",
        "WEBREFRESH",
        "WEBSTOP",
        "WEBFORWARD",
        "WEBBACK",
        "MYCOMPUTER",
        "MAIL",
        "MEDIASELECT",
        "J1 LEFT",
        "J1 RIGHT",
        "J1 UP",
        "J1 DOWN",
        "J1 Z UP",
        "J1 Z DOWN",
        "J1 Z LEFT",
        "J1 Z RIGHT",
        "J1 HAT LEFT",
        "J1 HAT RIGHT",
        "J1 HAT UP",
        "J1 HAT DOWN",
        "J1 Slider   1",
        "J1 Slider   2",
        "J1 Slider   3",
        "J1 Slider   4",
        "J1 Button 1",
        "J1 Button 2",
        "J1 Button 3",
        "J1 Button 4",
        "J1 Button 5",
        "J1 Button 6",
        "J1 Button 7",
        "J1 Button 8",
        "J1 Button 9",
        "J1 Button 10",
        "J1 Button 11",
        "J1 Button 12",
        "J1 Button 13",
        "J1 Button 14",
        "J1 Button 15",
        "J1 Button 16",
        "J2 LEFT",
        "J2 RIGHT",
        "J2 UP",
        "J2 DOWN",
        "J2 Z UP",
        "J2 Z DOWN",
        "J2 Z LEFT",
        "J2 Z RIGHT",
        "J2 HAT LEFT",
        "J2 HAT RIGHT",
        "J2 HAT UP",
        "J2 HAT DOWN",
        "J2 Slider   1",
        "J2 Slider   2",
        "J2 Slider   3",
        "J2 Slider   4",
        "J2 Button 1",
        "J2 Button 2",
        "J2 Button 3",
        "J2 Button 4",
        "J2 Button 5",
        "J2 Button 6",
        "J2 Button 7",
        "J2 Button 8",
        "J2 Button 9",
        "J2 Button 10",
        "J2 Button 11",
        "J2 Button 12",
        "J2 Button 13",
        "J2 Button 14",
        "J2 Button 15",
        "J2 Button 16",
        "SANS",
        "JOUEUR 1",
        "JOUEUR 2",
        "AVEC",
        "SANS",
        "ANTIALIASING",
        "Appuyez sur ENTREE pour changer les param\303\250tres de contr\303\264le",
        "Garder ces param\303\250tres",
        "R\303\251tablir anciens param\303\250tres",
        "SOURIS X",
        "SOURIS Y",
        "SOURIS Z",
        "SOURIS GAUCHE",
        "SOURIS DROITE",
        "SOURIS CENTRE",
        "souris",
        "Retour",
        "Accepter",
        "(empty)",
        "ECHAP",
        "1",
        "2",
        "3",
        "4",
        "5",
        "6",
        "7",
        "8",
        "9",
        "0",
        ")",
        "EGAL",
        "RET.ARR",
        "TAB",
        "A",
        "Z",
        "E",
        "R",
        "T",
        "Y",
        "U",
        "I",
        "O",
        "P",
        "^",
        "$",
        "ENTREE",
        "CTRL G",
        "Q",
        "S",
        "D",
        "F",
        "G",
        "H",
        "J",
        "K",
        "L",
        "M",
        "\303\271",
        "\302\262",
        "MAJ GAUCHE",
        "*",
        "W",
        "X",
        "C",
        "V",
        "B",
        "N",
        "VIRGULE",
        "POINT VIRGULE",
        "DEUX POINTS",
        "POINT D'EXCLAMATION",
        "MAJ D",
        "FOIS",
        "ALT G",
        "ESPACE",
        "VERR MAJ",
        "F1",
        "F2",
        "F3",
        "F4",
        "F5",
        "F6",
        "F7",
        "F8",
        "F9",
        "F10",
        "VERR NUM",
        "ARRET DEFIL",
        "7 NUM",
        "8 NUM",
        "9 NUM",
        "MOINS NUM",
        "4 NUM",
        "5 NUM",
        "6 NUM",
        "PLUS NUM",
        "1 NUM",
        "2 NUM",
        "3 NUM",
        "0 NUM",
        "POINT NUM",
        "",
        "",
        "<",
        "F11",
        "F12",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "F13",
        "F14",
        "F15",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "KANA",
        "",
        "",
        "ABNT_C1",
        "",
        "",
        "",
        "",
        "",
        "CONVERT",
        "",
        "NOCONVERT",
        "",
        "YEN",
        "ABNT_C2",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "EGAL NUM",
        "",
        "",
        "PREVTRACK",
        "%",
        "M",
        "\302\260",
        "KANJI",
        "STOP",
        "AX",
        "UNLABELED",
        "",
        "NEXTTRACK",
        "",
        "",
        "ENTR NUM",
        "CTRL D",
        "",
        "",
        "MUTE",
        "CALC",
        "PLAY",
        "",
        "MEDIASTOP",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "VOLDOWN",
        "",
        "VOLUP",
        "",
        "www",
        "POINT NUM",
        "",
        "DIV NUM",
        "",
        "IMPR SYST",
        "ALTGR",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "PAUSE ATTN",
        "",
        "ORIG",
        "HAUT",
        "PG HT",
        "",
        "GAUCHE",
        "",
        "DROITE",
        "",
        "FIN",
        "BAS",
        "PG BAS",
        "INSER",
        "SUPPR",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "WINDOWS G",
        "WINDOWS D",
        "APPS",
        "POWER",
        "SLEEP",
        "",
        "",
        "",
        "WAKE",
        "",
        "WEBSEARCH",
        "WEBFAVORITES",
        "WEBREFRESH",
        "WEBSTOP",
        "WEBFORWARD",
        "WEBBACK",
        "MYCOMPUTER",
        "MAIL",
        "MEDIASELECT",
        "J1 GAUCHE",
        "J1 DROITE",
        "J1 HAUT",
        "J1 BAS",
        "J1 Z HAUT",
        "J1 Z BAS",
        "J1 Z GAUCHE",
        "J1 Z DROITE",
        "J1 HAT G",
        "J1 HAT D",
        "J1 HAT HAUT",
        "J1 HAT BAS",
        "J1 S1 HAUT",
        "J1 S1 BAS",
        "J1 S2 HAUT",
        "J1 S2 BAS",
        "J1 BOUT1",
        "J1 BOUT2",
        "J1 BOUT3",
        "J1 BOUT4",
        "J1 BOUT5",
        "J1 BOUT6",
        "J1 BOUT7",
        "J1 BOUT8",
        "J1 BOUT9",
        "J1 BOUT10",
        "J1 BOUT11",
        "J1 BOUT12",
        "J1 BOUT13",
        "J1 BOUT14",
        "J1 BOUT15",
        "J1 BOUT16",
        "J2 GAUCHE",
        "J2 DROITE",
        "J2 HAUT",
        "J2 BAS",
        "J2 Z HAUT",
        "J2 Z BAS",
        "J2 Z GAUCHE",
        "J2 Z DROITE",
        "J2 HAT G",
        "J2 HAT D",
        "J2 HAT HAUT",
        "J2 HAT BAS",
        "J2 S1 HAUT",
        "J2 S1 BAS",
        "J2 S2 HAUT",
        "J2 S2 BAS",
        "J2 BOUT1",
        "J2 BOUT2",
        "J2 BOUT3",
        "J2 BOUT4",
        "J2 BOUT5",
        "J2 BOUT6",
        "J2 BOUT7",
        "J2 BOUT8",
        "J2 BOUT9",
        "J2 BOUT10",
        "J2 BOUT11",
        "J2 BOUT12",
        "J2 BOUT13",
        "J2 BOUT14",
        "J2 BOUT15",
        "J2 BOUT16",
        "S\303\254",
        "No",
        "DISABILITATO",
        "GIOCATORE 1",
        "GIOCATORE 2",
        "MOUSE X",
        "MOUSE Y",
        "MOUSE Z",
        "SINISTRO MOUSE",
        "DESTRO MOUSE",
        "CENTRALE MOUSE",
        "ANTIALIAS",
        "Premi INVIO per cambiare le impostazioni dei comandi",
        "mouse",
        "Indietro",
        "Accetta",
        "Mantieni impostazioni video",
        "Ripristina impostazioni video",
        "(EMPTY)",
        "ESC",
        "1",
        "2",
        "3",
        "4",
        "5",
        "6",
        "7",
        "8",
        "9",
        "0",
        "'",
        "\303\254",
        "INDIETRO",
        "TAB",
        "Q",
        "W",
        "E",
        "R",
        "T",
        "Y",
        "U",
        "I",
        "O",
        "P",
        "\303\250",
        "+",
        "INVIO",
        "CTRL SX",
        "A",
        "S",
        "D",
        "F",
        "G",
        "H",
        "J",
        "K",
        "L",
        "\303\262",
        "\303\240",
        "\\",
        "<",
        "\303\271",
        "Z",
        "X",
        "C",
        "V",
        "B",
        "N",
        "M",
        ",",
        ".",
        "-",
        "MAIUSC DX",
        "ASTER.",
        "ALT SX",
        "SPAZIO",
        "BLOC MAIUSC",
        "F1",
        "F2",
        "F3",
        "F4",
        "F5",
        "F6",
        "F7",
        "F8",
        "F9",
        "F10",
        "BLOC NUM",
        "BLOC SCORR",
        "TASTNUM 7",
        "TASTNUM 8",
        "TASTNUM 9",
        "TASTNUM -",
        "TASTNUM 4",
        "TASTNUM 5",
        "TASTNUM 6",
        "TASTNUM +",
        "TASTNUM 1",
        "TASTNUM 2",
        "TASTNUM 3",
        "TASTNUM 0",
        "TASTNUM .",
        "",
        "",
        "<",
        "F11",
        "F12",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "F13",
        "F14",
        "F15",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "KANA",
        "",
        "",
        "ABNT_C1",
        "",
        "",
        "",
        "",
        "",
        "CONVERT",
        "",
        "NOCONVERT",
        "",
        "YEN",
        "ABNT_C2",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "TASTNUM =",
        "",
        "",
        "PREVTRACK",
        "AT",
        ":",
        "_",
        "KANJI",
        "STOP",
        "AX",
        "UNLABELED",
        "",
        "NEXTTRACK",
        "",
        "",
        "TASTNUM INVIO",
        "CTRL DX",
        "",
        "",
        "MUTE",
        "CALC",
        "PLAY",
        "",
        "MEDIASTOP",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "VOL GI\303\231",
        "",
        "VOL SU",
        "",
        "WEBHOME",
        "TASTNUM ,",
        "",
        "TASTNUM /",
        "",
        "RSIST",
        "ALT DX",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "PAUSA",
        "",
        "HOME",
        "FRECCIA SU",
        "PAGSU",
        "",
        "FRECCIA SX",
        "",
        "FRECCIA DX",
        "",
        "FINE",
        "FRECCIA GI\303\231",
        "PAGGI\303\231",
        "INS",
        "CANC",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "TASTO WIN SX",
        "TASTO WIN DX",
        "APPS",
        "POWER",
        "SLEEP",
        "",
        "",
        "",
        "WAKE",
        "",
        "WEBSEARCH",
        "WEBFAVORITES",
        "WEBREFRESH",
        "WEBSTOP",
        "WEBFORWARD",
        "WEBBACK",
        "MYCOMPUTER",
        "MAIL",
        "MEDIASELECT",
        "J1 SINISTRA",
        "J1 DESTRA",
        "J1 SU",
        "J1 GI\303\231",
        "J1 Z SU",
        "J1 Z GI\303\231",
        "J1 Z SINISTRA",
        "J1 Z DESTRA",
        "J1 HAT SINISTRA",
        "J1 HAT DESTRA",
        "J1 HAT SU",
        "J1 HAT GI\303\231",
        "J1 S1 SU",
        "J1 S1 GI\303\231",
        "J1 S2 SU",
        "J1 S2 GI\303\231",
        "J1 PULS1",
        "J1 PULS2",
        "J1 PULS3",
        "J1 PULS4",
        "J1 PULS5",
        "J1 PULS6",
        "J1 PULS7",
        "J1 PULS8",
        "J1 PULS9",
        "J1 PULS10",
        "J1 PULS11",
        "J1 PULS12",
        "J1 PULS13",
        "J1 PULS14",
        "J1 PULS15",
        "J1 PULS16",
        "J2 SINISTRA",
        "J2 DESTRA",
        "J2 SU",
        "J2 GI\303\231",
        "J2 Z SU",
        "J2 Z GI\303\231",
        "J2 Z SINISTRA",
        "J2 Z DESTRA",
        "J2 HAT SINISTRA",
        "J2 HAT DESTRA",
        "J2 HAT SU",
        "J2 H\006T GI\303\231",
        "J2 S1 SU",
        "J2 S1 GI\303\231",
        "J2 S2 SU",
        "J2 S2 GI\303\231",
        "J2 PULS1",
        "J2 PULS2",
        "J2 PULS3",
        "J2 PULS4",
        "J2 PULS5",
        "J2 PULS6",
        "J2 PULS7",
        "J2 PULS8",
        "J2 PULS9",
        "J2 PULS10",
        "J2 PULS11",
        "J2 PULS12",
        "J2 PULS13",
        "J2 PULS14",
        "J2 PULS15",
        "J2 PULS16",
        "Ein",
        "Aus",
        "DEAKTIVIERT",
        "SPIELER 1",
        "SPIELER 2",
        "MAUS X",
        "MAUS Y",
        "MAUS Z",
        "L MAUSTASTE",
        "R MAUSTASTE",
        "M MAUSTASTE",
        "maus",
        "Zur\303\274ck",
        "Annehmen",
        "Diese Einstellung beibehalten",
        "Diese Einstellung beibehalten",
        "ANTIALIAS",
        "Dr\303\274cke ENTER, um Kontrollereinstellungen zu \303\244nder",
        "(LEER)",
        "ESC",
        "1",
        "2",
        "3",
        "4",
        "5",
        "6",
        "7",
        "8",
        "9",
        "0",
        "\303\237",
        "+",
        "R\303\234CKTASTE",
        "TAB",
        "Q",
        "W",
        "E",
        "R",
        "T",
        "Z",
        "U",
        "I",
        "O",
        "P",
        "\303\234",
        "+",
        "EINGABE",
        "STRG LINKS",
        "A",
        "S",
        "D",
        "F",
        "G",
        "H",
        "J",
        "K",
        "L",
        "\303\226",
        "\303\204",
        "^",
        "UMSCH LINKS",
        "#",
        "Y",
        "X",
        "C",
        "V",
        "B",
        "N",
        "M",
        ",",
        ".",
        "-",
        "UMSCH RECHTS",
        "NUM *",
        "ALT LINKS",
        "LEERTASTE",
        "FESTSTELLTASTE",
        "F1",
        "F2",
        "F3",
        "F4",
        "F5",
        "F6",
        "F7",
        "F8",
        "F9",
        "F10",
        "NUM",
        "ROLLEN",
        "NUM 7",
        "NUM 8",
        "NUM 9",
        "NUM -",
        "NUM 4",
        "NUM 5",
        "NUM 6",
        "NUM +",
        "NUM 1",
        "NUM 2",
        "NUM 3",
        "NUM 0",
        "NUM ,",
        "",
        "",
        "<",
        "F11",
        "F12",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "F13",
        "F14",
        "F15",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "KANA",
        "",
        "",
        "ABNT_C1",
        "",
        "",
        "",
        "",
        "",
        "CONVERT",
        "",
        "NOCONVERT",
        "",
        "YEN",
        "ABNT_C2",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "NUM EQUAL",
        "",
        "",
        "PREVTRACK",
        "\303\244",
        "\303\266",
        "\077",
        "KANJI",
        "STOP",
        "AX",
        "UNBENANNT",
        "",
        "NEXTTRACK",
        "",
        "",
        "NUM EINGABE",
        "STRG RECHTS",
        "",
        "",
        "MUTE",
        "CALC",
        "PLAY",
        "",
        "MEDIASTOP",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "VOLDOWN",
        "",
        "VOLUP",
        "",
        "WEBHOME",
        "NUM ,",
        "",
        "NUM /",
        "",
        "SYSRQ",
        "ALT RECHTS",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "PAUSE",
        "",
        "Pos1",
        "PFEIL OBEN",
        "BILD AUF",
        "",
        "PFEIL LINKS",
        "",
        "PFEIL RECHTS",
        "",
        "ENDE",
        "PFEIL UNTEN",
        "BILD AB",
        "EINFG",
        "ENTF",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "WIN-TASTE LINKS",
        "WIN-TASTE RECHTS",
        "APPS",
        "POWER",
        "SLEEP",
        "",
        "",
        "",
        "WAKE",
        "",
        "WEBSEARCH",
        "WEBFAVORITES",
        "WEBREFRESH",
        "WEBSTOP",
        "WEBFORWARD",
        "WEBBACK",
        "MYCOMPUTER",
        "MAIL",
        "MEDIASELECT",
        "J1 LINKS",
        "J1 RECHTS",
        "J1 HOCH",
        "J1 RUNTER",
        "J1 Z-Achse HOCH",
        "J1 Z-Achse RUNTER",
        "J1 Z-Achse LINKS",
        "J1 Z-Achse RECHTS",
        "J1 HAT LINKS",
        "J1 HAT RECHTS",
        "J1 HAT HOCH",
        "J1 HAT RUNTER",
        "J1 S1 HOCH",
        "J1 S1 RUNTER",
        "J1 S2 HOCH",
        "J1 S2 RUNTER",
        "J1 TASTE 1",
        "J1 TASTE 2",
        "J1 TASTE 3",
        "J1 TASTE 4",
        "J1 TASTE 5",
        "J1 TASTE 6",
        "J1 TASTE 7",
        "J1 TASTE 8",
        "J1 TASTE 9",
        "J1 TASTE 10",
        "J1 TASTE 11",
        "J1 TASTE 12",
        "J1 TASTE 13",
        "J1 TASTE 14",
        "J1 TASTE 15",
        "J1 TASTE 16",
        "J2 LINKS",
        "J2 RECHTS",
        "J2 HOCH",
        "J2 RUNTER",
        "J2 Z-Achse HOCH",
        "J2 Z-Achse RUNTER",
        "J2 Z-Achse LINKS",
        "J2 Z-Achse RECHTS",
        "J2 HAT LINKS",
        "J2 HAT RECHTS",
        "J2 HAT HOCH",
        "J2 HAT RUNTER",
        "J2 S1 HOCH",
        "J2 S1 RUNTER",
        "J2 S2 HOCH",
        "J2 S2 RUNTER",
        "J2 TASTE 1",
        "J2 TASTE 2",
        "J2 TASTE 3",
        "J2 TASTE 4",
        "J2 TASTE 5",
        "J2 TASTE 6",
        "J2 TASTE 7",
        "J2 TASTE 8",
        "J2 TASTE 9",
        "J2 TASTE 10",
        "J2 TASTE 11",
        "J2 TASTE 12",
        "J2 TASTE 13",
        "J2 TASTE 14",
        "J2 TASTE 15",
        "J2 TASTE 16",
        "DESACTIVADO",
        "JUGADOR 1",
        "JUGADOR 2",
        "RAT\303\223N X",
        "RAT\303\223N Y",
        "RAT\303\223N Z",
        "RAT\303\223N IZDO",
        "RAT\303\223N DCHO",
        "RAT\303\223N CENT",
        "rat\303\263n",
        "Atr\303\241s",
        "Aceptar",
        "Mantener esta visualizaci\303\263n",
        "Restablecer visualizaci\303\263n anterior",
        "ANTIALIAS",
        "Pulsa INTRO para cambiar la configuraci\303\263n de los controles",
        "S\303\215",
        "NO",
        "(VAC\303\215O)",
        "ESC",
        "1",
        "2",
        "3",
        "4",
        "5",
        "6",
        "7",
        "8",
        "9",
        "0",
        "'",
        "\302\241",
        "RETRO.",
        "TAB",
        "Q",
        "W",
        "E",
        "R",
        "T",
        "Y",
        "U",
        "I",
        "O",
        "P",
        "`",
        "+",
        "INTRO",
        "CONTROL IZQ.",
        "A",
        "S",
        "D",
        "F",
        "G",
        "H",
        "J",
        "K",
        "L",
        "\303\261",
        "\302\264",
        "\302\272",
        "MAY\303\232S IZQ.",
        "\303\247",
        "Z",
        "X",
        "C",
        "V",
        "B",
        "N",
        "M",
        "COMA",
        "PUNTO",
        "-",
        "MAY\303\232S DER.",
        "MULT",
        "ALT IZQ.",
        "ESPACIO",
        "BLOQ MAY\303\232S",
        "F1",
        "F2",
        "F3",
        "F4",
        "F5",
        "F6",
        "F7",
        "F8",
        "F9",
        "F10",
        "BLOQ N\303\232M",
        "BLOQ DESPL",
        "N\303\232M 7",
        "N\303\232M 8",
        "N\303\232M 9",
        "N\303\232M MENOS",
        "N\303\232M 4",
        "N\303\232M 5",
        "N\303\232M 6",
        "N\303\232M M\303\201S",
        "N\303\232M 1",
        "N\303\232M 2",
        "N\303\232M 3",
        "N\303\232M 0",
        "N\303\232M PUNTO",
        "",
        "",
        "<",
        "F11",
        "F12",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "F13",
        "F14",
        "F15",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "KANA",
        "",
        "",
        "ABNT_C1",
        "",
        "",
        "",
        "",
        "",
        "CONVERT",
        "",
        "NOCONVERT",
        "",
        "YEN",
        "ABNT_C2",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "N\303\232M IGUAL",
        "",
        "",
        "PISTA ANT",
        "ARROBA",
        "DOS PUNTOS",
        "SUBRAYAR",
        "KANJI",
        "DETENER",
        "AX",
        "UNLABELED",
        "",
        "PISTA SIG",
        "",
        "",
        "N\303\232M INT",
        "CTRL DCHA",
        "",
        "",
        "SILENCIO",
        "CALC",
        "REPROD",
        "",
        "DETENER",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "VOL ABAJ",
        "",
        "VOL ARRI",
        "",
        "INICIOWEB",
        "N\303\232M COMA",
        "",
        "N\303\232M DIV",
        "",
        "PETSIS",
        "ALT DCHA",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "PAUSA",
        "",
        "INICIO",
        "FLECHA ARR",
        "RE P\303\201G",
        "",
        "FLECHA IZDA",
        "",
        "FLECHA DCHA",
        "",
        "FIN",
        "FLECHA ABAJO",
        "AV P\303\201G",
        "INSERT",
        "SUPR",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "WIN ID",
        "RT WIN",
        "APPS",
        "POWER",
        "SLEEP",
        "",
        "",
        "",
        "WAKE",
        "",
        "WEBSEARCH",
        "WEBFAVORITES",
        "WEBREFRESH",
        "WEBSTOP",
        "WEBFORWARD",
        "WEBBACK",
        "MYCOMPUTER",
        "MAIL",
        "MEDIASELECT",
        "J1 IZDA",
        "J1 DCHA",
        "J1 ARR",
        "J1 ABAJO",
        "J1 Z ARR",
        "J1 Z ABJ",
        "J1 Z IZDA",
        "J1 Z DCHA",
        "J1 MOV. IZDA",
        "J1 MOV. DCHA",
        "J1 MOV. ARR",
        "J1 MOV. ABJ",
        "J1 S1 ARRIBA",
        "J1 S1 ABJ",
        "J1 S2 ARRIBA",
        "J1 S2 ABJ",
        "J1 BOT1",
        "J1 BOT2",
        "J1 BOT3",
        "J1 BOT4",
        "J1 BOT5",
        "J1 BOT6",
        "J1 BOT7",
        "J1 BOT8",
        "J1 BOT9",
        "J1 BOT10",
        "J1 BOT11",
        "J1 BOT12",
        "J1 BOT13",
        "J1 BOT14",
        "J1 BOT15",
        "J1 BOT16",
        "J2 IZDA",
        "J2 DCHA",
        "J2 ARRIBA",
        "J2 ABAJO",
        "J2 Z ARRIBA",
        "J2 Z ABAJO",
        "J2 Z IZDA",
        "J2 Z DCHA",
        "J2 MOV. IZDA",
        "J2 MOV. DCHA",
        "J2 MOV. ARR",
        "J2 MOV. ABJ",
        "J2 S1 ARRIBA",
        "J2 S1 ABAJO",
        "J2 S2 ARRIBA",
        "J2 S2 ABAJO",
        "J2 BOT1",
        "J2 BOT2",
        "J2 BOT3",
        "J2 BOT4",
        "J2 BOT5",
        "J2 BOT6",
        "J2 BOT7",
        "J2 BOT8",
        "J2 BOT9",
        "J2 BOT10",
        "J2 BOT11",
        "J2 BOT12",
        "J2 BOT13",
        "J2 BOT14",
        "J2 BOT15",
        "J2 BOT16",
        "ANTIALIAS",
        "Tryk RETUR for at \303\246ndre kontrolindstillinger",
        "(TOM)",
        "ESC",
        "1",
        "2",
        "3",
        "4",
        "5",
        "6",
        "7",
        "8",
        "9",
        "0",
        "PLUS",
        "ACCENT",
        "TILBAGE",
        "TAB",
        "Q",
        "W",
        "E",
        "R",
        "T",
        "Y",
        "U",
        "I",
        "O",
        "P",
        "\303\205",
        "TREMA",
        "ENTER",
        "V CTRL",
        "A",
        "S",
        "D",
        "F",
        "G",
        "H",
        "J",
        "K",
        "L",
        "\303\206",
        "\303\230",
        "\302\275",
        "V SHIFT",
        "'",
        "Z",
        "X",
        "C",
        "V",
        "B",
        "N",
        "M",
        ",",
        ".",
        "-",
        "H SHIFT",
        "GANGE",
        "V ALT",
        "MELLEMRUMSTAST",
        "CAPSLOCK",
        "F1",
        "F2",
        "F3",
        "F4",
        "F5",
        "F6",
        "F7",
        "F8",
        "F9",
        "F10",
        "NUMLOCK",
        "SCROLL LOCK",
        "NUM 7",
        "NUM 8",
        "NUM 9",
        "NUM MINUS",
        "NUM 4",
        "NUM 5",
        "NUM 6",
        "NUM PLUS",
        "NUM 1",
        "NUM 2",
        "NUM 3",
        "NUM 0",
        "NUM KOMMA",
        "",
        "",
        "<",
        "F11",
        "F12",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "F13",
        "F14",
        "F15",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "KANA",
        "",
        "",
        "ABNT_C1",
        "",
        "",
        "",
        "",
        "",
        "CONVERT",
        "",
        "NOCONVERT",
        "",
        "YEN",
        "ABNT_C2",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "NUM LIG MED",
        "",
        "",
        "PREVTRACK",
        "ANF\303\230RSELSTEGN",
        "STORT \303\206",
        "SP\303\230RGSM\303\205LSTEGN",
        "KANJI",
        "STOP",
        "AX",
        "UDEN ANGIVELSE",
        "",
        "N\303\206STESPOR",
        "",
        "",
        "NUM ENT",
        "HJR CTRL",
        "",
        "",
        "MUTE",
        "REGN",
        "PLAY",
        "",
        "MEDIASTOP",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "VOLNED",
        "",
        "VOLOP",
        "",
        "WEBHOME",
        "NUM KOMMA",
        "",
        "NUM DIV",
        "",
        "SYSRQ",
        "HJR ALT",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "PAUSE",
        "",
        "HOME",
        "PIL OP",
        "PG UP",
        "",
        "PIL VENSTRE",
        "",
        "PIL H\303\230JRE",
        "",
        "END",
        "PIL NED",
        "PG DN",
        "INSERT",
        "DELETE",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "VN WIN",
        "HJR WIN",
        "APPS",
        "POWER",
        "SLEEP",
        "",
        "",
        "",
        "WAKE",
        "",
        "WEBSEARCH",
        "WEBFAVORITES",
        "WEBREFRESH",
        "WEBSTOP",
        "WEBFORWARD",
        "WEBBACK",
        "MYCOMPUTER",
        "MAIL",
        "MEDIASELECT",
        "J1 VENSTRE",
        "J1 H\303\230JRE",
        "J1 OP",
        "J1 NED",
        "J1 Z OP",
        "J1 Z NED",
        "J1 Z VENSTR",
        "J1 Z H\303\230JRE",
        "J1 HAT VN",
        "J1 HAT HR",
        "J1 HAT OP",
        "J1 HAT ND",
        "J1 S1 OP",
        "J1 S1 NED",
        "J1 S2 OP",
        "J1 S2 NED",
        "J1 KNP1",
        "J1 KNP2",
        "J1 KNP3",
        "J1 KNP4",
        "J1 KNP5",
        "J1 KNP6",
        "J1 KNP7",
        "J1 KNP8",
        "J1 KNP9",
        "J1 KNP10",
        "J1 KNP11",
        "J1 KNP12",
        "J1 KNP13",
        "J1 KNP14",
        "J1 KNP15",
        "J1 KNP16",
        "J2 VENSTRE",
        "J2 H\303\230JRE",
        "J2 OP",
        "J2 NED",
        "J2 Z OP",
        "J2 Z NED",
        "J2 Z VENSTR",
        "J2 Z H\303\230JRE",
        "J2 HAT VN",
        "J2 HAT HR",
        "J2 HAT OP",
        "J2 HAT ND",
        "J2 S1 OP",
        "J2 S1 NED",
        "J2 S2 OP",
        "J2 S2 NED",
        "J2 KNP1",
        "J2 KNP2",
        "J2 KNP3",
        "J2 KNP4",
        "J2 KNP5",
        "J2 KNP6",
        "J2 KNP7",
        "J2 KNP8",
        "J2 KNP9",
        "J2 KNP10",
        "J2 KNP11",
        "J2 KNP12",
        "J2 KNP13",
        "J2 KNP14",
        "J2 KNP15",
        "J2 KNP16",
        "mus",
        "Tilbage",
        "Accept\303\251r",
        "DEAKTIVERET",
        "SPILLER 1",
        "SPILLER 2",
        "MUS X",
        "MUS Y",
        "MUS Z",
        "V MUSETAST",
        "H MUSETAST",
        "MIDT. MUSETAST",
        "TIL",
        "FRA",
        "(empty)",
        "ESC",
        "1",
        "2",
        "3",
        "4",
        "5",
        "6",
        "7",
        "8",
        "9",
        "0",
        "-",
        "=",
        "BACK",
        "TAB",
        "\320\271",
        "\321\206",
        "\321\203",
        "\320\272",
        "\320\265",
        "\320\275",
        "\320\263",
        "\321\210",
        "\321\211",
        "\320\267",
        "\321\205",
        "\321\212",
        "ENTER",
        "\320\233\320\225\320\222. CTRL",
        "\320\244",
        "\320\253",
        "\320\222",
        "\320\220",
        "\320\237",
        "\320\240",
        "\320\236",
        "\320\233",
        "\320\224",
        "\320\226",
        "\320\255",
        "\320\201",
        "\320\233\320\225\320\222. SHIFT",
        "\\",
        "\320\257",
        "\320\247",
        "\320\241",
        "\320\234",
        "\320\230",
        "\320\242",
        "\320\254",
        "\320\221",
        "\320\256",
        ".",
        "\320\237\320\240\320\220\320\222. SHIFT",
        "*",
        "\320\233\320\225\320\222. ALT",
        "\320\237\320\240\320\236\320\221\320\225\320\233",
        "CAPLOCK",
        "F1",
        "F2",
        "F3",
        "F4",
        "F5",
        "F6",
        "F7",
        "F8",
        "F9",
        "F10",
        "NUMLOCK",
        "SCROLL LOCK",
        "7 \320\246\320\230\320\244\320\240.",
        "8 \320\246\320\230\320\244\320\240.",
        "9 \320\246\320\230\320\244\320\240.",
        "- \320\246\320\230\320\244\320\240.",
        "4 \320\246\320\230\320\244\320\240.",
        "5 \320\246\320\230\320\244\320\240.",
        "6 \320\246\320\230\320\244\320\240.",
        "+ \320\246\320\230\320\244\320\240.",
        "1 \320\246\320\230\320\244\320\240.",
        "2 \320\246\320\230\320\244\320\240.",
        "3 \320\246\320\230\320\244\320\240.",
        "0 \320\246\320\230\320\244\320\240.",
        ". \320\246\320\230\320\244\320\240.",
        "",
        "",
        "\\",
        "F11",
        "F12",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "F13",
        "F14",
        "F15",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "KANA",
        "",
        "",
        "ABNT_C1",
        "",
        "",
        "",
        "",
        "",
        "\320\237\320\240\320\225\320\236\320\221\320\240\320\220\320\227\320\236\320\222\320\220\320\242\320\254",
        "",
        // NOLINTNEXTLINE(bugprone-suspicious-missing-comma)
        "\320\235\320\225 "
        "\320\237\320\240\320\225\320\236\320\221\320\240\320\220\320\227\320\236\320\222\320\253\320\222\320\220\320\242\320\254",
        "",
        "YEN",
        "ABNT_C2",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "NUM EQUAL",
        "",
        "",
        "PREVTRACK",
        "AT",
        ":",
        "_",
        "KANJI",
        ".",
        "AX",
        "\320\221\320\225\320\227 \320\234\320\225\320\242\320\232\320\230",
        "",
        "NEXTTRACK",
        "",
        "",
        "ENTER \320\246\320\230\320\244\320\240.",
        "\320\237\320\240\320\220\320\222. CTRL",
        "",
        "",
        "\320\237\320\240\320\230\320\223\320\233\320\243\320\250\320\230\320\242\320\254",
        "CALC",
        "PLAY",
        "",
        "MEDIASTOP",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "\320\242\320\230\320\250\320\225",
        "",
        "\320\223\320\240\320\236\320\234\320\247\320\225",
        "",
        "WEBHOME",
        ", \320\246\320\230\320\244\320\240.",
        "",
        "/ \320\246\320\230\320\244\320\240.",
        "",
        "PRT SCR",
        "\320\237\320\240\320\220\320\222. ALT",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "\320\237\320\220\320\243\320\227\320\220",
        "",
        "HOME",
        "\320\222\320\222\320\225\320\240\320\245",
        "PG UP",
        "",
        "\320\222\320\233\320\225\320\222\320\236",
        "",
        "\320\222\320\237\320\240\320\220\320\222\320\236",
        "",
        "END",
        "\320\222\320\235\320\230\320\227",
        "PG DOWN",
        "INSERT",
        "DELETE",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "\320\233\320\225\320\222. WIN",
        "\320\237\320\240\320\220\320\222. WIN",
        "APPS",
        "POWER",
        "SLEEP",
        "",
        "",
        "",
        "WAKE",
        "",
        "WEBSEARCH",
        "WEBFAVORITES",
        "WEBREFRESH",
        "WEBSTOP",
        "WEBFORWARD",
        "WEBBACK",
        "MYCOMPUTER",
        "MAIL",
        "MEDIASELECT",
        "(empty)",
        "ESC",
        "1",
        "2",
        "3",
        "4",
        "5",
        "6",
        "7",
        "8",
        "9",
        "0",
        "MINUS",
        "ZNAK R\303\223WNO\305\232CI",
        "BACKSPACE",
        "TAB",
        "Q",
        "W",
        "E",
        "R",
        "T",
        "Y",
        "U",
        "I",
        "O",
        "P",
        "LEWY NAWIAS",
        "PRAWY NAWIAS",
        "ENTER",
        "L CTRL",
        "A",
        "S",
        "D",
        "F",
        "G",
        "H",
        "J",
        "K",
        "L",
        "\305\232REDNIK",
        "APOSTROF",
        "GRAVIS",
        "L SHIFT",
        "BACKSLASH",
        "Z",
        "X",
        "C",
        "V",
        "B",
        "N",
        "M",
        "KROPKA",
        "STOP",
        "FORE SLASH",
        "P SHIFT",
        "MULT",
        "L ALT",
        "SPACJA",
        "CAPLOCK",
        "F1",
        "F2",
        "F3",
        "F4",
        "F5",
        "F6",
        "F7",
        "F8",
        "F9",
        "F10",
        "NUMLOCK",
        "SCROLL LOCK",
        "NUM 7",
        "NUM 8",
        "NUM 9",
        "NUM MINUS",
        "NUM 4",
        "NUM 5",
        "NUM 6",
        "NUM ADD",
        "NUM 1",
        "NUM 2",
        "NUM 3",
        "NUM 0",
        "NUM KROPKA",
        "",
        "",
        "OEM_102",
        "F11",
        "F12",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "F13",
        "F14",
        "F15",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "KANA",
        "",
        "",
        "ABNT_C1",
        "",
        "",
        "",
        "",
        "",
        "CONVERT",
        "",
        "NOCONVERT",
        "",
        "JEN",
        "ABNT_C2",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "NUM ZNAK R\303\223WNO\305\232CI",
        "",
        "",
        "POPRZEDNIA \305\232CIE\305\273KA",
        "@",
        "DWUKROPEK",
        "PODKRE\305\232LENIE",
        "KANJI",
        "STOP",
        "AX",
        "NIE OZNACZONE",
        "",
        "NAST\304\230PNA \305\232CIE\305\273KA",
        "",
        "",
        "NUM ENT",
        "PR CTRL",
        "",
        "",
        "WYCISZENIE",
        "KALK",
        "PLAY",
        "",
        "MEDIA ZATRZYMANIE",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "ZMNIEJSZENIE G\305\201O\305\232NO\305\232CI",
        "",
        "ZWI\304\230KSZENIE G\305\201O\305\232NO\305\232CI",
        "",
        "INTERNET",
        "NUM PRZECINEK",
        "",
        "NUM ZNAK DZIELENIA",
        "",
        "SYSRQ",
        "PR ALT",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "PAUSE",
        "",
        "HOME",
        "G\303\223RA",
        "PG UP",
        "",
        "LEWO",
        "",
        "PRAWO",
        "",
        "END",
        "D\303\223\305\201",
        "PG DOWN",
        "INSERT",
        "DELETE",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "LT WIN",
        "PR WIN",
        "APLIK",
        "POWER",
        "SLEEP",
        "",
        "",
        "",
        "WAKE",
        "",
        "WEBSEARCH",
        "WEBFAVORITES",
        "WEBREFRESH",
        "WEBSTOP",
        "WEBFORWARD",
        "WEBBACK",
        "MYCOMPUTER",
        "MAIL",
        "MEDIASELECT",
        "Behold denne visning",
        "Gendan tidligere visning",
        "FROM CONTROL PANEL",
        "Depuis Panneau Contr\303\264le",
        "DAL PANNELLO DI CONTROLLO",
        "IN SYSTEMSTEUERUNG",
        "DESDE PANEL CONTROL",
        "FRA KONTROLPANEL",
    };

    /* The number of controls (24) until the controls screen's init counts those in use. */
    static int PcCtlCount = 24;

    static char PcCtlBlank1[36] = "                                ";

    static char PcCtlBlank2[36] = "                                ";

    /* The back and apply texts of the current language. */
    char *PcCtlBackText = "";

    char *PcCtlApplyText = "";

    /* The controls' names: the default table, then two (the first and second player's
     * movement and the other actions) for each language. */
    static char *PcActionNames[312] = {
        "left",
        "right",
        "up",
        "down",
        "r left",
        "r right",
        "r up",
        "r down",
        "triangle",
        "circle",
        "cross",
        "square",
        "pad left",
        "pad right",
        "pad up",
        "pad down",
        "L1",
        "L2",
        "R1",
        "R2",
        "START",
        "SELECT",
        "l stick",
        "r stick",
        "Move Left",
        "Move Right",
        "Move Up",
        "Move Down",
        NULL,
        NULL,
        NULL,
        NULL,
        "Tag",
        "Special",
        "Jump",
        "Action",
        NULL,
        NULL,
        NULL,
        NULL,
        "Character toggle up",
        NULL,
        "Character toggle down",
        NULL,
        "Start/pause",
        NULL,
        NULL,
        NULL,
        "Run",
        "Walk",
        "Move Up",
        "Move Down",
        NULL,
        NULL,
        NULL,
        NULL,
        "Tag",
        "Special",
        "Jump",
        "Action",
        NULL,
        NULL,
        NULL,
        NULL,
        "Character toggle up",
        NULL,
        "Character toggle down",
        NULL,
        "Start/pause",
        NULL,
        NULL,
        NULL,
        "aller \303\240 gauche",
        "aller \303\240 droite",
        "aller en haut",
        "aller en bas",
        NULL,
        NULL,
        NULL,
        NULL,
        "changer de personnage",
        "sp\303\251cial",
        "saut",
        "action",
        NULL,
        NULL,
        NULL,
        NULL,
        "parcourir personnage haut",
        NULL,
        "parcourir personnage bas",
        NULL,
        "commencer/pause",
        NULL,
        NULL,
        NULL,
        "courir",
        "marcher",
        "aller en haut",
        "aller en bas",
        NULL,
        NULL,
        NULL,
        NULL,
        "changer de personnage",
        "sp\303\251cial",
        "saut",
        "action",
        NULL,
        NULL,
        NULL,
        NULL,
        "parcourir personnage haut",
        NULL,
        "parcourir personnage bas",
        NULL,
        "commencer/pause",
        NULL,
        NULL,
        NULL,
        "muovi a sinistra",
        "muovi a destra",
        "muovi in su",
        "muovi in gi\303\271",
        NULL,
        NULL,
        NULL,
        NULL,
        "selezione",
        "speciale",
        "salto",
        "azione",
        NULL,
        NULL,
        NULL,
        NULL,
        "personaggio successivo",
        NULL,
        "personaggio precedente",
        NULL,
        "inizio/pausa",
        NULL,
        NULL,
        NULL,
        "corri",
        "cammina",
        "muovi in su",
        "muovi in gi\303\271",
        NULL,
        NULL,
        NULL,
        NULL,
        "selezione",
        "speciale",
        "salto",
        "azione",
        NULL,
        NULL,
        NULL,
        NULL,
        "personaggio successivo",
        NULL,
        "personaggio precedente",
        NULL,
        "inizio/pausa",
        NULL,
        NULL,
        NULL,
        "nach links",
        "nach rechts",
        "nach oben",
        "nach unten",
        NULL,
        NULL,
        NULL,
        NULL,
        "abklatschen",
        "spezial",
        "springen",
        "aktion",
        NULL,
        NULL,
        NULL,
        NULL,
        "charaktere durchschalten",
        NULL,
        "charaktere durchschalten",
        NULL,
        "start/pause",
        NULL,
        NULL,
        NULL,
        "rennen",
        "gehen",
        "nach oben",
        "nach unten",
        NULL,
        NULL,
        NULL,
        NULL,
        "abklatschen",
        "spezial",
        "springen",
        "aktion",
        NULL,
        NULL,
        NULL,
        NULL,
        "charaktere durchschalten",
        NULL,
        "charaktere durchschalten",
        NULL,
        "start/pause",
        NULL,
        NULL,
        NULL,
        "moverse a la izquierda",
        "moverse a la derecha",
        "moverse hacia arriba",
        "moverse hacia abajo",
        NULL,
        NULL,
        NULL,
        NULL,
        "relevo",
        "especial",
        "saltar",
        "acci\303\263n",
        NULL,
        NULL,
        NULL,
        NULL,
        "alternar personaje arriba",
        NULL,
        "alternar personaje abajo",
        NULL,
        "inicio/pausa",
        NULL,
        NULL,
        NULL,
        "correr",
        "andar",
        "moverse hacia arriba",
        "moverse hacia abajo",
        NULL,
        NULL,
        NULL,
        NULL,
        "relevo",
        "especial",
        "saltar",
        "acci\303\263n",
        NULL,
        NULL,
        NULL,
        NULL,
        "alternar personaje arriba",
        NULL,
        "alternar personaje abajo",
        NULL,
        "inicio/pausa",
        NULL,
        NULL,
        NULL,
        "bev\303\246g til venstre",
        "bev\303\246g til h\303\270jre",
        "bev\303\246g op",
        "bev\303\246g ned",
        NULL,
        NULL,
        NULL,
        NULL,
        "mark\303\251r",
        "s\303\246rlig",
        "hop",
        "action",
        NULL,
        NULL,
        NULL,
        NULL,
        "skift figur op",
        NULL,
        "skift figur ned",
        NULL,
        "start/pause",
        NULL,
        NULL,
        NULL,
        "l\303\270b",
        "g\303\245",
        "bev\303\246g op",
        "bev\303\246g ned",
        NULL,
        NULL,
        NULL,
        NULL,
        "mark\303\251r",
        "s\303\246rlig",
        "hop",
        "action",
        NULL,
        NULL,
        NULL,
        NULL,
        "skift figur op",
        NULL,
        "skift figur ned",
        NULL,
        "start/pause",
        NULL,
        NULL,
        NULL,
    };
}

/* The controls screen's state (names ours). */
extern "C" {
    static NUCONFIGSETTINGS *PcCtlTable1;
    static NUCONFIGSETTINGS *PcCtlTable2;
    static char *PcCtlLabel;
    static int PcCtlPlayer;
    static int PcCtlWaiting;
    static int PcCtlRow[24];
    int PcCtlMouseKeyA;
    int PcCtlMouseKeyB;
    static const unsigned char *PcCtlMouse;
    static PADSTATE *PcCtlPad1;
    static PADSTATE *PcCtlPad2;
    static PADCAPS *PcCtlCaps1;
    static PADCAPS *PcCtlCaps2;
    static unsigned int PcCtlPadMask1;
    static unsigned int PcCtlPadMask2;
    char *PcCtlOffText;
    char *PcCtlOnText;
    static char **PcCtlPlayerNames;
    char *PcCtlAntialiasText;
    static char *PcCtlEnterText;
    static char **PcCtlNames2;
    static char PcCtlName1[36];
    static char PcCtlNameBuf2[0xc00];
    static char *PcCtlNamePtrs1[24];
    static char PcCtlNameBuf1[0xc00];
    static char *PcCtlNamePtrs2[24];
    static int PcCtlReady;

    extern int pc_config_unknown_6cb228; /* the players in use: both, the first, the second */
    int PcInput_KeyChanged(int key);
    int PCGetQualityLevelWrapper(void);
    void PCSetQualityLevelWrapper(int level);
    int GetSfxId(char *name);
}

/* The row that waits for a key, the pads' states before the last update and what they are
 * doing now. */
static int PcCtlWaitingRow;

static PADSTATE *PcCtlOldPad1;

static PADSTATE *PcCtlOldPad2;

static unsigned int PcCtlNowMask1;

static unsigned int PcCtlNowMask2;

/* Whether a key index is a keyboard key. */
extern "C" int NuInputIsKeyboardKey(unsigned int key) {
    if (key == 0xdd || key == 0xdb || key == 0xdc || key == 0x45 || key == 0x46 || key == 0xb7 || key == 0xc5 || key == 0x3a) {
        return 0;
    }
    if (key >= 2 && key <= 0x3a) {
        return 1;
    }
    if (key >= 0x45 && key <= 0x54) {
        return 1;
    }
    if (key >= 0x9c && key <= 0x9d) {
        return 1;
    }
    if (key >= 0xb3 && key <= 0xdd) {
        return 1;
    }
    return 0;
}

/* The name of a key index: the keyboard's, then the pad's and the mouse's. */
static char *NuInputKeyName(int key) {
    if (key == 0) {
        return PcNoKeyName;
    }
    if (key < 0xee) {
        if (key == 0x56) {
            key = 0x2b;
        }
        return TextInputKeyNames[key];
    }
    if (key < 0xf6) {
        return PcPadKeyNames[key - 0xf0];
    }
    if (key < 0x117) {
        return PcMouseKeyNames[key - 0xf7];
    }
    return PcMouseKeyNames[key - 0xf8];
}

/* Whether a mouse key of the given kind (1: 0xf6-0x117, else 0x117-0x138) is bound to one
 * of the controls in use for a player. */
extern "C" int PcCtlMouseKeyUsed(int player, int which) {
    int result;
    int lo;
    int hi;
    int *used;
    int *cur;
    int n;
    int off;

    result = 0;
    if (which == 1) {
        lo = 0xf6;
        hi = 0x117;
    } else {
        lo = 0x117;
        hi = 0x138;
    }
    off = player == 1 ? 24 : 0;
    cur = &PcInputCur1.v[off];
    used = &PcControlUsed[off];
    for (n = 4; n != 0; n--) {
        do {
            if (*used == 0) {
                break;
            }
            if (*cur > lo && *cur < hi) {
                result = 1;
            }
            used++;
            cur++;
            if (*used == 0) {
                break;
            }
            if (*cur > lo && *cur < hi) {
                result = 1;
            }
            used++;
            cur++;
            if (*used == 0) {
                break;
            }
            if (*cur > lo && *cur < hi) {
                result = 1;
            }
            used++;
            cur++;
            if (*used == 0) {
                break;
            }
            if (*cur > lo && *cur < hi) {
                result = 1;
            }
            used++;
            cur++;
            if (*used == 0) {
                break;
            }
            if (*cur > lo && *cur < hi) {
                result = 1;
            }
            used++;
            cur++;
            if (*used == 0) {
                break;
            }
            if (*cur > lo && *cur < hi) {
                result = 1;
            }
            used++;
            cur++;
        } while (0);
    }
    return result;
}

/* What a pad is doing as a bit mask: the sticks and sliders past their thresholds, the hat's
 * direction and the buttons held (-1 without a state, 0 without capabilities). */
extern "C" unsigned int PcPadMask(PADSTATE *state, PADCAPS *caps) {
    unsigned int mask;
    unsigned int axes;
    int i;

    mask = 0;
    if (state == NULL) {
        return -1;
    }
    if (caps == NULL) {
        return 0;
    }
    axes = caps->axes;
    if (axes >= 4) {
        if (state->axis[5] < 12000) {
            mask = 0x10;
        }
        if (state->axis[5] > 52000) {
            mask |= 0x20;
        }
        if (state->axis[2] < 12000) {
            mask |= 0x40;
        }
        if (state->axis[2] > 52000) {
            mask |= 0x80;
        }
    } else if (axes >= 2) {
        if (state->axis[1] < 12000) {
            mask = 4;
        }
        if (state->axis[1] > 52000) {
            mask |= 8;
        }
        if (state->axis[0] < 12000) {
            mask |= 1;
        }
        if (state->axis[0] > 52000) {
            mask |= 2;
        }
    }
    if (state->pov[0] == 0) {
        mask |= 0x400;
    }
    if (state->pov[0] == 18000) {
        mask |= 0x800;
    }
    if (state->pov[0] == 27000) {
        mask |= 0x100;
    }
    if (state->pov[0] == 9000) {
        mask |= 0x200;
    }
    if (axes >= 5) {
        if (state->axis[6] < 12000) {
            mask |= 0x1000;
        }
        if (state->axis[6] > 52000) {
            mask |= 0x2000;
        }
    }
    if (axes >= 6) {
        if (state->axis[7] < 12000) {
            mask |= 0x4000;
        }
        if (state->axis[7] > 52000) {
            mask |= 0x8000;
        }
    }
    for (i = 0; i < 16; i++) {
        if (state->buttons[i] > 0) {
            mask |= 1 << (i + 16);
        }
    }
    return mask;
}

/* Whether device `dev` has a control that's in use bound to a pad button. */
extern "C" int NuInputPadBound(int dev) {
    int i;

    for (i = 0; i < 24; i++) {
        if (PcControlUsed[i] != 0 && PcInputMap[dev][i] > 0xf6) {
            return 1;
        }
    }
    return 0;
}

/* Unbinds whichever other controls (of either table) are bound to the same key as control
 * `index`. */
extern "C" int PcCtlClearDuplicates(int index) {
    int key;
    int i;
    int used;

    key = (&PcInputCur1.v[0])[index];
    for (i = 0; i < 48; i++) {
        if (i < 24) {
            used = PcControlUsed[i];
            if (used == 0) {
                continue;
            }
        } else {
            used = PcControlUsed[i - 24];
            if (used == 0) {
                continue;
            }
        }
        if (index != i && (&PcInputCur1.v[0])[i] == key) {
            (&PcInputCur1.v[0])[i] = 0;
        }
    }
    return -1;
}

#define LT(addr) (PcLangText[((addr) - 0x60c560) / 4])
#define LA(addr) (PcActionNames[((addr) - 0x60eb40) / 4])

/* A string copy as the original's inlined loop. */
static __inline void StrCopy(char *dst, char *src) {
    char c;

    do {
        c = *src++;
        *dst++ = c;
    } while (c != '\0');
}

/* Sets up the controls screens' texts for the current language: the labels, the key, pad and
 * mouse button names, and the two tables of control names (copied, with "xx" for the unused
 * ones; the defaults when `names1` is NULL), then which of the 24 controls are in use. */
extern "C" void PcCtlInitText(char **names1, char **names2, char **padnames) {
    int valid[32];
    int i;
    int n;
    int off;

    if (names1 == NULL) {
        names1 = &PcActionNames[0];
        names2 = names1;
    }
    PcCtlBackText = LT(0x60c588);
    TextInputKeyNames = &LT(0x60c5a8);
    PcMouseKeyNames = &LT(0x60c960);
    PcPadKeyNames = &LT(0x60c590);
    PcCtlPlayerNames = &LT(0x60c570);
    PcCtlApplyText = LT(0x60c58c);
    PcCtlOnText = LT(0x60c57c);
    PcCtlOffText = LT(0x60c580);
    PcAntialiasNames[1] = PcCtlOffText;
    if (padnames != NULL) {
        if (padnames[0] != NULL) {
            StrCopy(PcCtlName1, padnames[0]);
        }
        if (padnames[1] != NULL) {
            StrCopy(PcCtlBlank1, padnames[1]);
        }
    }
    switch (NuLanguageGet()) {
        case 2:
            PcCtlLabel = LT(0x60ca9c);
            PcCtlBackText = LT(0x60caa0);
            PcCtlApplyText = LT(0x60caa4);
            PcCtlOnText = LT(0x60ca6c);
            PcCtlOffText = LT(0x60ca70);
            PcAntialiasNames[1] = PcCtlOffText;
            PcKeepDisplayText = LT(0x60ca7c);
            PcRestoreDisplayText = LT(0x60ca80);
            names1 = &LA(0x60ec60);
            names2 = &LA(0x60ecc0);
            TextInputKeyNames = &LT(0x60caa8);
            PcMouseKeyNames = &LT(0x60ce60);
            PcPadKeyNames = &LT(0x60ca84);
            PcCtlPlayerNames = &LT(0x60ca60);
            PcCtlAntialiasText = LT(0x60ca74);
            PcCtlEnterText = LT(0x60ca78);
            PcAntialiasNames[0] = LT(0x60ead4);
            break;
        case 4:
            PcCtlLabel = LT(0x60d48c);
            PcCtlBackText = LT(0x60d490);
            PcCtlApplyText = LT(0x60d494);
            PcCtlOnText = LT(0x60d460);
            PcCtlOffText = LT(0x60d464);
            PcAntialiasNames[1] = PcCtlOffText;
            PcKeepDisplayText = LT(0x60d498);
            PcRestoreDisplayText = LT(0x60d49c);
            names1 = &LA(0x60ede0);
            names2 = &LA(0x60ee40);
            TextInputKeyNames = &LT(0x60d4a8);
            PcMouseKeyNames = &LT(0x60d860);
            PcPadKeyNames = &LT(0x60d474);
            PcCtlPlayerNames = &LT(0x60d468);
            PcCtlAntialiasText = LT(0x60d4a0);
            PcCtlEnterText = LT(0x60d4a4);
            PcAntialiasNames[0] = LT(0x60eadc);
            break;
        case 5:
            PcCtlLabel = LT(0x60cf94);
            PcCtlBackText = LT(0x60cf98);
            PcCtlApplyText = LT(0x60cf9c);
            PcCtlOnText = LT(0x60cf60);
            PcCtlOffText = LT(0x60cf64);
            PcAntialiasNames[1] = PcCtlOffText;
            PcKeepDisplayText = LT(0x60cfa0);
            PcRestoreDisplayText = LT(0x60cfa4);
            names1 = &LA(0x60ed20);
            names2 = &LA(0x60ed80);
            TextInputKeyNames = &LT(0x60cfa8);
            PcMouseKeyNames = &LT(0x60d360);
            PcPadKeyNames = &LT(0x60cf74);
            PcCtlPlayerNames = &LT(0x60cf68);
            PcCtlAntialiasText = LT(0x60cf8c);
            PcCtlEnterText = LT(0x60cf90);
            PcAntialiasNames[0] = LT(0x60ead8);
            break;
        case 3:
            PcCtlLabel = LT(0x60d984);
            PcCtlBackText = LT(0x60d988);
            PcCtlApplyText = LT(0x60d98c);
            PcCtlOnText = LT(0x60d9a0);
            PcCtlOffText = LT(0x60d9a4);
            PcAntialiasNames[1] = PcCtlOffText;
            PcKeepDisplayText = LT(0x60d990);
            PcRestoreDisplayText = LT(0x60d994);
            names1 = &LA(0x60eea0);
            names2 = &LA(0x60ef00);
            TextInputKeyNames = &LT(0x60d9a8);
            PcMouseKeyNames = &LT(0x60dd60);
            PcPadKeyNames = &LT(0x60d96c);
            PcCtlPlayerNames = &LT(0x60d960);
            PcCtlAntialiasText = LT(0x60d998);
            PcCtlEnterText = LT(0x60d99c);
            PcAntialiasNames[0] = LT(0x60eae0);
            break;
        case 8:
            PcCtlLabel = LT(0x60e320);
            PcCtlBackText = LT(0x60e324);
            PcCtlApplyText = LT(0x60e328);
            PcCtlOnText = LT(0x60e350);
            PcCtlOffText = LT(0x60e354);
            PcAntialiasNames[1] = PcCtlOffText;
            PcKeepDisplayText = LT(0x60eac8);
            PcRestoreDisplayText = LT(0x60eacc);
            names1 = &LA(0x60ef60);
            names2 = &LA(0x60efc0);
            TextInputKeyNames = &LT(0x60de68);
            PcMouseKeyNames = &LT(0x60e220);
            PcPadKeyNames = &LT(0x60e338);
            PcCtlPlayerNames = &LT(0x60e32c);
            PcCtlAntialiasText = LT(0x60de60);
            PcCtlEnterText = LT(0x60de64);
            PcAntialiasNames[0] = LT(0x60eae4);
            break;
        case 0xc:
            TextInputKeyNames = &LT(0x60e358);
            break;
        case 0xb:
            TextInputKeyNames = &LT(0x60e710);
            break;
        default:
            PcCtlLabel = LT(0x60c584);
            PcCtlBackText = LT(0x60c588);
            PcCtlApplyText = LT(0x60c58c);
            PcCtlOnText = LT(0x60c57c);
            PcCtlOffText = LT(0x60c580);
            PcAntialiasNames[1] = PcCtlOffText;
            PcKeepDisplayText = LT(0x60c560);
            PcRestoreDisplayText = LT(0x60c564);
            names1 = &LA(0x60eba0);
            names2 = &LA(0x60ec00);
            TextInputKeyNames = &LT(0x60c5a8);
            PcMouseKeyNames = &LT(0x60c960);
            PcPadKeyNames = &LT(0x60c590);
            PcCtlPlayerNames = &LT(0x60c570);
            PcCtlAntialiasText = LT(0x60c568);
            PcCtlEnterText = LT(0x60c56c);
            PcAntialiasNames[0] = LT(0x60ead0);
            break;
    }
    memset(valid, 0, sizeof(valid));
    if (names1 != NULL) {
        off = 0;
        i = 0;
        do {
            if (names1[i] != NULL) {
                StrCopy(&PcCtlNameBuf1[off], names1[i]);
                PcCtlNamePtrs1[i] = &PcCtlNameBuf1[off];
                valid[i] = 1;
            } else {
                strcpy(&PcCtlNameBuf1[off], "xx");
                PcCtlNamePtrs1[i] = NULL;
                valid[i] = 0;
            }
            if (names2 != NULL) {
                if (names2[i] != NULL) {
                    StrCopy(&PcCtlNameBuf2[off], names2[i]);
                    PcCtlNamePtrs2[i] = &PcCtlNameBuf2[off];
                } else {
                    strcpy(&PcCtlNameBuf2[off], "xx");
                    PcCtlNamePtrs2[i] = NULL;
                }
            }
            off += 0x80;
            i++;
        } while (off < 0xc00);
    }
    NuPCEmptyFolded(valid, 0x18);
    PcControlUsed = (int *)PcCtlNamePtrs1;
    PcCtlNames2 = names2 != NULL ? PcCtlNamePtrs2 : NULL;

    n = 0;
    for (i = 0; i < 0x18; i++) {
        PcCtlRow[n] = i;
        if (PcControlUsed[i] != 0) {
            n++;
        }
    }
    PcCtlCount = n;
    PcCtlReady = 1;
}

/* The tail-calling wrapper nuconfig's defaults call (name ours). */
extern "C" void ConfigInitUnknown5277b0(char **names1, char **names2, char **padnames) {
    PcCtlInitText(names1, names2, padnames);
}

/* A line of the controls screen: DrawMenuEntryEx's text at an x offset from the menu's, which
 * leaves the menu's row and the overrides alone; the colour is the entry colour (the flash
 * colours for the selected row) or, when `entry` is 0, the plain menu colour. */
extern "C" void MenuDrawControlText(MENU *menu, char *txt, unsigned char alpha, float xoff, int entry) {
    unsigned char r;
    unsigned char g;
    unsigned char b;
    float scale;
    float x;
    float y;

    alpha = alpha > 0x80 ? 0x80 : alpha;
    scale = (menu->scale == 0.0f ? MENUTEXTSCALE : menu->scale) * dme_sy;
    if (menu->backdropVec != NULL) {
        x = xoff + menu->draw_x;
        y = menu->draw_y;
        x = menu->backdropVec->x * menu->backdropScale + x;
        y = menu->backdropVec->y * menu->backdropScale + y;
        Text3DEx2((unsigned char *)txt, x, y, menu->draw_z, dme_sx * scale, scale, scale, 0, 0, 0, 0, alpha >> 2);
    }
    if ((unsigned int)menu->draw_i >= (unsigned int)menu->y_min && (unsigned int)menu->draw_i <= (unsigned int)menu->y_max) {
        if (menu->draw_i == menu->y) {
            if (menu_flash != 0) {
                r = MENUFLASH0R;
                g = MENUFLASH0G;
                b = MENUFLASH0B;
            } else {
                r = MENUFLASH1R;
                g = MENUFLASH1G;
                b = MENUFLASH1B;
            }
            if (menu_pulsate > 0.0f) {
                r = PULSE(MENUFLASH1R, MENUFLASH0R);
                g = PULSE(MENUFLASH1G, MENUFLASH0G);
                b = PULSE(MENUFLASH1B, MENUFLASH0B);
            }
        } else {
            if (dme_rgb != 0) {
                r = dme_r;
                g = dme_g;
                b = dme_b;
            } else {
                r = MENUENTRYR;
                g = MENUENTRYG;
                b = MENUENTRYB;
            }
        }
        if (entry == 0) {
            r = MENUNORMALR;
            g = MENUNORMALG;
            b = MENUNORMALB;
        }
        if (menu->backdropVec != NULL) {
            Text3DEx((unsigned char *)txt, xoff + menu->draw_x, menu->draw_y, menu->draw_z, dme_sx * scale, scale, scale, 0, r, g, b,
                     alpha);
        } else {
            MenuText3DEx((unsigned char *)txt, xoff + menu->draw_x, menu->draw_y, menu->draw_z, dme_sx * scale, scale, scale, 0, r, g, b,
                         alpha);
        }
    }
}

/* The controls screen: a row per control with both players' keys, the mouse speed, the
 * players in use and the way back. */
extern "C" void MenuDrawControls(MENU *menu) {
    char text[32];
    char *key;
    int i;

    menu->scale = 0.4f;
    menu->dy = -0.09f;
    menu->draw_y = 0.44f;
    for (i = 0; i < PcCtlCount; i++) {
        if (i > 1 && i < 4 && pc_config_unknown_6cb228 == 1) {
            key = PcCtlBlank2;
        } else if (PcCtlWaiting != 0 && PcCtlPlayer != 1 && i == menu->y) {
            key = ".........";
        } else {
            key = NuInputKeyName(PcCtlTable1->v[PcCtlRow[i]]);
        }
        MenuDrawControlText(menu, key, 0xff, -0.6f, PcCtlPlayer == 0);
        if (i > 1 && i < 4 && pc_config_unknown_6cb228 == 2) {
            key = PcCtlBlank2;
        } else if (PcCtlWaiting != 0 && PcCtlPlayer != 0 && i == menu->y) {
            key = ".........";
        } else {
            key = NuInputKeyName(PcCtlTable2->v[PcCtlRow[i]]);
        }
        MenuDrawControlText(menu, key, 0xff, 0.6f, PcCtlPlayer == 1);
        if (PcCtlPlayer == pc_config_unknown_6cb228 - 1 && PcCtlNames2 != NULL) {
            DrawMenuEntry(menu, PcCtlNames2[PcCtlRow[i]]);
        } else {
            DrawMenuEntry(menu, ((char **)PcControlUsed)[PcCtlRow[i]]);
        }
    }
    if (PcCtlNames2 != NULL) {
        if (pc_config_unknown_6cb228 != 0) {
            memset(text, 'I', sizeof(text));
            text[PCGetQualityLevelWrapper() - 14] = '\0';
            MenuDrawControlText(menu, text, 0xff, 0.4f, 1);
        }
        MenuDrawControlText(menu, PcCtlLabel, 0xff, -0.4f, 1);
        DrawMenuEntry(menu, PcCtlPlayerNames[pc_config_unknown_6cb228]);
    }
    DrawMenuEntry(menu, PcCtlBackText);
    if (PcCtlWaiting == 0 && menu->y != menu->y_max) {
        Text3DEx((unsigned char *)PcCtlEnterText, 0.0f, -0.75f, 1.0f, 0.4f, 0.4f, 0.4f, 0, 0, 0x7f, 0xff, 0x80);
    }
    Text3DEx((unsigned char *)PcCtlBlank1, 0.0f, -0.85f, 1.0f, 0.4f, 0.4f, 0.4f, 0, 0, 0x7f, 0xff, 0x80);
}

/* Binds a key to a row of the controls screen, for a player. */
extern "C" void PcCtlBind(int player, int row, int key) {
    int index;

    index = PcCtlRow[row] + player * 24;
    (&PcInputCur1.v[0])[index] = key;
    PcCtlClearDuplicates(index);
    NuPCEmptyFolded(&PcInputCur1);
    PcCtlWaiting = 0;
}

/* Reads the two pads' states for the controls screen. */
extern "C" void PcCtlReadPads(void) {
    PcCtlPad1 = (PADSTATE *)PcGetPad(0);
    PcCtlPad2 = (PADSTATE *)PcGetPad(1);
    PcCtlPadMask1 = PcPadMask(PcCtlPad1, PcCtlCaps1);
    PcCtlPadMask2 = PcPadMask(PcCtlPad2, PcCtlCaps2);
}

/* Picks the two tables of controls the menus show (from the mode, else the devices in use)
 * and copies them. */
static __forceinline void NuInputSelectTables(void) {
    NUCONFIGSETTINGS *map;
    int f0;
    int f1;

    f1 = PCGetKeyFlag(1);
    f0 = PCGetKeyFlag(0);
    if (PcInputMode != 0) {
        map = (NUCONFIGSETTINGS *)PcInputMap[PcInputMode];
    } else if (f0 == 0 && NuInputPadBound(0) == 1) {
        map = (NUCONFIGSETTINGS *)PcInputMap[0];
    } else {
        map = (NUCONFIGSETTINGS *)PcInputMap[2];
    }
    PcInputSrc1 = map;
    f1 = PCGetKeyFlag(1);
    f0 = PCGetKeyFlag(0);
    if (PcInputMode != 0) {
        map = (NUCONFIGSETTINGS *)PcInputMap[PcInputMode + 1];
    } else if (f1 == 0 && NuInputPadBound(1) == 1) {
        map = (NUCONFIGSETTINGS *)PcInputMap[1];
    } else {
        map = (NUCONFIGSETTINGS *)PcInputMap[3];
    }
    PcInputCur1 = *PcInputSrc1;
    PcInputSrc2 = map;
    PcInputCur2 = *map;
}

/* Opens the controls screen, with the control tables in use. */
extern "C" void MenuEnterControls(void) {
    PcCtlPlayer = 0;
    PcCtlWaiting = 0;
    PcCtlCaps1 = (PADCAPS *)PcGetPad(0);
    PcCtlCaps2 = (PADCAPS *)PcGetPad(1);
    NuInputSelectTables();
    PcCtlTable1 = &PcInputCur1;
    PcCtlTable2 = &PcInputCur2;
    sprintf(PcCtlBlank2, "(%s)", PcCtlLabel);
    NewMenu(0x3fe, 0, -1);
}

/* The text for a control's key: the first table's if only one player is wanted (b is
 * NULL), the second's if neither is, else "<key> (1)/ <key> (2)". */
extern "C" char *GetButtonIconString(int button, char *a, char *b) {
    NuInputSelectTables();
    if (a != NULL) {
        if (b != NULL) {
            strcpy(PcButtonText, NuInputKeyName(PcInputCur1.v[button]));
            strcat(PcButtonText, " (");
            strcat(PcButtonText, "1");
            strcat(PcButtonText, ")/ ");
            strcat(PcButtonText, NuInputKeyName(PcInputCur2.v[button]));
            strcat(PcButtonText, " (");
            strcat(PcButtonText, "2");
            strcat(PcButtonText, ")");
            return PcButtonText;
        }
        strcpy(PcButtonText, NuInputKeyName(PcInputCur1.v[button]));
        return PcButtonText;
    }
    strcpy(PcButtonText, NuInputKeyName(PcInputCur2.v[button]));
    return PcButtonText;
}

/* Which input of a pad is active, as the number the controls screen binds: the axes' two
 * directions, the hat's, then the buttons (-1 if none). `ignore` is the mask of inputs that
 * were already active. */
extern "C" int PcPadFirstInput(PADSTATE *state, PADCAPS *caps, unsigned int ignore) {
    unsigned int axes;
    int i;

    if (state == NULL) {
        return -1;
    }
    if (caps == NULL) {
        return -1;
    }
    axes = caps->axes;
    if (axes >= 4) {
        if (state->axis[5] < 12000 && (ignore & 0x10) == 0) {
            return 4;
        }
        if (state->axis[5] > 52000 && (ignore & 0x20) == 0) {
            return 5;
        }
        if (state->axis[2] < 12000 && (ignore & 0x40) == 0) {
            return 6;
        }
        if (state->axis[2] > 52000 && (ignore & 0x80) == 0) {
            return 7;
        }
    }
    if (axes >= 2) {
        if (state->axis[1] < 12000 && (ignore & 4) == 0) {
            return 2;
        }
        if (state->axis[1] > 52000 && (ignore & 8) == 0) {
            return 3;
        }
        if (state->axis[0] < 12000 && (ignore & 1) == 0) {
            return 0;
        }
        if (state->axis[0] > 52000 && (ignore & 2) == 0) {
            return 1;
        }
    }
    if (state->pov[0] == 0) {
        return 10;
    }
    if (state->pov[0] == 18000) {
        return 11;
    }
    if (state->pov[0] == 27000) {
        return 8;
    }
    if (state->pov[0] == 9000) {
        return 9;
    }
    if (axes >= 5) {
        if (state->axis[6] < 12000 && (ignore & 0x1000) == 0) {
            return 12;
        }
        if (state->axis[6] > 52000 && (ignore & 0x2000) == 0) {
            return 13;
        }
    }
    if (axes >= 6) {
        if (state->axis[7] < 12000 && (ignore & 0x4000) == 0) {
            return 14;
        }
        if (state->axis[7] > 52000 && (ignore & 0x8000) == 0) {
            return 15;
        }
    }
    for (i = 0; i < 16; i++) {
        if (state->buttons[i] > 0) {
            return i + 16;
        }
    }
    return -1;
}

/* The key (or mouse/pad input) the player pressed on the controls screen, as the number the
 * bindings hold (-1 if none). */
extern "C" int PcCtlPollKey(void) {
    int key;
    int flags;
    int player;
    int f0;
    int f1;
    const unsigned char *mouse;
    int sum;

    key = -1;
    if (PcInput_GetKeyboardOverride() != 0) {
        int k = PcInput_GetKeyboardOverride();
        if (NuInputIsKeyboardKey(k) == 1) {
            key = k;
        }
        return key;
    }
    if (PcCtlMouseKeyA != -1) {
        f1 = PCGetKeyFlag(1);
        f0 = PCGetKeyFlag(0);
        flags = 0;
        if (f0 != 0) {
            flags = 1;
        }
        if (f1 != 0) {
            flags += 2;
        }
        player = PcCtlPlayer;
        if ((flags & NuInputPadBound(player)) == 0) {
            if (PcCtlMouseKeyUsed(player, 2) == 0 && PcCtlMouseKeyUsed(player ^ 1, 1) == 0) {
                key = PcCtlMouseKeyA + 0xf7;
            }
            return key;
        }
    }
    if (PcCtlMouseKeyB != -1) {
        f1 = PCGetKeyFlag(1);
        f0 = PCGetKeyFlag(0);
        flags = 0;
        if (f0 != 0) {
            flags = 1;
        }
        if (f1 != 0) {
            flags += 2;
        }
        player = PcCtlPlayer;
        if ((flags & NuInputPadBound(player)) == 0) {
            if (PcCtlMouseKeyUsed(player, 1) == 0 && PcCtlMouseKeyUsed(player ^ 1, 2) == 0) {
                key = PcCtlMouseKeyB + 0x118;
            }
            return key;
        }
    }
    mouse = PcCtlMouse;
    sum = mouse[0xc] + mouse[0xd] + mouse[0xe];
    if (sum != 0) {
        if (mouse[0xc] != 0) {
            key = 0xf3;
        } else {
            key = mouse[0xd] != 0 ? 0xf4 : 0xf5;
        }
    }
    return key;
}

/* The controls screen's input: left and right pick the player (or the mouse speed), a row
 * waits for its new key, F1 takes the changes back and F3 sets the defaults. */
static __inline int PcPadFilter(int key, int mask) {
    if ((1 << key) & mask & 0xf0ff) {
        return -1;
    }
    return key;
}

extern "C" void MenuUpdateControls(MENU *menu) {
    int row;
    int level;
    int key;

    row = menu->y_max - 1;
    PcCtlMouse = PcInput_GetMouseSample();
    PcCtlOldPad1 = PcCtlPad1;
    PcCtlOldPad2 = PcCtlPad2;
    PcCtlPad1 = (PADSTATE *)PcGetPad(0);
    PcCtlPad2 = (PADSTATE *)PcGetPad(1);
    PcCtlCaps1 = (PADCAPS *)PcGetPad(0);
    PcCtlCaps2 = (PADCAPS *)PcGetPad(1);
    PcCtlNowMask1 = PcPadMask(PcCtlPad1, PcCtlCaps1);
    PcCtlNowMask2 = PcPadMask(PcCtlPad2, PcCtlCaps2);
    PcCtlMouseKeyA = PcPadFirstInput(PcCtlPad1, PcCtlCaps1, PcCtlPadMask1 & PcCtlNowMask1);
    PcCtlMouseKeyB = PcPadFirstInput(PcCtlPad2, PcCtlCaps2, PcCtlPadMask2 & PcCtlNowMask2);
    PcCtlMouseKeyA = PcPadFilter(PcCtlMouseKeyA, PcCtlPadMask1 & PcCtlNowMask1);
    PcCtlMouseKeyB = PcPadFilter(PcCtlMouseKeyB, PcCtlPadMask2 & PcCtlNowMask2);
    if ((menu->RIGHT != 0 || menu->LEFT != 0) && PcCtlWaiting == 0) {
        if (menu->y == row) {
            level = PCGetQualityLevelWrapper();
            if (menu->RIGHT != 0 && level < 25) {
                PCSetQualityLevelWrapper(level + 1);
            } else {
                if (menu->LEFT != 0 && level > 15) {
                    level--;
                }
                PCSetQualityLevelWrapper(level);
            }
        } else {
            PcCtlPlayer = (PcCtlPlayer - 1) & 1;
        }
    }
    if (menu->CANCEL != 0 && PcCtlWaiting == 0) {
        BackupMenu();
        menu->sfx = GetSfxId("MenuBack");
    }
    if (menu->SELECT != 0) {
        if (menu->y < row) {
            if (PcCtlWaiting == 0) {
                PcCtlWaiting = 1;
                PcCtlWaitingRow = menu->y;
            }
        } else if (menu->y == row && PcCtlNames2 != NULL) {
            pc_config_unknown_6cb228++;
            if (pc_config_unknown_6cb228 == 3) {
                pc_config_unknown_6cb228 = 0;
            }
        } else {
            *PcInputSrc1 = PcInputCur1;
            *PcInputSrc2 = PcInputCur2;
            BackupMenu();
        }
    }
    if (PcCtlWaiting != 0) {
        menu->y = PcCtlWaitingRow;
        menu->itemwait_time = 0.0f;
    }
    if (PcCtlWaiting == 1 && PcInput_GetKeyboardOverride() == 0 && PcCtlPollKey() == -1) {
        PcCtlWaiting = 2;
    }
    if (PcCtlWaiting == 2) {
        key = PcCtlPollKey();
        if (key != -1) {
            PcCtlBind(PcCtlPlayer, menu->y, key);
        }
    }
    if (PcInput_KeyChanged(0x3b)) {
        PcInputCur1 = *PcInputSrc1;
        PcInputCur2 = *PcInputSrc2;
        pc_config_unknown_6cb228 = 0;
    }
    if (PcInput_KeyChanged(0x3d)) {
        if (PCGetKeyFlag(0) == 0) {
            PcInputCur1 = *(NUCONFIGSETTINGS *)PcInputDefaults[0];
        } else {
            PcInputCur1 = *(NUCONFIGSETTINGS *)PcInputDefaults[2];
        }
        if (PCGetKeyFlag(1) == 0) {
            PcInputCur2 = *(NUCONFIGSETTINGS *)PcInputDefaults[1];
        } else {
            PcInputCur2 = *(NUCONFIGSETTINGS *)PcInputDefaults[3];
        }
        pc_config_unknown_6cb228 = 0;
    }
}
