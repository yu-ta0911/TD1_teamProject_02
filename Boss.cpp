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

void Boss::Initialize(float playerY, int playerHeight) {
    leftTextureHandle_ = Novice::LoadTexture("./Resources/images/BossMoveLeft.png");
    rightTextureHandle_ = Novice::LoadTexture("./Resources/images/BossMoveRight.png");

    // 足音SEの読み込み
    stepSeHandle_ = Novice::LoadAudio("./Resources/sounds/BossFootMark.mp3");
    stepPlayHandle_ = -1;

    x_ = 1500.0f;
    y_ = (playerY + playerHeight) - kHeight_;

    animationFrame_ = 0;
    animationTimer_ = 0;
    isLeft_ = true;
    hitTimer_ = 0;
}

void Boss::Update(float playerX, int playerWidth) {
    if (hitTimer_ > 0) {
        hitTimer_--;
    }

    // 弱点タイマーのカウントダウン
    if (weakPointTimer_ > 0) {
        weakPointTimer_--;
    }

    // 近接攻撃（弱点露出攻撃）の10秒クールタイムカウントダウン
    if (meleeCooldown_ > 0) {
        meleeCooldown_--;
    }

    // スラッシュ2回後のクールダウンカウントダウン
    if (slashBurstCooldown_ > 0) {
        slashBurstCooldown_--;
    }

    float bossCenterX = x_ + kWidth_ * 0.5f;
    float playerCenterX = playerX + playerWidth * 0.5f;
    float diffX = playerCenterX - bossCenterX;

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
    int handle = isLeft_ ? leftTextureHandle_ : rightTextureHandle_;
    unsigned int color = (hitTimer_ > 0) ? 0xFF4444FF : 0xFFFFFFFF;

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

    // 弱点のピンク円を最前面に描画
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

    hitTimer_ = 10;
}