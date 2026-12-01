#include "Boss.h"
#include <Novice.h>
#include <Windows.h>
#include <gdiplus.h>
#include <algorithm>
#include <cmath>
#include "Map.h"

#pragma comment(lib, "gdiplus.lib")

namespace {
    void EnsureGdiplusInitialized() {
        static bool initialized = false;
        if (!initialized) {
            Gdiplus::GdiplusStartupInput input;
            ULONG_PTR token = 0;
            Gdiplus::GdiplusStartup(&token, &input, nullptr);
            initialized = true;
        }
    }

    // PNGが読めなかった場合のフォールバック（見た目サイズに合わせたシルエット配列を生成し貫通を防ぐ）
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
    EnsureGdiplusInitialized();
    Gdiplus::Bitmap bmp(path);
    if (bmp.GetLastStatus() != Gdiplus::Ok) {
        return false;
    }
    outW = static_cast<int>(bmp.GetWidth());
    outH = static_cast<int>(bmp.GetHeight());
    outAlpha.resize(static_cast<size_t>(outW) * static_cast<size_t>(outH));

    Gdiplus::Rect rect(0, 0, outW, outH);
    Gdiplus::BitmapData data;
    if (bmp.LockBits(&rect, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &data) != Gdiplus::Ok) {
        return false;
    }

    const unsigned char* base = static_cast<const unsigned char*>(data.Scan0);
    for (int y = 0; y < outH; y++) {
        const unsigned char* row = base + y * data.Stride;
        for (int x = 0; x < outW; x++) {
            outAlpha[static_cast<size_t>(y) * outW + x] = row[x * 4 + 3];
        }
    }
    bmp.UnlockBits(&data);
    return true;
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
    stepSeHandle_ = -1;
    isPrewarmed_ = false;
}

void Boss::Initialize(float playerY, int playerHeight) {
    if (leftTextureHandle_ == 0) {
        leftTextureHandle_ = Novice::LoadTexture("./Resources/images/BossMoveLeft.png");
        rightTextureHandle_ = Novice::LoadTexture("./Resources/images/BossMoveRight.png");
        leftAttackTextureHandle_ = Novice::LoadTexture("./Resources/images/BossattackLeft.png");
        rightAttackTextureHandle_ = Novice::LoadTexture("./Resources/images/BossattackRight.png");
        leftSlashSheetHandle_ = Novice::LoadTexture("./Resources/images/BossSlashLeft.png");
        rightSlashSheetHandle_ = Novice::LoadTexture("./Resources/images/BossSlashRight.png");
        leftSlashTextureHandle_ = Novice::LoadTexture("./Resources/images/slashLeft.png");
        rightSlashTextureHandle_ = Novice::LoadTexture("./Resources/images/slashRight.png");
        stepSeHandle_ = Novice::LoadAudio("./Resources/sounds/BossFootMark.mp3");

        // ボス本体・プレイヤー画像のピクセル不透明度を読み込み（失敗時はシルエット自動生成で貫通防止）
        if (!LoadPngAlpha(L"./Resources/images/BossMoveLeft.png", leftMoveAlpha_, leftMoveSheetW_, leftMoveSheetH_)) {
            BuildFallbackSilhouette(leftMoveAlpha_, leftMoveSheetW_, leftMoveSheetH_, kWidth_, kHeight_, kWalkFrameCount_);
        }
        if (!LoadPngAlpha(L"./Resources/images/BossMoveRight.png", rightMoveAlpha_, rightMoveSheetW_, rightMoveSheetH_)) {
            BuildFallbackSilhouette(rightMoveAlpha_, rightMoveSheetW_, rightMoveSheetH_, kWidth_, kHeight_, kWalkFrameCount_);
        }
        if (!LoadPngAlpha(L"./Resources/images/playermove.png", playerMoveAlpha_, playerMoveSheetW_, playerMoveSheetH_)) {
            BuildFallbackSilhouette(playerMoveAlpha_, playerMoveSheetW_, playerMoveSheetH_, 64, 64, 4);
        }
        if (!LoadPngAlpha(L"./Resources/images/playerCatch.png", playerCatchAlpha_, playerCatchSheetW_, playerCatchSheetH_)) {
            BuildFallbackSilhouette(playerCatchAlpha_, playerCatchSheetW_, playerCatchSheetH_, 64, 64, 1);
        }
    }

    hp_ = kMaxHp_;
    stepPlayHandle_ = -1;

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

    attackPattern_ = 0;
    isSlashActive_ = false;
    isPrewarmed_ = false;
}

bool Boss::IsBodyPointHit(float worldX, float worldY) const {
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
    if (otherAlpha.empty()) {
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
    if (hitTimer_ > 0) {
        hitTimer_--;
    }

    float bossCenterX = x_ + kWidth_ * 0.5f;
    float playerCenterX = playerX + playerWidth * 0.5f;
    float diffX = playerCenterX - bossCenterX;

    if (isSlashActive_)
    {
        slashX_ += slashVx_;
        slashY_ += slashVy_;

        if (slashX_ < -kSlashSize_ || slashX_ > kMapWidth * kTileSize + kSlashSize_ ||
            slashY_ < -kSlashSize_ || slashY_ > kMapHeight * kTileSize + kSlashSize_)
        {
            isSlashActive_ = false;
        }
    }

    if (isAttacking_)
    {
        int frameTime = (attackPattern_ == 1) ? kAttackFrameTime_ : kSlashFrameTime_;
        int frameCount = (attackPattern_ == 1) ? kAttackFrameCount_ : kSlashFrameCount_;

        attackTimer_++;
        if (attackTimer_ >= frameTime)
        {
            attackTimer_ = 0;
            attackFrame_++;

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

    int nextPattern = 0;
    if (playerHooked)
    {
        nextPattern = 2;
    }
    else if (std::abs(diffX) <= kAttackRange_)
    {
        nextPattern = 1;
    }

    if (nextPattern != 0 && attackCooldown_ <= 0)
    {
        attackPattern_ = nextPattern;
        isLeft_ = diffX < 0.0f;
        isAttacking_ = true;
        attackFrame_ = 0;
        attackTimer_ = 0;
        animationFrame_ = 0;
        animationTimer_ = 0;

        if (attackPattern_ == 1)
        {
            attackDrawX_ = isLeft_ ? x_ - (kAttackFrameWidth_ - kWidth_) : x_;
        }
        else
        {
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

        // ボスが歩いてプレイヤー画像ピクセルに触れる場合は進まず手前で止まる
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
    if (!isPrewarmed_) {
        int preloadHandles[] = {
            leftAttackTextureHandle_, rightAttackTextureHandle_,
            leftSlashSheetHandle_, rightSlashSheetHandle_,
            leftSlashTextureHandle_, rightSlashTextureHandle_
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

    if (isSlashActive_)
    {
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
    if (hp_ > 0) {
        hp_--;
    }
}