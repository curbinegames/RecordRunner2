
#if 1 /* define group */

/* include */

/* base include */
#include <cmath>
#include <array>
#include <DxLib.h>

/* curbine code include */
#include <dxcur.h>
#include <dxdraw.h>
#include <sancur.h>
#include <strcur.h>

/* rec system include */
#include <RecSystem.h>
#include <option.h>
#include <recr_cutin.h>
#include <RecSave.h>
#include <RecScoreFile.h>
#include <RecWindowRescale.h>
#include <challenge.h>
#include <resultChall.h>

/* rec play include */
#include <playbox.h>
#include <PlayAuto.h>
#include <PlayCamera.h>
#include <PlayNoteJudge.h>

/* rec sub include */
#include <RecordLoad2.h>
#include <recp_cal_ddif_2.h>
#include <result.h>

/* define */

#endif /* define group */

// #define REC_PLAY_DEBUG_ENABLE

#ifdef REC_PLAY_DEBUG_ENABLE
static int s_debug_num_1 = 0;
static int s_debug_num_2 = 0;
static int s_debug_num_3 = 0;
#endif

typedef rec_map_eff_data_t mapeff_t;

class rec_play_notepic_c {
private:
	struct {
		dxcur_pic_c notebase = dxcur_pic_c(L"picture/play/hit.png");
		dxcur_pic_c hitcircle[6] = {
			dxcur_pic_c(L"picture/play/hitc-G.png"),
			dxcur_pic_c(L"picture/play/hitc-R.png"),
			dxcur_pic_c(L"picture/play/hitc-B.png"),
			dxcur_pic_c(L"picture/play/hitc-Y.png"),
			dxcur_pic_c(L"picture/play/hitc-X.png"),
			dxcur_pic_c(L"picture/play/hitc-W.png"),
		};
		dxcur_pic_c catchi[3] = {};
		dxcur_pic_c up     = dxcur_pic_c(L"picture/play/up.png");
		dxcur_pic_c down   = dxcur_pic_c(L"picture/play/down.png");
		dxcur_pic_c left   = dxcur_pic_c(L"picture/play/left.png");
		dxcur_pic_c right  = dxcur_pic_c(L"picture/play/right.png");
		dxcur_pic_c bomb   = dxcur_pic_c(L"picture/play/bomb.png");
		dxcur_pic_c goust  = dxcur_pic_c(L"picture/play/goust.png");
	} pic;

public:
	rec_play_notepic_c(void) {
		switch (optiondata.catchColor) {
		case 0: /* RGB */
			this->pic.catchi[0].reload(_T("picture/play/catch_R.png"));
			this->pic.catchi[1].reload(_T("picture/play/catch_G.png"));
			this->pic.catchi[2].reload(_T("picture/play/catch_B.png"));
			break;
		case 1: /* pink only */
			this->pic.catchi[0].reload(_T("picture/play/catch_R.png"));
			this->pic.catchi[1].reload(_T("picture/play/catch_R.png"));
			this->pic.catchi[2].reload(_T("picture/play/catch_R.png"));
			break;
		}
	}

private:
	/**
	 * @return 0: 通常表示, 1: 非表示スキップ, 2:3秒ブレーク
	 */
	int CheckView(const rec_score_file_t &recfp, int Htime) const {
		int Vtime = recfp.mapeff.viewT.searchDataFront(Htime);
		int Ntime = recfp.time.now;
		if (IS_BETWEEN(Vtime, 3000, Htime - Ntime)) { return 2; } /* 3秒ブレーク */
		if ((Vtime + Ntime) <= Htime) { return 1; } /* 非表示スキップ */
		return 0;
	}

	/**
	 * @brief 描画するX位置を計算する
	 */
	int CalXpos(
		const rec_score_file_t &recfp, const rec_play_lanepos_t &lanePos,
		const note_box_2_t &note, int iLine
	) const {
		bool   XLockp = recfp.mapeff.lock.x.searchDataFront(note.hittime);
		int    Ntime  = recfp.time.now;
		double Speedp = recfp.mapeff.speedt[iLine].searchDataFront(note.hittime);
		const rec_map_eff_data_t &mapeff = recfp.mapeff;
		const rec_scrool_data_t &scrool = recfp.mapeff.scrool.nowData();

		int DrawX = 0;
		DrawX  = (2 * Speedp * (note.viewtime - scrool.speed * Ntime - scrool.basetime) / 5);
		DrawX += (XLockp ? note.xpos : lanePos.x[iLine]);
		return DrawX;
	}

	void DrawNotesBase(int x, int y, int cr, int lane, const dxcur_camera_c &camera, note_material mat) const {
		DxPic_t DrawID = 0;
		switch (mat) {
		case 1: /* TODO: enumにする */
		case 3:
		case 4:
		case 5:
		case 6:
			camera.drawpic(x, y, this->pic.notebase.handle());
			break;
		}
		switch (mat) {
		case 1:
			DrawID = this->pic.hitcircle[cr].handle();
			break;
		case 2:
			DrawID = this->pic.catchi[lane].handle();
			break;
		case 3:
			DrawID = this->pic.up.handle();
			break;
		case 4:
			DrawID = this->pic.down.handle();
			break;
		case 5:
			DrawID = this->pic.left.handle();
			break;
		case 6:
			DrawID = this->pic.right.handle();
			break;
		case 7:
			DrawID = this->pic.bomb.handle();
			break;
		case 8:
			DrawID = this->pic.goust.handle();
			break;
		}
		camera.drawpic(x, y, DrawID);
	}

	/**
	 * @return false: 3秒ブレーク判定, true: 継続判定
	 */
	bool DrawNoteOne(
		const rec_score_file_t &recfp, const rec_play_lanepos_t &lanePos,
		const dxcur_camera_c &camera, const note_box_2_t &note, int iLine
	) const {
		int ret = this->CheckView(recfp, note.hittime);
		if (ret == 2) { return false; } /* 3秒ブレーク */
		if (ret == 1) { return true;  } /* 非表示スキップ */

		bool YLockp = recfp.mapeff.lock.y.searchDataFront(note.hittime);
		int  DrawX  = this->CalXpos(recfp, lanePos, note, iLine);
		int  DrawY  = (YLockp ? note.ypos : lanePos.y[iLine]);

		this->DrawNotesBase(DrawX, DrawY, note.color, iLine, camera, note.object);
		return true;
	}

	void DrawNotesAll(
		const rec_score_file_t &recfp, const rec_play_lanepos_t &lanePos,
		const dxcur_camera_c &camera
	) const {
		for (int iLine = 0; iLine < 3; iLine++) {
			const cvec<note_box_2_t> &note = recfp.mapdata.note[iLine];
			for (size_t i = note.nowNo(); i < note.size(); i++) {
				if (!this->DrawNoteOne(recfp, lanePos, camera, note[i], iLine)) {
					break;
				}
			}
		}
	}

	void DrawGhostAll(
		const rec_score_file_t &recfp, const rec_play_lanepos_t &lanePos,
		const dxcur_camera_c &camera
	) const {
		const cvec<note_box_2_t> &gnote = recfp.mapeff.gnote;
		for (size_t i = gnote.nowNo(); i < gnote.size(); i++) {
			if (!this->DrawNoteOne(recfp, lanePos, camera, gnote[i], gnote[i].lane)) {
				break;
			}
		}
	}

public:
	/* TODO: ゴーストノーツは全表示で良いかも */
	/* TODO: てかレーンアイテム作りたい */
	void draw(
		const rec_score_file_t &recfp, const rec_play_lanepos_t &lanePos,
		const dxcur_camera_c &camera
	) const {
		this->DrawGhostAll(recfp, lanePos, camera);
		this->DrawNotesAll(recfp, lanePos, camera);
	}
};

class rec_play_back_pic_c {
private:
	int sky_baseX = 0;
	int ground_baseX = 0;
	dxcur_pic_c sky;
	dxcur_pic_c ground;
	dxcur_pic_c water;

public:
	rec_play_back_pic_c(void) = default;

	rec_play_back_pic_c(const rec_score_file_t &recfp) { this->reload(recfp); }

	rec_play_back_pic_c(const tstring &sky, const tstring &ground, const tstring &water) :
		sky(sky.c_str()), ground(ground.c_str()), water(water.c_str())
	{}

	void reload(const rec_score_file_t &recfp) {
		sky.reload(   recfp.nameset.sky.c_str()   );
		ground.reload(recfp.nameset.ground.c_str());
		water.reload( recfp.nameset.water.c_str() );
	}

	/* (ret / 100) */
	void update(
		const rec_map_eff_data_t &mapeff, const dxcur_camera_c &cam, const dxcur_camera_c &skycam
	) {
		double camX = 0;
		double camY = 0;
		double scrool = mapeff.scrool.nowData().speed;
		double speed3 = mapeff.speedt[3].nowData();
		double speed4 = mapeff.speedt[4].nowData();

		this->sky_baseX -= (int)(100 * speed3 * scrool);
		while (1) {
			camX = this->sky_baseX / 100;
			skycam.WorldToScreen(camX, camY);
			if (IS_BETWEEN(-WINDOW_SIZE_X * skycam.getZoom(), camX, 0)) { break; }
			if (camX > 0) {
				this->sky_baseX -= WINDOW_SIZE_X * 100;
			}
			if (camX < -WINDOW_SIZE_X * skycam.getZoom()) {
				this->sky_baseX += WINDOW_SIZE_X * 100;
			}
		}

		this->ground_baseX -= (int)(500 * speed4 * scrool);
		while (1) {
			camX = this->ground_baseX / 100;
			cam.WorldToScreen(camX, camY);
			if (IS_BETWEEN(-WINDOW_SIZE_X * cam.getZoom(), camX, 0)) { break; }
			if (camX > 0) {
				this->ground_baseX -= WINDOW_SIZE_X * 100;
			}
			if (camX < -WINDOW_SIZE_X * cam.getZoom()) {
				this->ground_baseX += WINDOW_SIZE_X * 100;
			}
		}
	}

	void draw(const int Yline[], const dxcur_camera_c &cam, const dxcur_camera_c &skycam) const {
		for (int loop = this->sky_baseX / 100; loop + skycam.getX() / 5 < 70000; loop += 640) {
			skycam.drawpic(loop, Yline[3] / 5 - 160, this->sky.handle());
		}
		for (int loop = this->ground_baseX / 100; loop + cam.getX() < 70000; loop += 640) {
			cam.drawpic(loop, Yline[3] - 400, this->ground.handle());
			cam.drawpic(loop, Yline[4] - 400, this->water.handle());
		}
	}
};

#pragma region ボーナス系

class rec_play_bonus_cover_c {
private:
	DxTime_t Stime = 0;
	int alpha = 0;
	dxcur_pic_c pic{_T("picture/Black.png")};

public:
	void draw(void) const {
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, this->alpha);
		RecRescaleDrawGraph(0, 0, this->pic.handle(), TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 255);
	}

	void update(DxTime_t Ntime) {
		this->alpha = lins_scale(1800, 127, 2000, 0, Ntime);
	}

	void setBonus(void) {
		this->Stime = GetNowCount();
	}
};

class rec_play_bonus_slight_c {
private:
	DxTime_t Stime = 0;

	int posX[24] = {};
	int posY[24] = {};
	size_t count = 0;

	dxcur_pic_c pic_list[3] = {
		dxcur_pic_c(_T("picture/play/Bonus-Smalllight1.png")),
		dxcur_pic_c(_T("picture/play/Bonus-Smalllight2.png")),
		dxcur_pic_c(_T("picture/play/Bonus-Smalllight3.png"))
	};
	DxPic_t using_pic = DXLIB_PIC_NULL;

public:
	void draw(void) const {
		DxTime_t Ntime = GetNowCount() - this->Stime;

		for (int i = 0; i < this->count; i++) {
			int posX = this->posX[i];
			int posY = this->posY[i];
			int alpha = lins(100, 720, 1000, -240, Ntime);
			alpha = maxs_2(pals(posY, 255, posY + 240, 0, alpha), 0);
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
			RecRescaleDrawGraph(posX, posY, using_pic, TRUE); /* TODO: 回転したい */
		}
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 255);
	}

	void setBonus(int mat) {
		int Bonus = -1;
		this->using_pic = this->pic_list[mat - 1].handle();
		this->Stime = GetNowCount();
		this->count = 6 * (4 - Bonus);

		for (int i = 0; i < 2; i++) {
			for (int j = 0; j < 3; j++) {
				for (int k = 0; k < 4 - Bonus; k++) {
					posX[12 * i + 4 * j + k] = j * 180 + this->Stime % (57137 + 29 * i + 67 * j + 127 * k) % 180;
					posY[12 * i + 4 * j + k] = i * 190 + this->Stime % (62843 + 37 * i + 67 * j + 157 * k) % 190;
				}
			}
		}
	}
};

class rec_play_bonus_blight_c {
private:
	DxTime_t Stime = 0;
	int alpha = 0;
	size_t count = 0;
	dxcur_pic_c pic{_T("picture/play/Bonus-Biglight.png")};

public:
	void draw(void) const {
		DxTime_t Ntime = GetNowCount() - this->Stime;
		if (Ntime < 100) { return; }
		if (1000 < Ntime) { return; }
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, this->alpha);
		for (int i = 0; i < this->count; i++) {
			double angle = Ntime / 200.0;
			angle += 3.14 * (180.0 / this->count) * i / 180.0;
			RecRescaleDrawRotaGraph(320, 240, 1, angle, this->pic.handle(), TRUE);
		}
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 255);
	}

	void update(DxTime_t Ntime) {
		if (IS_BETWEEN(100, Ntime, 1000)) {
			for (int i = 0; i < this->count; i++) {
				this->alpha = lins(500, 255, 1000, 0, maxs_2(Ntime, 500));
			}
		}
	}

	void setBonus(int mat) {
		this->count = mat;
		this->Stime = GetNowCount();
	}
};

class rec_play_bonus_ring_c {
private:
	DxTime_t Stime = 0;

	int LeftPos  = 0;
	int UpPos    = 0;
	int RightPos = 0;
	int DownPos  = 0;
	int alpha    = 0;

	dxcur_pic_c pic{_T("picture/play/Bonus-Ring.png")};

public:
	void draw(void) const {
		DxTime_t Ntime = GetNowCount() - this->Stime;
		if (Ntime < 100) { return; }
		if (1000 < Ntime) { return; }
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, this->alpha);
		RecRescaleDrawExtendGraph(this->LeftPos, this->UpPos, this->RightPos, this->DownPos, this->pic.handle(), TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 255);
	}

	void update(DxTime_t Ntime) {
		if (IS_BETWEEN(100, Ntime, 1000)) {
			this->LeftPos  = lins(100, 320 - 160, 1000, 320 - 240, Ntime);
			this->UpPos    = lins(100, 240 - 160, 1000, 240 - 240, Ntime);
			this->RightPos = lins(100, 320 + 160, 1000, 320 + 240, Ntime);
			this->DownPos  = lins(100, 240 + 160, 1000, 240 + 240, Ntime);
			this->alpha    = lins_scale(700, 255, 1000, 0, Ntime);
		}
	}

	void setBonus(void) {
		this->Stime = GetNowCount();
	}
};

class rec_play_bonus_flash_c {
private:
	DxTime_t Stime = 0;
	int alpha = 0;
	dxcur_pic_c pic{_T("picture/White.png")};

public:
	void draw(void) const {
		DxTime_t Ntime = GetNowCount() - this->Stime;
		if (Ntime < 100) { return; }
		if (300 < Ntime) { return; }
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, this->alpha);
		RecRescaleDrawGraph(0, 0, this->pic.handle(), TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 255);
	}

	void update(DxTime_t Ntime) {
		if (IS_BETWEEN(100, Ntime, 300)) {
			this->alpha = lins(100, 191, 300, 0, Ntime);
		}
	}

	void setBonus(void) {
		this->Stime = GetNowCount();
	}
};

class rec_play_bonus_text_c {
private:
	const int sizeX = 319;
	const int sizeY = 54;
	DxTime_t Stime = 0;

	int LeftPos  = 0;
	int UpPos    = 0;
	int RightPos = 0;
	int DownPos  = 0;
	int alpha    = 0;

	dxcur_pic_c pic_list[3] = {
		dxcur_pic_c(_T("picture/NOMISS.png"   )),
		dxcur_pic_c(_T("picture/FULLCOMBO.png")),
		dxcur_pic_c(_T("picture/PERFECT.png"  ))
	};
	DxPic_t using_pic = DXLIB_PIC_NULL;

public:
	void draw(void) const {
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, this->alpha);
		RecRescaleDrawExtendGraph(this->LeftPos, this->UpPos, this->RightPos, this->DownPos, this->using_pic, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 255);
	}

	void update(DxTime_t Ntime) {
		if (Ntime < 1800) {
			this->LeftPos  = lins_scale(0, 320 - sizeX * 8 / 2, 100, 320 - sizeX / 2, Ntime);
			this->UpPos    = lins_scale(0, 240 - sizeY * 8 / 2, 100, 240 - sizeY / 2, Ntime);
			this->RightPos = lins_scale(0, 320 + sizeX * 8 / 2, 100, 320 + sizeX / 2, Ntime);
			this->DownPos  = lins_scale(0, 240 + sizeY * 8 / 2, 100, 240 + sizeY / 2, Ntime);
			this->alpha    = 255;
		}
		else { /* (1800 <= NTime) */
			int LeftPos  = lins_scale(2000, 320 - sizeX, 1800, 320 - sizeX / 2, Ntime);
			int UpPos    = lins_scale(2000, 240 - sizeY, 1800, 240 - sizeY / 2, Ntime);
			int RightPos = lins_scale(2000, 320 + sizeX, 1800, 320 + sizeX / 2, Ntime);
			int DownPos  = lins_scale(2000, 240 + sizeY, 1800, 240 + sizeY / 2, Ntime);
			int alpha    = lins_scale(1800, 255, 2000, 0, Ntime);
		}
	}

	void setBonus(int mat) {
		this->using_pic = this->pic_list[mat - 1].handle();
		this->Stime = GetNowCount();
	}
};

class rec_play_bonus_snd_c {
private:
	dxcur_snd_c snd[3] = {
		dxcur_snd_c(_T("sound/a-nomiss.mp3"   )),
		dxcur_snd_c(_T("sound/a-fullcombo.mp3")),
		dxcur_snd_c(_T("sound/a-perfect.mp3"  ))
	};

public:
	rec_play_bonus_snd_c(void) {
		ChangeVolumeSoundMem(optiondata.SEvolume * 255 / 10, this->snd[0].handle());
		ChangeVolumeSoundMem(optiondata.SEvolume * 255 / 10, this->snd[1].handle());
		ChangeVolumeSoundMem(optiondata.SEvolume * 255 / 10, this->snd[2].handle());
	}

	void setBonus(int mat) {
		this->snd[mat - 1].PlaySound();
	}
};

class rec_play_bonus_c {
private:
	bool enable = false;
	DxTime_t Stime = 0;

	rec_play_bonus_cover_c  g_bonus_cover;
	rec_play_bonus_slight_c g_bonus_slight;
	rec_play_bonus_blight_c g_bonus_blight;
	rec_play_bonus_ring_c   g_bonus_ring;
	rec_play_bonus_flash_c  g_bonus_flash;
	rec_play_bonus_text_c   g_bonus_text;
	rec_play_bonus_snd_c    g_bonus_snd;

public:
	void draw(void) const {
		if (!this->enable) { return; }
		g_bonus_cover.draw();
		g_bonus_slight.draw();
		g_bonus_blight.draw();
		g_bonus_ring.draw();
		g_bonus_flash.draw();
		g_bonus_text.draw();
	}

	void update(void) {
		if (!this->enable) { return; }
		DxTime_t Ntime = GetNowCount() - this->Stime;
		if (2000 < Ntime) {
			this->enable = false;
			return;
		}
		g_bonus_cover.update(Ntime);
		g_bonus_blight.update(Ntime);
		g_bonus_ring.update(Ntime);
		g_bonus_flash.update(Ntime);
		g_bonus_text.update(Ntime);
	}

	void setBonus(const rec_play_judge_t &judge) {
		int mat = 0;
		if (judge.miss > 0) { return; }
		if (judge.safe > 0) {
			mat = 1;
		}
		else if (judge.good > 0) {
			mat = 2;
		}
		else {
			mat = 3;
		}
		this->Stime = GetNowCount();
		this->enable = true;
		g_bonus_snd.setBonus(mat);
		g_bonus_cover.setBonus();
		g_bonus_slight.setBonus(mat);
		g_bonus_blight.setBonus(mat);
		g_bonus_ring.setBonus();
		g_bonus_flash.setBonus();
		g_bonus_text.setBonus(mat);
	}
};

#pragma endregion ボーナス系

#pragma region sub action

static void RecResetPlayPartNum(short LineMoveN[]) {
	LineMoveN[0] = 0;
	LineMoveN[1] = 0;
	LineMoveN[2] = 0;
	return;
}

static void RecResetPlayRecfpMapeffNum(rec_map_eff_data_t &mapeff) {
	mapeff.camera.resetNo();
	mapeff.scrool.resetNo();
	mapeff.carrow.resetNo();
	mapeff.move.y[0].resetNo();
	mapeff.move.y[1].resetNo();
	mapeff.move.y[2].resetNo();
	mapeff.move.y[3].resetNo();
	mapeff.move.y[4].resetNo();
	mapeff.move.x[0].resetNo();
	mapeff.move.x[1].resetNo();
	mapeff.move.x[2].resetNo();
	mapeff.chamo[0].resetNo();
	mapeff.chamo[1].resetNo();
	mapeff.chamo[2].resetNo();
	mapeff.fall.resetNo();
	mapeff.lock.x.resetNo();
	mapeff.lock.y.resetNo();
	mapeff.viewT.resetNo();
	mapeff.speedt[0].resetNo();
	mapeff.speedt[1].resetNo();
	mapeff.speedt[2].resetNo();
	mapeff.speedt[3].resetNo();
	mapeff.speedt[4].resetNo();
	mapeff.Movie.resetNo();
	mapeff.viewLine.resetNo();
	return;
}

static void RecResetPlayObjectNum(rec_score_file_t &recfp) {
	recfp.mapdata.note[0].resetNo();
	recfp.mapdata.note[1].resetNo();
	recfp.mapdata.note[2].resetNo();
	return;
}

static void Getxxxpng(tstring &str, int num) {
	str += num / 100 + '0';
	str += num / 10 % 10 + '0';
	str += num % 10 + '0';
	str += _T(".png");
}

static void recSetLine(int line[], cvec<rec_mapeff_move_st> move[], int Ntime, int loop) {
	for (int iLine = 0; iLine < loop; iLine++) {
		line[iLine] =
			(int)movecal_scale(
				move[iLine].nowData().mode,
				move[iLine].nowData().Stime,
				move[iLine].offsetData(-1).pos,
				move[iLine].nowData().Etime,
				move[iLine].nowData().pos, Ntime);
	}
}

class rec_play_item_c {
	std::vector<DxPic_t> vec;

public:
	rec_play_item_c(void) = default;

	rec_play_item_c(const tstring &folderPath) {
		this->reload(folderPath);
	}

	~rec_play_item_c() {
		this->clear();
	}

	void reload(const tstring &folderPath) {
		DxPic_t handbuf;
		tstring strbuf;
		this->clear();
		for (size_t i = 0; i < 1000; i++) {
			strbuf = folderPath;
			Getxxxpng(strbuf, i);
			handbuf = LoadGraph(strbuf.c_str());
			if (handbuf == -1) { break; }
			this->vec.push_back(handbuf);
		}
	}

	void clear(void) {
		for (size_t i = 0; i < this->vec.size(); i++) {
			DeleteGraph(this->vec[i]);
		}
		this->vec.clear();
	}

	const std::vector<DxPic_t> &GetItemList(void) const {
		return vec;
	}

	DxPic_t handle(size_t index) const {
		if (this->vec.size() <= index) { return DXLIB_PIC_NULL; }
		return this->vec[index];
	}
};

static void PlayDrawItem(
	const rec_map_eff_data_t &mapeff, int Ntime, int Xmidline,
	const dxcur_camera_c &camera_c, const rec_play_item_c &item
) {
	int drawA;
	int drawX;
	int drawY;
	int drawS;
	int drawR;
	rec_play_xy_set_t camera;
	camera.x = camera_c.getX();
	camera.y = camera_c.getY();
	for (size_t i = mapeff.Movie.nowNo(); i < mapeff.Movie.size(); i++) {
		const item_box &pMovie = mapeff.Movie.at(i);
		if ((Ntime < pMovie.starttime) || (pMovie.endtime < Ntime)) { continue; }
		//base setting
		drawA = (int)movecal(pMovie.movemode,
			pMovie.starttime, pMovie.startalpha,
			pMovie.endtime, pMovie.endalpha, Ntime);
		drawX = (int)movecal(pMovie.movemode,
			pMovie.starttime, pMovie.startXpos,
			pMovie.endtime, pMovie.endXpos, Ntime);
		drawY = (int)movecal(pMovie.movemode,
			pMovie.starttime, pMovie.startYpos,
			pMovie.endtime, pMovie.endYpos, Ntime);
		drawS = (int)movecal(pMovie.movemode,
			pMovie.starttime, pMovie.startsize,
			pMovie.endtime, pMovie.endsize, Ntime);
		drawR = (int)movecal(pMovie.movemode,
			pMovie.starttime, pMovie.startrot,
			pMovie.endtime, pMovie.endrot, Ntime);
		//material setting
		if (pMovie.eff.lock == 1) { drawY -= 25; }
		if (pMovie.eff.bpm_alphr == 1) {
			drawA = lins(0, drawA, 60000 / mapeff.v_BPM.nowData(), 0,
				(Ntime - mapeff.v_BPM.nowDataTime()) % (int)(60000 / mapeff.v_BPM.nowData()));
		}
		if (pMovie.eff.chara_alphr == 1) {
			drawA = lins(320, drawA, 60, 0, betweens(60, abss(Xmidline, drawX), 320));
		}
		if (pMovie.eff.bpm_size == 1) {
			drawS = pals(60000 / mapeff.v_BPM.nowData(), drawS / 2.0, 0, drawS,
				(Ntime - mapeff.v_BPM.nowDataTime()) % (int)(60000 / mapeff.v_BPM.nowData()));
		}
		if (pMovie.eff.edge_size == 1) {
			drawS = betweens(0, lins(540, drawS, 640, 0, drawX), drawS);
			drawS = betweens(0, lins(100, drawS, 0, 0, drawX), drawS);
		}
		//drawing
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, drawA);
		if (pMovie.eff.lock == 1) {
			RecRescaleDrawDeformationPic(
				drawX, drawY, drawS / 100.0, drawS / 100.0, drawR, item.handle(pMovie.ID)
			);
		}
		else {
			camera_c.drawpicDeformationDeg(drawX, drawY, drawS / 100.0, drawR, item.handle(pMovie.ID));
		}
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
	}
}

static int GetRemainNotes(rec_play_judge_t judge, int Notes) {
	return Notes - judge.just - judge.good - judge.safe - judge.miss;
}

static int GetHighScore(const rec_to_play_set_t &ps) {
	tstring fileName;
	rec_save_score_t scoreBuf;
	RecGetMusicFolderName(fileName, ps.packNo, ps.musicNo);
	RecSaveReadScoreOneDif(scoreBuf, fileName, (rec_dif_t)ps.dif);
	return scoreBuf.score;
}

static void RecPlayStepCameraNum(cvec<rec_camera_data_t> &camera, DxTime_t Ntime) {
	while (!camera.isEndNo() && camera.offsetData(1).starttime <= Ntime) {
		camera.stepNo();
	}
}

static void RecPlayStepMovieNum(cvec<item_box> &movie, DxTime_t Ntime) {
	if (optiondata.backbright == 0) { return; }
	if (movie.size() == 0) { return; }
	while (!movie.isEndNo() && movie.nowData().endtime <= Ntime) { movie.stepNo(); }
}

static void RecPlayStepGuideLineNum(
	short guideN[], const cvec<rec_mapeff_move_st> ymove[], DxTime_t Ntime
) {
	for (int iLane = 0; iLane < 3; iLane++) {
		while (
			guideN[iLane] + 1 < ymove[iLane].size() &&
			((ymove[iLane].at(guideN[iLane]).Stime >= 0 &&
			ymove[iLane].at(guideN[iLane]).Etime <= Ntime) ||
			ymove[iLane].at(guideN[iLane]).mode == 4))
		{
			guideN[iLane]++;
		}
	}
	return;
}

static void RecPlayStepMoveNum(cvec<rec_mapeff_move_st> &move, DxTime_t Ntime) {
	while (!move.isEndNo() && move.nowData().Etime <= Ntime) { move.stepNo(); }
}

static void RecPlayStepAllNum(rec_score_file_t &recfp, short *guideN) {
	recfp.mapeff.gnote.stepNoTime(recfp.time.now);

	/* chamo */
	recfp.mapeff.chamo[0].stepNoTime(recfp.time.now);
	recfp.mapeff.chamo[1].stepNoTime(recfp.time.now);
	recfp.mapeff.chamo[2].stepNoTime(recfp.time.now);

	/* speedt */
	recfp.mapeff.speedt[0].stepNoTime(recfp.time.now);
	recfp.mapeff.speedt[1].stepNoTime(recfp.time.now);
	recfp.mapeff.speedt[2].stepNoTime(recfp.time.now);

	recfp.mapeff.v_BPM.stepNoTime(recfp.time.now);
	RecPlayStepCameraNum(recfp.mapeff.camera, recfp.time.now);
	recfp.mapeff.scrool.stepNoTime(recfp.time.now);
	RecPlayStepMovieNum(recfp.mapeff.Movie, recfp.time.now);
	RecPlayStepGuideLineNum(guideN, recfp.mapeff.move.y, recfp.time.now);
	recfp.mapeff.carrow.stepNoTime(recfp.time.now);
	recfp.mapeff.lock.x.stepNoTime(recfp.time.now);
	recfp.mapeff.lock.y.stepNoTime(recfp.time.now);
	recfp.mapeff.viewT.stepNoTime(recfp.time.now);
	recfp.mapeff.viewLine.stepNoTime(recfp.time.now);
	RecPlayStepMoveNum(recfp.mapeff.move.y[0], recfp.time.now);
	RecPlayStepMoveNum(recfp.mapeff.move.y[1], recfp.time.now);
	RecPlayStepMoveNum(recfp.mapeff.move.y[2], recfp.time.now);
	RecPlayStepMoveNum(recfp.mapeff.move.x[0], recfp.time.now);
	RecPlayStepMoveNum(recfp.mapeff.move.x[1], recfp.time.now);
	RecPlayStepMoveNum(recfp.mapeff.move.x[2], recfp.time.now);

	if (optiondata.backbright != 0) {
		recfp.mapeff.speedt[3].stepNoTime(recfp.time.now);
		recfp.mapeff.fall.stepNoTime(recfp.time.now);
		RecPlayStepMoveNum(recfp.mapeff.move.y[3], recfp.time.now);
		RecPlayStepMoveNum(recfp.mapeff.move.y[4], recfp.time.now);
	}
	return;
}

/* キー入力 */
static void RecPlayActSubKey(
	rec_score_file_t &recfp, int AutoFlag, int &StopFrag, short LineMoveN[]
) {
	InputAllKeyHold();
	if (AutoFlag == 1) {
		switch (GetKeyPushOnce()) {
		case KEY_INPUT_SPACE:
			(StopFrag) *= -1;
			if (StopFrag == 1) { rec_bgm_system_g.Stop(); }
			else {
				rec_bgm_system_g.SetCurrentPosition((int)((double)recfp.time.now / 1000.0 * REC_DEFAULT_MUSIC_SAMPLE_RATE));
				rec_bgm_system_g.Play(true, false, false);
			}
			break;
		default:
			break;
		}
	}

	if (StopFrag != 1) { return; }

	switch (GetKeyPushOnce()) {
	case KEY_INPUT_LEFT:
		recfp.time.now = maxs_2(recfp.time.now - 10000, 0);
		RecResetPlayObjectNum(recfp);
		RecResetPlayRecfpMapeffNum(recfp.mapeff);
		RecResetPlayPartNum(LineMoveN);
		for (int iLane = 0; iLane < 3; iLane++) {
			while (recfp.mapdata.note[iLane].nowData().hittime < recfp.time.now &&
				(recfp.mapdata.note[iLane].nowNo() + 1) < recfp.mapdata.note[iLane].size())
			{
				recfp.mapdata.note[iLane].stepNo();
			}
		}
		break;
	case KEY_INPUT_RIGHT:
		recfp.time.now += 10000;
		for (int iLane = 0; iLane < 3; iLane++) {
			while (recfp.mapdata.note[iLane].nowData().hittime < recfp.time.now &&
				(recfp.mapdata.note[iLane].nowNo() + 1) < recfp.mapdata.note[iLane].size())
			{
				recfp.mapdata.note[iLane].stepNo();
			}
		}
		break;
	default:
		break;
	}
	return;
}

static void RacPlayDrawFieldGrid(const dxcur_camera_c &camera) {
	double worldLeft  = -50;
	double worldUp    = -50;
	double worldRight = WINDOW_SIZE_X + 50;
	double worldDown  = WINDOW_SIZE_Y + 50;
	int leftNum  = 0;
	int upNum    = 0;
	int rightNum = 0;
	int downNum  = 0;
	camera.ScreenToWorld(worldLeft,  worldUp);
	camera.ScreenToWorld(worldRight, worldDown);
	leftNum  = (worldLeft  - 160) / 50;
	upNum    = (worldUp    - 108) / 50;
	rightNum = (worldRight - 160) / 50;
	downNum  = (worldDown  - 108) / 50;
	for (int inum = upNum; inum <= downNum; inum++) {
		double drawX = 30;
		double drawY = 50 * inum + 8 + 100;
		camera.WorldToScreen(drawX, drawY);
		DrawFormatString(30 * WINDOW_SIZE_X / OLD_WINDOW_SIZE_X, drawY, COLOR_WHITE, _T("%d"), inum);
	}
	for (int inum = leftNum; inum <= rightNum; inum++) {
		double drawX = 50 * inum + 160;
		double drawY = 108;
		camera.WorldToScreen(drawX, drawY);
		DrawFormatString(drawX, 108 * WINDOW_SIZE_Y / OLD_WINDOW_SIZE_Y, COLOR_WHITE, _T("%d"), inum);
	}
	return;
}

/* キャッチ判定に使う数値を計算 */
static void RecPlayCalLaneTrack(int LaneTrack[], const rec_play_key_hold_c &keyhold, int charaput, int Ntime) {
	LaneTrack[charaput] = Ntime;
	if (keyhold.IsMidAction()) { LaneTrack[1] = Ntime; }
	else if (keyhold.IsUpAction()) { LaneTrack[0] = Ntime; }
	else if (keyhold.IsDownAction()) { LaneTrack[2] = Ntime; }
	if (LaneTrack[0] <= LaneTrack[2]) { LaneTrack[1] = maxs_2(LaneTrack[1], LaneTrack[0]); }
	else { LaneTrack[1] = maxs_2(LaneTrack[1], LaneTrack[2]); } 
	return;
}

/**
 * @brief rssファイルを新たに作るかどうかの判定をする。
 * @param[in] mapPath マップのパス
 * @param[in] shift 作成指定
 * @return bool 作成フラグ
 */
static bool RecPlayMakeRssCheck(const tstring &mapPath, int shift) {
	FILE *fp = nullptr;
	if (shift == 1) { return true; }
	if ((_wfopen_s(&fp, mapPath.c_str(), _T("rb")) != 0) || (fp == nullptr)) { return true; }
	fclose(fp);
	return false;
}

#pragma endregion sub action

#if 1 /* Guide Line */

/**
 * moveのデータ内の時間timeにおける位置を取得する
 */
static int RecMapGetPosFromMove(const cvec<rec_mapeff_move_st> &move, int time) {
	int ret = 0;
	int offset = 1;

	/* offsetを計算 */
	while (
		offset + 1 < move.size() &&
		IS_BETWEEN(0, move.at(offset).Etime, time)
	) {
		offset++;
	}

	/* 最初のStimeに達していなかったら初期値を帰す */
	if (move.at(offset).Stime < 0) {
		return move.at(offset - 1).pos;
	}

	/* offsetのEtimeとStimeが逆転してて、NtimeがStimeに達していなかったら一つ前のposを取る */
	if (move.at(offset).Etime <= move.at(offset).Stime) {
		if (time < move.at(offset).Stime) {
			return move.at(offset - 1).pos;
		}
		else {
			return move.at(offset).pos;
		}
	}

	/* move中ならその区間の位置を返す */
	if (IS_BETWEEN(0, move.at(offset).Stime, time) && move.at(offset).Etime > time) {
		return movecal(move.at(offset).mode,
			move.at(offset).Stime,
			move.at(offset - 1).pos,
			move.at(offset).Etime, move.at(offset).pos,
			time);
	}

	/* 末尾に達していたら末尾のposを返す */
	if (offset + 1 == move.size() && move.at(offset).Etime <= time) {
		return move.at(offset).pos;
	}

	return move.at(offset - 1).pos;

	return ret;
}

static void RecPlayGetTimeLanePosBase(int *DrawX, int *DrawY, const rec_move_all_set_t *move,
	const rec_play_lanepos_t *lanePos, double speedt, bool Ylock, const rec_scrool_data_t &scrool,
	int Ntime, int Ptime, int lane
) {
	/* TODO: 今後使うから消すな */
	const double scroolSpeed = scrool.speed;
	const double scroolBaseTime = scrool.basetime;

	*DrawY = (Ylock ? RecMapGetPosFromMove(move->y[lane], Ptime) : lanePos->y[lane]) + 15;

	/* TODO: スクロールの考慮ができていない、てかVtime作りたい */
	*DrawX = (int)((speedt * 20 * (Ptime - Ntime) + 5000) / 50) + 50;
	*DrawX += lanePos->x[lane] - 150 + 15;
	return;
}

static void RecPlayGetTimeLanePos(int *retX, int *retY, const rec_map_eff_data_t *mapeff,
	const rec_play_lanepos_t *lanePos, int iLine, int Ntime, int Ptime)
{
	/* TODO: 関数まとめ */
	RecPlayGetTimeLanePosBase(retX, retY, &mapeff->move, lanePos,
		mapeff->speedt[iLine].searchDataFront(Ptime),
		mapeff->lock.y.searchDataFront(Ptime),
		mapeff->scrool.nowData(), Ntime, Ptime, iLine);
}

void RecPlayDrawGuideBorder(
	const rec_score_file_t *recfp, const dxcur_camera_c &camera_pos, const rec_play_lanepos_t *lanePos
) {
	int Ptime = 0;
	int pnum  = 0;
	DxTime_t Ntime = recfp->time.now;
	static const uint divColor = 20;

	/* Ntime以上のPスポットを計算したい */
	/* Pスポットとなりえる配列は[offset, offset + 60000 / (bpm / 4), offset + 2 * 60000 / (bpm / 4), ...] */
	/* これは等差数列、初項 = offset, 公差 = 240000 / bpm, Pスポット = 初項 + n * 公差, (ここでは、nは0スタート) */
	/* Ntime <= Pスポット となるような最小のPスポットがほしい */
	/* Ntime <= 初項 + n * 公差 */
	/* Ntime - 初項 <= n * 公差 */
	/* (Ntime - 初項) / 公差 <= n */
	/* roundup((Ntime - 初項) / 公差) = n */
	/* roundup((Ntime - offset) / (240000 / bpm)) = n */
	/* roundup((Ntime - offset) * bpm / 240000) = n */
	pnum = (Ntime - recfp->time.offset) * recfp->mapdata.bpm / 24000;
	pnum = maxs_2(pnum, 0);
	if ((pnum % 10) != 0) { pnum = pnum / 10 + 1; }
	else { pnum = pnum / 10; }

	for (uint iNum = 0; iNum < 7; iNum++) {
		int posX1 = 0;
		int posY1 = 0;
		int posX2 = 0;
		int posY2 = 0;
		int posX3 = 0;
		int posY3 = 0;

		/* 位置計算 */
		Ptime = recfp->time.offset + 240000 * (pnum + iNum) / recfp->mapdata.bpm;

		if (!recfp->mapeff.viewLine.searchDataFront(Ptime)) { continue; }
		if (recfp->time.end < Ptime) { return; }

		RecPlayGetTimeLanePos(&posX1, &posY1, &recfp->mapeff, lanePos, 0, Ntime, Ptime);
		RecPlayGetTimeLanePos(&posX2, &posY2, &recfp->mapeff, lanePos, 1, Ntime, Ptime);
		RecPlayGetTimeLanePos(&posX3, &posY3, &recfp->mapeff, lanePos, 2, Ntime, Ptime);

		if (abss(posY1, posY2) < 25) {
			posY1 = posY2 - 20;
			posX1 = posX2;
		}
		if (abss(posY3, posY2) < 25) {
			posY3 = posY2 + 25;
			posX3 = posX2;
		}

		for (uint idraw = 0; idraw < divColor; idraw++) {
			int drawX  = lins( 0, posX1, divColor    , posX2, idraw);
			int drawY  = lins( 0, posY1, divColor    , posY2, idraw);
			int drawX2 = lins(-1, posX1, divColor - 1, posX2, idraw);
			int drawY2 = lins(-1, posY1, divColor - 1, posY2, idraw);
			int hueP   = lins( 0,     0, divColor - 1,    96, idraw);
			DrawLineRecField(
				camera_pos, drawX, drawY, drawX2, drawY2,
				GetColorCurRainbow(hueP, 100, 100), optiondata.barThick
			);
		}
		for (uint idraw = 0; idraw < divColor; idraw++) {
			int drawX  = lins( 0, posX2, divColor    , posX3, idraw);
			int drawY  = lins( 0, posY2, divColor    , posY3, idraw);
			int drawX2 = lins(-1, posX2, divColor - 1, posX3, idraw);
			int drawY2 = lins(-1, posY2, divColor - 1, posY3, idraw);
			int hueP   = lins( 0,    96, divColor - 1,   192, idraw);
			DrawLineRecField(
				camera_pos, drawX, drawY, drawX2, drawY2,
				GetColorCurRainbow(hueP, 100, 100), optiondata.barThick
			);
		}
	}
	return;
}

#define RET_DRAW       0
#define RET_DISABLE    1
#define RET_OVERSCREEN 2
#define RET_FINISH     3

/* ラスライン */
static int PlayShowLastGuideLine(const rec_map_eff_data_t *mapeff, const cvec<rec_mapeff_move_st> &Ymove,
	const rec_play_lanepos_t *lanePos, const dxcur_camera_c &camera_c,
	int Line, int iDraw, int drawC, int Ntime, bool viewEn)
{
	int drawLeft = 0;
	int drawRight = 0;
	int drawY1 = 0;
	int drawY2 = 0;
	RecPlayGetTimeLanePos(&drawLeft, &drawY1, mapeff, lanePos, Line, Ntime, Ymove.lastData().Etime);
	drawRight = 1280 - camera_c.getX();
	drawY2    = drawY1;
	if (960 < drawLeft) { return RET_FINISH; }
	if (!viewEn) { return RET_FINISH; }
	DrawLineRecField(camera_c, drawLeft, drawY1, drawRight, drawY2, drawC, optiondata.lineThick);
	return RET_FINISH;
}

/* スタートライン */
static int PlayShowStartGuideLine(const rec_map_eff_data_t *mapeff, const cvec<rec_mapeff_move_st> &Ymove,
	const rec_play_lanepos_t *lanePos, const dxcur_camera_c &camera_c,
	int Line, int drawC, int Ntime, bool viewEn)
{
	int drawLeft = 0;
	int drawRight = 0;
	int drawY1 = 0;
	int drawY2 = 0;
	RecPlayGetTimeLanePos(&drawRight, &drawY2, mapeff, lanePos, Line, Ntime, Ymove[0].Stime);
	drawLeft = 0 - camera_c.getX();
	drawY1   = drawY2;
	if (960 < drawLeft) { return RET_OVERSCREEN; }
	if (!viewEn) { return RET_DISABLE; }
	DrawLineRecField(camera_c, drawLeft, drawY1, drawRight, drawY2, drawC, optiondata.lineThick);
	return RET_DRAW;
}

/* move繋ぎライン */
static int PlayShowChainGuideLine(const rec_map_eff_data_t *mapeff, const cvec<rec_mapeff_move_st> &Ymove,
	const rec_play_lanepos_t *lanePos, const dxcur_camera_c &camera_c,
	int Line, int iDraw, int drawC, int Ntime, bool viewEn)
{
	int drawLeft = 0;
	int drawRight = 0;
	int drawY1 = 0;
	int drawY2 = 0;
	RecPlayGetTimeLanePos(&drawLeft,  &drawY1, mapeff, lanePos, Line, Ntime, Ymove[iDraw - 1].Etime);
	RecPlayGetTimeLanePos(&drawRight, &drawY2, mapeff, lanePos, Line, Ntime, Ymove[iDraw].Stime);
	drawY2 = drawY1;
	if (960 < drawLeft) { return RET_OVERSCREEN; }
	if (!viewEn) { return RET_DISABLE; }
	DrawLineRecField(camera_c, drawLeft, drawY1, drawRight, drawY2, drawC, optiondata.lineThick);
	return RET_DRAW;
}

/* moveライン */
static int PlayShowMovingGuideLine(const rec_map_eff_data_t *mapeff, const cvec<rec_mapeff_move_st> &Ymove,
	const rec_play_lanepos_t *lanePos, const dxcur_camera_c &camera_c,
	int Line, int iDraw, int drawC, int Ntime, bool viewEn)
{
	int drawLeft = 0;
	int drawRight = 0;
	int drawY1 = 0;
	int drawY2 = 0;
	RecPlayGetTimeLanePos(&drawLeft,  &drawY1, mapeff, lanePos, Line, Ntime, Ymove[iDraw].Stime);
	RecPlayGetTimeLanePos(&drawRight, &drawY2, mapeff, lanePos, Line, Ntime, Ymove[iDraw].Etime);
	if (960 < drawLeft) { return RET_OVERSCREEN; }
	if (!viewEn) { return RET_DISABLE; }
	DrawLineCurveRecField(
		camera_c, drawLeft, drawY1, drawRight, drawY2, Ymove[iDraw].mode, drawC, optiondata.lineThick
	);
	return RET_DRAW;
}

/* move後直角ライン */
static int PlayShowOuterGuideLine(const rec_map_eff_data_t *mapeff, const cvec<rec_mapeff_move_st> &Ymove,
	const rec_play_lanepos_t *lanePos, const dxcur_camera_c &camera_c,
	int Line, int iDraw, int drawC, int Ntime, bool viewEn)
{
	int drawLeft = 0;
	int drawRight = 0;
	int drawY1 = 0;
	int drawY2 = 0;
	RecPlayGetTimeLanePos(&drawLeft,  &drawY1, mapeff, lanePos, Line, Ntime, Ymove[iDraw].Stime);
	RecPlayGetTimeLanePos(&drawRight, &drawY2, mapeff, lanePos, Line, Ntime, Ymove[iDraw].Etime);
	if (960 < drawLeft) { return RET_DISABLE; } // TODO: 止血コード、本来RET_OVERSCREEN
	if (!viewEn) { return RET_DISABLE; }
	DrawLineCurveRecField(
		camera_c, drawLeft, drawY1, drawRight, drawY2, Ymove[iDraw].mode, drawC, optiondata.lineThick
	);
	return RET_DRAW;
}

/* move前直角ライン */
static int PlayShowInnerGuideLine(const rec_map_eff_data_t *mapeff, const cvec<rec_mapeff_move_st> &Ymove,
	const rec_play_lanepos_t *lanePos, const dxcur_camera_c &camera_c,
	int Line, int iDraw, int drawC, int Ntime, bool viewEn)
{
	int drawLeft = 0;
	int drawRight = 0;
	int drawY1 = 0;
	int drawY2 = 0;
	RecPlayGetTimeLanePos(&drawLeft,  &drawY1, mapeff, lanePos, Line, Ntime, Ymove[iDraw].Stime);
	RecPlayGetTimeLanePos(&drawRight, &drawY2, mapeff, lanePos, Line, Ntime, Ymove[iDraw].Stime + 1);
	if (960 < drawLeft) { return RET_DISABLE; } // TODO: 止血コード、本来RET_OVERSCREEN
	if (!viewEn) { return RET_DISABLE; }
	DrawLineRecField(camera_c, drawLeft, drawY1, drawRight, drawY2, drawC, optiondata.lineThick);
	return RET_DRAW;
}

/* 通常ライングループ(move後直角ライン+move繋ぎライン+move前直角ライン+moveライン) */
static int PlayShowGuideLineStandard(const rec_map_eff_data_t *mapeff, const cvec<rec_mapeff_move_st> &Ymove,
	const rec_play_lanepos_t *lanePos, const dxcur_camera_c &camera_c,
	int Line, int iDraw, int drawC, int Ntime, bool viewEn)
{
	int ret = 0;
	ret = PlayShowOuterGuideLine(mapeff, Ymove, lanePos, camera_c, Line, iDraw, drawC, Ntime, viewEn);
	if (ret == RET_OVERSCREEN) { return RET_OVERSCREEN; }
	ret = PlayShowChainGuideLine(mapeff, Ymove, lanePos, camera_c, Line, iDraw, drawC, Ntime, viewEn);
	if (ret == RET_OVERSCREEN) { return RET_OVERSCREEN; }
	ret = PlayShowInnerGuideLine(mapeff, Ymove, lanePos, camera_c, Line, iDraw, drawC, Ntime, viewEn);
	if (ret == RET_OVERSCREEN) { return RET_OVERSCREEN; }
	return PlayShowMovingGuideLine(mapeff, Ymove, lanePos, camera_c, Line, iDraw, drawC, Ntime, viewEn);
}

/* ラスライングループ(move後直角ライン+ラスライン) */
static int PlayShowLastGuideLineGroup(const rec_map_eff_data_t *mapeff, const cvec<rec_mapeff_move_st> &Ymove,
	const rec_play_lanepos_t *lanePos, const dxcur_camera_c &camera,
	int Line, int iDraw, int drawC, int Ntime, bool viewEn)
{
	int ret = 0;
	ret = PlayShowOuterGuideLine(mapeff, Ymove, lanePos, camera, Line, iDraw, drawC, Ntime, viewEn);
	if (ret == RET_OVERSCREEN) { return RET_OVERSCREEN; }
	return PlayShowLastGuideLine(mapeff, Ymove, lanePos, camera, Line, iDraw, drawC, Ntime, viewEn);
}

static int PlayShowGuideLine(const rec_score_file_t *recfp, const rec_play_lanepos_t *lanePos,
	const dxcur_camera_c &camera_c, int Line, int iDraw
) {
	int Ntime = recfp->time.now;
	const cvec<rec_mapeff_move_st> &Ymove = recfp->mapeff.move.y[Line];
	const rec_map_eff_data_t *mapeff = &recfp->mapeff;

	int drawC = 0;

	const bool viewEn = recfp->mapeff.viewLine.searchDataFront(Ymove[iDraw].Stime);

	// color code
	switch (Line) {
	case 0:
		drawC = COLOR_RED;
		break;
	case 1:
		drawC = COLOR_GREEN;
		break;
	case 2:
		drawC = COLOR_BLUE;
		break;
	}

	if (iDraw + 1 == Ymove.size()) {
		PlayShowGuideLineStandard(mapeff, Ymove, lanePos, camera_c, Line, iDraw, drawC, Ntime, viewEn);
		return PlayShowLastGuideLineGroup(mapeff, Ymove, lanePos, camera_c, Line, iDraw, drawC, Ntime, viewEn);
	}

	if (iDraw < 1) {
		return PlayShowStartGuideLine(mapeff, Ymove, lanePos, camera_c, Line, drawC, Ntime, viewEn);
	}

	return PlayShowGuideLineStandard(mapeff, Ymove, lanePos, camera_c, Line, iDraw, drawC, Ntime, viewEn);
}

static void PlayShowAllGuideLine(const rec_score_file_t *recfp, const rec_play_lanepos_t *lanePos,
	const dxcur_camera_c &camera, const short LineMoveN[])
{
	int ret = 0;

	for (int iLine = 0; iLine < 3; iLine++) {
		for (int iDraw = LineMoveN[iLine]; 1; iDraw++) {
			ret = PlayShowGuideLine(recfp, lanePos, camera, iLine, iDraw);
			if (ret == RET_OVERSCREEN) { break; }
			if (ret == RET_FINISH) { break; }
		}
	}
	return;
}

#undef RET_DRAW
#undef RET_DISABLE
#undef RET_OVERSCREEN

#endif /* Guide Line */

#if 1 /* control */

static void RecPlayGetKeyhold(rec_score_file_t *recfp, rec_play_key_hold_c &keyhold, int *holdG,
	bool AutoFlag)
{
	char key[256];

	GetHitKeyStateAll(key);
	if (AutoFlag) {
		if (key[KEY_INPUT_G] == 0) { *holdG = 0; }
		else if (key[KEY_INPUT_G] == 1) { (*holdG)++; }
		AutoAution(keyhold, recfp->mapdata.note, recfp->time.now);
	}
	else {
		if (key[KEY_INPUT_Z]          == 0) keyhold.z = 0;
		else if (key[KEY_INPUT_Z]     == 1) keyhold.z++;
		if (key[KEY_INPUT_X]          == 0) keyhold.x = 0;
		else if (key[KEY_INPUT_X]     == 1) keyhold.x++;
		if (key[KEY_INPUT_C]          == 0) keyhold.c = 0;
		else if (key[KEY_INPUT_C]     == 1) keyhold.c++;
		if (key[KEY_INPUT_UP]         == 0) keyhold.up = 0;
		else if (key[KEY_INPUT_UP]    == 1) keyhold.up++;
		if (key[KEY_INPUT_LEFT]       == 0) keyhold.left = 0;
		else if (key[KEY_INPUT_LEFT]  == 1) keyhold.left++;
		if (key[KEY_INPUT_RIGHT]      == 0) keyhold.right = 0;
		else if (key[KEY_INPUT_RIGHT] == 1) keyhold.right++;
		if (key[KEY_INPUT_DOWN]       == 0) keyhold.down = 0;
		else if (key[KEY_INPUT_DOWN]  == 1) keyhold.down++;
	}
}

#endif

#if 1 /* class */

class rec_play_judge_pic_c {
private:
	dxcur_pic_c pic[4] = {
		dxcur_pic_c(_T("picture/play/judge-just.png")),
		dxcur_pic_c(_T("picture/play/judge-good.png")),
		dxcur_pic_c(_T("picture/play/judge-safe.png")),
		dxcur_pic_c(_T("picture/play/judge-miss.png"))
	};

	DxTime_t state[4] = {};

public:
	void draw(const dxcur_camera_c &camera, const rec_play_lanepos_t *lanePos, int charaput) const {
		int BaseDrawX = 0;
		int BaseDrawY = 0;
		int drawY = 0;
		switch (optiondata.combopos) {
		case 0:
			BaseDrawX = 270;
			BaseDrawY = 100;
			break;
		case 1:
			BaseDrawX = 10;
			BaseDrawY = 100;
			break;
		case 2:
			BaseDrawX = 530;
			BaseDrawY = 100;
			break;
		case 3:
			BaseDrawX = 270;
			BaseDrawY = 260;
			break;
		case 4:
			BaseDrawX = camera.getX() + lanePos->x[charaput] - 120;
			BaseDrawY = camera.getY() + lanePos->y[charaput] - 100;
			break;
		default:
			return;
		}
		for (int i = 0; i < 4; i++) {
			if (GetNowCount() - this->state[i] < 750) {
				drawY = BaseDrawY + pals(250, 0, 0, 25, mins_2(GetNowCount() - this->state[i], 250));
				RecRescaleDrawGraph(BaseDrawX, drawY, this->pic[i].handle(), TRUE);
			}
		}
	}

	void setJudge(note_judge judge) {
		if (judge == NOTE_JUDGE_PJUST) {
			this->state[0] = GetNowCount();
		}
		else {
			this->state[judge] = GetNowCount();
		}
	}
};

class rec_play_hiteff_c {
private:
	struct {
		dxcur_divpic_c   hit{_T("picture/play/hiteff.png"  ), 5, 5, 1, 50, 50};
		dxcur_divpic_c    up{_T("picture/play/upeff.png"   ), 5, 5, 1, 50, 50};
		dxcur_divpic_c  down{_T("picture/play/downeff.png" ), 5, 5, 1, 50, 50};
		dxcur_divpic_c  left{_T("picture/play/lefteff.png" ), 5, 5, 1, 50, 50};
		dxcur_divpic_c right{_T("picture/play/righteff.png"), 5, 5, 1, 50, 50};
		dxcur_divpic_c  bomb{_T("picture/play/bombeff.png" ), 5, 5, 1, 50, 50};
	} pic;

	struct {
		DxTime_t time = 0;
		note_judge judge = NOTE_JUDGE_NONE;
		note_material note = NOTE_NONE;
	} state[3];

public:
	void update(void) {
		for (int lineNo = 0; lineNo < 3; lineNo++) {
			if (this->state[lineNo].time + 750 < GetNowCount()) {
				this->state[lineNo].time = 0;
				this->state[lineNo].judge = NOTE_JUDGE_NONE;
				this->state[lineNo].note = NOTE_NONE;
			}
		}
	}

	void drawOne(
		const dxcur_camera_c &camera_pos, const rec_play_lanepos_t &lanePos, int lineNo
	) const {
		note_material notemat = NOTE_NONE;
		DxPic_t img = 0;
		int frame = 0;
		int xpos = lanePos.x[lineNo] - 10;
		int ypos = lanePos.y[lineNo] - 10;

		switch (this->state[lineNo].note - 1) {
		case 0:
			notemat = NOTE_HIT;
			break;
		case 1:
			notemat = NOTE_CATCH;
			break;
		case 2:
			notemat = NOTE_UP;
			break;
		case 3:
			notemat = NOTE_DOWN;
			break;
		case 4:
			notemat = NOTE_LEFT;
			break;
		case 5:
			notemat = NOTE_RIGHT;
			break;
		case 6:
			notemat = NOTE_BOMB;
			break;
		default:
			return;
		}

		if (this->state[lineNo].time + 250 <= GetNowCount()) {
			return;
		}

		switch (notemat) {
		case NOTE_HIT:
		case NOTE_CATCH:
		case NOTE_UP:
		case NOTE_DOWN:
		case NOTE_LEFT:
		case NOTE_RIGHT:
			if ((this->state[lineNo].judge < NOTE_JUDGE_JUST ||
				this->state[lineNo].judge > NOTE_JUDGE_SAFE) &&
				this->state[lineNo].judge != NOTE_JUDGE_PJUST)
			{
				return;
			}
			break;
		case NOTE_BOMB:
			if (this->state[lineNo].judge != NOTE_JUDGE_MISS) {
				return;
			}
			break;
		default:
			return;
		}

		frame = (GetNowCount() - this->state[lineNo].time + 250) / 50 % 5;

		switch (notemat) {
		case NOTE_HIT:
		case NOTE_CATCH:
			img = this->pic.hit.handle(frame);
			break;
		case NOTE_UP:
			img = this->pic.up.handle(frame);
			break;
		case NOTE_DOWN:
			img = this->pic.down.handle(frame);
			break;
		case NOTE_LEFT:
			img = this->pic.left.handle(frame);
			break;
		case NOTE_RIGHT:
			img = this->pic.right.handle(frame);
			break;
		case NOTE_BOMB:
			img = this->pic.bomb.handle(frame);
			break;
		default:
			return;
		}

		camera_pos.drawpic(xpos, ypos, img);
	}

	void draw(const dxcur_camera_c &camera_pos, const rec_play_lanepos_t &lanePos) const {
		this->drawOne(camera_pos, lanePos, 0);
		this->drawOne(camera_pos, lanePos, 1);
		this->drawOne(camera_pos, lanePos, 2);
	}

	void setEff(note_judge judge, note_material mat, int LineNo) {
		this->state[LineNo].time  = GetNowCount();
		this->state[LineNo].judge = judge;
		this->state[LineNo].note  = mat;
	}
};

static class rec_play_score_calculator_c {
private:
	void CalDistans(rec_play_userpal_t &userpal, const rec_play_time_set_t &time) {
		switch (userpal.status) {
		case REC_PLAY_STATUS_PLAYING:
			userpal.Dscore.SetDist(maxs_2(time.now - time.offset, 0));
			break;
		case REC_PLAY_STATUS_CLEARED:
			userpal.Dscore.SetDist(time.end - time.offset);
			break;
		case REC_PLAY_STATUS_DROPED:
			break;
		}
	}

public:
	void RecPlayCalUserPal(
		rec_play_userpal_t &userpal, short notes, rec_play_time_set_t &time, int AutoFg
	) {
		userpal.Mcombo = maxs_2(userpal.Mcombo, userpal.Ncombo);
		//ライフが0未満の時、1毎に減点スコアを20増やす。
		if (0 < userpal.life.getLoss()) {
			userpal.score.AddLoss(userpal.life.getLoss() * 20);
			userpal.life.resetLoss();
		}
		//スコア計算
		userpal.score.SetScore(userpal.judgeCount, userpal.Mcombo, notes);
		//ステータス
		if (
			(userpal.life.getLife() <= 0) &&
			userpal.status == REC_PLAY_STATUS_PLAYING && AutoFg == 0
		) {
			userpal.status = REC_PLAY_STATUS_DROPED;
			userpal.Dscore.SetDrop();
		}
		else if (userpal.status != REC_PLAY_STATUS_DROPED &&
			maxs_2(time.now - time.offset, 0) > time.end - time.offset)
		{ //CLEARED
			userpal.status = REC_PLAY_STATUS_CLEARED;
		}
		//距離計算
		this->CalDistans(userpal, time);
		return;
	}
};

static class rec_play_draw_back_c {
private:
	void DrawFallBack(int Yline, const rec_play_item_c &item, int itemNo) {
		static int baseX = 0;
		static int baseY = 0;
		for (int ix = 0; ix < 2; ix++) {
			for (int iy = 0; iy < 3; iy++) {
				RecRescaleDrawGraph(baseX + ix * 640, baseY + Yline - iy * 480,
					item.handle(itemNo), TRUE);
			}
		}
		baseX -= 5;
		baseY += 2;
		if (baseX <= -640) { baseX += 640; }
		if (baseY >= 640) { baseY -= 480; }
	}

public:
	//落ち物背景表示
	void PlayDrawBackGround(
		const rec_map_eff_data_t &mapeff, const int Yline[], const rec_play_item_c &item
	) {
		if (mapeff.fall.nowData() >= 0) {
			DrawFallBack(Yline[3], item, mapeff.fall.nowData());
		}
	}
};

static class rec_play_combo_c {
private:
	static constexpr int COMBO_PIC_GAP = 50;
	int combo = 0;
	DxTime_t Stime = 0;
	double BPM = 120.0;
	struct {
		dxcur_number_pic_c white  = dxcur_number_pic_c(_T("picture/play/NumberComboWhite.png"));
		dxcur_number_pic_c green  = dxcur_number_pic_c(_T("picture/play/NumberComboGreen.png"));
		dxcur_number_pic_c cyan   = dxcur_number_pic_c(_T("picture/play/NumberComboCyan.png"));
		dxcur_number_pic_c blue   = dxcur_number_pic_c(_T("picture/play/NumberComboBlue.png"));
		dxcur_number_pic_c purple = dxcur_number_pic_c(_T("picture/play/NumberComboPurple.png"));
	} pic;
	int eff_time = 0;
	int eff_num  = 0;

public:
	rec_play_combo_c(void) {
		this->pic.white.SetPicGapAll( COMBO_PIC_GAP);
		this->pic.green.SetPicGapAll( COMBO_PIC_GAP);
		this->pic.cyan.SetPicGapAll(  COMBO_PIC_GAP);
		this->pic.blue.SetPicGapAll(  COMBO_PIC_GAP);
		this->pic.purple.SetPicGapAll(COMBO_PIC_GAP);
	}

public:
	void update(int val) {
		int border = (int)(val / 100) * 100;
		if (this->combo < border && border <= val) {
			this->eff_time = GetNowCount();
			this->eff_num  = border;
		}
		this->combo = val;
	}

	void drawNum(int x, int y, double size, int alpha, int num) const {
		int half_alpha = alpha / 2;
		if (num < 200) {
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, lins(10, alpha,  200, half_alpha, num));
			this->pic.green.DrawNum(x, y, size, num);
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, lins(10,     0,  200, half_alpha, num));
			this->pic.cyan.DrawNum(x, y, size, num);
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
		}
		else if (num < 500) {
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, lins(200, alpha,  500, half_alpha, num));
			this->pic.cyan.DrawNum(x, y, size, num);
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, lins(200,     0,  500, half_alpha, num));
			this->pic.blue.DrawNum(x, y, size, num);
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
		}
		else if (num < 1000) {
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, lins(500, alpha, 1000, half_alpha, num));
			this->pic.blue.DrawNum(x, y, size, num);
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, lins(500,     0, 1000, half_alpha, num));
			this->pic.purple.DrawNum(x, y, size, num);
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
		}
		else {
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
			this->pic.purple.DrawNum(x, y, size, num);
			SetDrawBlendMode(DX_BLENDMODE_ALPHA,   255);
		}
	}

	void draw(uint winSizeX, DxTime_t Ntime) const {
		int keta = 2;
		int drawX = 0;
		double size = lins(0, 0, 1280, 1.8, winSizeX);
		int eff_Ntime = GetNowCount() - this->eff_time;
		if (combo < 10) { return; }
		else if (combo < 100) { keta = 2; }
		else if (combo < 1000) { keta = 3; }
		else { keta = 4; }
		drawX = winSizeX / 2 - (keta * COMBO_PIC_GAP / 2 + 15) * size;
		this->drawNum(drawX, 200, size, 255, combo);
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, pals(0, 63, 60000 / this->BPM, 0, std::fmod(Ntime - this->Stime, 60000 / this->BPM)));
		this->pic.white.DrawNum(drawX, 200, size, combo);
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
		if (eff_Ntime < 250) {
			int    effX =       lins(  0, drawX, 250, drawX - keta * 22, eff_Ntime);
			int    effY =       lins(  0,   200, 250,   200 -        40, eff_Ntime);
			double effS =       lins(  0,  size, 250,        size * 1.4, eff_Ntime);
			double effA = lins_scale(125,   255, 250,                 0, eff_Ntime);
			this->drawNum(effX, effY, effS, effA, combo);
		}
	}

	void SetStime(DxTime_t time) {
		this->Stime = time;
	}

	void SetBPM(double bpm) {
		this->BPM = bpm;
	}
};

static class rec_play_runner_c {
private:
	int hitpose  = 0; /* ヒットエフェクトの番号 */
	int charahit = 0; /* ランナーがノーツを叩いた絶対時間 */
	int position = 0; /* ランナーの位置 */
	struct {
		dxcur_divpic_c fly;
		dxcur_divpic_c run;
		dxcur_divpic_c swim;
		std::vector<dxcur_divpic_c> hit;
	} pic;
	double pic_scale = 1 / 3.0;

private:
	int get_handle_old(int oldID) const {
		if (IS_BETWEEN(0, oldID, 5)) {
			return this->pic.fly.handle(oldID);
		}
		if (IS_BETWEEN(6, oldID, 11)) {
			return this->pic.run.handle(oldID - 6);
		}
		if (IS_BETWEEN(12, oldID, 17)) {
			return this->pic.swim.handle(oldID - 12);
		}
		if (!this->pic.hit.empty()) {
			if (IS_BETWEEN(24, oldID, 29)) {
				return this->pic.hit[0].handle(oldID - 24);
			}
			if (IS_BETWEEN(30, oldID, 36)) {
				return this->pic.hit[1].handle(oldID - 30);
			}
		}
	}

public:
	rec_play_runner_c(void) {
		tstring folderPath = _T("picture/runner/");
		dxcur_divpic_c bufpic;
		switch (optiondata.chara) {
		case 0:
			folderPath += _T("picker/");
			break;
		case 1:
			folderPath += _T("gator/");
			break;
		case 2:
			folderPath += _T("taylor/");
			break;
		}
		this->pic.run.reload(folderPath + _T("run.png") , 6, 3, 2);
		this->pic.fly.reload(folderPath + _T("fly.png") , 6, 3, 2);
		if (!this->pic.fly.IsValid()) {
			this->pic.fly.reload(folderPath + _T("run.png"), 6, 3, 2);
		}
		this->pic.swim.reload(folderPath + _T("swim.png"), 6, 3, 2);
		if (!this->pic.swim.IsValid()) {
			this->pic.swim.reload(folderPath + _T("run.png"), 6, 3, 2);
		}

		this->pic.hit.push_back(dxcur_divpic_c(folderPath + _T("hit1.png"), 6, 3, 2));
		if (!this->pic.hit.back().IsValid()) { this->pic.hit.pop_back(); }
		this->pic.hit.push_back(dxcur_divpic_c(folderPath + _T("hit2.png"), 6, 3, 2));
		if (!this->pic.hit.back().IsValid()) { this->pic.hit.pop_back(); }
		this->pic.hit.push_back(dxcur_divpic_c(folderPath + _T("hit3.png"), 6, 3, 2));
		if (!this->pic.hit.back().IsValid()) { this->pic.hit.pop_back(); }
	}

	void draw(
		const rec_play_lanepos_t &lanePos, const dxcur_camera_c &camera,
		const rec_map_eff_data_t &mapeff, int Ntime, bool turn
	) const {
		int x = lanePos.x[this->position];
		int y = lanePos.y[this->position] - 75;
		int offsetX = 0;
		int picID = 0;

		if (!this->is_hitting()) {
			offsetX = pals_scale(250, 0, 0, 50, GetNowCount() - charahit);
			picID = lins_scale(0, 24 + this->hitpose * 6, 750, 29 + this->hitpose * 6, GetNowCount() - charahit);
		}
		else {
			offsetX = 0;
			picID = (int)(Ntime * mapeff.v_BPM.nowData() / 20000) % 6 + mapeff.chamo[this->position].nowData() * 6;
		}

		if (turn) {
			camera.drawpicDeformationRad(x - offsetX + 110, y + 80, this->pic_scale, 0, this->get_handle_old(picID), true );
		}
		else {
			camera.drawpicDeformationRad(x + offsetX -  80, y + 80, this->pic_scale, 0, this->get_handle_old(picID), false);
		}
	}

	void add_hitpose(int add) {
		this->hitpose = (this->hitpose + add) % 2;
	}

	void set_charahit(int val) {
		this->charahit = val;
	}

	int get_charahit(void) const {
		return this->charahit;
	}

	void set_pos(int pos) {
		this->position = pos;
	}

	int get_pos(void) const {
		return this->position;
	}

	bool is_hitting(void) const {
		return 750 + charahit < GetNowCount();
	}
};

static class rec_play_runner_field_c {
#define CHARA_POS_UP 0
#define CHARA_POS_MID 1
#define CHARA_POS_DOWN 2

private:
	rec_play_runner_c runner;
	rec_play_chara_hit_attack_t hitatk;
	dxcur_pic_c charaguideimg = dxcur_pic_c(_T("picture/play/Cguide.png"));
	dxcur_pic_c judghimg      = dxcur_pic_c(_T("picture/play/Marker.png"));
	rec_play_hiteff_c hiteff;

public:
	/**
	 * 上下キー入力があったらそれに準ずる
	 * 上記以外で、左右キー入力があったらmid
	 * 上記以外で、近くにactノーツがあったらmid
	 * 上記以外で、HITノーツを叩いた後だったら叩いた場所
	 * 上記以外ならmid
	 */
	void UpdateCharapos(int time, cvec<note_box_2_t> note[], const rec_play_key_hold_c &keyhold) {
		int ans = CHARA_POS_MID;
		// key action
		if (keyhold.IsUpAction()) {
			this->runner.set_pos(CHARA_POS_UP);
			return;
		}
		if (keyhold.IsDownAction()) {
			this->runner.set_pos(CHARA_POS_DOWN);
			return;
		}
		if (keyhold.IsMidAction()) {
			this->runner.set_pos(CHARA_POS_MID);
			return;
		}
		// near catch or bomb
		if (IS_NEAR_NOTE_ACTOR_ANYLANE(note, time, 100)) {
			this->runner.set_pos(CHARA_POS_MID);
			return;
		}
		// hit note
		if (this->hitatk.time != -1000) {
			this->runner.set_pos(this->hitatk.pos);
			return;
		}
		this->runner.set_pos(CHARA_POS_MID);
		return;
	}

	/* Hitatkの更新。時間切れ解除が主 */
	void UpdateHitatk(const rec_play_key_hold_c &keyhold, int Ntime) {
		if (
			keyhold.IsJustPushAnyArrow() || ((this->hitatk.time + 750) < Ntime)
		) {
			this->hitatk.time = -1000;
		}
	}

	void UpdateCharahit(const rec_play_key_hold_c &keyhold) {
		if (((50 + this->runner.get_charahit() < GetNowCount()) && keyhold.IsJustPushAnyArrow()) ||
			(this->runner.get_charahit() + 750 < GetNowCount())
		) {
			this->runner.set_charahit(0);
		}
		if (keyhold.IsJustPushAnyHit()) { this->runner.set_charahit(GetNowCount()); }
	}

	void SetHitatkByEvent(rec_hitatk_event_ec event, int Ntime) {
		switch (event) {
		case REC_HITATK_EVENT_RESET:
			this->hitatk.time = -1000;
			this->runner.set_charahit(0);
			break;
		case REC_HITATK_EVENT_UP:
			this->hitatk.pos  = 0;
			this->hitatk.time = Ntime;
			break;
		case REC_HITATK_EVENT_MID:
			this->hitatk.pos  = 1;
			this->hitatk.time = Ntime;
			break;
		case REC_HITATK_EVENT_DOWN:
			this->hitatk.pos  = 2;
			this->hitatk.time = Ntime;
			break;
		}
	}

	void ViewRunner(const rec_map_eff_data_t &mapeff, const rec_play_lanepos_t &lanePos,
		const dxcur_camera_c &camera_pos, int Ntime) const
	{
		// view chara pos guide
		if (mapeff.carrow.nowData()) {
			camera_pos.drawpic(
				lanePos.x[this->runner.get_pos()] -  4,
				lanePos.y[this->runner.get_pos()] -  4, this->charaguideimg.handle()
			);
		}
		else {
			camera_pos.drawpicTurn(
				lanePos.x[this->runner.get_pos()] - 56,
				lanePos.y[this->runner.get_pos()] -  4, this->charaguideimg.handle()
			);
		}
		//判定マーカーの表示
		for (int i = 0; i < 3; i++) {
			camera_pos.drawpic(lanePos.x[i], lanePos.y[i], this->judghimg.handle());
		}
		/* キャラ表示 */
		this->runner.draw(lanePos, camera_pos, mapeff, Ntime, !mapeff.carrow.nowData());
	}

	void drawHiteff(const dxcur_camera_c &camera_pos, const rec_play_lanepos_t &lanePos) const {
		this->hiteff.draw(camera_pos, lanePos);
	}

	void updateHiteff(void) {
		this->hiteff.update();
	}

	void addHitPose(int add) {
		this->runner.add_hitpose(add);
	}

	void setHiteff(note_judge judge, note_material mat, int LineNo) {
		this->hiteff.setEff(judge, mat, LineNo);
	}

	int getCharaPos(void) const {
		return this->runner.get_pos();
	}
};

static class rec_play_sbar_c {
private:
	dxcur_pic_c baseImg = dxcur_pic_c(_T("picture/play/scoreber.png"));
	struct {
		dxcur_pic_c Green = dxcur_pic_c(_T("picture/play/LIFEbar.png"));
		dxcur_pic_c Yellow = dxcur_pic_c(_T("picture/play/LIFEbar2.png"));
		dxcur_pic_c Red = dxcur_pic_c(_T("picture/play/LIFEbar3.png"));
	} Lbarimg;
	dxcur_pic_c Tbarimg[2] = {
		dxcur_pic_c(_T("picture/play/TIMEbar.png")), dxcur_pic_c(_T("picture/play/TIMEbar2.png"))
	};
	dxcur_pic_c sbbarimg = dxcur_pic_c(_T("picture/play/scoreber2.png"));

private:
	int CalPosScore(const rec_play_score_c &score, int RemainNotes, int Notes, int combo, int MaxCombo) const {
		int PosCombo = maxs_2(combo + RemainNotes, MaxCombo);
		return score.GetJudgeScore() + 90000 * RemainNotes / Notes + 10000 * PosCombo / Notes;
	}

	void RunningStats(rec_play_judge_t judge, int PosScore, int HighScore) const {
		int x1 = 6;
		int y1 = 6;
		int x2 = 188;
		int y2 = 6;
		int x3 = 150;
		int y3 = 69;
		int x4 = 6;
		int y4 = 69;
		DxColor_t CrG = GetColor(63, 63, 63);
		DxColor_t CrD = GetColor(255, 63, 127);
		DxColor_t CrY = GetColor(255, 255, 0);
		DxColor_t CrC = GetColor(0, 255, 255);

		if (judge.miss > 0) {
			RecRescaleDrawTriangle(x1, y1, x2, y2, x3, y3, CrG, TRUE);
		}
		else if (judge.safe > 0) {
			RecRescaleDrawTriangle(x1, y1, x2, y2, x3, y3, CrD, TRUE);
		}
		else if (judge.good > 0) {
			RecRescaleDrawTriangle(x1, y1, x2, y2, x3, y3, CrY, TRUE);
		}
		else {
			RecRescaleDrawTriangle(x1, y1, x2, y2, x3, y3, CrC, TRUE);
		}
		if (PosScore < HighScore) {
			RecRescaleDrawTriangle(x1, y1, x3, y3, x4, y4, CrG, TRUE);
		}
		else {
			DxColor_t Cr = GetColor(lins(HighScore, 255, 100000, 0, PosScore), 255, lins(HighScore, 0, 100000, 255, PosScore));
			RecRescaleDrawTriangle(x1, y1, x3, y3, x4, y4, Cr, TRUE);
		}
	}

	void ViewScore(const rec_play_score_c &score, int Hscore, int Ntime) const {
		DxColor_t Cr = COLOR_WHITE;
		int view_score = score.GetViewScore(Ntime);
		if (Hscore <= view_score) { Cr = COLOR_YELLOW; }
		RecRescaleDrawFormatString(490, 20, Cr, L"SCORE:%d", view_score);
	}

	void ViewLife(int life, int Exlife) const {
		int DrawX = lins(0, -114, 500, 177, life);
		if (100 < life) {
			RecRescaleDrawGraph(DrawX, 3, this->Lbarimg.Green.handle(), TRUE);
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, lins(100, 255, 500, 0, life));
			RecRescaleDrawGraph(DrawX, 3, this->Lbarimg.Yellow.handle(), TRUE);
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
		}
		else {
			RecRescaleDrawGraph(DrawX, 3, this->Lbarimg.Red.handle(), TRUE);
		}
		DrawX = lins(0, -114, 500, 177, Exlife);
		RecRescaleDrawGraph(DrawX, 3, this->Lbarimg.Red.handle(), TRUE);
		/* TODO: DrawBoxで表現する */
		// DrawBoxAnchor(24, 4, 572, 52, COLOR_GREEN, DXDRAW_ANCHOR_TOP_CENTRE, TRUE);
		RecRescaleDrawFormatString(440, 10, COLOR_WHITE, L"%3d", life);
	}

	void ViewDist(rec_play_status_t status, const distance_score_c *Dscore,
		const rec_play_time_set_t *time, const rec_ddif_time_t *mdiftime, bool holdG) const
	{
		int DrawX = 0;
		int DrawNo = 0;
		DxColor_t cr = COLOR_WHITE;

		if (status == REC_PLAY_STATUS_CLEARED) {
			DrawNo = 1;
			cr = COLOR_BLACK;
		}
		DrawX = (291 * Dscore->GetDist() - 136 * time->end + 136 * time->offset) / (time->end - time->offset);
		RecRescaleDrawGraph(DrawX, 38, this->Tbarimg[DrawNo].handle(), TRUE);
		RecRescaleDrawFormatString(180, 45, cr, L"%.3fkm", Dscore->GetAllPoint());
		if (holdG) {
			DrawX = lins(time->offset, 175, time->end, 466, mdiftime->notes);
			RecRescaleDrawLine(DrawX, 38, DrawX - 19, 72, GetColor(  0,   0, 255));
			DrawX = lins(time->offset, 175, time->end, 466, mdiftime->arrow);
			RecRescaleDrawLine(DrawX, 38, DrawX - 19, 72, GetColor(255,   0,   0));
			DrawX = lins(time->offset, 175, time->end, 466, mdiftime->chord);
			RecRescaleDrawLine(DrawX, 38, DrawX - 19, 72, GetColor(  0, 255,   0));
			DrawX = lins(time->offset, 175, time->end, 466, mdiftime->chain);
			RecRescaleDrawLine(DrawX, 38, DrawX - 19, 72, GetColor(127,   0, 255));
			DrawX = lins(time->offset, 175, time->end, 466, mdiftime->trill);
			RecRescaleDrawLine(DrawX, 38, DrawX - 19, 72, GetColor(255, 255,   0));
			DrawX = lins(time->offset, 175, time->end, 466, mdiftime->meldy);
			RecRescaleDrawLine(DrawX, 38, DrawX - 19, 72, GetColor(255, 127, 255));
			DrawX = lins(time->offset, 175, time->end, 466, mdiftime->actor);
			RecRescaleDrawLine(DrawX, 38, DrawX - 19, 72, GetColor(255, 127,   0));
			DrawX = lins(time->offset, 175, time->end, 466, mdiftime->trick);
			RecRescaleDrawLine(DrawX, 38, DrawX - 19, 72, GetColor(127,   0,   0));
		}
	}

	void ViewRunStatus(const rec_play_userpal_t *userpal, int notes, int HighScore) const {
		int RemainNotes = GetRemainNotes(userpal->judgeCount, notes);
		int PosScore = this->CalPosScore(userpal->score, RemainNotes, notes, userpal->Ncombo, userpal->Mcombo);
		this->RunningStats(userpal->judgeCount, PosScore, HighScore);
	}

	void ViewDdif(const int ddif[], int ddifG1) {
		int DrawX1 = 0;
		int DrawY1 = 0;
		int DrawX2 = 0;
		int DrawY2 = 0;
		int leftLimit = 0;
		int rightLimit = 0;
		DxColor_t Cr = COLOR_WHITE;

		leftLimit = lins(0, 155, ddifG1, 175, ddif[0]);
		rightLimit = lins(0, 447, ddifG1, 467, ddif[24]);

		for (int iBlock = 0; iBlock <= 23; iBlock++) {
			DrawX1 = lins(0, leftLimit, 24, rightLimit, iBlock);
			DrawX2 = lins(0, leftLimit, 24, rightLimit, iBlock + 1);
			DrawY1 = lins(0, 72, ddifG1, 38, iBlock);
			DrawY2 = lins(0, 72, ddifG1, 38, iBlock + 1);
			RecRescaleDrawLine(DrawX1, DrawY1, DrawX2, DrawY2, Cr);
		}
	}

public:
	void ViewScoreBar(const rec_play_userpal_t *userpal, const rec_play_time_set_t *time,
		const rec_map_detail_t *mapdata, int Hscore, bool holdG) const
	{
		RecRescaleDrawGraph(0, 0, this->baseImg.handle(), TRUE);
		this->ViewScore(userpal->score, Hscore, time->now);
		this->ViewLife(userpal->life.getLife(), userpal->Exlife.getLife());
		this->ViewDist(userpal->status, &userpal->Dscore, time, &mapdata->mpal.time, holdG);
		RecRescaleDrawGraph(0, 0, this->sbbarimg.handle(), TRUE);
		this->ViewRunStatus(userpal, mapdata->notes, Hscore);
	}
};

class rec_play_gapbar_c {
private:
	dxcur_pic_c gapbarimg  = dxcur_pic_c(L"picture/play/GapBer.png");
	dxcur_pic_c gaplineimg = dxcur_pic_c(L"picture/play/GapBerLine.png");

public:
	void ViewGapBar(const cur_deviation_c *gap) const {
		int No = gap->GetHead() % 30;

		RecRescaleDrawGraph(219, 460, this->gapbarimg.handle(), TRUE);

		for (int i = 0; i < 30; i++) {
			No = LOOP_SUB(No, 30);
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, lins(0, 255, 29, 0, i));
			/* TODO: オプションで、時間で上下にずらすのもあり? */
			/* TODO: オプションで、左右反転 */
			RecRescaleDrawGraph(318 - gap->GetList(No), 460, this->gaplineimg.handle(), TRUE);
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, 225);
		}
	}
};

class rec_play_keyview_c {
private:
	int enable = optiondata.keydetail;
	int count[7] = { 0,0,0,0,0,0,0 };
	dxcur_pic_c KeyViewimg[2];

public:
	rec_play_keyview_c(void) {
		if (!this->enable) { return; }
		this->KeyViewimg[0].reload(_T("picture/play/KeyViewOff.png"));
		this->KeyViewimg[1].reload(_T("picture/play/KeyViewOn.png"));
	}

	void update(const rec_play_key_hold_c &keyhold) {
		if (!this->enable) { return; }
		if (keyhold.z     == 1) { this->count[0]++; }
		if (keyhold.x     == 1) { this->count[1]++; }
		if (keyhold.c     == 1) { this->count[2]++; }
		if (keyhold.up    == 1) { this->count[3]++; }
		if (keyhold.down  == 1) { this->count[4]++; }
		if (keyhold.left  == 1) { this->count[5]++; }
		if (keyhold.right == 1) { this->count[6]++; }
	}

	void ViewKeyview(const rec_play_key_hold_c &keyhold) const {
		if (!this->enable) { return; }
		RecRescaleDrawGraph(  5, 445, this->KeyViewimg[mins_2(keyhold.z,     1)].handle(), REC_RESCALE_BOTTOM_LEFT);
		RecRescaleDrawGraph( 40, 445, this->KeyViewimg[mins_2(keyhold.x,     1)].handle(), REC_RESCALE_BOTTOM_LEFT);
		RecRescaleDrawGraph( 75, 445, this->KeyViewimg[mins_2(keyhold.c,     1)].handle(), REC_RESCALE_BOTTOM_LEFT);
		RecRescaleDrawGraph(570, 410, this->KeyViewimg[mins_2(keyhold.up,    1)].handle(), REC_RESCALE_BOTTOM_RIGHT);
		RecRescaleDrawGraph(570, 445, this->KeyViewimg[mins_2(keyhold.down,  1)].handle(), REC_RESCALE_BOTTOM_RIGHT);
		RecRescaleDrawGraph(535, 445, this->KeyViewimg[mins_2(keyhold.left,  1)].handle(), REC_RESCALE_BOTTOM_RIGHT);
		RecRescaleDrawGraph(605, 445, this->KeyViewimg[mins_2(keyhold.right, 1)].handle(), REC_RESCALE_BOTTOM_RIGHT);
		if (this->count[0] == 0) { RecRescaleAnchorDrawString(10, 450, L"Z", COLOR_WHITE, REC_RESCALE_BOTTOM_LEFT); }
		else { RecRescaleAnchorDrawFormatString(10, 450, COLOR_WHITE, REC_RESCALE_BOTTOM_LEFT, L"%2d", this->count[0] % 100); }
		if (this->count[1] == 0) { RecRescaleAnchorDrawString(45, 450, L"X", COLOR_WHITE, REC_RESCALE_BOTTOM_LEFT); }
		else { RecRescaleAnchorDrawFormatString(45, 450, COLOR_WHITE, REC_RESCALE_BOTTOM_LEFT, L"%2d", this->count[1] % 100); }
		if (this->count[2] == 0) { RecRescaleAnchorDrawString(80, 450, L"C", COLOR_WHITE, REC_RESCALE_BOTTOM_LEFT); }
		else { RecRescaleAnchorDrawFormatString(80, 450, COLOR_WHITE, REC_RESCALE_BOTTOM_LEFT, L"%2d", this->count[2] % 100); }
		if (this->count[3] == 0) { RecRescaleAnchorDrawString(575, 415, L"↑", COLOR_WHITE, REC_RESCALE_BOTTOM_RIGHT); }
		else { RecRescaleAnchorDrawFormatString(575, 415, COLOR_WHITE, REC_RESCALE_BOTTOM_RIGHT, L"%2d", this->count[3] % 100); }
		if (this->count[4] == 0) { RecRescaleAnchorDrawString(575, 450, L"↓", COLOR_WHITE, REC_RESCALE_BOTTOM_RIGHT); }
		else { RecRescaleAnchorDrawFormatString(575, 450, COLOR_WHITE, REC_RESCALE_BOTTOM_RIGHT, L"%2d", this->count[4] % 100); }
		if (this->count[5] == 0) { RecRescaleAnchorDrawString(540, 450, L"←", COLOR_WHITE, REC_RESCALE_BOTTOM_RIGHT); }
		else { RecRescaleAnchorDrawFormatString(540, 450, COLOR_WHITE, REC_RESCALE_BOTTOM_RIGHT, L"%2d", this->count[5] % 100); }
		if (this->count[6] == 0) { RecRescaleAnchorDrawString(610, 450, L"→", COLOR_WHITE, REC_RESCALE_BOTTOM_RIGHT); }
		else { RecRescaleAnchorDrawFormatString(610, 450, COLOR_WHITE, REC_RESCALE_BOTTOM_RIGHT, L"%2d", this->count[6] % 100); }
	}
};

class rec_play_fps_c {
private:
	std::array<DxTime_t, 60> queue{};
	size_t head = 0;
	size_t count = 0;

	void push(DxTime_t Ntime) {
		if (count < queue.size()) {
			queue[(head + count) % queue.size()] = Ntime;
			count++;
		}
		else {
			queue[head] = Ntime;
			head = (head + 1) % queue.size();
		}
	}

	void pop(void) {
		if (count == 0) { return; }
		head = (head + 1) % queue.size();
		count--;
	}

	DxTime_t front(void) const {
		if (count == 0) { return 0; }
		return queue[head];
	}

	DxTime_t back(void) const {
		if (count == 0) { return 0; }
		return queue[(head + count - 1) % queue.size()];
	}

public:
	/* Ntime = GetNowCount() */
	void update(DxTime_t Ntime) {
		this->push(Ntime);
		while ((5 < this->count) && (1000 < this->back() - this->front())) {
			this->pop();
		}
	}

	double GetFps(void) const {
		if (this->count < 2) { return 0; }
		return DIV_AVOID_ZERO(1000 * (this->count - 1), this->back() - this->front(), 0);
	}
};

class rec_play_allset_c {
public:
	int AllNotesHitTime = -1;
	int LaneTrack[3] = { -150,-150,-150 };
	rec_play_lanepos_t lanePos;
	rec_play_userpal_t userpal;

	rec_play_back_pic_c backpic;
	rec_play_notepic_c noteimg;
	rec_play_sbar_c sbarClass;
	rec_play_item_c itemClass;
	rec_play_gapbar_c gapbarClass;
	rec_play_runner_field_c runnerClass;
	rec_play_combo_c comboPicClass;
	rec_play_judge_pic_c judgepicClass;
	rec_play_keyview_c keyviewClass;
	rec_play_fps_c fpsClass;
	rec_play_bonus_c bonusClass;

	dxcur_pic_c filterimg = dxcur_pic_c(_T("picture/Black.png"));
	dxcur_pic_c dropimg   = dxcur_pic_c(_T("picture/play/drop.png"));
	dxcur_pic_c dangerimg = dxcur_pic_c(_T("picture/play/danger.png"));

	dxcur_camera_c cameraClass;
	dxcur_camera_c cameraSkyClass;

	rec_cutin_c cutin;

private:
	void DrawDebug(const rec_score_file_t &recfp) const {
		RecRescaleDrawFormatString(20, 120, COLOR_WHITE, L"mdif: %.2f",
			recfp.mapdata.mpal.mdif / 100.0);
		RacPlayDrawFieldGrid(this->cameraClass);
		RecRescaleDrawFormatString(
			20, 140, COLOR_WHITE,
			_T("camera: x=%d, y=%d,\n        zoom=%.2f, rot=%.1f"),
			this->cameraClass.getX(),    this->cameraClass.getY(),
			this->cameraClass.getZoom(), this->cameraClass.getAngleDeg()
		);
	}

public:
	void UpdateAll(
		int &Stime,
		int AutoFlag,
		int &StopFrag,
		rec_score_file_t &recfp,
		rec_play_key_hold_c &keyhold,
		rec_play_snditem_all_c &snd_set_class
	) {
		//計算
		//カメラ移動
		RecPlaySetCamera(this->cameraClass, this->cameraSkyClass, recfp.mapeff.camera, recfp.time.now);
		//lanePos.x(横位置)の計算
		recSetLine(this->lanePos.x, recfp.mapeff.move.x, recfp.time.now, 3);
		//lanePos.y(縦位置)の計算
		if (optiondata.backbright == 0) {
			recSetLine(this->lanePos.y, recfp.mapeff.move.y, recfp.time.now, 3);
		}
		else {
			recSetLine(this->lanePos.y, recfp.mapeff.move.y, recfp.time.now, 5);
		}
		this->runnerClass.UpdateCharapos(recfp.time.now, recfp.mapdata.note, keyhold);
		this->runnerClass.UpdateHitatk(keyhold, recfp.time.now);
		this->runnerClass.UpdateCharahit(keyhold);
		//キャッチ判定に使う数値を計算
		RecPlayCalLaneTrack(this->LaneTrack, keyhold, this->runnerClass.getCharaPos(), recfp.time.now);
		/* ノーツ判定 */ {
			rec_hitatk_event_ec hitatk_ev = REC_HITATK_EVENT_NONE;
			std::queue<rec_judge_event_st> event_queue;
			RecJudgeAllNotes(
				event_queue, recfp.mapdata.note, recfp.time.now, keyhold, hitatk_ev,
				this->LaneTrack, this->runnerClass.getCharaPos(), &this->userpal, snd_set_class
			);
			while (!event_queue.empty()) {
				this->runnerClass.setHiteff(
					event_queue.front().judge, event_queue.front().mat,
					event_queue.front().lineNo
				);
				this->judgepicClass.setJudge(event_queue.front().judge);
				event_queue.pop();
			}
			this->runnerClass.SetHitatkByEvent(hitatk_ev, recfp.time.now);
		}
		/* スコア計算 */ {
			rec_play_score_calculator_c action;
			action.RecPlayCalUserPal(this->userpal, recfp.mapdata.notes, recfp.time, AutoFlag);
		}
		//ノーツが全部なくなった瞬間の時間を記録
		if (GetRemainNotes(this->userpal.judgeCount, recfp.mapdata.notes) == 0 && this->AllNotesHitTime < 0) {
			this->AllNotesHitTime = GetNowCount();
		}
		//時間計算
		if (StopFrag == -1) {
			recfp.time.now = GetNowCount() - Stime + optiondata.offset * 5;
		}
		else {
			Stime = GetNowCount() - recfp.time.now + optiondata.offset * 5;
		}

		this->bonusClass.update();
		this->runnerClass.updateHiteff();
		this->runnerClass.addHitPose(keyhold.GetHitPushCount());
		this->comboPicClass.update(this->userpal.Ncombo);

		if (optiondata.backbright != 0) {
			this->backpic.update(recfp.mapeff, this->cameraClass, this->cameraSkyClass);
		}
		this->fpsClass.update(recfp.time.now);
		//オートでなく、ノーミス以上を出したら演出
		if (AutoFlag == 0 && this->AllNotesHitTime + 2000 > GetNowCount()) {
			this->AllNotesHitTime = 0;
			this->bonusClass.setBonus(this->userpal.judgeCount); /* TODO: もっと内部で呼びたい */
		}

		//終了時間から5秒以上たって、曲が終了したらカットイン再生。
		if ((this->cutin.IsClosing() == 0) &&
			(recfp.time.end + 5000 <= recfp.time.now) &&
			(rec_bgm_system_g.RecCheckSoundMem() == 0))
		{
			this->cutin.SetCutTipFg(CUTIN_TIPS_NONE);
			this->cutin.SetIo(CUT_FRAG_IN);
		}

		this->keyviewClass.update(keyhold);
	}

	void DrawAllUI(
		const rec_score_file_t &recfp,
		int holdG,
		int HighScore,
		int AutoFlag,
		const short LineMoveN[],
		const rec_play_key_hold_c &keyhold
	) const {
		//背景表示
		if (optiondata.backbright != 0) {
			rec_play_draw_back_c action;
			this->backpic.draw(this->lanePos.y, this->cameraClass, this->cameraSkyClass);
			action.PlayDrawBackGround(recfp.mapeff, this->lanePos.y, this->itemClass);
		}
		//フィルター表示
		switch (optiondata.backbright) {
		case 1:
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, 170);
			RecRescaleDrawGraph(0, 0, this->filterimg.handle(), TRUE);
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
			break;
		case 2:
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, 85);
			RecRescaleDrawGraph(0, 0, this->filterimg.handle(), TRUE);
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
			break;
		}
		//アイテム表示
		if (optiondata.backbright != 0) {
			PlayDrawItem(recfp.mapeff, recfp.time.now, this->lanePos.x[1],
				this->cameraClass, this->itemClass);
		}
		//コンボ表示
		this->comboPicClass.draw(1280, recfp.time.now);
		// view line
		PlayShowAllGuideLine(&recfp, &this->lanePos, this->cameraClass, LineMoveN);
		RecPlayDrawGuideBorder(&recfp, this->cameraClass, &this->lanePos);
		/* キャラ周り表示 */
		this->runnerClass.ViewRunner(recfp.mapeff, this->lanePos, this->cameraClass, recfp.time.now);
		this->runnerClass.drawHiteff(this->cameraClass, this->lanePos);
		//判定表示
		this->judgepicClass.draw(this->cameraClass, &this->lanePos, this->runnerClass.getCharaPos());
		/* 音符表示 */
		this->noteimg.draw(recfp, this->lanePos, this->cameraClass);

		//スコアバー表示
		this->sbarClass.ViewScoreBar(&this->userpal, &recfp.time, &recfp.mapdata, HighScore, holdG);
		//判定ずれバー表示
		this->gapbarClass.ViewGapBar(&this->userpal.gap);
		//キー押し状況表示(オプション)
		this->keyviewClass.ViewKeyview(keyhold);
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
		//デバッグ表示
		if (AutoFlag == 1) {
			RecRescaleDrawFormatString(20,  80, COLOR_WHITE, L"FPS: %.2f", this->fpsClass.GetFps());
			RecRescaleDrawFormatString(20, 100, COLOR_WHITE, L"Autoplay");
		}
		if (holdG >= 1) {
			this->DrawDebug(recfp);
		}
		RECR_DEBUG(0, RecPlayDebug[0]);
		RECR_DEBUG(1, RecPlayDebug[1]);
		RECR_DEBUG(2, RecPlayDebug[2]);

		if (this->userpal.status == REC_PLAY_STATUS_DROPED) { RecRescaleDrawGraph(0, 0, this->dropimg.handle(), TRUE); }
		else if (this->userpal.life.getLife() <= 100) { RecRescaleDrawGraph(0, 0, this->dangerimg.handle(), TRUE); }
		this->bonusClass.draw();
		this->cutin.DrawCut();
	}

};

#endif /* class */

/* main action */

/**
 * @param[out] toResult result用パラメータの受け皿
 * @param[in] ps プレイする譜面の情報
 * @param[in] rrsPath 譜面パス
 * @return now_scene_t 次のシーン
 */
static now_scene_t RecPlayMain(
	rec_to_result_st &toResult, const rec_to_play_set_t &ps, const tstring &rrsPath
) {
	int holdG = 0;
	int StopFrag = -1;
	short LineMoveN[3] = { 0,0,0 };
	int Stime = 0;
	int HighScore = GetHighScore(ps);

	tstring folderPath; RecGetMusicFolderPath(folderPath, ps.packNo, ps.musicNo);

	rec_score_file_t recfp;
	rec_play_allset_c allsetClass;
	rec_play_key_hold_c keyhold;
	rec_play_snditem_all_c snd_set_class(folderPath);

	if (rec_score_fread(recfp, rrsPath) == false) { return SCENE_EXIT; } /* TODO: EXITにしてるのは、どうなの? */

	allsetClass.itemClass.reload(folderPath);
	allsetClass.backpic.reload(recfp);

	//ゲーム開始前の下準備
	recfp.mapdata.notes = notzero(recfp.mapdata.notes);
	allsetClass.comboPicClass.SetBPM(recfp.mapdata.bpm);
	allsetClass.comboPicClass.SetStime(recfp.time.offset);
	RecResetPlayObjectNum(recfp);
	rec_bgm_system_g.SetMem(recfp.nameset.mp3FN);
	rec_bgm_system_g.Play(true, false, true);
	Stime = GetNowCount();
	allsetClass.cutin.SetIo(CUT_FRAG_OUT);
	//ゲーム開始
	//終了判定->キー入力->計算->描画->ウェイトの順で処理する
	while (1) {
		//終了判定
		//カットイン再生から2秒以上たったら抜ける。
		if (allsetClass.cutin.IsEndAnim()) {
			rec_bgm_system_g.Stop();
			break;
		}

#ifdef REC_PLAY_DEBUG_ENABLE
		s_debug_num_1 = 0;
		s_debug_num_2 = 0;
		s_debug_num_3 = 0;
#endif

		//キー入力
		if (GetWindowUserCloseFlag(TRUE)) { return SCENE_EXIT; }
		RecPlayStepAllNum(recfp, LineMoveN); /* RecPlayGetKeyhold()よりも先に実行しなければならない */
		RecPlayGetKeyhold(&recfp, keyhold, &holdG, ps.autoFg);
		RecPlayActSubKey(recfp, ps.autoFg, StopFrag, LineMoveN);
		if (CheckHitKey(KEY_INPUT_ESCAPE)) {
			rec_bgm_system_g.Stop();
			return SCENE_SELECT;
		}

		allsetClass.UpdateAll(Stime, ps.autoFg, StopFrag, recfp, keyhold, snd_set_class);
		ClearDrawScreen(); /* 描画エリアここから */
		allsetClass.DrawAllUI(recfp, holdG, HighScore, ps.autoFg, LineMoveN, keyhold);
#ifdef REC_PLAY_DEBUG_ENABLE
		DrawFormatString(500, 100, COLOR_WHITE, _T("debug1: %d"), s_debug_num_1);
		DrawFormatString(500, 120, COLOR_WHITE, _T("debug2: %d"), s_debug_num_2);
		DrawFormatString(500, 140, COLOR_WHITE, _T("debug3: %d"), s_debug_num_3);
#endif
		ScreenFlip(); /* 描画エリアここまで */

		//ウェイト
		WaitTimer(WAIT_TIME_ON_GAMELOOP);
	}

	toResult.map_detail = recfp.mapdata;
	toResult.userpal    = allsetClass.userpal;
	toResult.nameset    = recfp.nameset;

	return ps.autoFg == 1 ? SCENE_SELECT : SCENE_RESULT;
}

/**
 * @brief プレイシーンの実行
 * @param[in] ps プレイする譜面の情報
 * @return now_scene_t 次のシーン
 */
now_scene_t play3(const rec_to_play_set_t &ps) {
	rec_error_t status = REC_ERROR_NONE;
	now_scene_t ret = SCENE_EXIT;
	tstring mapPath;
	rec_to_result_st toResult;

	status = RecGetMusicMapRrsPath(mapPath, ps.packNo, ps.musicNo, (rec_dif_t)ps.dif);
	if (status != REC_ERROR_NONE) {
		if (ps.isChallenge) {
			return SCENE_CHALLENGE;
		}
		else {
			return SCENE_SELECT;
		}
	}

	if (RecPlayMakeRssCheck(mapPath, ps.shift)) {
		RecordLoad2(ps.packNo, ps.musicNo, ps.dif);
		cal_ddif_3(mapPath.c_str());
	}

	ret = RecPlayMain(toResult, ps, mapPath);

	if (ret == SCENE_RESULT) {
		if (ps.isChallenge) {
			rec_chall_savedata_c chall_data;
			rec_chall_savedata_c for_result_data;
			chall_data.ReadData();
			chall_data.SetScore(toResult.nameset.songN, (rec_dif_t)ps.dif, toResult.map_detail.Lv, toResult.userpal.score.GetAllScore());
			chall_data.now_section++;
			chall_data.ResetList();
			chall_data.WriteData(); // リザルト入って終了されるとシークレットに行かれる。順番考えないといけないね
			if (chall_data.now_section == 4) {
				chall_data.best_score = max(chall_data.best_score, chall_data.GetNowScore());
				for_result_data = chall_data;
				chall_data.ResetScore();
				chall_data.WriteData();
			}
			ret = result(toResult, ps);
			if (for_result_data.now_section == 4) {
				RecResultChall(for_result_data);
			}
		}
		else {
			ret = result(toResult, ps);
		}
	}

	if (ret == SCENE_EXIT) { return SCENE_EXIT; }

	if ((ret == SCENE_SELECT) && ps.isChallenge) {
		ret = SCENE_CHALLENGE;
	}
	return ret;
}
