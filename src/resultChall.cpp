
#include <RecSystem.h>
#include <resultChall.h>

now_scene_t RecResultChall(const rec_chall_savedata_c &view_data) {
	rec_cutin_c cutin;
	rec_bgm_system_g.SetMem(_T("song/The_Slow_Art_of_Becoming.culk"));
	rec_bgm_system_g.Play(true, true, true);
	cutin.SetIo(CUT_FRAG_OUT);
	while (1) {
		ClearDrawScreen(); /* 描画エリアここから */

		/* 背景 */
		/* 曲情報 */
		for (size_t i = 0; i < 3; i++) {
			DrawFormatString(5, 5 + i * 25, COLOR_WHITE, _T("%s / Lv.%d / score:%d / LvBonus:(pic_handle[%d])"),
				view_data.now_score[i].music_name.c_str(),
				view_data.now_score[i].level,
				view_data.now_score[i].score,
				view_data.now_score[i].level
			);
		}
		/* 総合スコア */
		DrawFormatString(5, 120, COLOR_WHITE, _T("Total Score:%d / Best Score:%d"),
			view_data.GetNowScore(),
			view_data.best_score
		);

		cutin.DrawCut();

		ScreenFlip(); /* 描画エリアここまで */

		//エンターが押された
		if (CheckHitKey(KEY_INPUT_RETURN) == 1 && cutin.IsClosing() == 0) {
			cutin.SetCutTipFg(CUTIN_TIPS_ON);
			cutin.SetTipNo();
			cutin.SetIo(CUT_FRAG_IN);
		}
		if (cutin.IsEndAnim()) {
			rec_bgm_system_g.Stop();
			break;
		}
		if (GetWindowUserCloseFlag(TRUE)) { return SCENE_EXIT; }
	}

	return SCENE_SELECT;
}
