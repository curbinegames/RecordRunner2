
#include <array>
#include <queue>
#include <RecSystem.h>
#include <RecSave.h>
#include <RecWindowRescale.h>
#include <RecordLoad2.h>
#include <selectBase.h>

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

#pragma region class

#pragma region rec_select_musiclist_c

rec_error_t rec_select_musiclist_c::ReadMusicOneDif(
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

void rec_select_musiclist_c::ReadHighscore(MUSIC_BOX_2 &songdata, const tstring &songName, rec_dif_t dif) const {
    rec_save_score_t score;
    RecSaveReadScoreOneDif(score, songName, dif);
    songdata.Hscore    = score.score;
    songdata.Hacc      = score.acc;
    songdata.Hdis      = score.dist;
    songdata.ScoreRate = score.scoreRate;
    songdata.ClearRank = score.clearRank;
    return;
}

void rec_select_musiclist_c::ReadMusic(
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
void rec_select_musiclist_c::ReadPack(const tstring &packname, size_t packIndex) {
    tstring listpath = _T("record/") + packname;
    std::vector<tstring> musiclist;

    // GetFolderListWchar(musiclist, listpath);
    RecGetMusicList(musiclist, packname);
    if (musiclist.empty()) { return; }

    for (size_t i = 0; i < musiclist.size(); i++) {
        this->ReadMusic(packname, musiclist[i], packIndex, i);
    }
}

/**
 * @brief recordフォルダ内のサブフォルダを取得し、各サブフォルダ内のlist.txtを読み込む。
 * list.txtの内容はsongdataに格納される。取得に失敗した場合は何もせずに終了する。
 */
rec_select_musiclist_c::rec_select_musiclist_c(void) {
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

const MUSIC_BOX_2& rec_select_musiclist_c::operator[](int n) const {
    return this->data[betweens(0, n, data.size() - 1)];
}

const MUSIC_BOX_2& rec_select_musiclist_c::at(int n) const {
    return this->data.at(betweens(0, n, data.size() - 1));
}

size_t rec_select_musiclist_c::size(void) const {
    return this->data.size();
}

#pragma endregion
/* rec_select_musiclist_c */

#pragma region rec_serect_music_set_c

/**
 * @brief 現在の this->sort の内容をハイスコア順に並び替える
 * @param なし
 * @return なし
 */
void rec_serect_music_set_c::SortByHScore(void) {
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
void rec_serect_music_set_c::SortByLevel(void) {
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
void rec_serect_music_set_c::SortByDefault(void) {
    if (this->sort.empty()) { return; }
    std::sort(this->sort.begin(), this->sort.end(), [this](uint a, uint b) {
        return a < b;
    });
}

/**
 * @brief 現在の this->sort の内容を this->sortMode に従って並び替える
 */
void rec_serect_music_set_c::SortByNowMode(void) {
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

void rec_serect_music_set_c::Search(bool (*filter_func)(const MUSIC_BOX_2 &detail, int view_dif), int view_dif) {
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

void rec_serect_music_set_c::SearchChallenge(int max_level) {
    this->sort.clear();
    max_level = betweens(6, max_level, 11);
    int search_level = 0;
    while (true) {
        if (12 < this->sort.size()) { break; }
        switch (this->sort.size()) {
        case 0:
        case 1:
            search_level = max_level - 5;
            break;
        case 2:
        case 3:
        case 4:
            search_level = max_level - 4;
            break;
        case 5:
        case 6:
        case 7:
            search_level = max_level - 3;
            break;
        case 8:
        case 9:
            search_level = max_level - 2;
            break;
        case 10:
        case 11:
            search_level = max_level - 1;
            break;
        case 12:
            search_level = max_level;
            break;
        }
        int index = GetRand(this->detail.size() - 1);
        if (this->detail[index].level == search_level) {
            this->sort.push_back(index);
        }
    }
}

void rec_serect_music_set_c::SetChallengeList(const std::array<size_t, 13> &list) {
    this->sort.clear();
    for (size_t i = 0; i < list.size(); i++) { this->sort.push_back(list[i]); }
}

void rec_serect_music_set_c::GetChallengeList(std::array<size_t, 13> &list) {
    for (size_t i = 0; i < list.size(); i++) { list[i] = this->sort[i]; }
}

const MUSIC_BOX_2& rec_serect_music_set_c::operator[](size_t n) const {
    return this->detail[sort[betweens(0, n, sort.size() - 1)]];
}

const MUSIC_BOX_2& rec_serect_music_set_c::at(size_t n) const {
    return this->detail[sort[betweens(0, n, sort.size() - 1)]];
}

/* 読み込んだ譜面データの数 */
size_t rec_serect_music_set_c::sizeAll(void) const {
    return this->detail.size();
}

/* 絞り込みをした後の譜面データの数 */
size_t rec_serect_music_set_c::sizeSort(void) const {
    return this->sort.size();
}

#pragma endregion
/* rec_serect_music_set_c */

#pragma region rec_serect_backpic_c

rec_serect_backpic_c::rec_serect_backpic_c(const tstring &path) : back(path) {}

void rec_serect_backpic_c::DrawBackPic(void) {
    this->backpos = (this->backpos - 2) % 640; /* TODO: 別関数にできる */
    RecRescaleDrawGraph(this->backpos, 0, this->back.handle(), TRUE);
    RecRescaleDrawGraph(this->backpos + 640, 0, this->back.handle(), TRUE);
}

#pragma endregion
/* rec_serect_backpic_c */

#pragma region rec_serect_preview_sound_c

void rec_serect_preview_sound_c::StartSnd(void) {
    rec_bgm_system_g.SetCurrentPosition(this->preTime[this->SongPrePat]);
    rec_bgm_system_g.SetVolume(0);
    rec_bgm_system_g.Play(true, false, false);
    WaitTimer(WAIT_TIME_AFTER_MUSICPLAY);
    this->SongPreSTime = GetNowCount();
}

int rec_serect_preview_sound_c::UpdateSnd(const MUSIC_BOX_2 &songdata, int dif) {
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

void rec_serect_preview_sound_c::CheckTime(void) {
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

void rec_serect_preview_sound_c::CheckSnd(const MUSIC_BOX_2 &songdata, int dif) {
    if (this->preSC + MUSE_KEYTM < GetNowCount()) {
        if (this->UpdateSnd(songdata, dif) == 1) {
            this->StartSnd();
        }
    }
}

void rec_serect_preview_sound_c::SetPresc(int Ntime) {
    this->preSC = Ntime;
}

#pragma endregion
/* rec_serect_preview_sound_c */

#pragma region rec_serect_disk_c

void rec_serect_disk_c::DrawChall(int baseX, int baseY) {
    DrawGraphAnchor(baseX, baseY, this->challBar.handle(), DXDRAW_ANCHOR_TOP_RIGHT);
    tstring strbuf = _T("");
    switch (this->chall_round) {
    case 1:
        strbuf = _T("1st section");
        break;
    case 2:
        strbuf = _T("2nd section");
        break;
    case 3:
        strbuf = _T("Final section");
        break;
    case 4:
        strbuf = _T("Secret section");
        break;
    }
    DrawFormatStringToHandleAnchor(baseX - 270, baseY + 12, COLOR_BLACK, SmallFontData,
        DXDRAW_ANCHOR_TOP_RIGHT, _T("%s"), strbuf.c_str());
    DrawFormatStringToHandleAnchor(baseX - 265, baseY + 37, COLOR_BLACK, SmallFontData,
        DXDRAW_ANCHOR_TOP_RIGHT, L"score:%d", this->chall_score);
}

void rec_serect_disk_c::DrawNamePlate(int baseX, int baseY) {
    DrawGraphAnchor(baseX - 30, baseY, this->rateBar.handle(), DXDRAW_ANCHOR_TOP_RIGHT);
    DrawGraphAnchor(baseX, baseY, this->runner.handle(), DXDRAW_ANCHOR_TOP_RIGHT);
    DrawFormatStringToHandleAnchor(baseX - 220, baseY + 12, COLOR_BLACK, SmallFontData,
        DXDRAW_ANCHOR_TOP_RIGHT, L"Lv:%2d", this->Lv);
    DrawFormatStringToHandleAnchor(baseX - 215, baseY + 37, COLOR_BLACK, SmallFontData,
        DXDRAW_ANCHOR_TOP_RIGHT, L"RATE:%d.%02d", this->rate / 100, this->rate % 100);
}

void rec_serect_disk_c::DrawDisk(int baseX, int baseY) {
    int moveC = 0;

    moveC = maxs_2(-1 * (GetNowCount() - this->startC) + MUSE_FADTM, 0);
    if (this->UD == REC_SELECT_VECT_DOWN) { this->Nrot += pals(0, 2, MUSE_FADTM, -75, moveC) / 100.0; }
    else { this->Nrot += pals(0, 2, MUSE_FADTM, 75, moveC) / 100.0; }
    if (this->Nrot > 6.28) { this->Nrot -= 6.28; }
    else if (this->Nrot < 0) { this->Nrot += 6.28; }
    DrawRotaGraphAnchor(baseX, baseY, 1, this->Nrot, this->disk.handle(), DXDRAW_ANCHOR_TOP_RIGHT, TRUE);
}

void rec_serect_disk_c::DrawSort(int baseX, int baseY, rec_select_sorttype_ec mode) {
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

rec_serect_disk_c::rec_serect_disk_c() {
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

void rec_serect_disk_c::SlideDisk(int vect) {
    this->UD = vect;
    this->startC = GetNowCount();
}

void rec_serect_disk_c::DrawDiskSet(int baseX, int baseY, rec_select_sorttype_ec mode, bool chall) {
    this->DrawNamePlate(baseX - 115, baseY - 20);
    if (chall) {
        this->DrawChall(baseX -  40, baseY + 50);
    }
    this->DrawDisk(baseX, baseY);
    this->DrawSort(baseX - 60, baseY + 85, mode);
}

void rec_serect_disk_c::SetChallData(int round, int score) {
    this->chall_round = round;
    this->chall_score = score;
}

#pragma endregion
/* rec_serect_disk_c */

#pragma region rec_select_difbar_c

void rec_select_difbar_c::ReloadDif4th(const tstring &difpath) {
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

void rec_select_difbar_c::draw(int baseX, int baseY) const {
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

void rec_select_difbar_c::SetDif(rec_dif_t dif) {
    if (this->now_dif == dif) { return; }
    if (this->now_dif < dif) { this->LR = REC_SELECT_VECT_RIGHT; }
    else { this->LR = REC_SELECT_VECT_LEFT; }
    this->bef_dif = this->now_dif;
    this->now_dif = dif;
    this->XstartC = GetNowCount();
}

#pragma endregion
/* rec_select_difbar_c */

#pragma region rec_serect_detail_c

void rec_serect_detail_c::DrawDifMark(int baseX, int baseY, const MUSIC_BOX_2 &songdata, int comdif) const {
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

void rec_serect_detail_c::DrawDifMpal(int baseX, int baseY, const rec_ddif_pal_t *mpal) const {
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

void rec_serect_detail_c::DrawDetail(int baseX, int baseY, const MUSIC_BOX_2 &songdata) const {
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

void rec_serect_detail_c::SetDif(rec_dif_t dif) {
    this->difbar.SetDif(dif);
}

void rec_serect_detail_c::ReloadDif4th(const tstring &difpath) {
    this->difbar.ReloadDif4th(difpath);
}

void rec_serect_detail_c::DrawDetailAll(int baseX, int baseY, const MUSIC_BOX_2 &songdata, int dif) const {
    this->DrawDifMark(baseX - 100, baseY - 365,  songdata, dif);
    this->difbar.draw(baseX -  15, baseY - 320                );
    this->DrawDifMpal(baseX -  20, baseY - 186, &songdata.mpal);
    this->DrawDetail( baseX      , baseY      ,  songdata     );
}

void rec_serect_detail_c::DrawDetailMinimal(int baseX, int baseY, int dif) const {
    MUSIC_BOX_2 buf;
    this->DrawDetailAll(baseX, baseY, buf, dif);
}

#pragma endregion
/* rec_serect_detail_c */

#pragma region rec_serect_jacket_c

void rec_serect_jacket_c::UpdateJacket(const tstring &jacketName) {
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

void rec_serect_jacket_c::DrawJacket(int baseX, int baseY, int size) const {
    DrawExtendGraph(baseX, baseY, baseX + size, baseY + size, this->jacketpic.handle(), TRUE);
}

#pragma endregion
/* rec_serect_jacket_c */

#pragma region rec_serect_snd_c

rec_serect_snd_c::rec_serect_snd_c() {
    this->sound.SetSound(_T("sound/arrow.wav"));
    this->sound.SetVolume(optiondata.SEvolume * 255 / 10);
}

void rec_serect_snd_c::PlaySnd() {
    this->sound.PlaySound();
}

#pragma endregion
/* rec_serect_snd_c */

#pragma endregion
/* class */

rec_select_key_et RecSerectKeyCheck() {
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

void RecSerectSetToPlay(rec_to_play_set_t &toPlay, const rec_select_command_st &cmd,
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
	return;
}
