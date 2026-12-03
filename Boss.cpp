#include "Boss.h"
#include <Novice.h>
#include <algorithm>
#include <cmath>
#include "Map.h"

namespace {
    void BuildFallbackSilhouette(std::vector<unsigned char>& outAlpha, int& outW, int& outH, int frameW, int frameH, int frames) {
        outW = frameW * frames;
        outH = frameH;
        outAlpha.assign(static_cast<size_t>(outW) * static_cast<size_t>(outH), 0);
        float rx = frameW * 0.22f;
        float ry = frameH * 0.45f;
        float cx = frameW * 0.5f;
        float cy = frameH * 0.55f;
        for (int f = 0; f < frames; f++) {
            for (int y = 0; y < frameH; y++) {
                for (int x = 0; x < frameW; x++) {
                    float dx = (x - cx) / rx;
                    float dy = (y - cy) / ry;
                    if (dx * dx + dy * dy <= 1.0f) {
                        outAlpha[static_cast<size_t>(y) * outW + (f * frameW + x)] = 255;
                    }
                }
            }
        }
    }
}

bool Boss::LoadPngAlpha(const wchar_t* path, std::vector<unsigned char>& outAlpha, int& outW, int& outH) {
    (void)path;
    (void)outAlpha;
    (void)outW;
    (void)outH;
    return false;
}

Boss::Boss() {
    leftTextureHandle_ = 0;
    rightTextureHandle_ = 0;
    leftAttackTextureHandle_ = 0;
    rightAttackTextureHandle_ = 0;
    leftSlashSheetHandle_ = 0;
    rightSlashSheetHandle_ = 0;
    leftSlashTextureHandle_ = 0;
    rightSlashTextureHandle_ = 0;
    deadTextureHandle_ = 0;
    stepSeHandle_ = -1;
    stepPlayHandle_ = -1;
    damageSeHandle_ = -1;
    damagePlayHandle_ = -1;
    attackSeHandle_ = -1;
    attackPlayHandle_ = -1;
    slashSeHandle_ = -1;
    slashPlayHandle_ = -1;
    isPrewarmed_ = false;
    weakPointTimer_ = 0;
    meleeCooldown_ = 0;
    slashCount_ = 0;
    slashBurstCooldown_ = 0;
}

void Boss::StopStepSe() {
    if (stepPlayHandle_ != -1) {
        Novice::StopAudio(stepPlayHandle_);
        stepPlayHandle_ = -1;
    }
}

void Boss::Initialize(float playerY, int playerHeight) {
    StopStepSe();

    if (leftTextureHandle_ == 0) {
        leftTextureHandle_ = Novice::LoadTexture("./Resources/images/BossMoveLeft.png");
        rightTextureHandle_ = Novice::LoadTexture("./Resources/images/BossMoveRight.png");
        leftAttackTextureHandle_ = Novice::LoadTexture("./Resources/images/BossattackLeft.png");
        rightAttackTextureHandle_ = Novice::LoadTexture("./Resources/images/BossattackRight.png");
        leftSlashSheetHandle_ = Novice::LoadTexture("./Resources/images/BossSlashLeft.png");
        rightSlashSheetHandle_ = Novice::LoadTexture("./Resources/images/BossSlashRight.png");
        leftSlashTextureHandle_ = Novice::LoadTexture("./Resources/images/slashLeft.png");
        rightSlashTextureHandle_ = Novice::LoadTexture("./Resources/images/slashRight.png");
        deadTextureHandle_ = Novice::LoadTexture("./Resources/images/BossDead.png");
        stepSeHandle_ = Novice::LoadAudio("./Resources/sounds/BossFootMark.mp3");
        damageSeHandle_ = Novice::LoadAudio("./Resources/sounds/BossDamage.mp3");
        attackSeHandle_ = Novice::LoadAudio("./Resources/sounds/BossAttack2.mp3");
        slashSeHandle_ = Novice::LoadAudio("./Resources/sounds/BossSlashCharge.mp3");

        BuildFallbackSilhouette(leftMoveAlpha_, leftMoveSheetW_, leftMoveSheetH_, kWidth_, kHeight_, kWalkFrameCount_);
        BuildFallbackSilhouette(rightMoveAlpha_, rightMoveSheetW_, rightMoveSheetH_, kWidth_, kHeight_, kWalkFrameCount_);
        BuildFallbackSilhouette(playerMoveAlpha_, playerMoveSheetW_, playerMoveSheetH_, 64, 64, 4);
        BuildFallbackSilhouette(playerCatchAlpha_, playerCatchSheetW_, playerCatchSheetH_, 64, 64, 1);
    }

    hp_ = kMaxHp_;
    isDead_ = false;
    isDeadFinished_ = false;
    deadFrame_ = 0;
    deadTimer_ = 0;

    x_ = 1500.0f;
    y_ = (playerY + playerHeight) - kHeight_;

    animationFrame_ = 0;
    animationTimer_ = 0;
    isLeft_ = true;
    hitTimer_ = 0;
    isAttacking_ = false;
    attackFrame_ = 0;
    attackTimer_ = 0;
    attackCooldown_ = 0;
    meleeCooldown_ = 0;
    slashCount_ = 0;
    slashBurstCooldown_ = 0;

    attackPattern_ = 0;
    isSlashActive_ = false;
    isPrewarmed_ = false;
    weakPointTimer_ = 0;
}

bool Boss::IsBodyPointHit(float worldX, float worldY) const {
    if (isDead_) {
        return false;
    }

    const std::vector<unsigned char>& bossAlpha = isLeft_ ? leftMoveAlpha_ : rightMoveAlpha_;
    int bSheetW = isLeft_ ? leftMoveSheetW_ : rightMoveSheetW_;
    int bSheetH = isLeft_ ? leftMoveSheetH_ : rightMoveSheetH_;
    if (bossAlpha.empty()) {
        return false;
    }

    int localX = static_cast<int>(worldX - x_);
    int localY = static_cast<int>(worldY - y_);
    if (localX < 0 || localX >= kWidth_ || localY < 0 || localY >= kHeight_) {
        return false;
    }

    int px = animationFrame_ * kWidth_ + localX;
    int py = localY;
    if (px < 0 || px >= bSheetW || py < 0 || py >= bSheetH) {
        return false;
    }

    return bossAlpha[static_cast<size_t>(py) * bSheetW + px] >= 32;
}

bool Boss::CheckBodyPixelOverlap(
    const std::vector<unsigned char>& otherAlpha, int otherSheetW, int otherSheetH,
    int otherSrcX, int otherSrcY, int otherW, int otherH,
    float otherX, float otherY, bool otherFlipX
) const {
    if (isDead_ || otherAlpha.empty()) {
        return false;
    }

    const std::vector<unsigned char>& bossAlpha = isLeft_ ? leftMoveAlpha_ : rightMoveAlpha_;
    int bSheetW = isLeft_ ? leftMoveSheetW_ : rightMoveSheetW_;
    int bSheetH = isLeft_ ? leftMoveSheetH_ : rightMoveSheetH_;
    if (bossAlpha.empty()) {
        return false;
    }

    int bSrcX = animationFrame_ * kWidth_;

    int left = static_cast<int>((std::max)(x_, otherX));
    int right = static_cast<int>((std::min)(x_ + kWidth_, otherX + otherW));
    int top = static_cast<int>((std::max)(y_, otherY));
    int bottom = static_cast<int>((std::min)(y_ + kHeight_, otherY + otherH));

    if (left >= right || top >= bottom) {
        return false;
    }

    for (int wy = top; wy < bottom; wy++) {
        int bLocalY = wy - static_cast<int>(y_);
        int oLocalY = wy - static_cast<int>(otherY);
        if (bLocalY < 0 || bLocalY >= kHeight_ || oLocalY < 0 || oLocalY >= otherH) continue;

        int oPy = otherSrcY + oLocalY;
        if (bLocalY >= bSheetH || oPy < 0 || oPy >= otherSheetH) continue;

        for (int wx = left; wx < right; wx++) {
            int bLocalX = wx - static_cast<int>(x_);
            int oLocalX = wx - static_cast<int>(otherX);
            if (bLocalX < 0 || bLocalX >= kWidth_ || oLocalX < 0 || oLocalX >= otherW) continue;

            if (otherFlipX) {
                oLocalX = (otherW - 1) - oLocalX;
            }

            int bPx = bSrcX + bLocalX;
            int oPx = otherSrcX + oLocalX;
            if (bPx < 0 || bPx >= bSheetW || oPx < 0 || oPx >= otherSheetW) continue;

            if (bossAlpha[static_cast<size_t>(bLocalY) * bSheetW + bPx] >= 32 &&
                otherAlpha[static_cast<size_t>(oPy) * otherSheetW + oPx] >= 32) {
                return true;
            }
        }
    }
    return false;
}

void Boss::Update(float playerX, int playerWidth, float playerY, int playerHeight, bool playerHooked) {
    if (isDead_) {
        StopStepSe();
        deadTimer_++;
        if (deadTimer_ >= kDeadFrameTime_) {
            deadTimer_ = 0;
            if (deadFrame_ < kDeadFrameCount_ - 1) {
                deadFrame_++;
            }
            else {
                isDeadFinished_ = true;
            }
        }
        return;
    }

    float bossCenterX = x_ + kWidth_ * 0.5f;
    float playerCenterX = playerX + playerWidth * 0.5f;
    bool playerFlipX = (playerCenterX > bossCenterX);

    if (playerHooked) {
        Update(playerX, playerWidth, playerY, playerHeight, playerHooked,
            playerCatchAlpha_, playerCatchSheetW_, playerCatchSheetH_, 0, 0, playerFlipX);
    }
    else {
        Update(playerX, playerWidth, playerY, playerHeight, playerHooked,
            playerMoveAlpha_, playerMoveSheetW_, playerMoveSheetH_, 0, 0, playerFlipX);
    }
}

void Boss::Update(
    float playerX, int playerWidth, float playerY, int playerHeight, bool playerHooked,
    const std::vector<unsigned char>& playerAlpha, int playerSheetW, int playerSheetH,
    int playerSrcX, int playerSrcY, bool playerFlipX
) {
    if (isDead_) {
        StopStepSe();
        deadTimer_++;
        if (deadTimer_ >= kDeadFrameTime_) {
            deadTimer_ = 0;
            if (deadFrame_ < kDeadFrameCount_ - 1) {
                deadFrame_++;
            }
            else {
                isDeadFinished_ = true;
            }
        }
        return;
    }

    if (hitTimer_ > 0) {
        hitTimer_--;
    }

    if (weakPointTimer_ > 0) {
        weakPointTimer_--;
    }

    if (meleeCooldown_ > 0) {
        meleeCooldown_--;
    }

    if (slashBurstCooldown_ > 0) {
        slashBurstCooldown_--;
    }

    float bossCenterX = x_ + kWidth_ * 0.5f;
    float playerCenterX = playerX + playerWidth * 0.5f;
    float diffX = playerCenterX - bossCenterX;

    if (isSlashActive_) {
        slashX_ += slashVx_;
        slashY_ += slashVy_;

        if (slashX_ < -kSlashSize_ || slashX_ > kMapWidth * kTileSize + kSlashSize_ ||
            slashY_ < -kSlashSize_ || slashY_ > kMapHeight * kTileSize + kSlashSize_) {
            isSlashActive_ = false;
        }
    }

    if (isAttacking_) {
        StopStepSe();
        int frameTime = (attackPattern_ == 1) ? kAttackFrameTime_ : kSlashFrameTime_;
        int frameCount = (attackPattern_ == 1) ? kAttackFrameCount_ : kSlashFrameCount_;

        attackTimer_++;
        if (attackTimer_ >= frameTime) {
            attackTimer_ = 0;
            attackFrame_++;

            if (attackPattern_ == 1 && attackFrame_ == kAttackHitStartFrame_) {
                if (attackSeHandle_ != -1) {
                    if (attackPlayHandle_ != -1 && Novice::IsPlayingAudio(attackPlayHandle_)) {
                        Novice::StopAudio(attackPlayHandle_);
                    }
                    attackPlayHandle_ = Novice::PlayAudio(attackSeHandle_, false, 0.8f);
                }
            }

            if (attackPattern_ == 1 && attackFrame_ == 4) {
                weakPointTimer_ = kWeakPointDuration_;
            }

            if (attackPattern_ == 2 && attackFrame_ == kSlashReleaseFrame_) {
                slashX_ = attackDrawX_ + (isLeft_ ? kSlashFrameWidth_ - kSlashSpawnX_ : kSlashSpawnX_);
                slashY_ = y_ + kHeight_ - kSlashFrameHeight_ + kSlashSpawnY_;

                float toPlayerX = (playerX + playerWidth * 0.5f) - slashX_;
                float toPlayerY = (playerY + playerHeight * 0.5f) - slashY_;
                slashAngle_ = std::atan2(toPlayerY, toPlayerX);
                slashVx_ = std::cos(slashAngle_) * kSlashSpeed_;
                slashVy_ = std::sin(slashAngle_) * kSlashSpeed_;
                isSlashActive_ = true;

                if (slashSeHandle_ != -1) {
                    if (slashPlayHandle_ != -1 && Novice::IsPlayingAudio(slashPlayHandle_)) {
                        Novice::StopAudio(slashPlayHandle_);
                    }
                    slashPlayHandle_ = Novice::PlayAudio(slashSeHandle_, false, 0.8f);
                }
            }

            if (attackFrame_ >= frameCount) {
                isAttacking_ = false;
                attackFrame_ = 0;

                if (attackPattern_ == 1) {
                    attackCooldown_ = kAttackCooldown_;
                    slashCount_ = 0;
                }
                else {
                    slashCount_++;
                    if (slashCount_ >= kMaxSlashBurst_) {
                        slashCount_ = 0;
                        slashBurstCooldown_ = kSlashBurstCooldown_;
                        attackCooldown_ = 0;
                    }
                    else {
                        attackCooldown_ = kSlashInterval_;
                    }
                }
            }
        }
        return;
    }

    if (attackCooldown_ > 0) {
        attackCooldown_--;
    }

    int nextPattern = 0;
    if (!playerHooked && meleeCooldown_ <= 0 && std::abs(diffX) <= kAttackRange_) {
        nextPattern = 1;
    }
    else if (slashBurstCooldown_ <= 0) {
        nextPattern = 2;
    }

    if (nextPattern != 0 && attackCooldown_ <= 0) {
        StopStepSe();
        attackPattern_ = nextPattern;
        isLeft_ = diffX < 0.0f;
        isAttacking_ = true;
        attackFrame_ = 0;
        attackTimer_ = 0;
        animationFrame_ = 0;
        animationTimer_ = 0;

        if (attackPattern_ == 1) {
            attackDrawX_ = isLeft_ ? x_ - (kAttackFrameWidth_ - kWidth_) : x_;
            meleeCooldown_ = kMeleeCooldown_;
        }
        else {
            attackDrawX_ = x_ - (isLeft_ ? kSlashOffsetLeft_ : kSlashOffsetRight_);
        }
        return;
    }

    bool isMoving = false;

    if (std::abs(diffX) > kStopDistance_) {
        float prevX = x_;
        if (diffX < 0.0f) {
            x_ -= kSpeed_;
            isLeft_ = true;
        }
        else {
            x_ += kSpeed_;
            isLeft_ = false;
        }

        if (CheckBodyPixelOverlap(playerAlpha, playerSheetW, playerSheetH, playerSrcX, playerSrcY, playerWidth, playerHeight, playerX, playerY, playerFlipX)) {
            x_ = prevX;
        }
        else {
            isMoving = true;
        }
    }

    if (isMoving) {
        animationTimer_++;
        if (animationTimer_ >= kAnimationSpeed_) {
            animationTimer_ = 0;
            animationFrame_ = (animationFrame_ + 1) % kWalkFrameCount_;

            if (stepSeHandle_ != -1) {
                StopStepSe();
                stepPlayHandle_ = Novice::PlayAudio(stepSeHandle_, false, 0.8f);
            }
        }
    }
    else {
        animationFrame_ = 0;
        animationTimer_ = 0;
        StopStepSe();
    }
}

void Boss::Draw() {
    if (!isPrewarmed_) {
        int preloadHandles[] = {
            leftAttackTextureHandle_, rightAttackTextureHandle_,
            leftSlashSheetHandle_, rightSlashSheetHandle_,
            leftSlashTextureHandle_, rightSlashTextureHandle_,
            deadTextureHandle_
        };
        for (int h : preloadHandles) {
            if (h != 0) {
                Novice::DrawQuad(
                    0, 0, 1, 0, 0, 1, 1, 1,
                    0, 0, 1, 1,
                    h, 0xFFFFFF01
                );
            }
        }
        isPrewarmed_ = true;
    }

    if (isDead_) {
        int drawW = kDeadFrameWidth_;
        int drawH = kDeadFrameHeight_;
        int drawX = static_cast<int>(x_ + kWidth_ * 0.5f - drawW * 0.5f);
        int drawY = static_cast<int>(y_) + kHeight_ - drawH;

        if (isLeft_) {
            Novice::DrawQuad(
                drawX, drawY,
                drawX + drawW, drawY,
                drawX, drawY + drawH,
                drawX + drawW, drawY + drawH,
                deadFrame_ * kDeadFrameWidth_, 0,
                kDeadFrameWidth_, kDeadFrameHeight_,
                deadTextureHandle_,
                0xFFFFFFFF
            );
        }
        else {
            Novice::DrawQuad(
                drawX + drawW, drawY,
                drawX, drawY,
                drawX + drawW, drawY + drawH,
                drawX, drawY + drawH,
                deadFrame_ * kDeadFrameWidth_, 0,
                kDeadFrameWidth_, kDeadFrameHeight_,
                deadTextureHandle_,
                0xFFFFFFFF
            );
        }
        return;
    }

    if (isSlashActive_) {
        bool toRight = slashVx_ >= 0.0f;
        int slashHandle = toRight ? rightSlashTextureHandle_ : leftSlashTextureHandle_;
        float baseAngle = toRight ? -kSlashBaseAngle_ : -(kPi_ - kSlashBaseAngle_);
        float cosR = std::cos(slashAngle_ - baseAngle);
        float sinR = std::sin(slashAngle_ - baseAngle);
        float half = kSlashSize_ * 0.5f;

        float offsetX[4] = { -half, half, -half, half };
        float offsetY[4] = { -half, -half, half, half };
        int cornerX[4];
        int cornerY[4];
        for (int i = 0; i < 4; i++) {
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

    if (isAttacking_ && attackPattern_ == 2) {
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
    }
    else if (isAttacking_) {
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
    }
    else {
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

    if (IsWeakPointActive()) {
        int wpX = static_cast<int>(GetWeakPointX());
        int wpY = static_cast<int>(GetWeakPointY());
        int wpR = static_cast<int>(kWeakPointRadius_);
        Novice::DrawEllipse(wpX, wpY, wpR + 4, wpR + 4, 0.0f, 0xFF88CC88, kFillModeSolid);
        Novice::DrawEllipse(wpX, wpY, wpR, wpR, 0.0f, 0xFF3399FF, kFillModeSolid);
    }
}

void Boss::OnHitBullet() {
    if (isDead_) {
        return;
    }

    if (damageSeHandle_ != -1) {
        if (damagePlayHandle_ != -1 && Novice::IsPlayingAudio(damagePlayHandle_)) {
            Novice::StopAudio(damagePlayHandle_);
        }
        damagePlayHandle_ = Novice::PlayAudio(damageSeHandle_, false, 0.8f);
    }

    hitTimer_ = 10;
    if (hp_ > 0) {
        hp_ -= 20;
        if (hp_ <= 0) {
            hp_ = 0;
            isDead_ = true;
            StopStepSe();
            deadFrame_ = 0;
            deadTimer_ = 0;
            isAttacking_ = false;
            isSlashActive_ = false;
            weakPointTimer_ = 0;
        }
    }
}

float Boss::GetWeakPointX() const {
    float ratioX = isLeft_ ? 0.42f : 0.58f;
    return x_ + kWidth_ * ratioX;
}

float Boss::GetWeakPointY() const {
    return y_ + kHeight_ * 0.22f;
}

bool Boss::IsWeakPointHit(float worldX, float worldY) const {
    if (!IsWeakPointActive()) {
        return false;
    }
    float dx = worldX - GetWeakPointX();
    float dy = worldY - GetWeakPointY();
    return (dx * dx + dy * dy) <= (kWeakPointRadius_ * kWeakPointRadius_);
}