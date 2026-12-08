#pragma once
#include <vector>

class Boss {
public:
    Boss();
    void Initialize(float playerY, int playerHeight);
    void Update(float playerX, int playerWidth, float playerY, int playerHeight, bool playerHooked);
    void Update(
        float playerX, int playerWidth, float playerY, int playerHeight, bool playerHooked,
        const std::vector<unsigned char>& playerAlpha, int playerSheetW, int playerSheetH,
        int playerSrcX, int playerSrcY, bool playerFlipX
    );
    void Draw();

    // 足音SE・BGMの制御
    void StopStepSe();
    void StopPhase2Bgm();
    void StopGameOverBgm();
    void StopAllAudio();

    // プレイヤー死亡時に呼び出す（第二形態BGM・足音を止めてゲームオーバーBGMを再生）
    void OnPlayerDead();

    // プレイヤーとボス本体の接触判定
    bool CheckBodyPixelOverlap(
        const std::vector<unsigned char>& otherAlpha, int otherSheetW, int otherSheetH,
        int otherSrcX, int otherSrcY, int otherW, int otherH,
        float otherX, float otherY, bool otherFlipX
    ) const;

    // 弾・カーソル用の本体画像ピクセル判定
    bool IsBodyPointHit(float worldX, float worldY) const;

    // 弱点（ピンク円）の判定・座標取得
    // ※頭踏み中は2コマ目（stompFrame_ >= 1：踏ん張り姿勢）になってから弱点を出す
    // ※第二形態では1回の弱点露出につきオーブ回収は2個まで
    bool IsWeakPointActive() const {
        if (weakPointTimer_ <= 0 || isDead_ || isTransforming_) return false;
        if (isStomped_ && stompFrame_ < 1) return false;
        if (phase_ == 2 && orbTakenCountInWeakPoint_ >= 2) return false;
        return true;
    }
    void OnOrbCollected() {
        if (phase_ == 2) {
            orbTakenCountInWeakPoint_++;
        }
    }
    float GetWeakPointX() const;
    float GetWeakPointY() const;
    float GetWeakPointRadius() const { return (phase_ == 2) ? kSmallWeakPointRadius_ : kWeakPointRadius_; }
    bool IsWeakPointHit(float worldX, float worldY) const;

    // 頭踏み状態・バウンド要求取得（Player側で踏んだ瞬間に上へ跳ねさせる）
    bool IsStomped() const { return isStomped_; }
    bool ConsumeStompBounce() {
        if (stompBouncePending_) {
            stompBouncePending_ = false;
            return true;
        }
        return false;
    }

    // 攻撃の当たり判定（第一形態の近接攻撃 ＋ 第二形態の突進・斬撃攻撃）
    bool IsMeleeAttackActive() const {
        if (isDead_ || isTransforming_ || isStomped_ || !isAttacking_) return false;
        if (attackPattern_ == 1) {
            return attackFrame_ >= kAttackHitStartFrame_ && attackFrame_ <= kAttackHitEndFrame_;
        }
        if (attackPattern_ == 3) {
            return attackFrame_ == kSecondAttackHitFrame_;
        }
        if (attackPattern_ == 4) {
            return attackFrame_ == kSecondSlashHitFrame_;
        }
        return false;
    }
    float GetAttackHitLeft() const;
    float GetAttackHitRight() const;
    float GetAttackHitTop() const;
    float GetAttackHitBottom() const;

    bool IsSlashActive() const { return !isDead_ && !isTransforming_ && isSlashActive_; }
    float GetSlashX() const { return slashX_; }
    float GetSlashY() const { return slashY_; }
    float GetSlashRadius() const { return kSlashHitRadius_; }
    void OnSlashHitPlayer() { isSlashActive_ = false; }

    float GetVisualCenterX() const { return x_ + kWidth_ * 0.5f; }
    float GetVisualCenterY() const { return y_ + kHeight_ * 0.55f; }

    float GetX() const { return x_; }
    float GetY() const { return y_; }
    int GetWidth() const { return kWidth_; }
    int GetHeight() const { return kHeight_; }

    void OnHitBullet();
    int GetHp() const { return hp_; }
    int GetMaxHp() const { return (phase_ == 2) ? kPhase2MaxHp_ : kMaxHp_; }

    // 形態・状態取得
    int GetPhase() const { return phase_; }
    bool IsPhase2() const { return phase_ == 2; }
    bool IsTransforming() const { return isTransforming_; }
    bool IsDead() const { return isDead_; }
    bool IsDeadFinished() const { return isDeadFinished_; }

    // 第二形態へ移行した瞬間を1度だけ検知（弾の持ち越し禁止リセット用）
    bool ConsumePhase2Transition() {
        if (justEnteredPhase2_) {
            justEnteredPhase2_ = false;
            return true;
        }
        return false;
    }

private:
    static bool LoadPngAlpha(const wchar_t* path, std::vector<unsigned char>& outAlpha, int& outW, int& outH);
    void DrawDeathAnimation(float centerX, bool isLeft);

    const int kWidth_ = 327;
    const int kHeight_ = 288;
    const float kStopDistance_ = 0.0f;
    const float kSpeed_ = 0.8f;
    const float kPhase2Speed_ = 1.2f; // 第二形態の移動速度

    const int kAnimationSpeed_ = 45;
    const int kWalkFrameCount_ = 4;

    // 第一形態・攻撃アニメーション（9コマ、1コマ465x471）
    const int kAttackFrameWidth_ = 465;
    const int kAttackFrameHeight_ = 471;
    const int kAttackFrameCount_ = 9;
    const int kAttackFrameTime_ = 12;
    const int kAttackHitStartFrame_ = 5;
    const int kAttackHitEndFrame_ = 6;
    const int kAttackCooldown_ = 120;      // 近接攻撃後の硬直クールタイム（2秒）
    const int kSlashInterval_ = 60;        // 1発目と2発目の間の連射間隔（1秒 = 60fps × 1）
    const int kMaxSlashBurst_ = 2;         // スラッシュ連続発射回数（2回）
    const int kSlashBurstCooldown_ = 180;  // 2回撃った後のクールダウン（3秒間近づいてくる）
    const int kMeleeCooldown_ = 480;       // 弱点を出す近接攻撃の専用クールタイム（8秒 = 60fps × 8）
    const float kAttackRange_ = 300.0f;

    // 弱点（ピンク円）設定
    const int kWeakPointDuration_ = 60;          // 第一形態の弱点表示時間（1秒）
    const int kStompWeakPointDuration_ = 150;    // 第二形態・2コマ目での弱点表示時間（150F = 2.5秒）
    const float kWeakPointRadius_ = 22.0f;       // 第一形態の弱点半径
    const float kSmallWeakPointRadius_ = 15.0f;  // 第二形態の小さい弱点半径

    // 第二形態・頭踏みアニメーション（BossLeftStanp   _2.png / BossRightStanp   _2.png: 2コマ）
    const int kStompFrameCount_ = 2;
    const int kStompFrameTime_ = 10;   // 1コマ目（××よろけ）のフレーム数
    const int kStompHoldTime_ = 150;   // 2コマ目（踏ん張り・弱点露出）のフレーム数（150F = 2.5秒）
    const int kStompCooldown_ = 45;    // 連続踏み防止クールタイム

    // 第一形態・近接攻撃のダメージ矩形（右向き基準・斬撃が振るわれる範囲）
    const float kAttackHitLeft_ = 160.0f;
    const float kAttackHitRight_ = 455.0f;
    const float kAttackHitTop_ = 100.0f;
    const float kAttackHitBottom_ = 471.0f;

    // 攻撃パターン2：斬撃を飛ばす（4コマ、1コマ690x471）
    const int kSlashFrameWidth_ = 690;
    const int kSlashFrameHeight_ = 471;
    const int kSlashFrameCount_ = 4;
    const int kSlashFrameTime_ = 8;
    const int kSlashReleaseFrame_ = 3;
    const float kSlashOffsetRight_ = 186.0f;
    const float kSlashOffsetLeft_ = 193.0f;
    const float kSlashSpawnX_ = 397.0f;
    const float kSlashSpawnY_ = 250.0f;
    const int kSlashSize_ = 192;
    const float kSlashSpeed_ = 10.0f;
    const float kSlashHitRadius_ = 90.0f;
    const float kSlashBaseAngle_ = 0.65f;
    const float kPi_ = 3.14159265f;

    // 第二形態・地上突進攻撃（BossSecondAttackLeft/Right.png: 4コマ）
    const int kSecondAttackFrameCount_ = 4;
    const int kSecondAttackFrameTime_ = 11;      // 1〜3コマ目の溜め時間（各11フレーム）
    const int kSecondAttackLungeFrameTime_ = 32; // 4コマ目（突進到達までの時間：ゆっくりに調整）
    const int kSecondAttackHitFrame_ = 3;        // 4コマ目（index 3）に突進＆当たり判定発生
    const float kSecondAttackRange_ = 1600.0f;   // 突進を開始する距離
    const float kSecondAttackMaxSpeed_ = 22.0f;  // 1フレームあたりの最大突進速度上限
    const int kSecondAttackCooldown_ = 120;      // 突進後のクールタイム（2秒）

    // 第二形態・斬撃攻撃（BossSecondSlashLeft/Right.png: 4コマ、約1秒）
    const int kSecondSlashFrameCount_ = 4;
    const int kSecondSlashFrameTime_ = 15;       // 15f × 4コマ = 60f（約1秒）
    const int kSecondSlashHitFrame_ = 3;         // 4コマ目（index 3）で斬撃判定＆斬撃波発生
    const int kSecondSlashAfterCooldown_ = 150;  // 斬撃後のクールタイム（2.5秒）

    // 死亡・形態移行アニメーション（BossDead.png: 9コマ / BossSecondDeadLeft/Right.png: 9コマ）
    const int kDeadFrameWidth_ = 690;
    const int kDeadFrameHeight_ = 471;
    const int kDeadFrameCount_ = 9;
    const int kDeadFrameTime_ = 18;
    const int kSecondDeadFrameCount_ = 9;
    const int kSecondDeadFrameTime_ = 23; // 23f × 9コマ = 207f（約3.5秒かけて消滅）
    const int kTransformTriggerFrame_ = 4; // 5枚目(index 4)到達で第二形態へ移行し、残りを重ねて再生

    float x_ = 1500.0f;
    float y_ = 0.0f;

    // 前フレームのプレイヤー足元Y座標（上から踏みつけたかの判定用）
    float prevPlayerBottom_ = 0.0f;
    bool hasPrevPlayerBottom_ = false;

    // 第二形態・地上突進用の横移動速度
    float lungeVx_ = 0.0f;

    int animationFrame_ = 0;
    int animationTimer_ = 0;
    bool isLeft_ = true;
    int hitTimer_ = 0;

    const int kMaxHp_ = 140;
    const int kPhase2MaxHp_ = 160;
    int hp_ = kMaxHp_;

    // 形態・死亡アニメーション用
    int phase_ = 1;
    bool isTransforming_ = false;
    bool justEnteredPhase2_ = false;
    bool phase2NextIsSlash_ = false; // 突進クールタイム後に斬撃を出すフラグ
    bool isDead_ = false;
    bool isDeadFinished_ = false;
    int deadFrame_ = 0;
    int deadTimer_ = 0;
    int deadTextureHandle_ = 0;
    int secondLeftDeadTextureHandle_ = 0;
    int secondRightDeadTextureHandle_ = 0;
    int secondLeftDeadFrameW_ = 327;
    int secondLeftDeadFrameH_ = 288;
    int secondRightDeadFrameW_ = 327;
    int secondRightDeadFrameH_ = 288;

    // 第一形態の死亡演出（第二形態に重ねて最後のコマまで再生する）
    bool isDeathOverlay_ = false;
    float deathOverlayCenterX_ = 0.0f;
    bool deathOverlayIsLeft_ = true;

    // 第二形態・頭踏まれアニメーション用
    bool isStomped_ = false;
    int stompFrame_ = 0;
    int stompTimer_ = 0;
    int stompHoldTimer_ = 0;
    int stompCooldown_ = 0;
    bool stompBouncePending_ = false;
    int leftStompTextureHandle_ = 0;
    int rightStompTextureHandle_ = 0;
    int leftStompFrameW_ = 327;
    int leftStompFrameH_ = 288;
    int rightStompFrameW_ = 327;
    int rightStompFrameH_ = 288;

    // 移動テクスチャ（第一形態 / 第二形態）
    int leftTextureHandle_ = 0;
    int rightTextureHandle_ = 0;
    int secondLeftTextureHandle_ = 0;
    int secondRightTextureHandle_ = 0;
    int secondLeftFrameW_ = 327;
    int secondLeftFrameH_ = 288;
    int secondRightFrameW_ = 327;
    int secondRightFrameH_ = 288;

    // 第二形態攻撃テクスチャ
    int secondLeftAttackTextureHandle_ = 0;
    int secondRightAttackTextureHandle_ = 0;
    int secondLeftAttackFrameW_ = 380;
    int secondLeftAttackFrameH_ = 288;
    int secondRightAttackFrameW_ = 380;
    int secondRightAttackFrameH_ = 288;

    // 第二形態斬撃テクスチャ
    int secondLeftSlashTextureHandle_ = 0;
    int secondRightSlashTextureHandle_ = 0;
    int secondLeftSlashFrameW_ = 380;
    int secondLeftSlashFrameH_ = 288;
    int secondRightSlashFrameW_ = 380;
    int secondRightSlashFrameH_ = 288;

    // サウンド・BGMハンドル
    int stepSeHandle_ = -1;
    int secondStepSeHandle_ = -1;
    int stepPlayHandle_ = -1;
    int damageSeHandle_ = -1;
    int damagePlayHandle_ = -1;
    int attackSeHandle_ = -1;
    int attackPlayHandle_ = -1;
    int secondAttackSeHandle_ = -1;
    int secondAttackPlayHandle_ = -1;
    int slashSeHandle_ = -1;
    int slashPlayHandle_ = -1;
    int slashShotSeHandle_ = -1;
    int slashShotPlayHandle_ = -1;
    int phase2BgmHandle_ = -1;
    int phase2BgmPlayHandle_ = -1;
    int gameOverBgmHandle_ = -1;
    int gameOverBgmPlayHandle_ = -1;

    bool isAttacking_ = false;
    int attackFrame_ = 0;
    int attackTimer_ = 0;
    int attackCooldown_ = 0;
    int meleeCooldown_ = 0;
    int slashCount_ = 0;
    int slashBurstCooldown_ = 0;
    float attackDrawX_ = 0.0f;
    int leftAttackTextureHandle_ = 0;
    int rightAttackTextureHandle_ = 0;

    // 弱点タイマー
    int weakPointTimer_ = 0;
    int orbTakenCountInWeakPoint_ = 0;

    int attackPattern_ = 0;
    bool isSlashActive_ = false;
    float slashX_ = 0.0f;
    float slashY_ = 0.0f;
    float slashVx_ = 0.0f;
    float slashVy_ = 0.0f;
    float slashAngle_ = 0.0f;
    int leftSlashSheetHandle_ = 0;
    int rightSlashSheetHandle_ = 0;
    int leftSlashTextureHandle_ = 0;
    int rightSlashTextureHandle_ = 0;

    bool isPrewarmed_ = false;

    // ボス本体・プレイヤー画像のピクセルアルファ配列（接触判定用）
    std::vector<unsigned char> leftMoveAlpha_;
    int leftMoveSheetW_ = 0, leftMoveSheetH_ = 0;
    std::vector<unsigned char> rightMoveAlpha_;
    int rightMoveSheetW_ = 0, rightMoveSheetH_ = 0;

    std::vector<unsigned char> playerMoveAlpha_;
    int playerMoveSheetW_ = 0, playerMoveSheetH_ = 0;
    std::vector<unsigned char> playerCatchAlpha_;
    int playerCatchSheetW_ = 0, playerCatchSheetH_ = 0;
};