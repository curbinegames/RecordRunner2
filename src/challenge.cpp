/**
 * やりたいこと
 * リロード中の背景
 * マウス選択機能の復活
 * 譜面改造の対策
 */

#if 1 /* include */

#include <array>
#include <queue>

/* base include */
#include <DxLib.h>

/* curbine code include */
#include <dxcur.h>
#include <dxdraw.h>
#include <sancur.h>
#include <strcur.h>

/* rec system include */
#include <RecSystem.h>
#include <option.h>
#include <playbox.h>
#include <recr_cutin.h>
#include <RecSave.h>
#include <RecScoreFile.h>
#include <RecWindowRescale.h>

/* others include */
#include <RecordLoad2.h>
#include <recp_cal_ddif_2.h>
#include <selectBase.h>

/* own include */
#include <challenge.h>

#endif /* include */

#if 1 /* sub action */

/**
 * 曲リストを並び替えします
 * @param[in] songdata 曲データ
 * @param[in] dif 難易度
 * TODO: songdata_set_tの中に入れる。
 */
static void SortSong(songdata_set_t &songdata) {
	songdata.SearchChallenge(6);
	songdata.SortByNowMode();
}

/**
 * SortSongで並び替えをした後、cmdを前と同じ曲に合わせます
 * @param[in] songdata 曲データ
 * @param[in] mode 並び替えの方法
 * @param[in] dif 難易度
 * @param[out] cmd commandの格納場所
 */
static void SortSongWithSave(songdata_set_t &songdata, int dif, int &cmd) {
	tstring save;
	if (songdata.sizeSort() == 0) {
		cmd = 0;
		SortSong(songdata);
		return;
	}
	save = songdata[betweens(0, cmd, songdata.sizeSort() - 1)].musicName.get_str();
	SortSong(songdata);
	for (int i = 0; i < songdata.sizeSort(); i++) {
		if (save == songdata[i].musicName.get_str()) {
			cmd = i;
			break;
		}
	}
	cmd = min(cmd, songdata.sizeSort() - 1);
	return;
}

static int GetNowScore(const rec_chall_savedata_c &data) {
	int ret = 0;
	for (size_t i = 0; i < data.now_score.size(); i++) {
		ret += data.now_score[i].score;
	}
	return ret;
}

#endif /* sub action */

#pragma region ui class

static class rec_chall_musicbar_c {
private:
#define VIEW_COUNT 9

	int UD = REC_SELECT_VECT_DOWN;
	int startC = -MUSE_FADTM;
	dxcur_pic_c bar[2] = {
		dxcur_pic_c(L"picture/select/songbarB.png"),
		dxcur_pic_c(L"picture/select/songbarY.png")
	};
	dxcur_pic_c folder_bar[2] = {
		dxcur_pic_c(L"picture/select/folderB.png"),
		dxcur_pic_c(L"picture/select/folderY.png")
	};
	dxcur_pic_c CRate[5] = {
		dxcur_pic_c(L"picture/select/MarkD.png"),
		dxcur_pic_c(L"picture/select/MarkC.png"),
		dxcur_pic_c(L"picture/select/MarkNM.png"),
		dxcur_pic_c(L"picture/select/MarkFC.png"),
		dxcur_pic_c(L"picture/select/MarkP.png")
	};
	dxcur_pic_c rankP[6] = {
		dxcur_pic_c(L"picture/select/MiniRC.png"),
		dxcur_pic_c(L"picture/select/MiniS.png"),
		dxcur_pic_c(L"picture/select/MiniA.png"),
		dxcur_pic_c(L"picture/select/MiniB.png"),
		dxcur_pic_c(L"picture/select/MiniC.png"),
		dxcur_pic_c(L"picture/select/MiniD.png")
	};
public:
	std::vector<tstring> folder_str;

private:
	void DrawClear(int x, int y, int clearNo) const {
		if (0 <= clearNo && clearNo <= 4) {
			DrawGraph(x, y, this->CRate[clearNo].handle(), TRUE);
		}
	}

	void DrawRack(int x, int y, int rankNo) const {
		if (0 <= rankNo && rankNo <= 5) {
			DrawGraph(x, y, this->rankP[rankNo].handle(), TRUE);
		}
	}

	void DrawMainFolderOne(int dif, int BasePosX, int BasePosY, const tstring &str) const {
		DrawGraph(BasePosX - 120, BasePosY - 170, this->folder_bar[1].handle(), TRUE);
		DrawStringToHandle(BasePosX - 30, BasePosY - 137, str.c_str(), COLOR_BLACK, SmallFontData);
	}

	void DrawSubFolderOne(int dif, int BasePosX, int BasePosY, const tstring &str) const {
		DrawGraph(BasePosX - 120, BasePosY - 170, this->folder_bar[0].handle(), TRUE);
		DrawStringToHandle(BasePosX - 30, BasePosY - 137, str.c_str(), COLOR_WHITE, SmallFontData);
	}

	void DrawMainOne(int dif, int BasePosX, int BasePosY, const MUSIC_BOX_2 &songdata) const {
		DrawGraph(BasePosX - 120, BasePosY - 170, this->bar[1].handle(), TRUE);
		DrawStringToHandle(BasePosX - 30, BasePosY - 157, songdata.musicName.get_str().c_str(), COLOR_BLACK, SmallFontData);
		DrawStringToHandle(BasePosX - 30, BasePosY - 129, songdata.artist.get_str().c_str(), COLOR_BLACK, SmallFontData);
		this->DrawClear(BasePosX + 156, BasePosY - 132, songdata.ClearRank - 1);
		this->DrawRack(BasePosX + 156, BasePosY - 132, songdata.ScoreRate);
		for (int idif = 0; idif < 3; idif++) {
			DrawFormatStringToHandle(BasePosX - 25 + idif * 70, BasePosY - 97,
				COLOR_BLACK, SmallFontData, L"%2d", songdata.levelList[idif]);
		}
	}

	void DrawSubOne(int dif, int BasePosX, int BasePosY, const MUSIC_BOX_2 &songdata) const {
		DrawGraph(BasePosX - 120, BasePosY - 170, this->bar[0].handle(), TRUE);
		DrawStringToHandle(BasePosX - 30, BasePosY - 157, songdata.musicName.get_str().c_str(), COLOR_WHITE, SmallFontData);
		DrawStringToHandle(BasePosX - 30, BasePosY - 129, songdata.artist.get_str().c_str(), COLOR_WHITE, SmallFontData);
		this->DrawClear(BasePosX + 152, BasePosY - 163, songdata.ClearRank - 1);
		this->DrawRack(BasePosX + 152, BasePosY - 163, songdata.ScoreRate);
	}

public:
	void SlideBar(int vect) {
		this->UD = vect;
		this->startC = GetNowCount();
	}

	void DrawMusic(int Ypos, const rec_select_command_st &cmd, const songdata_set_t &songdata) const {
		int BasePosX = 0;
		int BasePosY = 0;
		int slide = 0;
		int picsong = 0;
		int moveC = 0;

		if (songdata.sizeSort() == 0) {
			slide = pals(0, 0, 250, this->UD * 80, moveC);
			BasePosY = slide + 4 * 80 + Ypos - 170 + lins(5, 180, 7, 100, VIEW_COUNT);
			BasePosX = lins(480, 80, 240, 40, BasePosY);
			this->DrawMainFolderOne(cmd.dif, BasePosX, BasePosY, _T("該当する曲が存在しません"));
			return;
		}

		moveC = maxs_2(-1 * (GetNowCount() - this->startC) + MUSE_FADTM, 0);
		picsong = (cmd.music + songdata.sizeSort() - (VIEW_COUNT / 2)) % songdata.sizeSort();

		for (int count = 0; count < VIEW_COUNT; count++) {
			slide = pals(0, 0, 250, this->UD * 80, moveC);
			BasePosY = slide + count * 80 + Ypos - 170;
			if (count <= (VIEW_COUNT / 2)) {
				BasePosY += lins(5, 180, 7, 100, VIEW_COUNT);
			}
			else {
				BasePosY += lins(5, 220, 7, 140, VIEW_COUNT);
			}
			BasePosX = lins(480, 80, 240, 40, BasePosY);

			if (count == (VIEW_COUNT / 2)) {
				this->DrawMainOne(cmd.dif, BasePosX, BasePosY, songdata[picsong]);
			}
			else {
				this->DrawSubOne(cmd.dif, BasePosX, BasePosY, songdata[picsong]);
			}

			picsong = (picsong + 1) % songdata.sizeSort();
		}
	}

#undef VIEW_COUNT
};

static class rec_chall_ui_c {
private:

public:
	rec_serect_backpic_c backpic{_T("picture/select/CHback.png")};
	rec_serect_jacket_c jacket;
	rec_chall_musicbar_c musicbar;
	rec_serect_disk_c disk;
	rec_serect_detail_c detail;
	rec_helpbar_c help;
	rec_cutin_c cutin;
	rec_serect_preview_sound_c previewSnd;
	rec_serect_snd_c snd;
	rec_se_system_c folderSnd = rec_se_system_c(_T("sound/folderSel.wav"));

	rec_chall_ui_c() = default;
	~rec_chall_ui_c() = default;

	void InitUi(const MUSIC_BOX_2 &songdata, int dif, const rec_chall_savedata_c &chall_data) {
		this->jacket.UpdateJacket(songdata.jacketPath);
		this->detail.ReloadDif4th(songdata.difP);
		this->previewSnd.UpdateSnd(songdata, dif);
		this->previewSnd.StartSnd();
		this->disk.SetChallData(chall_data.now_section, GetNowScore(chall_data));
	}

	void Update4th(const tstring &jacketName, int cmd_folder) {
		if (cmd_folder == 1) {
			jacket.UpdateJacket(jacketName);
			previewSnd.SetPresc(GetNowCount());
		}
		snd.PlaySnd();
	}

	void UpdateUD(const MUSIC_BOX_2 &songdata, int vect, int cmd_folder) {
		if (cmd_folder == 1) {
			this->detail.ReloadDif4th(songdata.difP);
		}
		this->musicbar.SlideBar(vect);
		this->disk.SlideDisk(vect);
		this->Update4th(songdata.jacketPath, cmd_folder);
	}

	void DrawUi(const rec_select_command_st &cmd, songdata_set_t &songdata) {
		if (songdata.sizeSort() == 0) {
			this->backpic.DrawBackPic();
			this->musicbar.DrawMusic(300, cmd, songdata);
			this->disk.DrawDiskSet(-30, 25, songdata.sortMode, true);
			this->detail.DrawDetailMinimal(20, 60, cmd.dif);
			this->previewSnd.CheckTime();
		}
		else {
			this->backpic.DrawBackPic();
			this->jacket.DrawJacket(380, 85, 500);
			this->musicbar.DrawMusic(300, cmd, songdata);
			this->disk.DrawDiskSet(-30, 25, songdata.sortMode, true);
			this->detail.DrawDetailAll(20, 60, songdata[cmd.music], cmd.dif);
			this->previewSnd.CheckTime();
			this->previewSnd.CheckSnd(songdata[cmd.music], cmd.dif);
		}
		this->help.DrawHelp(rec_helpbar_type_ec::CHALLENGE);
		this->cutin.DrawCut();
	}
};

#pragma endregion
/* ui class */

#pragma region rec_chall_savedata_c

bool rec_chall_savedata_c::ReadData(void) {
	FILE *fp;
	_wfopen_s(&fp, _T("save/Chall.dat"), _T("rb"));
	if (fp == nullptr) { return false; }

	for (size_t i = 0; i < this->now_score.size(); i++) {
		ReadFileForTString(this->now_score[i].music_name, fp);
		fread(&this->now_score[i].dif_type, sizeof(rec_dif_t), 1, fp);
		fread(&this->now_score[i].level,    sizeof(int),       1, fp);
		fread(&this->now_score[i].score,    sizeof(int),       1, fp);
	}
	fread(&this->best_score, sizeof(int), 1, fp);
	for (size_t i = 0; i < this->list.size(); i++) {
		fread(&this->list[i], sizeof(size_t), 1, fp);
	}
	fclose(fp);
	return true;
}

bool rec_chall_savedata_c::WriteData(void) const {
	FILE *fp;
	_wfopen_s(&fp, L"save/Chall.dat", L"wb");
	if (fp == nullptr) { return false; }

	for (size_t i = 0; i < this->now_score.size(); i++) {
		WriteFileForTString(this->now_score[i].music_name, fp);
		fwrite(&this->now_score[i].dif_type, sizeof(rec_dif_t), 1, fp);
		fwrite(&this->now_score[i].level,    sizeof(int),       1, fp);
		fwrite(&this->now_score[i].score,    sizeof(int),       1, fp);
	}
	fwrite(&this->best_score, sizeof(int), 1, fp);
	for (size_t i = 0; i < this->list.size(); i++) {
		fwrite(&this->list[i], sizeof(size_t), 1, fp);
	}
	fclose(fp);
	return true;
}

int rec_chall_savedata_c::CalNextLevel(void) const {
	if (this->now_section <= 1) { return 6; }
	int ret = 6;
	for (size_t i = 0; i + 1 < this->now_section; i++) {
		if ((this->now_section == 4) &&
			(REC_CHALL_STEP11_BORDER < this->now_score[i].score)
		) {
			ret = max(ret, 11);
		}
		else if (REC_CHALL_STEP10_BORDER < this->now_score[i].score) {
			ret = max(ret, 10);
		}
		else if (REC_CHALL_STEP9_BORDER < this->now_score[i].score) {
			ret = max(ret, 9);
		}
		else if (REC_CHALL_STEP8_BORDER < this->now_score[i].score) {
			ret = max(ret, 8);
		}
		else if (REC_CHALL_STEP7_BORDER < this->now_score[i].score) {
			ret = max(ret, 7);
		}
	}
	return ret;
}

void rec_chall_savedata_c::SetScore(const tstring music_name, rec_dif_t dif, int lv, int score) {
	size_t idx = this->now_section - 1;
	this->now_score[idx].music_name = music_name;
	this->now_score[idx].dif_type   = dif;
	this->now_score[idx].level      = lv;
	switch (lv) {
	case 1:
		this->now_score[idx].score = score * REC_CHALL_DIF_BONUS_1;
		break;
	case 2:
		this->now_score[idx].score = score * REC_CHALL_DIF_BONUS_2;
		break;
	case 3:
		this->now_score[idx].score = score * REC_CHALL_DIF_BONUS_3;
		break;
	case 4:
		this->now_score[idx].score = score * REC_CHALL_DIF_BONUS_4;
		break;
	case 5:
		this->now_score[idx].score = score * REC_CHALL_DIF_BONUS_5;
		break;
	case 6:
		this->now_score[idx].score = score * REC_CHALL_DIF_BONUS_6;
		break;
	case 7:
		this->now_score[idx].score = score * REC_CHALL_DIF_BONUS_7;
		break;
	case 8:
		this->now_score[idx].score = score * REC_CHALL_DIF_BONUS_8;
		break;
	case 9:
		this->now_score[idx].score = score * REC_CHALL_DIF_BONUS_9;
		break;
	case 10:
		this->now_score[idx].score = score * REC_CHALL_DIF_BONUS_10;
		break;
	case 11:
		this->now_score[idx].score = score * REC_CHALL_DIF_BONUS_11;
		break;
	default:
		this->now_score[idx].score = 0;
		break;
	}
}

void rec_chall_savedata_c::ResetList(void) {
	for (size_t i = 0; i < this->list.size(); i++) {
		this->list[i] = 0;
	}
}

#pragma endregion
/* rec_chall_savedata_c */

#if 1 /* after class action */

static void RecSerectKeyActUD(rec_select_command_st &cmd, int vect,
	rec_chall_ui_c &uiClass, songdata_set_t &songdata)
{
	if (songdata.sizeSort() == 0) { return; }

	size_t list_size = songdata.sizeSort();

	switch (vect) {
	case REC_SELECT_VECT_UP:
		cmd.music--;
		if (cmd.music < 0) { cmd.music = list_size - 1; }
		break;
	case REC_SELECT_VECT_DOWN:
		cmd.music++;
		if (cmd.music >= list_size) { cmd.music = 0; }
		break;
	default:
		return;
	}

	cmd.dif = songdata[cmd.music].LvType;

	uiClass.UpdateUD(songdata[cmd.music], vect, 1);

	return;
}

static void RecChallSetToPlay(rec_to_play_set_t &toPlay, const rec_select_command_st &cmd,
	const songdata_set_t &songdata)
{
	if (CheckHitKey(KEY_INPUT_LSHIFT) == 1 || CheckHitKey(KEY_INPUT_RSHIFT) == 1) {
		toPlay.shift = 1;
	}
	else { toPlay.shift = 0; }
	toPlay.autoFg  = 0;
	toPlay.packNo  = songdata[cmd.music].packNo;
	toPlay.musicNo = songdata[cmd.music].musicNo;
	toPlay.dif     = songdata[cmd.music].LvType;
	return;
}

static void RecSerectKeyActAll(now_scene_t &next, rec_to_play_set_t &toPlay,
	rec_select_command_st &cmd, rec_chall_ui_c &uiClass, songdata_set_t &songdata)
{
	rec_select_key_et key = REC_SELECT_KEY_NONE;

	/* 操作検出*/
	if (uiClass.cutin.IsClosing() == 0) { key = RecSerectKeyCheck(); }
	else { key = REC_SELECT_KEY_NONE; }

	/* 動作 */
	switch (key) {
	case REC_SELECT_KEY_RETURN:
		// 選択できる曲であるかどうか (Lvが0以上であるかで判定)
		if (songdata[cmd.music].level < 0) { break; }
		RecChallSetToPlay(toPlay, cmd, songdata);
		next = SCENE_MUSIC;
		uiClass.cutin.SetCutTipFg(CUTIN_TIPS_SONG);
		uiClass.cutin.SetCutSong(songdata[cmd.music].musicName.get_str(),
			songdata[cmd.music].jacketPath);
		uiClass.cutin.SetIo(CUT_FRAG_IN);
		break;
	case REC_SELECT_KEY_UP:
		RecSerectKeyActUD(cmd, REC_SELECT_VECT_UP,    uiClass, songdata);
		break;
	case REC_SELECT_KEY_DOWN:
		RecSerectKeyActUD(cmd, REC_SELECT_VECT_DOWN,  uiClass, songdata);
		break;
	case REC_SELECT_KEY_ESC:
		next = SCENE_MENU;
		uiClass.cutin.SetTipNo();
		uiClass.cutin.SetCutTipFg(CUTIN_TIPS_ON);
		uiClass.cutin.SetIo(CUT_FRAG_IN);
		break;
	default:
		break;
	}

	return;
}

#endif /* after class action */

now_scene_t rec_challenge(rec_to_play_set_t &toPlay) {
	/* int */
	rec_select_command_st cmd;

	/* typedef */
	now_scene_t next = SCENE_EXIT;
	songdata_set_t songdata;
	rec_chall_savedata_c challdata;

	/* class */
	rec_chall_ui_c uiClass;

	SortSong(songdata);
	GetMouseWheelRotVol();
	while (GetMouseInputLog2(NULL, NULL, NULL, NULL, true) == 0) {}
	uiClass.cutin.SetIo(CUT_FRAG_OUT);
	challdata.ReadData();
	if (challdata.list[0] == 0 && challdata.list[12] == 0) {
		songdata.SearchChallenge(6);
		songdata.GetChallengeList(challdata.list);
	}
	else {
		songdata.SetChallengeList(challdata.list);
	}

	uiClass.InitUi(songdata[cmd.music], cmd.dif, challdata);

	while (1) {
		ClearDrawScreen();
		uiClass.DrawUi(cmd, songdata);
		ScreenFlip();
		RecSerectKeyActAll(next, toPlay, cmd, uiClass, songdata);
		if (next == SCENE_RELOAD) { return SCENE_RELOAD; }
		if (uiClass.cutin.IsEndAnim()) { break; }
		if (GetWindowUserCloseFlag(TRUE)) {
			next = SCENE_EXIT;
			break;
		}
		WaitTimer(WAIT_TIME_ON_GAMELOOP);
	}

	challdata.WriteData();

	toPlay.isChallenge = true;

	return next;
}
