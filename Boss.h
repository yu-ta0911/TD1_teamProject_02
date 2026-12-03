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

    // 足音SEを即座に停止する
    void StopStepSe();

    // プレイヤーとボス本体の接触判定
    bool CheckBodyPixelOverlap(
        const std::vector<unsigned char>& otherAlpha, int otherSheetW, int otherSheetH,
        int otherSrcX, int otherSrcY, int otherW, int otherH,
        float otherX, float otherY, bool otherFlipX
    ) const;

    // 弾・カーソル用の本体画像ピクセル判定
    bool IsBodyPointHit(float worldX, float worldY) const;

    // 弱点（ピンク円）の判定・座標取得
    bool IsWeakPointActive() const { return weakPointTimer_ > 0 && !isDead_; }
    float GetWeakPointX() const;
    float GetWeakPointY() const;
    float GetWeakPointRadius() const { return kWeakPointRadius_; }
    bool IsWeakPointHit(float worldX, float worldY) const;

    // 攻撃の当たり判定
    bool IsMeleeAttackActive() const {
        return !isDead_ && isAttacking_ && attackPattern_ == 1 &&
            attackFrame_ >= kAttackHitStartFrame_ && attackFrame_ <= kAttackHitEndFrame_;
    }
    float GetAttackHitLeft() const { return attackDrawX_ + (isLeft_ ? kAttackFrameWidth_ - kAttackHitRight_ : kAttackHitLeft_); }
    float GetAttackHitRight() const { return attackDrawX_ + (isLeft_ ? kAttackFrameWidth_ - kAttackHitLeft_ : kAttackHitRight_); }
    float GetAttackHitTop() const { return y_ + kHeight_ - kAttackFrameHeight_ + kAttackHitTop_; }
    float GetAttackHitBottom() const { return y_ + kHeight_ - kAttackFrameHeight_ + kAttackHitBottom_; }

    bool IsSlashActive() const { return !isDead_ && isSlashActive_; }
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
    int GetMaxHp() const { return kMaxHp_; }

    bool IsDead() const { return isDead_; }
    bool IsDeadFinished() const { return isDeadFinished_; }

private:
    static bool LoadPngAlpha(const wchar_t* path, std::vector<unsigned char>& outAlpha, int& outW, int& outH);

    const int kWidth_ = 327;
    const int kHeight_ = 288;
    const float kStopDistance_ = 0.0f;
    const float kSpeed_ = 0.8f;

    const int kAnimationSpeed_ = 45;
    const int kWalkFrameCount_ = 4;

    // 攻撃アニメーション（9コマ、1コマ465x471）
    const int kAttackFrameWidth_ = 465;
    const int kAttackFrameHeight_ = 471;
    const int kAttackFrameCount_ = 9;
    const int kAttackFrameTime_ = 12;
    const int kAttackHitStartFrame_ = 3;
    const int kAttackHitEndFrame_ = 5;
    const int kAttackCooldown_ = 120;      // 近接攻撃後の硬直クールタイム（2秒）
    const int kSlashInterval_ = 60;        // 1発目と2発目の間の連射間隔（1秒 = 60fps × 1）
    const int kMaxSlashBurst_ = 2;         // スラッシュ連続発射回数（2回）
    const int kSlashBurstCooldown_ = 180;  // 2回撃った後のクールダウン（3秒間近づいてくる）
    const int kMeleeCooldown_ = 480;       // 弱点を出す近接攻撃の専用クールタイム（8秒 = 60fps × 8）
    const float kAttackRange_ = 300.0f;

    // 弱点（ピンク円）設定
    const int kWeakPointDuration_ = 60;    // 1秒間（60fps × 1）
    const float kWeakPointRadius_ = 22.0f;

    // 近接攻撃のダメージ矩形（右向き基準・斬撃が振るわれる範囲）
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
    const float kSlashSpawnX_ = 597.0f;
    const float kSlashSpawnY_ = 213.0f;
    const int kSlashSize_ = 192;
    const float kSlashSpeed_ = 10.0f;
    const float kSlashHitRadius_ = 60.0f;
    const float kSlashBaseAngle_ = 0.65f;
    const float kPi_ = 3.14159265f;

    // 死亡アニメーション（BossDead.png: 6210x471 = 9コマ、1コマ690x471）
    const int kDeadFrameWidth_ = 690;
    const int kDeadFrameHeight_ = 471;
    const int kDeadFrameCount_ = 9;
    const int kDeadFrameTime_ = 18;

    float x_ = 1500.0f;
    float y_ = 0.0f;

    int animationFrame_ = 0;
    int animationTimer_ = 0;
    bool isLeft_ = true;
    int hitTimer_ = 0;

    const int kMaxHp_ = 140;
    int hp_ = kMaxHp_;

    // 死亡アニメーション用
    bool isDead_ = false;
    bool isDeadFinished_ = false;
    int deadFrame_ = 0;
    int deadTimer_ = 0;
    int deadTextureHandle_ = 0;

    int leftTextureHandle_ = 0;
    int rightTextureHandle_ = 0;

    int stepSeHandle_ = -1;
    int stepPlayHandle_ = -1;
    int damageSeHandle_ = -1;
    int damagePlayHandle_ = -1;
    int attackSeHandle_ = -1;
    int attackPlayHandle_ = -1;
    int slashSeHandle_ = -1;
    int slashPlayHandle_ = -1;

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