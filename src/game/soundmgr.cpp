// from matohero src/game/soundmgr.cpp
#include "nu2api/nucore/nutypes.h"
#include "game/soundmgr.h"
#include "game/gamesys.h"
#include "game/levelmgr.h"
#include "game/player.h"
#include "game/profile.h"
#include "game/credits.h"
#include "game/support.h"
#include "game/creature.h"
#include "game/cutscn.h"
#include "game/lev.h"
#include "nu2api/numath/nuvec.h"
#include <string.h>

extern "C" {
#include "gameapi/gamelib/audio.h"
#include "nu2api/nusound3/nusound.h"
#include "nu2api/nucore/folded.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/nulang.h"
#include "gameapi/gui/gamemenu/apimenu.h"
}
extern VARIPTR *DAT_0064ecd0;
extern unsigned int DAT_0064eccc;

extern FPSPlayer *DAT_00652cbc;
extern char *DAT_006509e8;
extern int *DAT_0064dc44;
extern float FRAMETIME;
extern RadarManager *theRadar;
extern CutSceneManager *theCutSceneManager;
extern LevelManager *DAT_006517c0;
extern int DAT_00648c40; /* the Credits (an int placeholder) */
extern float DAT_0065173c;
extern float DAT_0069a9e8;
extern float CALCPOW_0_3f;
extern NUPAD *jpad[2];
extern "C" int PCSoundSetOptionD14(int mode);

#define CURLEV ((leveldata_s *)DAT_006509e8)

/* The streams the CFG's MUSIC lines name (0x14-byte entries, ended by a null name). */
NUSOUND_FILENAME_INFO *SoundStreamTable;

/* The streams the game starts with (a left/right pair per piece; InitHardwareSFX copies them
 * into SoundStreamTable). */
static NUSOUND_FILENAME_INFO DefaultSoundStreams[327] = {
    {"Audio\\_Music\\Titles_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Titles_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Hub_day_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Hub_day_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Hub_night_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Hub_night_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Gold_mode_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Gold_mode_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Water1_hi_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Water1_hi_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Desert_hi_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Desert_hi_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Stronghold_hi_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Stronghold_hi_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Jungle_hi_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Jungle_hi_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Volcano_hi_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Volcano_hi_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Mountain_hi_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Mountain_hi_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Water1_lo_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Water1_lo_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Desert_lo_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Desert_lo_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Stronghold_lo_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Stronghold_lo_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Jungle_lo_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Jungle_lo_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Volcano_lo_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Volcano_lo_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Mountain_lo_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Mountain_lo_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Water2_me_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Water2_me_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Stronghold_me_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Stronghold_me_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Mountain_me_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Mountain_me_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Water_Piraka_Boss_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Water_Piraka_Boss_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Desert_Piraka_Boss_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Desert_Piraka_Boss_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Stronghold_Piraka_Boss_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Stronghold_Piraka_Boss_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Jungle_Piraka_Boss_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Jungle_Piraka_Boss_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Volcano_Piraka_Boss_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Volcano_Piraka_Boss_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Mountain_Piraka_Boss_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Mountain_Piraka_Boss_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\7th_Piraka_Boss_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\7th_Piraka_Boss_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Dark_Hunter_Boss_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Dark_Hunter_Boss_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Rahkshi_Boss_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Rahkshi_Boss_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Piraka_Playground_1_l", 3763, 0, 0x3fff, 0},
    {"Audio\\_Music\\Piraka_Playground_1_r", 3763, 0, 0x3fff, 0},
    {"Audio\\_CutScenes\\W1\\W1_level_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W1\\W1_level_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W1\\W1_level_outro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W1\\W1_level_outro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W1\\W1_guurakh_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W1\\W1_guurakh_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W1\\W1_guurakh_finisher_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W1\\W1_guurakh_finisher_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W2\\W2_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W2\\W2_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W2\\W2_outro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W2\\W2_outro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W2\\W2_vezok_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W2\\W2_vezok_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W3\\W3_level_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W3\\W3_level_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W3\\W3_roodaka_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W3\\W3_roodaka_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W3\\W3_damage1_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W3\\W3_damage1_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W3\\W3_damage2_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W3\\W3_damage2_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W3\\W3_damage3_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W3\\W3_damage3_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W3\\W3_damage4_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W3\\W3_damage4_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W3\\W3_death_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W3\\W3_death_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W4\\W4_vezok_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W4\\W4_vezok_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W4\\W4_vezok_KO1_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W4\\W4_vezok_KO1_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W4\\W4_vezok_KO2_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W4\\W4_vezok_KO2_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W4\\W4_vezok_KO3_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W4\\W4_vezok_KO3_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W4\\W4_vezok_KO4_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W4\\W4_vezok_KO4_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W4\\W4_finishhim_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\W4\\W4_finishhim_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M1\\M1_level_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M1\\M1_level_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M1\\M1_level_outro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M1\\M1_level_outro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M1\\M1_rahkshi_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M1\\M1_rahkshi_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M1\\M1_rahkshi_defeated_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M1\\M1_rahkshi_defeated_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M2\\M2_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M2\\M2_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M2\\M2_outro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M2\\M2_outro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M3\\M3_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M3\\M3_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M3\\M3_intro_nidhiki1_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M3\\M3_intro_nidhiki1_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M3\\M3_nidhiki_ko1_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M3\\M3_nidhiki_ko1_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M3\\M3_nidhiki_ko2_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M3\\M3_nidhiki_ko2_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M3\\M3_nidhiki_ko3_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M3\\M3_nidhiki_ko3_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M3\\M3_finisher_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M3\\M3_finisher_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M4\\M4_thok_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M4\\M4_thok_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M4\\M4_thok_KO1_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M4\\M4_thok_KO1_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M4\\M4_thok_KO2_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M4\\M4_thok_KO2_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M4\\M4_thok_KO3_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M4\\M4_thok_KO3_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M4\\M4_thok_KO4_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M4\\M4_thok_KO4_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M4\\M4_thok_finisher_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\M4\\M4_thok_finisher_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S1\\S1_Level_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S1\\S1_Level_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S1\\S1_Level_outro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S1\\S1_Level_outro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S1\\S1_Panrahk_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S1\\S1_Panrahk_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S1\\S1_Panrahk_finisher_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S1\\S1_Panrahk_finisher_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S2\\S2_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S2\\S2_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S2\\S2_cliffhanger_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S2\\S2_cliffhanger_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S3\\S3_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S3\\S3_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S3\\S3_krekka_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S3\\S3_krekka_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S3\\S3_krekka_KO1_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S3\\S3_krekka_KO1_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S3\\S3_krekka_damage2_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S3\\S3_krekka_damage2_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S3\\S3_krekka_damage3_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S3\\S3_krekka_damage3_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S3\\S3_krekka_finisher_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S3\\S3_krekka_finisher_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S4\\S4_avak_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S4\\S4_avak_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S4\\S4_avak_KO_1_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S4\\S4_avak_KO_1_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S4\\S4_avak_KO_2_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S4\\S4_avak_KO_2_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S4\\S4_avak_KO_3_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S4\\S4_avak_KO_3_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S4\\S4_avak_KO_4_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S4\\S4_avak_KO_4_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S4\\S4_avak_KO_finisher_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\S4\\S4_avak_KO_finisher_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V1\\V1_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V1\\V1_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V1\\V1_outro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V1\\V1_outro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V1\\V1_Turakh_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V1\\V1_Turakh_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V1\\V1_Turakh_finisher_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V1\\V1_Turakh_finisher_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V2\\V2_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V2\\V2_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V2\\V2_hakann_cliffhanger_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V2\\V2_hakann_cliffhanger_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V3\\V3_level_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V3\\V3_level_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V3\\V3_Brutaka_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V3\\V3_Brutaka_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V3\\V3_Brutaka_damage1_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V3\\V3_Brutaka_damage1_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V3\\V3_Brutaka_damage2_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V3\\V3_Brutaka_damage2_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V3\\V3_Brutaka_damage3_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V3\\V3_Brutaka_damage3_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V3\\V3_Brutaka_finishing_move_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V3\\V3_Brutaka_finishing_move_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V4\\V4_hakann_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V4\\V4_hakann_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V4\\V4_ko1_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V4\\V4_ko1_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V4\\V4_ko2_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V4\\V4_ko2_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V4\\V4_ko3_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V4\\V4_ko3_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V4\\V4_ko4_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V4\\V4_ko4_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V4\\V4_hakann_finishing_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\V4\\V4_hakann_finishing_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J1\\J1_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J1\\J1_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J1\\J1_Lerahk_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J1\\J1_Lerahk_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J1\\J1_Lerahk_finisher_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J1\\J1_Lerahk_finisher_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J1\\J1_outro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J1\\J1_outro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J2\\J2_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J2\\J2_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J2\\J2_outro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J2\\J2_outro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J3\\J3_level_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J3\\J3_level_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J3\\J3_sidorak_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J3\\J3_sidorak_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J3\\J3_sidorak_damage1_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J3\\J3_sidorak_damage1_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J3\\J3_sidorak_damage2_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J3\\J3_sidorak_damage2_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J3\\J3_sidorak_damage3_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J3\\J3_sidorak_damage3_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J3\\J3_sidorak_damage4_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J3\\J3_sidorak_damage4_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J3\\J3_sidorak_finishing_move_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J3\\J3_sidorak_finishing_move_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J4\\J4_ZaktanIntro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J4\\J4_ZaktanIntro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J4\\J4_ZaktanKO1_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J4\\J4_ZaktanKO1_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J4\\J4_ZaktanKO2_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J4\\J4_ZaktanKO2_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J4\\J4_ZaktanKO3_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J4\\J4_ZaktanKO3_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J4\\J4_ZaktanKO4_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J4\\J4_ZaktanKO4_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J4\\J4_Zaktan_Finish_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\J4\\J4_Zaktan_Finish_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D1\\D1_introdesert_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D1\\D1_introdesert_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D1\\D1_vorahk_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D1\\D1_vorahk_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D1\\D1_finish_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D1\\D1_finish_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D1\\D1_outro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D1\\D1_outro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D2\\D2_level_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D2\\D2_level_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D2\\D2_cliffhanger_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D2\\D2_cliffhanger_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D3\\D3_level_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D3\\D3_level_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D3\\D3_axonn_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D3\\D3_axonn_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D3\\D3_axonn_finisher_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D3\\D3_axonn_finisher_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D3\\D3_axonn_KO1_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D3\\D3_axonn_KO1_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D3\\D3_axonn_KO2_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D3\\D3_axonn_KO2_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D3\\D3_axonn_KO3_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D3\\D3_axonn_KO3_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D3\\D3_axonn_KO4_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D3\\D3_axonn_KO4_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D4\\D4_reidak_intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D4\\D4_reidak_intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D4\\D4_reidak_finishing_move_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D4\\D4_reidak_finishing_move_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D4\\D4_reidak_damage1_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D4\\D4_reidak_damage1_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D4\\D4_reidak_damage2_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D4\\D4_reidak_damage2_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D4\\D4_reidak_damage3_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D4\\D4_reidak_damage3_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D4\\D4_reidak_damage4_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\D4\\D4_reidak_damage4_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\BigBad\\BB_FenrahkArrival_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\BigBad\\BB_FenrahkArrival_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\BigBad\\BB_FenrahkDepart_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\BigBad\\BB_FenrahkDepart_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\BigBad\\BB_Level_Intro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\BigBad\\BB_Level_Intro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\BigBad\\BB_KO1_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\BigBad\\BB_KO1_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\BigBad\\BB_KO2_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\BigBad\\BB_KO2_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\BigBad\\BB_KO3_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\BigBad\\BB_KO3_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\BigBad\\BB_Level_Outro_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\BigBad\\BB_Level_Outro_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\BigBad\\BB_Level_Outro_ALT_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\BigBad\\BB_Level_Outro_ALT_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\EndOfLevelZS\\EndOfLevelZS_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\EndOfLevelZS\\EndOfLevelZS_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Outro\\Final_Outro_EN_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Outro\\Final_Outro_EN_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_Bronco_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_Bronco_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_DivingBoard_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_DivingBoard_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_Fitness_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_Fitness_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_Pedalo_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_Pedalo_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_Piraka_Dance_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_Piraka_Dance_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_Piraka_Mix_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_Piraka_Mix_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_SandCastle_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_SandCastle_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_SeeSaw_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_SeeSaw_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_ShootingGallery_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_ShootingGallery_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_SunLounger_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_SunLounger_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_VIP_Bar_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_VIP_Bar_r", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_WindSurfer_l", 3763, 1, 0x3fff, 0},
    {"Audio\\_CutScenes\\Hub\\PB_WindSurfer_r", 3763, 1, 0x3fff, 0},
    {NULL, 0, 0, 0, 0},
};

/* How long a music change blocks the next one. */
static float suppress_duration = 6.0f;

void SoundManager::SFXAddSoundByID(int iSoundID) {
    int i;

    if (iSoundID != -1 && g_iLevelSoundBufferCount < 0x3f) {
        for (i = 0; i < g_iLevelSoundBufferCount; i++) {
            if (g_iLevelSoundBuffer[i] == iSoundID) {
                return;
            }
        }
        g_iLevelSoundBuffer[g_iLevelSoundBufferCount] = iSoundID;
        g_iLevelSoundBufferCount++;
    }
}

int SoundManager::FindStreamByName(char *name) {
    int i;

    for (i = 0; SoundStreamTable[i].Filename != NULL; i++) {
        if (NuStrIStr(SoundStreamTable[i].Filename, name) != NULL) {
            return i;
        }
    }
    return -1;
}

void SoundManager::PlayGoldMusic() {
    m_CurrentMusic = m_GoldMusic;
    PlayMusic(m_GoldMusic, 1);
}

void SoundManager::SetMusicOverride(i16 music) {
    m_MusicOverride = music;
    if (music != -1) {
        m_MusicState = 2;
        m_PreSeekMusic = -1;
    }
}

void SoundManager::ResetLevelMusic() {
    m_CurrentMusic = -1;
    m_PreSeekMusic = -1;
    m_MusicState = 2;
}

int SoundManager::MusicChangeAllowed() {
    int allowed;

    if (post_cutscene_timer != 0) {
        post_cutscene_timer--;
    }
    allowed = 1;
    if (DAT_00652cbc != NULL && DAT_00652cbc->LevelCompleteTimer != 0.0f) {
        allowed = 0;
    }
    if (Game.Field438 != 0) {
        m_SuppressMusicChange = 0.2f;
        allowed = 0;
    } else if (m_SuppressMusicChange > 0.0f) {
        allowed = 0;
    } else {
        if (CinematicInProgress(theCutSceneManager)) {
            post_cutscene_timer = post_cutscene_delay;
            allowed = 0;
        } else if (post_cutscene_timer != 0 || MusicSeeking() != 0 || MusicState() == 7 || MusicState() == 8 || MusicState() == 9 ||
                   MusicState() == 10 || MusicState() == 5 || MusicState() == 6) {
            allowed = 0;
        } else if (DAT_00652cbc != NULL && DAT_00652cbc->GoldMode != 0) {
            m_MusicState = 0;
            if (m_CurrentMusic != m_GoldMusic) {
                PlayGoldMusic();
                allowed = 0;
            } else {
                allowed = 0;
            }
        } else if (m_CurrentMusic == m_GoldMusic && m_MusicState < 2) {
            m_PreSeekMusic = -1;
            m_MusicState = 2;
            m_CurrentMusic = m_GoldMusic;
            m_SuppressMusicChange = 0.2f;
            allowed = 0;
        }
    }
    return allowed;
}

__inline int SoundManager::MusicTempo() {
    if (DAT_0064dc44 != NULL) {
        if (DAT_006517c0 != NULL && DAT_006517c0->DayNight.IsNightTime() != 0) {
            return 1;
        }
    } else if (theRadar != NULL && theRadar->hostiles_nearby) {
        return 1;
    }
    return 0;
}

int SoundManager::MusicChangeRequired() {
    int target_state;

    if (m_MusicOverride > -1) {
        return m_CurrentMusic != m_MusicOverride;
    }
    target_state = MusicTempo();
    if (DAT_006509e8 != NULL) {
        return m_CurrentMusic != CURLEV->LevelMusic[target_state].Track;
    }
    return 0;
}

void SoundManager::ProcessLevelMusic() {
    int new_music;
    float seek_pos;

    m_SuppressMusicChange -= FRAMETIME;
    if (m_SuppressMusicChange < 0.0f) {
        m_SuppressMusicChange = 0.0f;
    }
    if (Game.GenFlags[0x39] != 0 && DAT_006509e8 != NULL && MusicSeeking() == 0 && MusicChangeAllowed() != 0) {
        if (MusicChangeRequired() != 0) {
            new_music = m_MusicOverride;
            if (new_music > -1) {
                m_MusicState = 0;
            } else {
                if (m_MusicState > 1) {
                    m_MusicState = MusicTempo();
                } else {
                    m_MusicState = 1 - m_MusicState;
                }
                new_music = CURLEV->LevelMusic[m_MusicState].Track;
            }
            if (new_music == m_PreSeekMusic || (new_music == m_LastMusic && MusicState() != 4)) {
                SwapMusic((m_MusicState != 0) + 2);
                m_PreSeekMusic = -1;
            } else if (m_CurrentMusic == -1) {
                SoundStopMusic();
                PlayMusic(new_music, 1);
            } else {
                PlayMusic(new_music, 3);
            }
            m_LastMusic = m_CurrentMusic;
            m_CurrentMusic = new_music;
            m_SuppressMusicChange = suppress_duration;
        }
        if (CURLEV->LevelMusic[0].Track != CURLEV->LevelMusic[1].Track && m_PreSeekMusic == -1 && MusicState() == 4 &&
            m_CurrentMusic != m_MusicOverride) {
            seek_pos = 0.0f;
            if (m_MusicOverride > -1) {
                m_PreSeekMusic = m_MusicOverride;
            } else {
                if (CURLEV->LevelMusic[1 - m_MusicState].NumSeek > 0) {
                    seek_pos = CURLEV->LevelMusic[1 - m_MusicState].Seek[CURLEV->LevelMusic[1 - m_MusicState].SeekCurrent];
                    CURLEV->LevelMusic[1 - m_MusicState].SeekCurrent =
                        (CURLEV->LevelMusic[1 - m_MusicState].SeekCurrent + 1) % CURLEV->LevelMusic[1 - m_MusicState].NumSeek;
                }
                m_PreSeekMusic = CURLEV->LevelMusic[1 - m_MusicState].Track;
            }
            ResetPreSeek();
            SetPreSeekStartPoint(seek_pos);
            MusicPreSeek(m_PreSeekMusic);
        }
    }
}

SoundManager::SoundManager() {
    Type = TT_SOUNDMANAGER;
    theSoundManager = this;
    m_LastMusic = -1;
    m_CurrentMusic = -1;
    m_GoldMusic = -1;
    SoundPaused = 0;
    g_pCurrentTable = &g_levelSounds;
    g_iLevelSoundBufferCount = 0;
    g_iLevelSoundBuffer[0] = -1;
    m_VibrationOn = -2;
    ReverbEnabled = -2;
    PCSoundSetOptionD14(0);
    ReverbEnabled = 0;
    post_cutscene_delay = 10;
    post_cutscene_timer = 0;
}

SoundManager::~SoundManager() {
}

int SoundManager::PlayCutAudio(int Sfx, int Mode, instNUGCUTSCENE_s *inst) {
    if (Game.GenFlags[0xab] == 0) {
        Mode = 12;
    } else if (Mode != 12) {
        goto skip;
    }
    m_CurrentMusic = -1;
    m_PreSeekMusic = -1;
    m_MusicState = 2;
skip:
    m_CutsceneMusic = Sfx;
    return PlayCutMusic(Sfx, Mode, inst);
}

void SoundManager::PreSeekMusicForAfterCutscene() {
    int music;

    if (Game.GenFlags[0xab] != 0) {
        music = -1;
        if (DAT_006509e8 != NULL) {
            music = CURLEV->LevelMusic[MusicTempo()].Track;
        }
        if (m_MusicOverride != 0) {
            music = m_MusicOverride;
        }
        MusicPreSeek(music);
        m_CurrentMusic = music;
    }
}

/* The sound set-up: the stream table (with the language's letters in the outro's file names),
 * the SFX CFG and the menu sounds. */
void InitHardwareSFX() {
    int ix;
    int lang;
    char *left;
    char *right;
    char *copy;

    if (SoundStreamTable == NULL) {
        SoundStreamTable = (NUSOUND_FILENAME_INFO *)NuMemAllocFn(0x198c, ".\\soundmgr.cpp", 0x301);
        NuMemMove(SoundStreamTable, DefaultSoundStreams, 0x198c);
    }
    nusound_fade_start = 10.0f;
    nusound_fade_end = 100.0f;
    if (NuLanguageGet() != 1 && NuLanguageGet() != 0x12) {
        ix = theSoundManager->FindStreamByName("Final_outro");
        if (ix >= 0) {
            copy = (char *)NuMemAllocFn(NuStrLen(SoundStreamTable[ix].Filename) + 1, ".\\soundmgr.cpp", 0x313);
            NuStrCpy(copy, SoundStreamTable[ix].Filename);
            SoundStreamTable[ix].Filename = copy;
            copy = (char *)NuMemAllocFn(NuStrLen(SoundStreamTable[ix + 1].Filename) + 1, ".\\soundmgr.cpp", 0x317);
            NuStrCpy(copy, SoundStreamTable[ix + 1].Filename);
            SoundStreamTable[ix + 1].Filename = copy;
            left = strstr(SoundStreamTable[ix].Filename, "_EN");
            right = strstr(SoundStreamTable[ix + 1].Filename, "_EN");
            if (left != NULL && right != NULL) {
                lang = NuLanguageGet();
                switch (lang) {
                    case 2:
                        left[1] = 'F';
                        left[2] = 'R';
                        right[1] = 'F';
                        right[2] = 'R';
                        break;
                    case 5:
                        left[1] = 'I';
                        left[2] = 'T';
                        right[1] = 'I';
                        right[2] = 'T';
                        break;
                    case 4:
                        left[1] = 'G';
                        left[2] = 'E';
                        right[1] = 'G';
                        right[2] = 'E';
                        break;
                    case 3:
                        left[1] = 'S';
                        left[2] = 'P';
                        right[1] = 'S';
                        right[2] = 'P';
                        break;
                    case 8:
                        left[1] = 'D';
                        left[2] = 'A';
                        right[1] = 'D';
                        right[2] = 'A';
                        break;
                    case 0xb:
                        left[1] = 'P';
                        left[2] = 'L';
                        right[1] = 'P';
                        right[2] = 'L';
                        break;
                    case 0xc:
                        left[1] = 'R';
                        left[2] = 'U';
                        right[1] = 'R';
                        right[2] = 'U';
                        break;
                }
            }
        }
    }
    RegisterMusic(SoundStreamTable);
    InitSfx(DAT_0064ecd0, *(VARIPTR *)&DAT_0064eccc, "Audio\\Audio.cfg");
    MenuRegisterSoundFX(GetSfxId("SFX_MENUMOVE"), GetSfxId("SFX_MENUSELECT"), GetSfxId("SFX_MENUBACK"), GetSfxId("SFX_MENUNOENTRY"));
}

void SoundManager::ClearCutAudio() {
    if (m_CutsceneMusic == m_CurrentMusic) {
        SoundStopMusic();
        m_CurrentMusic = -1;
        m_PreSeekMusic = -1;
        m_MusicState = 2;
    }
    m_CutsceneMusic = -1;
}

void SoundManager::BeginLevel(leveldata_s *Lev, VARIPTR *Pntr, VARIPTR *End) {
    Reset();
    if (m_GoldMusic == -1) {
        m_GoldMusic = FindStreamByName("gold_mode");
    }
}

void SoundManager::Reset() {
    m_CurrentMusic = -1;
    m_PreSeekMusic = -1;
    m_MusicState = 1;
    m_MusicOverride = -1;
    m_CutsceneMusic = -1;
    m_SuppressMusicChange = 0.2f;
}

void SoundManager::ExitLevel(leveldata_s *Lev, int Completed) {
    ResetSounds();
    NuSoundStopSFX();
    NuEmptyFolded();
}

void SoundManager::ProcessEvenWhenPaused(gamepad_s *GamePad, NUPAD **Pad) {
    int quiet;
    int silent;
    float target;
    unsigned char vibration;

    quiet = 0;
    silent = 0;
    if (Game.GenFlags[0x39] != 0) {
        if ((DAT_00652cbc != NULL && (DAT_00652cbc->VortexJumping != 0 || DAT_00652cbc->LevelCompleteTimer != 0.0f)) ||
            (DAT_006517c0 != NULL && DAT_006517c0->FadeOutLevelNow != 0) || Game.Field438 != 0 ||
            (DAT_00648c40 != 0 && ((Credits *)DAT_00648c40)->m_FadingOut != 0)) {
            quiet = 1;
            silent = 1;
        }
        if (Game.Field3c0 != 0 && Game.DemoPan == 0) {
            quiet = 1;
        }
        if (Game.IsOnStatusScreen != 0 && DAT_006517c0 == NULL) {
            silent = 0;
        }
        target = 0.0f;
        if (quiet == 0) {
            target = 1.0f;
        }
        NewSeekHalfLife(&m_MusicFader, target, CALCPOW_0_3f);
        target = 0.0f;
        if (silent == 0) {
            target = 1.0f;
        }
        NewSeekHalfLife(&m_SoundFader, target, CALCPOW_0_3f);
        m_MusicFader = (1.0f - DAT_0065173c) * m_MusicFader;
        m_SoundFader = (1.0f - DAT_0065173c) * m_SoundFader;
        if (m_MusicFader != 1.0f) {
            SetMusicVolume(TheProfile.Preferences.MusicVol * m_MusicFader);
        }
        if (m_SoundFader != 1.0f) {
            SetSoundVolume(TheProfile.Preferences.SFXVol * m_SoundFader);
        }
        ProcessLevelMusic();
    }
    vibration = TheProfile.Preferences.Vibration != 0;
    m_VibrationOn = vibration;
    ((void (*)(int, NUPAD *))NuEmptyFolded)(0, m_VibrationOn ? jpad[0] : NULL);
    SoundUpdate(DAT_0069a9e8);
    NuSoundUpdate();
    if (Game.Field3c0 == 0 && silent == 0 && Game.Field438 == 0) {
        ResetSounds();
    }
}
