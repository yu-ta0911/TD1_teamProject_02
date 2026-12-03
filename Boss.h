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

    // プレイヤーとボス本体の接触判定
    bool CheckBodyPixelOverlap(
        const std::vector<unsigned char>& otherAlpha, int otherSheetW, int otherSheetH,
        int otherSrcX, int otherSrcY, int otherW, int otherH,
        float otherX, float otherY, bool otherFlipX
    ) const;

    // 弾・カーソル用の本体画像ピクセル判定
    bool IsBodyPointHit(float worldX, float worldY) const;

    //攻撃の当たり判定
    bool IsMeleeAttackActive() const {
        return isAttacking_ && attackPattern_ == 1 &&
            attackFrame_ >= kAttackHitStartFrame_ && attackFrame_ <= kAttackHitEndFrame_;
    }
    float GetAttackHitLeft() const { return attackDrawX_ + (isLeft_ ? kAttackFrameWidth_ - kAttackHitRight_ : kAttackHitLeft_); }
    float GetAttackHitRight() const { return attackDrawX_ + (isLeft_ ? kAttackFrameWidth_ - kAttackHitLeft_ : kAttackHitRight_); }
    float GetAttackHitTop() const { return y_ + kHeight_ - kAttackFrameHeight_ + kAttackHitTop_; }
    float GetAttackHitBottom() const { return y_ + kHeight_ - kAttackFrameHeight_ + kAttackHitBottom_; }

    bool IsSlashActive() const { return isSlashActive_; }
    float GetSlashX() const { return slashX_; }
    float GetSlashY() const { return slashY_; }
    float GetSlashRadius() const { return kSlashHitRadius_; }
    void OnSlashHitPlayer() { isSlashActive_ = false; }

    float GetVisualCenterX() const { return x_ + kWidth_ * 0.5f; }
    float GetVisualCenterY() const { return y_ + kHeight_ * 0.55f; }

    float GetVisualCenterX() const { return x_ + kWidth_ * 0.5f; }
    float GetVisualCenterY() const { return y_ + kHeight_ * 0.55f; }

    float GetX() const { return x_; }
    float GetY() const { return y_; }
    int GetWidth() const { return kWidth_; }
    int GetHeight() const { return kHeight_; }

    void OnHitBullet();
    int GetHp() const { return hp_; }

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
    const int kAttackCooldown_ = 120;
    const float kAttackRange_ = 300.0f;

    // 近接攻撃のダメージ矩形（右向き基準・斬撃が振るわれる範囲）
    const float kAttackHitLeft_ = 160.0f;
    const float kAttackHitRight_ = 455.0f;
    const float kAttackHitTop_ = 100.0f;
    const float kAttackHitBottom_ = 471.0f;

    // 攻撃パターン2：斬撃を飛ばす（4コマ、1コマ690x471）
    const int kSlashFrameWidth_ = 690;
    const int kSlashFrameHeight_ = 471;
    const int kSlashFrameCount_ = 4;
    const int kSlashFrameTime_ = 12;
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

    float x_ = 1500.0f;
    float y_ = 0.0f;

    int animationFrame_ = 0;
    int animationTimer_ = 0;
    bool isLeft_ = true;
    int hitTimer_ = 0;

    const int kMaxHp_ = 20;
    int hp_ = kMaxHp_;

    int leftTextureHandle_ = 0;
    int rightTextureHandle_ = 0;

    int stepSeHandle_ = -1;
    int stepPlayHandle_ = -1;

    bool isAttacking_ = false;
    int attackFrame_ = 0;
    int attackTimer_ = 0;
    int attackCooldown_ = 0;
    float attackDrawX_ = 0.0f;
    int leftAttackTextureHandle_ = 0;
    int rightAttackTextureHandle_ = 0;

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