#pragma once

#include <array>
#include <RecSystem.h>

typedef struct rec_chall_scoredata_s {
	tstring music_name;
	rec_dif_t dif_type = REC_DIF_EASY;
	int level = 1;
	int score = 0;
} rec_chall_scoredata_st;

typedef struct rec_chall_savedata_s {
	std::array<rec_chall_scoredata_st, 4> now_score;
	int now_stage = 1;
	int best_score = 0;
	std::array<size_t, 13> list{0};
} rec_chall_savedata_st;

extern void RecChallReadData(rec_chall_savedata_st &dest);
extern void RecChallWriteData(const rec_chall_savedata_st &dest);
extern now_scene_t rec_challenge(rec_to_play_set_t &toPlay);
