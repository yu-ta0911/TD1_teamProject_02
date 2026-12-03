#include "Boss.h"
#include <Novice.h>
#include <cmath>
#include "Map.h" // 画面サイズ（kMapWidth * kTileSize）参照用

void Boss::Initialize(float playerY, int playerHeight) { 
    leftTextureHandle_ = Novice::LoadTexture("./Resources/images/BossMoveLeft.png");
    rightTextureHandle_ = Novice::LoadTexture("./Resources/images/BossMoveRight.png");
    leftAttackTextureHandle_ = Novice::LoadTexture("./Resources/images/BossAttackLeft.png");
    rightAttackTextureHandle_ = Novice::LoadTexture("./Resources/images/BossAttackRight.png");
    leftSlashSheetHandle_ = Novice::LoadTexture("./Resources/images/BossSlashLeft.png");
    rightSlashSheetHandle_ = Novice::LoadTexture("./Resources/images/BossSlashRight.png");
    leftSlashTextureHandle_ = Novice::LoadTexture("./Resources/images/slashLeft.png");
    rightSlashTextureHandle_ = Novice::LoadTexture("./Resources/images/slashRight.png");

    // 足音SEの読み込み
    stepSeHandle_ = Novice::LoadAudio("./Resources/sounds/BossFootMark.mp3");
    stepPlayHandle_ = -1;

    //パターン2の予備動作音読み込み
    slashChargeSeHandle_ = Novice::LoadAudio("./Resources/sounds/BossSlashCharge.mp3");
    slashChargePlayHandle_ = -1;

	// パターン2のSEの読み込み
    slash2SeHandle_ = Novice::LoadAudio("./Resources/sounds/BossAttack2.mp3");
    slash2PlayHandle_ = -1;

    

    x_ = 1500.0f;
    y_ = (playerY + playerHeight) - kHeight_;

    //ボスの歩きアニメーション
    animationFrame_ = 0;
    animationTimer_ = 0;
    isLeft_ = true;
    hitTimer_ = 0;
    //攻撃アニメーションパターン１
    isAttacking_ = false;
    attackFrame_ = 0;
    attackTimer_ = 0;
    attackCooldown_ = 0;

    attackPattern_ = 0;
    isSlashActive_ = false;
}

void Boss::Update(float playerX, int playerWidth, float playerY, int playerHeight, bool playerHooked) {
    if (hitTimer_ > 0) {
        hitTimer_--;
    }

    float bossCenterX = x_ + kWidth_ * 0.5f;
    float playerCenterX = playerX + playerWidth * 0.5f;
    float diffX = playerCenterX - bossCenterX;

    // 飛ばした斬撃を進める（攻撃アニメーションが終わっても飛び続ける）
    if (isSlashActive_)
    {
        slashX_ += slashVx_;
        slashY_ += slashVy_;

        // 画面の外に出たら消す
        if (slashX_ < -kSlashSize_ || slashX_ > kMapWidth * kTileSize + kSlashSize_ ||
            slashY_ < -kSlashSize_ || slashY_ > kMapHeight * kTileSize + kSlashSize_)
        {
            isSlashActive_ = false;
        }
    }


    // 攻撃中は歩かず、攻撃アニメーションだけ進める
    if (isAttacking_)
    {
        int frameTime = (attackPattern_ == 1) ? kAttackFrameTime_ : kSlashFrameTime_;
        int frameCount = (attackPattern_ == 1) ? kAttackFrameCount_ : kSlashFrameCount_;

        attackTimer_++;
        if (attackTimer_ >= frameTime)
        {
            attackTimer_ = 0;
            attackFrame_++;

            // パターン2：振り抜いたコマで、その時のプレイヤーの位置に向けて斬撃を飛ばす
            if (attackPattern_ == 2 && attackFrame_ == kSlashReleaseFrame_)
            {
                slashX_ = attackDrawX_ + (isLeft_ ? kSlashFrameWidth_ - kSlashSpawnX_ : kSlashSpawnX_);
                slashY_ = y_ + kHeight_ - kSlashFrameHeight_ + kSlashSpawnY_;

                float toPlayerX = (playerX + playerWidth * 0.5f) - slashX_;
                float toPlayerY = (playerY + playerHeight * 0.5f) - slashY_;
                slashAngle_ = std::atan2(toPlayerY, toPlayerX);
                slashVx_ = std::cos(slashAngle_) * kSlashSpeed_;
                slashVy_ = std::sin(slashAngle_) * kSlashSpeed_;
                isSlashActive_ = true;

                if (slash2SeHandle_ != -1) {
                    if (slash2PlayHandle_ != -1) {
                        Novice::StopAudio(slash2PlayHandle_);
                    }
                    slash2PlayHandle_ = Novice::PlayAudio(slash2SeHandle_, false, 0.8f);
                }


                if (slash2SeHandle_ != -1) {
                    if (slash2PlayHandle_ != -1) {
                        Novice::StopAudio(slash2PlayHandle_);
                    }
                    slash2PlayHandle_ = Novice::PlayAudio(slash2SeHandle_, false, 0.8f);
                }

            }

            if (attackFrame_ >= frameCount)
            {
                isAttacking_ = false;
                attackFrame_ = 0;
                attackCooldown_ = kAttackCooldown_;
            }
        }
        return;
    }

    if (attackCooldown_ > 0)
    {
        attackCooldown_--;
    }

    // ぶら下がり中はパターン2、そうでなくて攻撃範囲に入ったらパターン1
    int nextPattern = 0;
    if (playerHooked)
    {
        nextPattern = 2;
    }
    else if (std::abs(diffX) <= kAttackRange_)
    {
        nextPattern = 1;
    }

    // プレイヤーが攻撃範囲に入ったら攻撃開始（向きは攻撃中ずっと固定）
    if (nextPattern != 0 && attackCooldown_ <= 0)
    {
        attackPattern_ = nextPattern;
        isLeft_ = diffX < 0.0f;
        isAttacking_ = true;
        attackFrame_ = 0;
        attackTimer_ = 0;
        animationFrame_ = 0;
        animationTimer_ = 0;

        // 画像の余白の分だけ描画位置をずらす
        if (attackPattern_ == 1)
        {
            attackDrawX_ = isLeft_ ? x_ - (kAttackFrameWidth_ - kWidth_) : x_;
        }
        else
        {
            attackDrawX_ = x_ - (isLeft_ ? kSlashOffsetLeft_ : kSlashOffsetRight_);

            if (slashChargeSeHandle_ != -1) {
                if (slashChargePlayHandle_ != -1) {
                    Novice::StopAudio(slashChargePlayHandle_);
                }
                slashChargePlayHandle_ = Novice::PlayAudio(slashChargeSeHandle_, false, 1.2f);
            }
        }
        return;
    }

    bool isMoving = false;

    if (std::abs(diffX) > kStopDistance_) {
        if (diffX < 0.0f) {
            x_ -= kSpeed_;
            isLeft_ = true;
        }
        else {
            x_ += kSpeed_;
            isLeft_ = false;
        }
        isMoving = true;
    }

    // 歩行アニメーション＆足音再生
    if (isMoving) {
        animationTimer_++;
        if (animationTimer_ >= kAnimationSpeed_) {
            animationTimer_ = 0;
            animationFrame_ = (animationFrame_ + 1) % kWalkFrameCount_;

            // 前の足音が鳴っていた場合止めてから新しい一歩の音を鳴らす
            if (stepSeHandle_ != -1) {
                if (stepPlayHandle_ != -1) {
                    Novice::StopAudio(stepPlayHandle_);
                }
                stepPlayHandle_ = Novice::PlayAudio(stepSeHandle_, false, 0.8f);
            }
        }
    }
    else {
        animationFrame_ = 0;
        animationTimer_ = 0;
    }
}

void Boss::Draw() {

    // 飛ばした斬撃（進行方向に合わせて、中心を軸に回転させて描画）
    if (isSlashActive_)
    {
        bool toRight = slashVx_ >= 0.0f;
        int slashHandle = toRight ? rightSlashTextureHandle_ : leftSlashTextureHandle_;
        float baseAngle = toRight ? -kSlashBaseAngle_ : -(kPi_ - kSlashBaseAngle_);
        float cosR = std::cos(slashAngle_ - baseAngle);
        float sinR = std::sin(slashAngle_ - baseAngle);
        float half = kSlashSize_ * 0.5f;

        // 四隅（左上、右上、左下、右下の順）
        float offsetX[4] = { -half, half, -half, half };
        float offsetY[4] = { -half, -half, half, half };
        int cornerX[4];
        int cornerY[4];
        for (int i = 0; i < 4; i++)
        {
            cornerX[i] = static_cast<int>(slashX_ + offsetX[i] * cosR - offsetY[i] * sinR);
            cornerY[i] = static_cast<int>(slashY_ + offsetX[i] * sinR + offsetY[i] * cosR);
        }

        Novice::DrawQuad(
            cornerX[0], cornerY[0], cornerX[1], cornerY[1],
            cornerX[2], cornerY[2], cornerX[3], cornerY[3],
            0, 0, kSlashSize_, kSlashSize_,
            slashHandle,
            0xFFFFFFFF
        );
    }

    int handle = isLeft_ ? leftTextureHandle_ : rightTextureHandle_;
    unsigned int color = (hitTimer_ > 0) ? 0xFF4444FF : 0xFFFFFFFF;

    // 攻撃パターン2の描画
    if (isAttacking_ && attackPattern_ == 2)
    {
        int slashSheetHandle = isLeft_ ? leftSlashSheetHandle_ : rightSlashSheetHandle_;
        int drawX = static_cast<int>(attackDrawX_);
        int drawY = static_cast<int>(y_) + kHeight_ - kSlashFrameHeight_;

        Novice::DrawQuad(
            drawX, drawY,
            drawX + kSlashFrameWidth_, drawY,
            drawX, drawY + kSlashFrameHeight_,
            drawX + kSlashFrameWidth_, drawY + kSlashFrameHeight_,
            attackFrame_ * kSlashFrameWidth_, 0,
            kSlashFrameWidth_, kSlashFrameHeight_,
            slashSheetHandle,
            color
        );
        return;
    }

    // 攻撃中は攻撃アニメーションを描画
    if (isAttacking_)
    {
        int attackHandle = isLeft_ ? leftAttackTextureHandle_ : rightAttackTextureHandle_;
        int drawX = static_cast<int>(attackDrawX_);
        int drawY = static_cast<int>(y_) + kHeight_ - kAttackFrameHeight_;

        Novice::DrawQuad(
            drawX, drawY,
            drawX + kAttackFrameWidth_, drawY,
            drawX, drawY + kAttackFrameHeight_,
            drawX + kAttackFrameWidth_, drawY + kAttackFrameHeight_,
            attackFrame_ * kAttackFrameWidth_, 0,
            kAttackFrameWidth_, kAttackFrameHeight_,
            attackHandle,
            color
        );
        return;
    }

    Novice::DrawQuad(
        static_cast<int>(x_), static_cast<int>(y_),
        static_cast<int>(x_ + kWidth_), static_cast<int>(y_),
        static_cast<int>(x_), static_cast<int>(y_ + kHeight_),
        static_cast<int>(x_ + kWidth_), static_cast<int>(y_ + kHeight_),
        animationFrame_ * kWidth_, 0,
        kWidth_, kHeight_,
        handle,
        color
    );
}

void Boss::OnHitBullet() {
    hitTimer_ = 10;
}