#pragma once

class Boss {
public:
    void Initialize(float playerY, int playerHeight);
    void Update(float playerX, int playerWidth, float playerY, int playerHeight, bool playerHooked);
    void Draw();

    // 当たり判定の左端
    float GetHitLeft() const { return x_ + kHitOffsetLeft_; }
    float GetHitRight() const { return x_ + kWidth_ - kHitOffsetRight_; }
    float GetHitTop() const { return y_ + kHitOffsetTop_; }
    float GetHitBottom() const { return y_ + kHeight_ - kHitOffsetBottom_; }

    float GetX() const { return x_; }
    float GetY() const { return y_; }
    int GetWidth() const { return kWidth_; }
    int GetHeight() const { return kHeight_; }

    void OnHitBullet();

    // 飛ばした斬撃（パターン2）の当たり判定
    bool IsSlashActive() const { return isSlashActive_; }
    float GetSlashX() const { return slashX_; }
    float GetSlashY() const { return slashY_; }
    float GetSlashRadius() const { return kSlashHitRadius_; }
    void OnSlashHitPlayer() { isSlashActive_ = false; }

    // 攻撃の当たり判定（斬撃エフェクトが出ているコマだけ有効）
    bool IsAttackHitActive() const { return isAttacking_ && attackPattern_ == 1 && attackFrame_ == kAttackHitFrame_; }
    float GetAttackHitLeft() const { return attackDrawX_ + (isLeft_ ? kAttackFrameWidth_ - kAttackHitRight_ : kAttackHitLeft_); }
    float GetAttackHitRight() const { return attackDrawX_ + (isLeft_ ? kAttackFrameWidth_ - kAttackHitLeft_ : kAttackHitRight_); }
    float GetAttackHitTop() const { return y_ + kHeight_ - kAttackFrameHeight_ + kAttackHitTop_; }
    float GetAttackHitBottom() const { return y_ + kHeight_ - kAttackFrameHeight_ + kAttackHitBottom_; }

private:
    const int kWidth_ = 327;
    const int kHeight_ = 288;
    const float kHitOffsetLeft_ = 100.0f;
    const float kHitOffsetRight_ = 100.0f;
    const float kHitOffsetTop_ = 100.0f;
    const float kHitOffsetBottom_ = 30.0f;
    const float kStopDistance_ = 0.0f;
    const float kSpeed_ = 0.8f;

    // 歩行と足音の間隔（数値を大きくするほどゆっくりになる：45フレーム＝約0.75秒に1歩）
    const int kAnimationSpeed_ = 45;
    const int kWalkFrameCount_ = 4;   // 歩行画像のコマ数

    // 攻撃アニメーション（9コマ、1コマ465x471。足元を歩行画像に合わせて描画する）
    const int kAttackFrameWidth_ = 465;
    const int kAttackFrameHeight_ = 471;
    const int kAttackFrameCount_ = 9;
    const int kAttackFrameTime_ = 8;      // 1コマあたりのフレーム数（大きいほどゆっくり）
    const int kAttackHitFrame_ = 4;       // 斬撃エフェクトが出るコマ
    const int kAttackCooldown_ = 120;     // 攻撃後の待ち時間（フレーム）
    const float kAttackRange_ = 250.0f;   // プレイヤーがこの距離まで近づいたら攻撃

    // 攻撃パターン2：斬撃を飛ばす（4コマ、1コマ690x471。ぶら下がり中のプレイヤーへ向けて飛ばす）
    const int kSlashFrameWidth_ = 690;
    const int kSlashFrameHeight_ = 471;
    const int kSlashFrameCount_ = 4;
    const int kSlashFrameTime_ = 12;          // 1コマあたりのフレーム数
    const int kSlashReleaseFrame_ = 3;        // 斬撃を飛ばすコマ（振り抜いたコマ）
    const float kSlashOffsetRight_ = 186.0f;  // 描画位置のずらし量（足元を歩行画像に合わせる）
    const float kSlashOffsetLeft_ = 193.0f;
    const float kSlashSpawnX_ = 597.0f;       // 剣先の位置（右向き画像基準。左向きは左右反転）
    const float kSlashSpawnY_ = 213.0f;
    const int kSlashSize_ = 192;              // 斬撃画像の大きさ
    const float kSlashSpeed_ = 10.0f;
    const float kSlashHitRadius_ = 60.0f;
    const float kSlashBaseAngle_ = 0.65f;     // 画像の三日月が向いている角度（右上＝約37度）
    const float kPi_ = 3.14159265f;

    // 攻撃の当たり判定（右向きの画像基準。左向きは左右反転して使う）
    const float kAttackHitLeft_ = 186.0f;
    const float kAttackHitRight_ = 450.0f;
    const float kAttackHitTop_ = 90.0f;
    const float kAttackHitBottom_ = 471.0f;

    float x_ = 1500.0f;
    float y_ = 0.0f;

    int animationFrame_ = 0;
    int animationTimer_ = 0;
    bool isLeft_ = true;
    int hitTimer_ = 0;

    int leftTextureHandle_ = 0;
    int rightTextureHandle_ = 0;

    // ボスの足音SEハンドル
    int stepSeHandle_ = -1;
    int stepPlayHandle_ = -1;

	//　パターン2のSEハンドル

    int slashChargeSeHandle_ = -1;
    int slashChargePlayHandle_ = -1;

    int slash2SeHandle_ = -1;
    int slash2PlayHandle_ = -1;

    // 攻撃の状態
    bool isAttacking_ = false;
    int attackFrame_ = 0;
    int attackTimer_ = 0;
    int attackCooldown_ = 0;
    float attackDrawX_ = 0.0f;
    int leftAttackTextureHandle_ = 0;
    int rightAttackTextureHandle_ = 0;

    int attackPattern_ = 0;   // 0:なし 1:近距離 2:斬撃を飛ばす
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
};