
/* base include */
#include <DxLib.h>

/* curbine code include */
#include <sancur.h>

/* rec system include */
#include <RecSystem.h>
#include <versionup.h>

/* rec sub include */
#include <title.h>
#include <menu.h>
#include <musicserect2.h>
#include <challenge.h>
#include <play2.h>
#include <RecAchievement.h>
#include <RecStory.h>
#include <option.h>

#define DX_MAIN_DEF HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow

#define TOOL_NAME L"Record Runner floating style" // ツールの名前

static void GameMain() {
	now_scene_t next = SCENE_TITLE;
	rec_to_play_set_t ps;
	RecOpenOptionFile2(&optiondata);
	upgrade_rate_f(); // レートのセーブデータ更新(Ver.1.04 -> Ver.1.05)
	fix10501to10502(); // セーブデータバグのfix(Ver.1.05.1 -> Ver.1.05.2)
	//ゲーム終了(nextが5のとき)までの間、処理を繰り返す
	while (next != 5) {
		//表示する画面を選択する
		switch (next) {
		case SCENE_TITLE:
			rec_bgm_system_g.Delete();
			next = title();
			break;
		case SCENE_MENU:
			rec_bgm_system_g.SetMem(_T("song/keep_slow_life.culk"));
			rec_bgm_system_g.Play(false, true, true);
			next = RecMenuBase();
			break;
		case SCENE_CHALLENGE:
			rec_bgm_system_g.Delete();
			next = rec_challenge(ps);
			break;
		case SCENE_SELECT:
			rec_bgm_system_g.Delete();
			next = musicserect(&ps);
			break;
		case SCENE_STORY:
			rec_bgm_system_g.SetMem(_T("song/keep_slow_life.culk"));
			rec_bgm_system_g.Play(false, true, true);
			next = RecStory();
			break;
		case SCENE_ACHIEVEMENT:
			rec_bgm_system_g.SetMem(_T("song/keep_slow_life.culk"));
			rec_bgm_system_g.Play(false, true, true);
			next = Achievement();
			break;
		case SCENE_OPTION:
			rec_bgm_system_g.SetMem(_T("song/keep_slow_life.culk"));
			rec_bgm_system_g.Play(false, true, true);
			next = option();
			break;
		case SCENE_MUSIC:
			rec_bgm_system_g.Delete();
			next = play3(ps);
			break;
		default:
			next = SCENE_EXIT;
			break;
		}
	}
}

static void RecSetWindowMode(void) {
	HWND hwnd = GetMainWindowHandle();
	LONG style = GetWindowLong(hwnd, GWL_STYLE);
	style |= WS_MAXIMIZEBOX; // 最大化を許可
	style |= WS_SIZEBOX; // ウィンドウサイズ変更を許可
	SetWindowLong(hwnd, GWL_STYLE, style);
}

/* WinMain関数はもう編集する必要なし */
int WINAPI WinMain(DX_MAIN_DEF) {
	(void)hInstance;
	(void)hPrevInstance;
	(void)lpCmdLine;
	(void)nCmdShow;
	SetOutApplicationLogValidFlag(FALSE); // Log.txtを作らない
	ChangeWindowMode(TRUE); // ウィンドウモードにする
	SetGraphMode(WINDOW_SIZE_X, WINDOW_SIZE_Y, 32); // ウィンドウサイズの変更
	SetAlwaysRunFlag(TRUE); // 非アクティブでも動くようにする
	SetWindowUserCloseEnableFlag(FALSE); // ×ボタンで勝手に閉じないようにする
	SetMainWindowText(TOOL_NAME); // ウィンドウの名前
	SetWindowSizeChangeEnableFlag(TRUE); // ウィンドウサイズを変えれるようにする
	SetFontSize(lins(OLD_WINDOW_SIZE_Y, 16, 720, 24, WINDOW_SIZE_Y)); //文字の大きさ
	if (DxLib_Init() == -1) { return -1; } // エラーで中断
	SetDrawScreen(DX_SCREEN_BACK); // 作画モード変更
	RecSetWindowMode(); // ウィンドウモードの設定
	RecOpenOptionFileSystem(); // レコランのオプション読み込み
	SmallFontData = CreateFontToHandle(NULL, -1, -1);
	LargeFontData = CreateFontToHandle(NULL, lins(OLD_WINDOW_SIZE_Y, 16, 720, 24, WINDOW_SIZE_Y), -1);
	GameMain(); // ゲーム処理
	DxLib_End(); // DxLib終わり
	return 0; // プログラム終わり
}
