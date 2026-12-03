#include <Novice.h>
#include "Map.h"
#include "Player.h"
#include "Boss.h"

const char kWindowTitle[] = "TD1_teamProject_02 with Novice 20250623";
const int kWindowWidth = 1920;
const int kWindowHeight = 1080;

enum Scene {
    TITLE,
    TUTORIAL,
    BATTLE,
    GAMECLEAR,
    GAMEOVER
};

// Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

    // ライブラリの初期化
    Novice::Initialize(kWindowTitle, kWindowWidth, kWindowHeight);

    // キー入力結果を受け取る箱
    char keys[256] = { 0 };
    char preKeys[256] = { 0 };

    // テクスチャ読み込み
    int titleHandle = Novice::LoadTexture("./Resources/images/gameTitle.png");
    int bgHandle = Novice::LoadTexture("./Resources/images/bg.png");
    int bossStageHandle = Novice::LoadTexture("./Resources/images/BossStage.png");
    int enterHandle = Novice::LoadTexture("./Resources/images/Enter.png");
    int gameClearHandle = Novice::LoadTexture("./Resources/images/gameClear.png");
    int gameOverHandle = Novice::LoadTexture("./Resources/images/gameOver.png");

    // チュートリアル説明画像（左から：移動、ワイヤー、オーブ回収、攻撃）
    int tutorialMoveHandle = Novice::LoadTexture("./Resources/images/tutorialMove.png");
    int tutorialWireHandle = Novice::LoadTexture("./Resources/images/tutorialWire.png");
    int tutorialOrbHandle = Novice::LoadTexture("./Resources/images/tutorialOrb.png");
    int tutorialAttackHandle = Novice::LoadTexture("./Resources/images/tutorialAttack.png");

    // 各クラスの生成・初期化
    Map map;
    map.Initialize();

    Player player;
    player.Initialize();

    Boss boss;
    boss.Initialize(player.GetY(), player.GetHeight());

    Scene scene = TITLE;

    // ウィンドウの×ボタンが押されるまでループ
    while (Novice::ProcessMessage() == 0) {
        // フレームの開始
        Novice::BeginFrame();

        // キー入力を受け取る
        memcpy(preKeys, keys, 256);
        Novice::GetHitKeyStateAll(keys);

        ///
        /// ↓更新処理ここから
        ///
        switch (scene) {
        case TITLE:
            // スペースキーまたは左クリックでチュートリアルへ（エンターでは反応しない）
            if ((keys[DIK_SPACE] && !preKeys[DIK_SPACE]) || Novice::IsTriggerMouse(0)) {
                player.Initialize();
                scene = TUTORIAL;
            }
            break;

        case TUTORIAL:
            player.UpdateTutorial(keys, preKeys, kWindowWidth);

            // チュートリアルからボス戦に移るときだけEnterキー
            if (keys[DIK_RETURN] && !preKeys[DIK_RETURN]) {
                player.Initialize();
                boss.Initialize(player.GetY(), player.GetHeight());
                scene = BATTLE;
            }
            break;

        case BATTLE:
            player.Update(keys, preKeys, boss, kWindowWidth);
            boss.Update(player.GetX(), player.GetWidth(), player.GetY(), player.GetHeight(), player.IsHooked());

            // プレイヤーが死んだらゲームオーバーへ
            if (player.GetHp() <= 0) {
                scene = GAMEOVER;
            }

            // ボスが死んだらゲームクリアへ
            if (boss.GetHp() <= 0) {
                scene = GAMECLEAR;
            }
            break;

        case GAMECLEAR:
            // Tキーでタイトルへ戻る
            if (keys[DIK_T] && !preKeys[DIK_T]) {
                scene = TITLE;
            }
            break;

        case GAMEOVER:
            // Rキーでリトライ
            if (keys[DIK_R] && !preKeys[DIK_R]) {
                player.Initialize();
                boss.Initialize(player.GetY(), player.GetHeight());
                scene = BATTLE;
            }
            // Tキーでタイトルへ戻る
            if (keys[DIK_T] && !preKeys[DIK_T]) {
                scene = TITLE;
            }
            break;
        }
        ///
        /// ↑更新処理ここまで
        ///

        ///
        /// ↓描画処理ここから
        ///
        switch (scene) {
        case TITLE:
            Novice::DrawSprite(0, 0, titleHandle, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
            break;

        case TUTORIAL:
            Novice::DrawSprite(0, 0, bgHandle, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
            map.Draw();

            // チュートリアル操作説明（左から：移動、ワイヤー、オーブ回収、攻撃）
            {
                const int kTutorialY = 380;
                const float kTutorialScale = 2.0f;
                Novice::DrawSprite(160, kTutorialY, tutorialMoveHandle, kTutorialScale, kTutorialScale, 0.0f, 0xFFFFFFFF);
                Novice::DrawSprite(510, kTutorialY, tutorialWireHandle, kTutorialScale, kTutorialScale, 0.0f, 0xFFFFFFFF);
                Novice::DrawSprite(860, kTutorialY, tutorialOrbHandle, kTutorialScale, kTutorialScale, 0.0f, 0xFFFFFFFF);
                Novice::DrawSprite(1210, kTutorialY, tutorialAttackHandle, kTutorialScale, kTutorialScale, 0.0f, 0xFFFFFFFF);
            }

            player.Draw();

            // 画面右側に「Boss stage」と「Enter」を表示
            Novice::DrawSprite(1550, 620, bossStageHandle, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
            Novice::DrawSprite(1550, 820, enterHandle, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);

            break;

        case BATTLE:
            Novice::DrawSprite(0, 0, bgHandle, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
            map.Draw();
            boss.Draw();
            player.Draw();

            // ボスの体力バー（右上・赤・高さ36px・天井ブロック行の中央高さ）
            {
                int bossHpMaxWidth = 500;
                int bossHpHeight = 36;
                int bossHpX = kWindowWidth - bossHpMaxWidth;
                int bossHpY = (kTileSize - bossHpHeight) / 2;
                int currentBossHpWidth = (bossHpMaxWidth * boss.GetHp()) / boss.GetMaxHp();
                if (currentBossHpWidth < 0) currentBossHpWidth = 0;

                // 背景（黒や暗いグレー）
                Novice::DrawBox(bossHpX, bossHpY, bossHpMaxWidth, bossHpHeight, 0.0f, 0x333333FF, kFillModeSolid);
                // 現在のHP（赤）
                if (currentBossHpWidth > 0) {
                    Novice::DrawBox(bossHpX, bossHpY, currentBossHpWidth, bossHpHeight, 0.0f, 0xFF2222FF, kFillModeSolid);
                }
                // 枠線（白）
                Novice::DrawBox(bossHpX, bossHpY, bossHpMaxWidth, bossHpHeight, 0.0f, 0xFFFFFFFF, kFillModeWireFrame);
            }

            // プレイヤーの体力バー（左下・緑・高さ36px・地面ブロック行の中央高さ）
            {
                int playerMaxHp = 100;
                int pBarWidth = kTileSize * 5;
                int pBarHeight = 36;
                int pBarX = 0;
                int pBarY = kWindowHeight - kTileSize + (kTileSize - pBarHeight) / 2;

                int currentPBarWidth = (pBarWidth * player.GetHp()) / playerMaxHp;
                if (currentPBarWidth < 0) currentPBarWidth = 0;

                Novice::DrawBox(pBarX, pBarY, pBarWidth, pBarHeight, 0.0f, 0x004400FF, kFillModeSolid);
                Novice::DrawBox(pBarX, pBarY, currentPBarWidth, pBarHeight, 0.0f, 0x00FF55FF, kFillModeSolid);
                Novice::DrawBox(pBarX, pBarY, pBarWidth, pBarHeight, 0.0f, 0xFFFFFFFF, kFillModeWireFrame);
            }

            break;

        case CLEAR:
            Novice::DrawSprite(0, 0, clearHandle, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
            break;

        case GAMEOVER:
            // プレイヤーは描画せず消去し、ボスはその場で動きを完全に止めたまま残す
            Novice::DrawSprite(0, 0, bgHandle, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
            map.Draw();
            boss.Draw();
            Novice::DrawSprite(0, 0, gameOverHandle, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
            break;

        case GAMECLEAR:
            Novice::DrawSprite(0, 0, gameClearHandle, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
            break;

        case GAMEOVER:
            Novice::DrawSprite(0, 0, gameOverHandle, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
            break;
        }
        ///
        /// ↑描画処理ここまで
        ///

        // フレームの終了
        Novice::EndFrame();

        // ESCキーが押されたらループを抜ける
        if (preKeys[DIK_ESCAPE] == 0 && keys[DIK_ESCAPE] != 0) {
            break;
        }
    }

    // ライブラリの終了
    Novice::Finalize();
    return 0;
}