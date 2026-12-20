/**
 * やりたいこと
 * リロード中の背景
 * マウス選択機能の復活
 * スペルミスを直す serect -> select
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
#include <musicserect2.h>

#endif /* include */


#pragma region music filter

typedef struct rec_select_folder_s {
	tstring folderName = _T("");
	bool dif_select = true;
	bool (*filter_func)(const MUSIC_BOX_2 &detail, int view_dif) = nullptr;
} rec_select_folder_st;

static bool rec_select_filter_all(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.LvType == view_dif); /* 難易度フィルタのみ */
}

static bool rec_select_filter_lv0(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 0);
}

static bool rec_select_filter_lv1(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 1);
}

static bool rec_select_filter_lv2(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 2);
}

static bool rec_select_filter_lv3(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 3);
}

static bool rec_select_filter_lv4(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 4);
}

static bool rec_select_filter_lv5(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 5);
}

static bool rec_select_filter_lv6(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 6);
}

static bool rec_select_filter_lv7(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 7);
}

static bool rec_select_filter_lv8(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 8);
}

static bool rec_select_filter_lv9(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 9);
}

static bool rec_select_filter_lv10(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 10);
}

static bool rec_select_filter_lv11(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level >= 11);
}

static bool rec_select_filter_scoreD(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.Hscore < RED_SCORE_C_BORDER );
}

static bool rec_select_filter_scoreC(const MUSIC_BOX_2 &detail, int view_dif) {
	return (IS_BETWEEN_RIGHT_LESS(RED_SCORE_C_BORDER, detail.Hscore, RED_SCORE_B_BORDER));
}

static bool rec_select_filter_scoreB(const MUSIC_BOX_2 &detail, int view_dif) {
	return (IS_BETWEEN_RIGHT_LESS(RED_SCORE_B_BORDER, detail.Hscore, RED_SCORE_A_BORDER));
}

static bool rec_select_filter_scoreA(const MUSIC_BOX_2 &detail, int view_dif) {
	return (IS_BETWEEN_RIGHT_LESS(RED_SCORE_A_BORDER, detail.Hscore, RED_SCORE_S_BORDER));
}

static bool rec_select_filter_scoreS(const MUSIC_BOX_2 &detail, int view_dif) {
	return (IS_BETWEEN_RIGHT_LESS(RED_SCORE_S_BORDER, detail.Hscore, RED_SCORE_RC_BORDER));
}

static bool rec_select_filter_scoreRC(const MUSIC_BOX_2 &detail, int view_dif) {
	return (RED_SCORE_RC_BORDER <= detail.Hscore);
}

static bool rec_select_filter_typeNP(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.ClearRank == REC_CLEAR_RANK_NO_PLAY);
}

static bool rec_select_filter_typeDP(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.ClearRank == REC_CLEAR_RANK_DROPED);
}

static bool rec_select_filter_typeCL(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.ClearRank == REC_CLEAR_RANK_CLEARED);
}

static bool rec_select_filter_typeNM(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.ClearRank == REC_CLEAR_RANK_NOMISS);
}

static bool rec_select_filter_typeFC(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.ClearRank == REC_CLEAR_RANK_FULLCOMBO);
}

static bool rec_select_filter_typePF(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.ClearRank == REC_CLEAR_RANK_PERFECT);
}

static bool rec_select_filter_original(const MUSIC_BOX_2 &detail, int view_dif) {
	if (detail.LvType != view_dif) { return false; }
	if (detail.packName == _T("Curbine Original 1")) { return true; }
	if (detail.packName == _T("Curbine Original 2")) { return true; }
	if (detail.packName == _T("Curbine Original 3")) { return true; }
	return false;
}

static bool rec_select_filter_freem(const MUSIC_BOX_2 &detail, int view_dif) {
	if (detail.LvType != view_dif) { return false; }
	return detail.packName == _T("From Free Music");
}

static bool rec_select_filter_nature(const MUSIC_BOX_2 &detail, int view_dif) {
	if (detail.LvType != view_dif) { return false; }
	return detail.packName == _T("Nature Prhysm Collection");
}

static bool rec_select_filter_without(const MUSIC_BOX_2 &detail, int view_dif) {
	if (detail.LvType != view_dif) { return false; }
	return detail.packName == _T("without Permission");
}

static bool rec_select_filter_spthanks(const MUSIC_BOX_2 &detail, int view_dif) {
	if (detail.LvType != view_dif) { return false; }
	return detail.packName == _T("special thanks");
}

static std::vector<rec_select_folder_st> s_folder_list = {
	{ _T("ALL"),                       true, rec_select_filter_all      },
	{ _T("LEVEL 0"),                  false, rec_select_filter_lv0      },
	{ _T("LEVEL 1"),                  false, rec_select_filter_lv1      },
	{ _T("LEVEL 2"),                  false, rec_select_filter_lv2      },
	{ _T("LEVEL 3"),                  false, rec_select_filter_lv3      },
	{ _T("LEVEL 4"),                  false, rec_select_filter_lv4      },
	{ _T("LEVEL 5"),                  false, rec_select_filter_lv5      },
	{ _T("LEVEL 6"),                  false, rec_select_filter_lv6      },
	{ _T("LEVEL 7"),                  false, rec_select_filter_lv7      },
	{ _T("LEVEL 8"),                  false, rec_select_filter_lv8      },
	{ _T("LEVEL 9"),                  false, rec_select_filter_lv9      },
	{ _T("LEVEL 10"),                 false, rec_select_filter_lv10     },
	{ _T("LEVEL 11+"),                false, rec_select_filter_lv11     },
	{ _T("SCORE D"),                  false, rec_select_filter_scoreD   },
	{ _T("SCORE C"),                  false, rec_select_filter_scoreC   },
	{ _T("SCORE B"),                  false, rec_select_filter_scoreB   },
	{ _T("SCORE A"),                  false, rec_select_filter_scoreA   },
	{ _T("SCORE S"),                  false, rec_select_filter_scoreS   },
	{ _T("SCORE RC"),                 false, rec_select_filter_scoreRC  },
	{ _T("No Play"),                  false, rec_select_filter_typeNP   },
	{ _T("Dropped"),                  false, rec_select_filter_typeDP   },
	{ _T("Cleared"),                  false, rec_select_filter_typeCL   },
	{ _T("No Miss"),                  false, rec_select_filter_typeNM   },
	{ _T("Full Combo"),               false, rec_select_filter_typeFC   },
	{ _T("Perfect"),                  false, rec_select_filter_typePF   },
	{ _T("Curbine Original"),          true, rec_select_filter_original },
	{ _T("From Free Music"),           true, rec_select_filter_freem    },
	{ _T("Nature Prhysm Collection"),  true, rec_select_filter_nature   },
	{ _T("without Permission"),        true, rec_select_filter_without  },
	{ _T("special thanks"),            true, rec_select_filter_spthanks }
};

#pragma endregion music filter

#if 1 /* all relord */

static void RecSelectAllRelordDrawInfo(const tstring &musicName, uint iDif) {
	const tstring difName[4] = { _T("AUTO"), _T("EASY"), _T("NORMAL"), _T("HARD") }; /* anotherは非表示 */
	static DxTime_t Btime = 0;

	if (((Btime + 50) >= GetNowCount()) || (iDif >= 4)) { return; }

	Btime = GetNowCount();
	ClearDrawScreen();
	DrawFormatString(5, 5, COLOR_WHITE, L"all record relording...\n%s[%s]", musicName.c_str(), difName[iDif].c_str());
	ScreenFlip();
	return;
}

static void RecSelectAllRelord(void) {
	tstring path;
	DxTime_t next_time = 0;
	std::vector<tstring> pack_list;
	if (RecGetPackList(pack_list) == false) { return; }

	for (uint iPack = 0; iPack < pack_list.size(); iPack++) {
		tstring pack_path = L"record/" + pack_list[iPack];
		std::vector<tstring> music_list;
		if (RecGetMusicList(music_list, pack_list[iPack]) == false) { continue; }
		for (uint iSong = 0; iSong < music_list.size(); iSong++) {
			for (uint iDif = 0; iDif < 5; iDif++) {
				if (next_time <= GetNowCount()) {
					RecSelectAllRelordDrawInfo(music_list[iSong], iDif);
					next_time = GetNowCount() + 100;
				}
				if (RecordLoad2(iPack, iSong, iDif) != REC_ERROR_NONE) {
					continue;
				}
				if (RecGetMusicMapRrsPath(path, iPack, iSong, (rec_dif_t)iDif) != 0) { continue; }
				cal_ddif_3(path.c_str());
			}
		}
	}
	return;
}

#endif

#if 1 /* sub action */

static int RecSerectGetDiscoverRate(int Hscore) {
	const int border_0    = 90000;
	const int border_25   = 92500;
	const int border_50   = 95000;
	const int border_750  = 98000;
	const int border_1000 = 99000;
	if (Hscore     < border_0) { return 0; }
	if (border_1000 <= Hscore) { return 1000; }
	if (IS_BETWEEN_RIGHT_LESS(border_750, Hscore, border_1000)) {
		return pals(border_1000, 1000, border_750, 750, Hscore);
	}
	if (IS_BETWEEN_RIGHT_LESS(border_50,  Hscore, border_750)) {
		return pals(border_50,     50, border_750, 750, Hscore);
	}
	if (IS_BETWEEN_RIGHT_LESS(border_25,  Hscore, border_50)) {
		return pals(border_50,     50, border_25,   25, Hscore);
	}
	if (IS_BETWEEN_RIGHT_LESS(border_0,   Hscore, border_25)) {
		return pals(border_0,       0, border_25,   25, Hscore);
	}
}

static bool RecSerectTrySecret(int Hscore) {
	return GetRand(1000) <= RecSerectGetDiscoverRate(Hscore);
}

static bool RecSelectFindSecret(MUSIC_BOX_2 *dest, const songdata_set_t &songdata, tstring musicName, int cmd) {
	for (size_t i = cmd; i < songdata.sizeAll(); i++) {
		if (songdata[cmd].musicName.get_str() != musicName) { return false; }
		if (songdata[cmd].LvType == REC_DIF_SECRET) {
			*dest = songdata[cmd];
			return true;
		}
	}
	return false;
}

static bool RecSerectTrySecret2(const songdata_set_t &songdata, int AutoFlag, int cmd, int dif) {
	const MUSIC_BOX_2 &target = songdata[cmd];
	if (AutoFlag == 1) { return false; }
	if (target.LvType != REC_DIF_HARD) { return false; }
	if (target.Hscore < 90000) { return false; }
	if (target.toSecret == false) { return false; }
	MUSIC_BOX_2 secret;
	if (RecSelectFindSecret(&secret, songdata, target.musicName.get_str(), cmd) == false) { return false; }
	if (secret.musicFilePath == _T("NULL")) { return false; }
	if (secret.Hscore > 0) { return false; }
	return RecSerectTrySecret(target.Hscore);
}

static bool Rec_Select_DifFilter(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.LvType == view_dif);
}

/**
 * 曲リストを並び替えします
 * @param[in] songdata 曲データ
 * @param[in] dif 難易度
 * TODO: songdata_set_tの中に入れる。
 */
static void SortSong(songdata_set_t &songdata, int dif, int folderNo) {
	songdata.Search(s_folder_list[folderNo].filter_func, dif);
	songdata.SortByNowMode();
}

/**
 * SortSongで並び替えをした後、cmdを前と同じ曲に合わせます
 * @param[in] songdata 曲データ
 * @param[in] mode 並び替えの方法
 * @param[in] dif 難易度
 * @param[out] cmd commandの格納場所
 */
static void SortSongWithSave(songdata_set_t &songdata, int dif, int &cmd, int folderNo) {
	tstring save;
	if (songdata.sizeSort() == 0) {
		cmd = 0;
		SortSong(songdata, dif, folderNo);
		return;
	}
	save = songdata[betweens(0, cmd, songdata.sizeSort() - 1)].musicName.get_str();
	SortSong(songdata, dif, folderNo);
	for (int i = 0; i < songdata.sizeSort(); i++) {
		if (save == songdata[i].musicName.get_str()) {
			cmd = i;
			break;
		}
	}
	cmd = min(cmd, songdata.sizeSort() - 1);
	return;
}

static void RecSerectLoadBefCmd(rec_select_command_st &cmd, rec_select_sorttype_ec &sortMode) {
	FILE *fp;
	_wfopen_s(&fp, L"save/SongSelect2.dat", L"rb");
	if (fp != NULL) {
		fread(&cmd.music, sizeof(int), 1, fp);
		fread(&cmd.dif, sizeof(int), 1, fp);
		fread(&sortMode, sizeof(rec_select_sorttype_ec), 1, fp);
		fread(&cmd.folderNo, sizeof(int), 1, fp);
		fclose(fp);
	}
	return;
}

static void RecSerectSaveBefCmd(const rec_select_command_st &cmd, rec_select_sorttype_ec sortMode) {
	FILE *fp;
	_wfopen_s(&fp, L"save/SongSelect2.dat", L"wb");
	if (fp != NULL) {
		fwrite(&cmd.music, sizeof(int), 1, fp);
		fwrite(&cmd.dif, sizeof(int), 1, fp);
		fwrite(&sortMode, sizeof(rec_select_sorttype_ec), 1, fp);
		fwrite(&cmd.folderNo, sizeof(int), 1, fp);
		fclose(fp);
	}
	return;
}

#endif /* sub action */

#pragma region ui class

static class rec_serect_musicbar_c {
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

	void DrawFolder(int Ypos, const rec_select_command_st &cmd) const {
		int BasePosX = 0;
		int BasePosY = 0;
		int slide = 0;
		int picsong = 0;
		int moveC = 0;

		moveC = maxs_2(-1 * (GetNowCount() - this->startC) + MUSE_FADTM, 0);
		picsong = (cmd.music + s_folder_list.size() - (VIEW_COUNT / 2)) % s_folder_list.size();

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
				this->DrawMainFolderOne(cmd.dif, BasePosX, BasePosY, s_folder_list[picsong].folderName);
			}
			else {
				this->DrawSubFolderOne(cmd.dif, BasePosX, BasePosY, s_folder_list[picsong].folderName);
			}

			picsong = (picsong + 1) % s_folder_list.size();
		}
	}

#undef VIEW_COUNT
};

static class rec_serect_ui_c {
private:

public:
	rec_serect_backpic_c backpic{_T("picture/select/MSback.png")};
	rec_serect_jacket_c jacket;
	rec_serect_musicbar_c musicbar;
	rec_serect_disk_c disk;
	rec_serect_detail_c detail;
	rec_helpbar_c help;
	rec_cutin_c cutin;
	rec_serect_preview_sound_c previewSnd;
	rec_serect_snd_c snd;
	rec_se_system_c folderSnd = rec_se_system_c(_T("sound/folderSel.wav"));

	rec_serect_ui_c() = default;
	~rec_serect_ui_c() = default;

	void InitUi(const MUSIC_BOX_2 &songdata, int dif) {
		this->detail.SetDif(songdata.LvType);
		this->jacket.UpdateJacket(songdata.jacketPath);
		this->detail.ReloadDif4th(songdata.difP);
		this->previewSnd.UpdateSnd(songdata, dif);
		this->previewSnd.StartSnd();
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
			this->detail.SetDif(songdata.LvType);
		}
		this->musicbar.SlideBar(vect);
		this->disk.SlideDisk(vect);
		this->Update4th(songdata.jacketPath, cmd_folder);
	}

	void UpdateLR(songdata_set_t &songdata, int *cmd, int dif, int vect, int cmd_folder, int cmd_folderNo) {
		if (cmd_folder == 1) {
			if (songdata.sizeSort() != 0) {
				this->detail.ReloadDif4th(songdata[*cmd].difP);
			}
		}
		SortSongWithSave(songdata, dif, *cmd, cmd_folderNo);
		if (songdata.sizeSort() == 0) {
			MUSIC_BOX_2 buf;
			this->detail.SetDif((rec_dif_t)dif);
			this->Update4th(buf.jacketPath, cmd_folder);
		}
		else {
			this->detail.SetDif(songdata[*cmd].LvType);
			this->Update4th(songdata[*cmd].jacketPath, cmd_folder);
		}
	}

	void UpdateInFolder(songdata_set_t &songdata, int *cmd, int dif, int vect, int cmd_folder, int cmd_folderNo) {
		if (cmd_folder == 1) {
			if (songdata.sizeSort() != 0) {
				this->detail.ReloadDif4th(songdata[*cmd].difP);
			}
		}
		this->folderSnd.reserveSound();
		this->folderSnd.playSound();
		if (songdata.sizeSort() != 0) {
			this->detail.SetDif(songdata[*cmd].LvType);
		}
		SortSongWithSave(songdata, dif, *cmd, cmd_folderNo);
		if (songdata.sizeSort() == 0) {
			MUSIC_BOX_2 buf;
			this->Update4th(buf.jacketPath, cmd_folder);
		}
		else {
			this->Update4th(songdata[*cmd].jacketPath, cmd_folder);
		}
	}

	void DrawUi(const rec_select_command_st &cmd, songdata_set_t &songdata) {
		if (cmd.folder == 0) {
			this->backpic.DrawBackPic();
			this->musicbar.DrawFolder(300, cmd);
			this->disk.DrawDiskSet(-30, 25, songdata.sortMode);
			this->detail.DrawDetailMinimal(20, 60, cmd.dif);
			this->previewSnd.CheckTime();
		}
		else if (songdata.sizeSort() == 0) {
			this->backpic.DrawBackPic();
			this->musicbar.DrawMusic(300, cmd, songdata);
			this->disk.DrawDiskSet(-30, 25, songdata.sortMode);
			this->detail.DrawDetailMinimal(20, 60, cmd.dif);
			this->previewSnd.CheckTime();
		}
		else {
			this->backpic.DrawBackPic();
			this->jacket.DrawJacket(380, 85, 500);
			this->musicbar.DrawMusic(300, cmd, songdata);
			this->disk.DrawDiskSet(-30, 25, songdata.sortMode);
			this->detail.DrawDetailAll(20, 60, songdata[cmd.music], cmd.dif);
			this->previewSnd.CheckTime();
			this->previewSnd.CheckSnd(songdata[cmd.music], cmd.dif);
		}
		this->help.DrawHelp(rec_helpbar_type_ec::SELECT);
		this->cutin.DrawCut();
	}
};

#pragma endregion
/* ui class */

#if 1 /* after class action */

static void RecSerectKeyActLR(rec_select_command_st &cmd, int vect,
	rec_serect_ui_c &uiClass, songdata_set_t &songdata)
{
	if (s_folder_list[cmd.folderNo].dif_select == false) { return; }
	if (cmd.folder == 0) { return; }
	switch (vect) {
	case REC_SELECT_VECT_LEFT:
		cmd.dif--;
		if (cmd.dif < 0) {
			cmd.dif = 0;
			return;
		}
		break;
	case REC_SELECT_VECT_RIGHT:
		cmd.dif++;
		if (cmd.dif > 4) {
			cmd.dif = 4;
			return;
		}
		break;
	default:
		return;
	}

	uiClass.UpdateLR(songdata, &cmd.music, cmd.dif, vect, cmd.folder, cmd.folderNo);

	return;
}

static void RecSerectKeyActUD(rec_select_command_st &cmd, int vect,
	rec_serect_ui_c &uiClass, songdata_set_t &songdata)
{
	size_t list_size = 0;
	if (cmd.folder == 1 && songdata.sizeSort() == 0) { return; }

	switch (cmd.folder) {
	case 0:
		list_size = s_folder_list.size();
		break;
	case 1:
		list_size = songdata.sizeSort();
		break;
	}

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

	if ((cmd.folder == 1) && (s_folder_list[cmd.folderNo].dif_select == false)) {
		cmd.dif = songdata[cmd.music].LvType;
	}

	if (cmd.folder == 0) {
		MUSIC_BOX_2 buf;
		uiClass.UpdateUD(buf, vect, cmd.folder);
	}
	else {
		uiClass.UpdateUD(songdata[cmd.music], vect, cmd.folder);
	}

	return;
}

static void RecSerectKeyActAll(now_scene_t &next, rec_to_play_set_t &toPlay,
	rec_select_command_st &cmd, rec_serect_ui_c &uiClass, songdata_set_t &songdata)
{
	rec_select_key_et key = REC_SELECT_KEY_NONE;

	/* 操作検出*/
	if (uiClass.cutin.IsClosing() == 0) { key = RecSerectKeyCheck(); }
	else { key = REC_SELECT_KEY_NONE; }

	/* 動作 */
	switch (key) {
	case REC_SELECT_KEY_RETURN:
		if (cmd.folder == 0) {
			cmd.folder = 1;
			cmd.folderNo = cmd.music;
			songdata.Search(s_folder_list[cmd.music].filter_func, cmd.dif);
			SortSongWithSave(songdata, cmd.dif, cmd.music, cmd.folderNo);
			uiClass.UpdateInFolder(songdata, &cmd.music, cmd.dif, REC_SELECT_VECT_DOWN, cmd.folder, cmd.folderNo);
		}
		else {
			// 選択できる曲であるかどうか (Lvが0以上であるかで判定)
			if (songdata.sizeSort() == 0) { break; }
			if (songdata[cmd.music].level < 0) { break; }
			RecSerectSetToPlay(toPlay, cmd, songdata);
			//隠し曲用
			if (RecSerectTrySecret2(songdata, toPlay.autoFg, cmd.music, cmd.dif) == true) {
				toPlay.dif = 5;
			}
			next = SCENE_MUSIC;
			uiClass.cutin.SetCutTipFg(CUTIN_TIPS_SONG);
			uiClass.cutin.SetCutSong(songdata[cmd.music].musicName.get_str(),
				songdata[cmd.music].jacketPath);
			uiClass.cutin.SetIo(CUT_FRAG_IN);
		}
		break;
	case REC_SELECT_KEY_BACK:
		if (cmd.folder == 1) {
			cmd.folder = 0;
			cmd.music = cmd.folderNo;
		}
		break;
	case REC_SELECT_KEY_UP:
		RecSerectKeyActUD(cmd, REC_SELECT_VECT_UP,    uiClass, songdata);
		break;
	case REC_SELECT_KEY_DOWN:
		RecSerectKeyActUD(cmd, REC_SELECT_VECT_DOWN,  uiClass, songdata);
		break;
	case REC_SELECT_KEY_LEFT:
		RecSerectKeyActLR(cmd, REC_SELECT_VECT_LEFT,  uiClass, songdata);
		break;
	case REC_SELECT_KEY_RIGHT:
		RecSerectKeyActLR(cmd, REC_SELECT_VECT_RIGHT, uiClass, songdata);
		break;
	case REC_SELECT_KEY_SORT:
		++songdata.sortMode;
		SortSongWithSave(songdata, cmd.dif, cmd.music, cmd.folderNo);
		break;
	case REC_SELECT_KEY_RELORD:
		next = SCENE_RELOAD;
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

static now_scene_t musicselect2(rec_to_play_set_t &toPlay) {
	/* int */
	rec_select_command_st cmd;

	/* typedef */
	now_scene_t next = SCENE_EXIT;
	songdata_set_t songdata;

	/* class */
	rec_serect_ui_c uiClass;

	RecSerectLoadBefCmd(cmd, songdata.sortMode);
	cmd.music = betweens(0, cmd.music, s_folder_list.size() - 1);
	cmd.dif = betweens(0, cmd.dif, 4);
	SortSong(songdata, cmd.dif, cmd.folderNo);
	if (songdata.sizeSort() == 0) {
		MUSIC_BOX_2 buf;
		uiClass.InitUi(buf, cmd.dif);
	}
	else {
		uiClass.InitUi(songdata[cmd.music], cmd.dif);
	}
	GetMouseWheelRotVol();
	while (GetMouseInputLog2(NULL, NULL, NULL, NULL, true) == 0) {}
	uiClass.cutin.SetIo(CUT_FRAG_OUT);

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

	RecSerectSaveBefCmd(cmd, songdata.sortMode);

	return next;
}

now_scene_t musicserect(rec_to_play_set_t *toPlay) {
	now_scene_t next = SCENE_EXIT;
	while (1) {
		next = musicselect2(*toPlay);
		/* RecSelectAllRelordを実行するためにはmusicserect2から抜ける必要がある。スタックオーバーフローを起こすから */
		if (next == SCENE_RELOAD) { RecSelectAllRelord(); }
		else { break; }
	}
	toPlay->isChallenge = false;
	return next;
}
