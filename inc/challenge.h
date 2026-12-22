#pragma once

#include <array>
#include <RecSystem.h>

#define REC_CHALL_DIF_BONUS_1  1.00
#define REC_CHALL_DIF_BONUS_2  1.10
#define REC_CHALL_DIF_BONUS_3  1.20
#define REC_CHALL_DIF_BONUS_4  1.30
#define REC_CHALL_DIF_BONUS_5  1.35
#define REC_CHALL_DIF_BONUS_6  1.40
#define REC_CHALL_DIF_BONUS_7  1.45
#define REC_CHALL_DIF_BONUS_8  1.50
#define REC_CHALL_DIF_BONUS_9  1.55
#define REC_CHALL_DIF_BONUS_10 1.65
#define REC_CHALL_DIF_BONUS_11 1.80

#define REC_CHALL_STEP7_BORDER  125000
#define REC_CHALL_STEP8_BORDER  130000
#define REC_CHALL_STEP9_BORDER  140000
#define REC_CHALL_STEP10_BORDER 145000
#define REC_CHALL_STEP11_BORDER 160000

#define REC_CHALL_BRONZE1_BORDER 253000 /* Lv2  C */
#define REC_CHALL_BRONZE2_BORDER 279500 /* Lv3  C */
#define REC_CHALL_BRONZE3_BORDER 310500 /* Lv4  C */
#define REC_CHALL_SILVER1_BORDER 345750 /* Lv5  B */
#define REC_CHALL_SILVER2_BORDER 364000 /* Lv6  B */
#define REC_CHALL_SILVER3_BORDER 377500 /* Lv7  B */
#define REC_CHALL_GOLD1_BORDER   409950 /* Lv8  A */
#define REC_CHALL_GOLD2_BORDER   424100 /* Lv9  A */
#define REC_CHALL_GOLD3_BORDER   446750 /* Lv10 S */
#define REC_CHALL_PLATIM1_BORDER 608000 /* Lv11 B */
#define REC_CHALL_PLATIM2_BORDER 617000 /* Lv11 A */
#define REC_CHALL_PLATIM3_BORDER 631400 /* Lv11 R */

typedef struct rec_chall_scoredata_s {
	tstring music_name;
	rec_dif_t dif_type = REC_DIF_EASY;
	int level = 1;
	int score = 0;
} rec_chall_scoredata_st;

class rec_chall_savedata_c {
public:
	std::array<rec_chall_scoredata_st, 4> now_score;
	int now_section = 1;
	int best_score = 0;
	std::array<size_t, 13> list{0};

	bool ReadData(void);
	bool WriteData(void) const;
	int CalNextLevel(void) const;
	void SetScore(const tstring music_name, rec_dif_t dif, int lv, int score);
	int GetNowScore(void) const;
	void ResetList(void);
	void ResetScore(void);
};

extern now_scene_t rec_challenge(rec_to_play_set_t &toPlay);
