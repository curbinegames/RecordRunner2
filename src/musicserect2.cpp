/**
 * やりたいこと
 * リロード中の背景
 * マウス選択機能の復活
 * スペルミスを直す serect -> select
 */

#if 1 /* include */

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

/* own include */
#include <musicserect2.h>

#endif /* include */

#if 1 /* define */

#define PackNumLim 16

#define MUSE_FADTM 250
#define MUSE_KEYTM 500

#define REC_SELECT_VECT_UP    -1
#define REC_SELECT_VECT_DOWN   1
#define REC_SELECT_VECT_LEFT   1
#define REC_SELECT_VECT_RIGHT -1

#define REC_SELECT_DEFAULT_SAMPLE_RATE 44100

#endif /* define */

typedef enum rec_select_key_e {
	REC_SELECT_KEY_NONE   = 0,
	REC_SELECT_KEY_RETURN = 1,
	REC_SELECT_KEY_BACK   = 2,
	REC_SELECT_KEY_UP     = 3,
	REC_SELECT_KEY_DOWN   = 4,
	REC_SELECT_KEY_LEFT   = 5,
	REC_SELECT_KEY_RIGHT  = 6,
	REC_SELECT_KEY_SORT   = 7,
	REC_SELECT_KEY_RELORD = 8,
	REC_SELECT_KEY_ESC    = 9
} rec_select_key_et;

enum class rec_select_sorttype_ec {
	DEFAULT,
	SCORE,
	LEVEL
};

rec_select_sorttype_ec &operator++(rec_select_sorttype_ec &val) {
    switch (val) {
    case rec_select_sorttype_ec::LEVEL: /* 上限ループ */
        val = rec_select_sorttype_ec::DEFAULT;
        break;
    default:
        val = static_cast<rec_select_sorttype_ec>(static_cast<int>(val) + 1);
    }
    return val;
}

typedef struct music_box_2 {
	bool toSecret  = false;
	int level      = -1;
	int preview[2] = {0, 10000};
	int Hscore     =  0;
	int Hdis       =  0;
	int packNo     =  0;
	int musicNo    =  0;
	double Hacc    =  0.0;
	int levelList[4] = {-1, -1, -1, -1}; //0=easy, 1=normal, 2=hard, 3=another
	rec_dif_t LvType = REC_DIF_EASY;
	rec_score_rate_t ScoreRate = REC_SCORE_RATE_NO_PLAY;
	rec_clear_rank_t ClearRank = REC_CLEAR_RANK_NO_PLAY;
	rec_system_langstr_c musicName;
	rec_system_langstr_c artist;
	tstring difP          = _T("");
	tstring packName      = _T("");
	tstring musicFilePath = _T("");
	tstring jacketPath    = _T("");
	rec_ddif_pal_t mpal;
} MUSIC_BOX_2;

typedef struct rec_select_command_s {
	int music  = 0;
	int dif    = 1;
	int folder = 1; /* 0=フォルダ選択, 1=曲選択 */
	int folderNo = 0; /* 選択中のフォルダ */
} rec_select_command_st;

class rec_select_musiclist_c {
private:
	std::vector<MUSIC_BOX_2> data;

private: /* 初期化系 */
	rec_error_t ReadMusicOneDif(
		MUSIC_BOX_2 &dest, const tstring &path, const tstring &packName,
		int packNum, int musicNo, rec_dif_t dif
	) const {
		rec_error_t err = REC_ERROR_NONE;
		rec_mapenc_basedata_st buf;
		err = RecMapencGetBaseData(buf, path);
		if (err != REC_ERROR_NONE) { return err; }
		dest.LvType        = dif;
		dest.level         = buf.level;
		dest.preview[0]    = buf.preview[0];
		dest.preview[1]    = buf.preview[1];
		dest.packNo        = packNum;
		dest.musicNo       = musicNo;
		dest.packName      = packName;
		dest.musicName     = buf.music_name;
		dest.artist        = buf.artist_name;
		dest.musicFilePath = buf.music_path;
		dest.jacketPath    = buf.jacket_path;
		dest.difP          = buf.difbar_path;
		return REC_ERROR_NONE;
	}

	void ReadHighscore(MUSIC_BOX_2 &songdata, const tstring &songName, rec_dif_t dif) const {
		rec_save_score_t score;
		RecSaveReadScoreOneDif(score, songName, dif);
		songdata.Hscore    = score.score;
		songdata.Hacc      = score.acc;
		songdata.Hdis      = score.dist;
		songdata.ScoreRate = score.scoreRate;
		songdata.ClearRank = score.clearRank;
		return;
	}

	void ReadMusic(
		const tstring &packName, const tstring &songName, int packNum, int musicNo
	) {
		int levelList[4] = {-1, -1, -1, -1}; //0=easy, 1=normal, 2=hard, 3=another
		bool detect_secret = false;
		std::queue<MUSIC_BOX_2> buf_list;
		for (int iDif = 0; iDif < 6; iDif++) {
			rec_error_t status = REC_ERROR_NONE;
			tstring txtpath = _T("record/");
			tstring subPath;
			tstring rrsPath;
			MUSIC_BOX_2 buf;
			txtpath += packName; //"record/<パック名>"
			txtpath += _T('/'); //"record/<パック名>/"
			txtpath += songName; //"record/<パック名>/<曲名>"
			txtpath += _T('/'); //"record/<パック名>/<曲名>/"
			subPath  = txtpath; //subPathにコピー
			txtpath += std::to_wstring(iDif); //"record/<パック名>/<曲名>/<難易度番号>"
			rrsPath  = txtpath; //rrsPathにコピー
			txtpath += _T(".txt"); //"record/<パック名>/<曲名>/<難易度番号>.txt"
			rrsPath += _T(".rrs"); //"record/<パック名>/<曲名>/<難易度番号>.rrs"
			status = this->ReadMusicOneDif(
				buf, txtpath, packName, packNum, musicNo, (rec_dif_t)iDif
			);
			if (status == REC_ERROR_NONE) {
				RecScoreReadDdif(buf.mpal, rrsPath);
				this->ReadHighscore(buf, songName, (rec_dif_t)iDif);
				switch (iDif) {
				case 1:
					levelList[0] = buf.level;
					break;
				case 2:
					levelList[1] = buf.level;
					break;
				case 3:
					levelList[2] = buf.level;
					break;
				case 4:
					levelList[3] = buf.level;
					break;
				case 5:
					detect_secret = true;
					break;
				}
				buf_list.push(buf);
			}
		}

		while (!buf_list.empty()) {
			MUSIC_BOX_2 buf = buf_list.front();
			buf.levelList[0] = levelList[0];
			buf.levelList[1] = levelList[1];
			buf.levelList[2] = levelList[2];
			buf.levelList[3] = levelList[3];
			if ((detect_secret == true) && (buf.LvType == REC_DIF_HARD)) {
				buf.toSecret = true;
			}
			this->data.push_back(buf);
			buf_list.pop();
		}
	}

	/**
	 * @brief 指定されたパック内の曲のデータをsongdataに格納する。
	 * @param[in] packname パック名
	 * @param[in] packIndex パックのインデックス
	 */
	void ReadPack(const tstring &packname, size_t packIndex) {
		tstring listpath = _T("record/") + packname;
		std::vector<tstring> musiclist;

		// GetFolderListWchar(musiclist, listpath);
		RecGetMusicList(musiclist, packname);
		if (musiclist.empty()) { return; }

		for (size_t i = 0; i < musiclist.size(); i++) {
			this->ReadMusic(packname, musiclist[i], packIndex, i);
		}
	}

public: /* 初期化系 */
	/**
	 * @brief recordフォルダ内のサブフォルダを取得し、各サブフォルダ内のlist.txtを読み込む。
	 * list.txtの内容はsongdataに格納される。取得に失敗した場合は何もせずに終了する。
	 */
	rec_select_musiclist_c(void) {
		int packNum = 0;
		int musicNo = 0;
		std::vector<tstring> packlist;

		// GetFolderListWchar(packlist, L"record");
		RecGetPackList(packlist);
		if (packlist.empty()) { return; }

		for (size_t i = 0; i < packlist.size(); i++) {
			this->ReadPack(packlist[i], i);
		}
	}

public: /* 番地検索系 */
	const MUSIC_BOX_2& operator[](int n) const {
		return this->data[betweens(0, n, data.size() - 1)];
	}

	const MUSIC_BOX_2& at(int n) const {
		return this->data.at(betweens(0, n, data.size() - 1));
	}

	size_t size(void) const {
		return this->data.size();
	}
};

class rec_serect_music_set_c {
public:
	rec_select_musiclist_c detail;
	std::vector<uint> sort;
	rec_select_sorttype_ec sortMode = rec_select_sorttype_ec::DEFAULT;
	bool (*last_used_filter_func)(const MUSIC_BOX_2 &detail, int view_dif) = nullptr;

public: /* 並び替え系 */
	/**
	 * @brief 現在の this->sort の内容をハイスコア順に並び替える
	 * @param なし
	 * @return なし
	 */
	void SortByHScore(void) {
		if (this->sort.empty()) { return; }
		std::sort(this->sort.begin(), this->sort.end(), [this](uint a, uint b) {
			return this->detail[a].Hscore > this->detail[b].Hscore;
		});
	}

	/**
	 * @brief 現在の this->sort の内容を難易度順に並び替える
	 * @param なし
	 * @return なし
	 */
	void SortByLevel(void) {
		if (this->sort.empty()) { return; }
		std::sort(this->sort.begin(), this->sort.end(), [this](uint a, uint b) {
			return this->detail[a].level < this->detail[b].level;
		});
	}

	/**
	 * @brief 現在の this->sort の内容をデフォルト順に並び替える
	 * @param なし
	 * @return なし
	 */
	void SortByDefault(void) {
		if (this->sort.empty()) { return; }
		std::sort(this->sort.begin(), this->sort.end(), [this](uint a, uint b) {
			return a < b;
		});
	}

	/**
	 * @brief 現在の this->sort の内容を this->sortMode に従って並び替える
	 */
	void SortByNowMode(void) {
		switch (this->sortMode) {
		case rec_select_sorttype_ec::LEVEL:
			this->SortByLevel();
			break;
		case rec_select_sorttype_ec::SCORE:
			this->SortByHScore();
			break;
		case rec_select_sorttype_ec::DEFAULT:
			this->SortByDefault();
			break;
		}
	}

public: /* 絞り込み系 */
	void Search(bool (*filter_func)(const MUSIC_BOX_2 &detail, int view_dif), int view_dif) {
		if (filter_func == nullptr) { return; }
		this->sort.clear();
		for (size_t i = 0; i < detail.size(); i++) {
			if (this->detail[i].LvType == 5) { continue; }
			if (filter_func(this->detail[i], view_dif)) {
				this->sort.push_back(i);
			}
		}
		last_used_filter_func = filter_func;
	}

public: /* 番地検索系 */
	const MUSIC_BOX_2& operator[](size_t n) const {
		return this->detail[sort[betweens(0, n, sort.size() - 1)]];
	}

	const MUSIC_BOX_2& at(size_t n) const {
		return this->detail[sort[betweens(0, n, sort.size() - 1)]];
	}

	/* 読み込んだ譜面データの数 */
	size_t sizeAll(void) const {
		return this->detail.size();
	}

	/* 絞り込みをした後の譜面データの数 */
	size_t sizeSort(void) const {
		return this->sort.size();
	}
};
typedef rec_serect_music_set_c songdata_set_t;

#pragma region music filter

typedef struct rec_select_folder_s {
	tstring folderName = _T("");
	bool dif_select = true;
	bool (*filter_func)(const MUSIC_BOX_2 &detail, int view_dif) = nullptr;
} rec_select_folder_st;

bool rec_select_filter_all(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.LvType == view_dif); /* 難易度フィルタのみ */
}

bool rec_select_filter_lv0(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 0);
}

bool rec_select_filter_lv1(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 1);
}

bool rec_select_filter_lv2(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 2);
}

bool rec_select_filter_lv3(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 3);
}

bool rec_select_filter_lv4(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 4);
}

bool rec_select_filter_lv5(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 5);
}

bool rec_select_filter_lv6(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 6);
}

bool rec_select_filter_lv7(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 7);
}

bool rec_select_filter_lv8(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 8);
}

bool rec_select_filter_lv9(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 9);
}

bool rec_select_filter_lv10(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level == 10);
}

bool rec_select_filter_lv11(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.level >= 11);
}

bool rec_select_filter_scoreD(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.Hscore < RED_SCORE_C_BORDER );
}

bool rec_select_filter_scoreC(const MUSIC_BOX_2 &detail, int view_dif) {
	return (IS_BETWEEN_RIGHT_LESS(RED_SCORE_C_BORDER, detail.Hscore, RED_SCORE_B_BORDER));
}

bool rec_select_filter_scoreB(const MUSIC_BOX_2 &detail, int view_dif) {
	return (IS_BETWEEN_RIGHT_LESS(RED_SCORE_B_BORDER, detail.Hscore, RED_SCORE_A_BORDER));
}

bool rec_select_filter_scoreA(const MUSIC_BOX_2 &detail, int view_dif) {
	return (IS_BETWEEN_RIGHT_LESS(RED_SCORE_A_BORDER, detail.Hscore, RED_SCORE_S_BORDER));
}

bool rec_select_filter_scoreS(const MUSIC_BOX_2 &detail, int view_dif) {
	return (IS_BETWEEN_RIGHT_LESS(RED_SCORE_S_BORDER, detail.Hscore, RED_SCORE_RC_BORDER));
}

bool rec_select_filter_scoreRC(const MUSIC_BOX_2 &detail, int view_dif) {
	return (RED_SCORE_RC_BORDER <= detail.Hscore);
}

bool rec_select_filter_typeNP(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.ClearRank == REC_CLEAR_RANK_NO_PLAY);
}

bool rec_select_filter_typeDP(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.ClearRank == REC_CLEAR_RANK_DROPED);
}

bool rec_select_filter_typeCL(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.ClearRank == REC_CLEAR_RANK_CLEARED);
}

bool rec_select_filter_typeNM(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.ClearRank == REC_CLEAR_RANK_NOMISS);
}

bool rec_select_filter_typeFC(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.ClearRank == REC_CLEAR_RANK_FULLCOMBO);
}

bool rec_select_filter_typePF(const MUSIC_BOX_2 &detail, int view_dif) {
	return (detail.ClearRank == REC_CLEAR_RANK_PERFECT);
}

bool rec_select_filter_original(const MUSIC_BOX_2 &detail, int view_dif) {
	if (detail.LvType != view_dif) { return false; }
	if (detail.packName == _T("Curbine Original 1")) { return true; }
	if (detail.packName == _T("Curbine Original 2")) { return true; }
	if (detail.packName == _T("Curbine Original 3")) { return true; }
	return false;
}

bool rec_select_filter_freem(const MUSIC_BOX_2 &detail, int view_dif) {
	if (detail.LvType != view_dif) { return false; }
	return detail.packName == _T("From Free Music");
}

bool rec_select_filter_nature(const MUSIC_BOX_2 &detail, int view_dif) {
	if (detail.LvType != view_dif) { return false; }
	return detail.packName == _T("Nature Prhysm Collection");
}

bool rec_select_filter_without(const MUSIC_BOX_2 &detail, int view_dif) {
	if (detail.LvType != view_dif) { return false; }
	return detail.packName == _T("without Permission");
}

bool rec_select_filter_spthanks(const MUSIC_BOX_2 &detail, int view_dif) {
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

static rec_select_key_et RecSerectKeyCheck() {
	rec_select_key_et ret = REC_SELECT_KEY_NONE;
	int mouseBtn = 0;
	int mouseX = 0;
	int mouseY = 0;
	int mouseAct = 0;
	int mouseHoil = 0;

#if 0 /* TODO: ウィンドウサイズ変更により座標がずれたので、一時的に消去 */
	/* マウス入力 */
	mouseAct = 0;
	while (GetMouseInputLog2(&mouseBtn, &mouseX, &mouseY, &mouseAct, true) == 0) {}
	if (mouseBtn == MOUSE_INPUT_LEFT && mouseAct == MOUSE_INPUT_LOG_UP) {
		if (5 <= mouseX && mouseX <= 280 && 195 <= mouseY && mouseY <= 290) {
			ret = REC_SELECT_KEY_RETURN;
		}
		if (5 <= mouseX && mouseX <= 245 && 5 <= mouseY && mouseY <= 175) {
			ret = REC_SERECT_KEY_UP;
		}
		if (5 <= mouseX && mouseX <= 305 && 310 <= mouseY && mouseY <= 475) {
			ret = REC_SERECT_KEY_DOWN;
		}
		if (505 <= mouseX && mouseX <= 635 && 5 <= mouseY && mouseY <= 130) {
			ret = REC_SERECT_KEY_SORT;
		}
	}
#endif

	/* ホイール入力 */
	mouseHoil = GetMouseWheelRotVol();
	if (1 <= mouseHoil)  { ret = REC_SELECT_KEY_UP;   } /* 奥回し */
	if (mouseHoil <= -1) { ret = REC_SELECT_KEY_DOWN; } /* 手前回し */

	/* キー入力 */
	InputAllKeyHold();
	switch (GetKeyPushOnce()) {
	case KEY_INPUT_RETURN:
		ret = REC_SELECT_KEY_RETURN;
		break;
	case KEY_INPUT_BACK:
		ret = REC_SELECT_KEY_BACK;
		break;
	case KEY_INPUT_UP:
		ret = REC_SELECT_KEY_UP;
		break;
	case KEY_INPUT_DOWN:
		ret = REC_SELECT_KEY_DOWN;
		break;
	case KEY_INPUT_LEFT:
		ret = REC_SELECT_KEY_LEFT;
		break;
	case KEY_INPUT_RIGHT:
		ret = REC_SELECT_KEY_RIGHT;
		break;
	case KEY_INPUT_Z:
		ret = REC_SELECT_KEY_SORT;
		break;
	case KEY_INPUT_F5:
		ret = REC_SELECT_KEY_RELORD;
		break;
	case KEY_INPUT_ESCAPE:
		ret = REC_SELECT_KEY_ESC;
		break;
	default:
		break;
	}

	return ret;
}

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

static void RecSerectSetToPlay(rec_to_play_set_t &toPlay, const rec_select_command_st &cmd,
	const songdata_set_t &songdata)
{
	int inum = 0;

	if (CheckHitKey(KEY_INPUT_LSHIFT) == 1 || CheckHitKey(KEY_INPUT_RSHIFT) == 1) {
		toPlay.shift = 1;
	}
	else { toPlay.shift = 0; }
	if (CheckHitKey(KEY_INPUT_P) == 1) { toPlay.autoFg = 1; }
	else { toPlay.autoFg = 0; }
	toPlay.packNo  = songdata[cmd.music].packNo;
	toPlay.musicNo = songdata[cmd.music].musicNo;
	toPlay.dif     = songdata[cmd.music].LvType;

	//隠し曲用
	if (RecSerectTrySecret2(songdata, toPlay.autoFg, cmd.music, cmd.dif) == true) {
		toPlay.dif = 5;
	}
	return;
}

#endif /* sub action */

#pragma region ui class

static class rec_serect_backpic_c {
private:
	dxcur_pic_c back = dxcur_pic_c(_T("picture/select/MSback.png"));
	int backpos = 0;

public:
	inline void DrawBackPic(void) {
		this->backpos = (this->backpos - 2) % 640; /* TODO: 別関数にできる */
		RecRescaleDrawGraph(this->backpos, 0, this->back.handle(), TRUE);
		RecRescaleDrawGraph(this->backpos + 640, 0, this->back.handle(), TRUE);
	}
};

static class rec_serect_preview_sound_c {
private:
	int preSC = 0;
	int SongPrePat = 0;
	int SongPreSTime = 0;
	int preTime[2] = {
		REC_SELECT_DEFAULT_SAMPLE_RATE * 10,
		REC_SELECT_DEFAULT_SAMPLE_RATE * 60
	};
	tstring playingsong = { L"NULL" };

public:
	void StartSnd() {
		rec_bgm_system_g.SetCurrentPosition(this->preTime[this->SongPrePat]);
		rec_bgm_system_g.SetVolume(0);
		rec_bgm_system_g.Play(true, false, false);
		WaitTimer(WAIT_TIME_AFTER_MUSICPLAY);
		this->SongPreSTime = GetNowCount();
	}

	int UpdateSnd(const MUSIC_BOX_2 &songdata, int dif) {
		if ((strands_direct(songdata.musicFilePath.c_str(), L"NULL") != 0) ||
			(strands(this->playingsong.c_str(), songdata.musicFilePath.c_str()) != 0))
		{
			return 0;
		}
		rec_bgm_system_g.Delete();
		this->playingsong = songdata.musicFilePath;
		rec_bgm_system_g.SetMem(this->playingsong);
		this->SongPrePat = 0;
		this->preTime[0] = songdata.preview[0];
		this->preTime[1] = songdata.preview[1];
		return 1;
	}

	void CheckTime(void) {
		int Ntime = GetNowCount();
		if (Ntime - this->SongPreSTime < 500) {
			rec_bgm_system_g.SetVolume(lins(0, 0, 500, 255, Ntime - this->SongPreSTime));
		}
		else if (IS_BETWEEN_RIGHT_LESS(500, Ntime - this->SongPreSTime, 14500)) {
			rec_bgm_system_g.SetVolume(255);
		}
		else if (IS_BETWEEN_RIGHT_LESS(14500, Ntime - this->SongPreSTime, 15000)) {
			rec_bgm_system_g.SetVolume(lins(14500, 255, 15000, 0, Ntime - this->SongPreSTime));
		}
		else if (15000 <= Ntime - this->SongPreSTime) {
			rec_bgm_system_g.Stop();
			this->SongPrePat = (this->SongPrePat + 1) % 2;
			this->StartSnd();
		}
	}

	void CheckSnd(const MUSIC_BOX_2 &songdata, int dif) {
		if (this->preSC + MUSE_KEYTM < GetNowCount()) {
			if (this->UpdateSnd(songdata, dif) == 1) {
				this->StartSnd();
			}
		}
	}

	void SetPresc(int Ntime) {
		this->preSC = Ntime;
	}
};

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

static class rec_serect_disk_c {
private:
	int Lv = 1;
	int UD = REC_SELECT_VECT_DOWN;
	int startC = -MUSE_FADTM;
	intx100_t rate = 0;
	double Nrot = 0.0;
	dxcur_pic_c disk = dxcur_pic_c(_T("picture/disk.png"));
	dxcur_pic_c runner;
	dxcur_pic_c rateBar;

	void DrawNamePlate(int baseX, int baseY) {
		DrawGraphAnchor(baseX - 30, baseY, this->rateBar.handle(), DXDRAW_ANCHOR_TOP_RIGHT);
		DrawGraphAnchor(baseX, baseY, this->runner.handle(), DXDRAW_ANCHOR_TOP_RIGHT);
		DrawFormatStringToHandleAnchor(baseX - 220, baseY + 12, COLOR_BLACK, SmallFontData,
			DXDRAW_ANCHOR_TOP_RIGHT, L"Lv:%2d", this->Lv);
		DrawFormatStringToHandleAnchor(baseX - 215, baseY + 37, COLOR_BLACK, SmallFontData,
			DXDRAW_ANCHOR_TOP_RIGHT, L"RATE:%d.%02d", this->rate / 100, this->rate % 100);
	}

	void DrawDisk(int baseX, int baseY) {
		int moveC = 0;

		moveC = maxs_2(-1 * (GetNowCount() - this->startC) + MUSE_FADTM, 0);
		if (this->UD == REC_SELECT_VECT_DOWN) { this->Nrot += pals(0, 2, MUSE_FADTM, -75, moveC) / 100.0; }
		else { this->Nrot += pals(0, 2, MUSE_FADTM, 75, moveC) / 100.0; }
		if (this->Nrot > 6.28) { this->Nrot -= 6.28; }
		else if (this->Nrot < 0) { this->Nrot += 6.28; }
		DrawRotaGraphAnchor(baseX, baseY, 1, this->Nrot, this->disk.handle(), DXDRAW_ANCHOR_TOP_RIGHT, TRUE);
	}

	void DrawSort(int baseX, int baseY, rec_select_sorttype_ec mode) {
		switch (mode) {
		case rec_select_sorttype_ec::DEFAULT:
			DrawStringToHandleAnchor(baseX, baseY, REC_STR_LANG(_T("デフォルト"), _T("default")), COLOR_WHITE, SmallFontData, DXDRAW_ANCHOR_TOP_RIGHT);
			break;
		case rec_select_sorttype_ec::LEVEL:
			DrawStringToHandleAnchor(baseX, baseY, REC_STR_LANG(_T("レベル順"), _T("level")), COLOR_WHITE, SmallFontData, DXDRAW_ANCHOR_TOP_RIGHT);
			break;
		case rec_select_sorttype_ec::SCORE:
			DrawStringToHandleAnchor(baseX, baseY, REC_STR_LANG(_T("スコア順"), _T("score")), COLOR_WHITE, SmallFontData, DXDRAW_ANCHOR_TOP_RIGHT);
			break;
		}
	}

public:
	rec_serect_disk_c() {
		rec_save_charaplay_t buf;
		RecSaveReadCharaPlay(&buf);

		this->rate = RecSaveGetFullRunnerRate() * 100.0;

		switch (optiondata.chara) {
		case 0:
			this->runner.reload(L"picture/select/Mpicker.png");
			this->Lv = buf.picker;
			break;
		case 1:
			this->runner.reload(L"picture/select/Mgator.png");
			this->Lv = buf.mapgator;
			break;
		case 2:
			this->runner.reload(L"picture/select/Mtaylor.png");
			this->Lv = buf.taylor;
			break;
		default:
			this->Lv = 0;
			break;
		}
		this->Lv++;

		if (this->rate < 2500) {
			this->rateBar.reload(L"picture/select/MSrate1.png");
		}
		else if (2500 <= this->rate && this->rate < 5500) {
			this->rateBar.reload(L"picture/select/MSrate2.png");
		}
		else if (5500 <= this->rate && this->rate < 9000) {
			this->rateBar.reload(L"picture/select/MSrate3.png");
		}
		else if (9000 <= this->rate && this->rate < 12000) {
			this->rateBar.reload(L"picture/select/MSrate4.png");
		}
		else {
			this->rateBar.reload(L"picture/select/MSrate5.png");
		}
	}

private:
public:
	void SlideDisk(int vect) {
		this->UD = vect;
		this->startC = GetNowCount();
	}

	void DrawDiskSet(int baseX, int baseY, rec_select_sorttype_ec mode) {
		this->DrawNamePlate(baseX - 115, baseY - 20);
		this->DrawDisk(baseX, baseY);
		this->DrawSort(baseX - 60, baseY + 85, mode);
	}
};

static class rec_select_difbar_c {
private:
	dxcur_pic_c pic[6] = {
		dxcur_pic_c(_T("picture/difauto.png")),
		dxcur_pic_c(_T("picture/difeasy.png")),
		dxcur_pic_c(_T("picture/difnormal.png")),
		dxcur_pic_c(_T("picture/difhard.png")),
		dxcur_pic_c(_T("picture/difanother.png")),
		dxcur_pic_c(_T("picture/difanother.png"))
	};
	tstring now_4th_name = _T("NULL");
	DxTime_t XstartC = 0;
	int LR = REC_SELECT_VECT_LEFT;
	rec_dif_t bef_dif = REC_DIF_EASY;
	rec_dif_t now_dif = REC_DIF_EASY;

public:
	rec_select_difbar_c(void) = default;
	~rec_select_difbar_c() = default;
	rec_select_difbar_c(const rec_select_difbar_c &obj) = delete;
	rec_select_difbar_c &operator=(const rec_select_difbar_c &obj) = delete;
	rec_select_difbar_c(rec_select_difbar_c &&obj) noexcept = delete;
	rec_select_difbar_c &operator=(rec_select_difbar_c &&obj) noexcept = delete;

public:
	void ReloadDif4th(const tstring &difpath) {
		if (strands(this->now_4th_name.c_str(), difpath.c_str()) == 1) { return; }

		DeleteGraph(this->pic[4].handle());
		DeleteGraph(this->pic[5].handle());

		this->pic[4].reload(difpath);
		if (!this->pic[4].IsValid()) {
			this->pic[4].reload(_T("picture/difanother.png"));
			this->pic[5] = this->pic[4];
			this->now_4th_name = _T("picture/difanother.png");
		}
		else {
			this->pic[5] = this->pic[4];
			this->now_4th_name = difpath;
		}
	}

	void draw(int baseX, int baseY) const {
		int XmoveC = maxs_2(-1 * (GetNowCount() - this->XstartC) + MUSE_FADTM, 0);

		if (this->LR == REC_SELECT_VECT_LEFT) {
			XmoveC = pals(0, 640, MUSE_FADTM, 460, XmoveC);
			DrawGraphAnchor(baseX, baseY, this->pic[now_dif].handle(), DXDRAW_ANCHOR_BOTTOM_RIGHT);
			DrawGraphAnchor(baseX + XmoveC - 461, baseY, this->pic[bef_dif].handle(), DXDRAW_ANCHOR_BOTTOM_RIGHT);
		}
		else if (this->LR == REC_SELECT_VECT_RIGHT) {
			XmoveC = pals(0, 460, MUSE_FADTM, 640, XmoveC);
			DrawGraphAnchor(baseX, baseY, this->pic[bef_dif].handle(), DXDRAW_ANCHOR_BOTTOM_RIGHT);
			DrawGraphAnchor(baseX + XmoveC - 461, baseY, this->pic[now_dif].handle(), DXDRAW_ANCHOR_BOTTOM_RIGHT);
		}
	}

	void SetDif(rec_dif_t dif) {
		if (this->now_dif == dif) { return; }
		if (this->now_dif < dif) { this->LR = REC_SELECT_VECT_RIGHT; }
		else { this->LR = REC_SELECT_VECT_LEFT; }
		this->bef_dif = this->now_dif;
		this->now_dif = dif;
		this->XstartC = GetNowCount();
	}
};

static class rec_serect_detail_c {
private:
	rec_select_difbar_c difbar;
	dxcur_pic_c detail = dxcur_pic_c(_T("picture/select/detail.png"));
	dxcur_pic_c mpalNamePic = dxcur_pic_c(_T("picture/select/mpalName.png"));
	struct {
		dxcur_pic_c tiny;
		dxcur_pic_c big;
	} difC[4] = {
		{ dxcur_pic_c(L"picture/select/Dif1S.png"), dxcur_pic_c(L"picture/select/Dif1B.png") },
		{ dxcur_pic_c(L"picture/select/Dif2S.png"), dxcur_pic_c(L"picture/select/Dif2B.png") },
		{ dxcur_pic_c(L"picture/select/Dif3S.png"), dxcur_pic_c(L"picture/select/Dif3B.png") },
		{ dxcur_pic_c(L"picture/select/Dif4S.png"), dxcur_pic_c(L"picture/select/Dif4B.png") }
	};

private:
	void DrawDifMark(int baseX, int baseY, const MUSIC_BOX_2 &songdata, int comdif) const {
		int posX = 0;
		int posY = 0;

		for (int i = 0; i < 4; i++) {
			posY = 0;
			if (comdif - 1 == i) { posY = 1; }
			if (comdif - 1 <= i) { posX = 1; }
			if (songdata.levelList[i] >= 0) {
				if (comdif - 1 == i) {
					DrawGraphAnchor(baseX + 11 * posX + 16 * i, baseY,
						this->difC[i].big.handle(), DXDRAW_ANCHOR_BOTTOM_RIGHT);
				}
				else {
					DrawGraphAnchor(baseX + 11 * posX + 16 * i, baseY,
						this->difC[i].tiny.handle(), DXDRAW_ANCHOR_BOTTOM_RIGHT);
				}
			}
		}
	}

	void DrawDifMpal(int baseX, int baseY, const rec_ddif_pal_t *mpal) const {
		const int thick = 8;
		const DxColor_t color[8] = {
			/*        赤,  緑,  青   */
			GetColor(  0,   0, 255), // 青
			GetColor(255,   0,   0), // 赤
			GetColor(  0, 255,   0), // 緑
			GetColor(127,   0, 255), // 紫
			GetColor(255, 255,   0), // 黄色
			GetColor(255, 127, 255), // ピンク
			GetColor(255, 127,   0), // オレンジ
			GetColor(127,   0,   0)	 // 茶色
		};
		const DxColor_t SubColor[8] = {
			/*        赤,  緑,  青   */
			GetColor(  0,   0, 127), // 青
			GetColor(127,   0,   0), // 赤
			GetColor(  0, 127,   0), // 緑
			GetColor( 63,   0, 127), // 紫
			GetColor(127, 127,   0), // 黄色
			GetColor(127,  63, 127), // ピンク
			GetColor(127,  63,   0), // オレンジ
			GetColor( 63,   0,   0)	 // 茶色
		};
#if REC_DEBUG == 1
		DrawBoxAnchor(baseX - lins(0, 0, 900, 450, mpal[dif].mdif) - 70, baseY - thick - 2 * thick * 0 - thick / 2, baseX - 70, baseY - 2 * thick * 7 - thick / 2, COLOR_WHITE, DXDRAW_ANCHOR_BOTTOM_RIGHT, TRUE);
		DrawBoxAnchor(baseX - lins(0, 0, 900, 450, mpal[dif].mdif) - 70, baseY - thick - 2 * thick * 0 - thick / 2, baseX - 70, baseY - 2 * thick * 7 - thick / 2, COLOR_BLACK, DXDRAW_ANCHOR_BOTTOM_RIGHT, FALSE);
#endif
		uint *p_mpal = (uint *)mpal;
		for (uint iPal = 0; iPal < 8; iPal++) {
			uint length = lins(0, 0, 900, 450, p_mpal[7 - iPal]);
			DrawBoxAnchor(
				baseX - length - 70, baseY - thick - 2 * thick * iPal - thick / 2,
				baseX - 70, baseY - 2 * thick * iPal - thick / 2, color[7 - iPal],
				DXDRAW_ANCHOR_BOTTOM_RIGHT, TRUE)
			;
			DrawBoxAnchor(
				baseX - length - 70, baseY - thick - 2 * thick * iPal - thick / 2,
				baseX - 70, baseY - 2 * thick * iPal - thick / 2, SubColor[7 - iPal],
				DXDRAW_ANCHOR_BOTTOM_RIGHT, FALSE
			);
		}
		DrawGraphAnchor(baseX, baseY, this->mpalNamePic.handle(), DXDRAW_ANCHOR_BOTTOM_RIGHT);
#if REC_DEBUG == 1
		for (uint iPal = 1; iPal < 11; iPal++) {
			DrawLineAnchor(baseX - lins(0, 0, 900, 450, iPal * 100) - 70, baseY - thick - 2 * thick * 0 - thick / 2, baseX - lins(0, 0, 900, 450, iPal * 100) - 70, baseY - 2 * thick * 7 - thick / 2, COLOR_RED, DXDRAW_ANCHOR_BOTTOM_RIGHT);
		}
#endif
	}

	void DrawDetail(int baseX, int baseY, const MUSIC_BOX_2 &songdata) const {
		const TCHAR starChar[2][2] = { _T("★"),_T("☆")};
		DrawGraphAnchor(baseX, baseY, this->detail.handle(), DXDRAW_ANCHOR_BOTTOM_RIGHT);
		DrawFormatStringToHandleAnchor(baseX - 330, baseY - 170, COLOR_BLACK, SmallFontData,
			DXDRAW_ANCHOR_BOTTOM_RIGHT, L"%s", songdata.packName.c_str());
		DrawFormatStringToHandleAnchor(baseX - 325, baseY - 145, COLOR_BLACK, SmallFontData,
			DXDRAW_ANCHOR_BOTTOM_RIGHT, L"Lv.%2d", songdata.level);
		for (int i = 0; i < 15; i++) {
			int temp = 0;
			if (10 <= i && songdata.level <= i) { break; }
			temp = (i < songdata.level) ? 0 : 1;
			DrawStringToHandleAnchor(baseX + 16 * i - 270, baseY - 145, starChar[temp],
				COLOR_BLACK, SmallFontData, DXDRAW_ANCHOR_BOTTOM_RIGHT);
		}
		DrawFormatStringToHandleAnchor(baseX - 320, baseY - 120, COLOR_BLACK, SmallFontData,
			DXDRAW_ANCHOR_BOTTOM_RIGHT, L"HighSCORE:%6d/%6.2f%%/%5.3fkm",
			songdata.Hscore, songdata.Hacc, songdata.Hdis / 1000.0);
	}

public:
	void SetDif(rec_dif_t dif) {
		this->difbar.SetDif(dif);
	}

	void ReloadDif4th(const tstring &difpath) {
		this->difbar.ReloadDif4th(difpath);
	}

	void DrawDetailAll(int baseX, int baseY, const MUSIC_BOX_2 &songdata, int dif) const {
		this->DrawDifMark(baseX - 100, baseY - 365,  songdata, dif);
		this->difbar.draw(baseX -  15, baseY - 320                );
		this->DrawDifMpal(baseX -  20, baseY - 186, &songdata.mpal);
		this->DrawDetail( baseX      , baseY      ,  songdata     );
	}

	void DrawDetailMinimal(int baseX, int baseY, int dif) const {
		MUSIC_BOX_2 buf;
		this->DrawDetailAll(baseX, baseY, buf, dif);
	}
};

static class rec_serect_jacket_c {
private:
	dxcur_pic_c jacketpic = dxcur_pic_c(_T("picture/NULL jucket.png"));
	tstring viewingjacket = { L"picture/NULL jucket.png" };

public:
	void UpdateJacket(const tstring &jacketName) {
		if (!jacketName.empty() && (strands(this->viewingjacket.c_str(), jacketName.c_str()) != 0)) { return; }
		DeleteGraph(this->jacketpic.handle());
		if (jacketName.empty()) {
			this->viewingjacket = _T("picture/NULL jucket.png");
		}
		else {
			this->viewingjacket = jacketName;
		}
		this->jacketpic.reload(this->viewingjacket);
	}

	void DrawJacket(int baseX, int baseY, int size) const {
		DrawExtendGraph(baseX, baseY, baseX + size, baseY + size, this->jacketpic.handle(), TRUE);
	}
};

static class rec_serect_snd_c {
private:
	dxcur_snd_c sound;

public:
	rec_serect_snd_c() {
		this->sound.SetSound(_T("sound/arrow.wav"));
		this->sound.SetVolume(optiondata.SEvolume * 255 / 10);
	}

	void PlaySnd() {
		this->sound.PlaySound();
	}
};

static class rec_serect_ui_c {
private:

public:
	rec_serect_backpic_c backpic;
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
		}
		this->musicbar.SlideBar(vect);
		this->disk.SlideDisk(vect);
		this->Update4th(songdata.jacketPath, cmd_folder);
	}

	void UpdateLR(songdata_set_t &songdata, int *cmd, int dif, int vect, int cmd_folder, int cmd_folderNo) {
		if (cmd_folder == 1) {
			this->detail.ReloadDif4th(songdata[*cmd].difP);
		}
		SortSongWithSave(songdata, dif, *cmd, cmd_folderNo);
		this->detail.SetDif(songdata[*cmd].LvType);
		if (songdata.sizeSort() == 0) {
			MUSIC_BOX_2 buf;
			this->Update4th(buf.jacketPath, cmd_folder);
		}
		else {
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
	return next;
}
