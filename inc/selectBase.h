
#define MUSE_FADTM 250
#define MUSE_KEYTM 500

#define REC_SELECT_VECT_UP    -1
#define REC_SELECT_VECT_DOWN   1
#define REC_SELECT_VECT_LEFT   1
#define REC_SELECT_VECT_RIGHT -1

enum class rec_select_sorttype_ec {
	DEFAULT,
	SCORE,
	LEVEL
};

extern rec_select_sorttype_ec &operator++(rec_select_sorttype_ec &val);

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

#pragma region class

class rec_select_musiclist_c {
private:
	std::vector<MUSIC_BOX_2> data;

private: /* 初期化系 */
	rec_error_t ReadMusicOneDif(
		MUSIC_BOX_2 &dest, const tstring &path, const tstring &packName,
		int packNum, int musicNo, rec_dif_t dif
	) const;

	void ReadHighscore(MUSIC_BOX_2 &songdata, const tstring &songName, rec_dif_t dif) const;

	void ReadMusic(
		const tstring &packName, const tstring &songName, int packNum, int musicNo
	);

	/**
	 * @brief 指定されたパック内の曲のデータをsongdataに格納する。
	 * @param[in] packname パック名
	 * @param[in] packIndex パックのインデックス
	 */
	void ReadPack(const tstring &packname, size_t packIndex);

public: /* 初期化系 */
	/**
	 * @brief recordフォルダ内のサブフォルダを取得し、各サブフォルダ内のlist.txtを読み込む。
	 * list.txtの内容はsongdataに格納される。取得に失敗した場合は何もせずに終了する。
	 */
	rec_select_musiclist_c(void);

public: /* 番地検索系 */
	const MUSIC_BOX_2& operator[](int n) const;

	const MUSIC_BOX_2& at(int n) const;

	size_t size(void) const;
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
	void SortByHScore(void);

	/**
	 * @brief 現在の this->sort の内容を難易度順に並び替える
	 * @param なし
	 * @return なし
	 */
	void SortByLevel(void);

	/**
	 * @brief 現在の this->sort の内容をデフォルト順に並び替える
	 * @param なし
	 * @return なし
	 */
	void SortByDefault(void);

	/**
	 * @brief 現在の this->sort の内容を this->sortMode に従って並び替える
	 */
	void SortByNowMode(void);

public: /* 絞り込み系 */
	void Search(bool (*filter_func)(const MUSIC_BOX_2 &detail, int view_dif), int view_dif);

public: /* チャレンジ用絞り込み */
	void SearchChallenge(int max_level);
	void SetChallengeList(const std::array<size_t, 13> &list);
	void GetChallengeList(std::array<size_t, 13> &list);

public: /* 番地検索系 */
	const MUSIC_BOX_2& operator[](size_t n) const;
	const MUSIC_BOX_2& at(size_t n) const;

	/* 読み込んだ譜面データの数 */
	size_t sizeAll(void) const;

	/* 絞り込みをした後の譜面データの数 */
	size_t sizeSort(void) const;
};

typedef rec_serect_music_set_c songdata_set_t;

class rec_serect_backpic_c {
private:
	dxcur_pic_c back;
	int backpos = 0;

public:
	rec_serect_backpic_c(void) = delete;
	rec_serect_backpic_c(const tstring &path);

public:
	void DrawBackPic(void);
};

class rec_serect_preview_sound_c {
private:
	int preSC = 0;
	int SongPrePat = 0;
	int SongPreSTime = 0;
	int preTime[2] = {
		REC_DEFAULT_MUSIC_SAMPLE_RATE * 10,
		REC_DEFAULT_MUSIC_SAMPLE_RATE * 60
	};
	tstring playingsong = { L"NULL" };

public:
	void StartSnd(void);
	int UpdateSnd(const MUSIC_BOX_2 &songdata, int dif);
	void CheckTime(void);
	void CheckSnd(const MUSIC_BOX_2 &songdata, int dif);
	void SetPresc(int Ntime);
};

class rec_serect_disk_c {
private:
	int Lv = 1;
	int UD = REC_SELECT_VECT_DOWN;
	int startC = -MUSE_FADTM;
	intx100_t rate = 0;
	double Nrot = 0.0;
	dxcur_pic_c disk = dxcur_pic_c(_T("picture/disk.png"));
	dxcur_pic_c runner;
	dxcur_pic_c rateBar;
	dxcur_pic_c challBar{_T("picture/select/CHbar.png")};

	int chall_round = 1;
	int chall_score = 0;

	void DrawChall(int baseX, int baseY);
	void DrawNamePlate(int baseX, int baseY);
	void DrawDisk(int baseX, int baseY);
	void DrawSort(int baseX, int baseY, rec_select_sorttype_ec mode);

public:
	rec_serect_disk_c();

public:
	void SlideDisk(int vect);
	void DrawDiskSet(int baseX, int baseY, rec_select_sorttype_ec mode, bool chall = false);

	void SetChallData(int round, int score);
};

class rec_select_difbar_c {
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
	void ReloadDif4th(const tstring &difpath);
	void draw(int baseX, int baseY) const;
	void SetDif(rec_dif_t dif);
};

class rec_serect_detail_c {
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
	void DrawDifMark(int baseX, int baseY, const MUSIC_BOX_2 &songdata, int comdif) const;
	void DrawDifMpal(int baseX, int baseY, const rec_ddif_pal_t *mpal) const;
	void DrawDetail(int baseX, int baseY, const MUSIC_BOX_2 &songdata) const;

public:
	void SetDif(rec_dif_t dif);
	void ReloadDif4th(const tstring &difpath);
	void DrawDetailAll(int baseX, int baseY, const MUSIC_BOX_2 &songdata, int dif) const;
	void DrawDetailMinimal(int baseX, int baseY, int dif) const;
};

class rec_serect_jacket_c {
private:
	dxcur_pic_c jacketpic = dxcur_pic_c(_T("picture/NULL jucket.png"));
	tstring viewingjacket = { L"picture/NULL jucket.png" };

public:
	void UpdateJacket(const tstring &jacketName);
	void DrawJacket(int baseX, int baseY, int size) const;
};

class rec_serect_snd_c {
private:
	dxcur_snd_c sound;

public:
	rec_serect_snd_c();

	void PlaySnd();
};

#pragma endregion class

extern rec_select_key_et RecSerectKeyCheck(void);
extern void RecSerectSetToPlay(
	rec_to_play_set_t &toPlay, const rec_select_command_st &cmd, const songdata_set_t &songdata
);