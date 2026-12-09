#include "Boss.h"
#include <Novice.h>
#include <Windows.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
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

    bool GetPngDimensions(const char* relPath, int& outW, int& outH) {
        std::ifstream file(relPath, std::ios::binary);
        if (!file) {
            char exePath[MAX_PATH] = {};
            GetModuleFileNameA(nullptr, exePath, MAX_PATH);
            std::string dir(exePath);
            size_t pos = dir.find_last_of("\\/");
            if (pos != std::string::npos) {
                dir = dir.substr(0, pos + 1);
                file.open(dir + relPath, std::ios::binary);
            }
        }
        if (!file) return false;

        unsigned char header[24] = {};
        file.read(reinterpret_cast<char*>(header), 24);
        if (file.gcount() != 24) return false;

        outW = (header[16] << 24) | (header[17] << 16) | (header[18] << 8) | header[19];
        outH = (header[20] << 24) | (header[21] << 16) | (header[22] << 8) | header[23];
        return (outW > 0 && outH > 0);
    }

    int LoadTextureWithFallback(const char* primaryPath, const char* fallbackPath, int& outW, int& outH, int frameCount) {
        int texW = 0, texH = 0;
        if (GetPngDimensions(primaryPath, texW, texH)) {
            outW = texW / frameCount;
            outH = texH;
            return Novice::LoadTexture(primaryPath);
        }
        if (fallbackPath != nullptr && GetPngDimensions(fallbackPath, texW, texH)) {
            outW = texW / frameCount;
            outH = texH;
            return Novice::LoadTexture(fallbackPath);
        }
        return Novice::LoadTexture(primaryPath);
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
    secondLeftTextureHandle_ = 0;
    secondRightTextureHandle_ = 0;
    secondLeftFrameW_ = kWidth_;
    secondLeftFrameH_ = kHeight_;
    secondRightFrameW_ = kWidth_;
    secondRightFrameH_ = kHeight_;
    secondLeftAttackTextureHandle_ = 0;
    secondRightAttackTextureHandle_ = 0;
    secondLeftAttackFrameW_ = 380;
    secondLeftAttackFrameH_ = kHeight_;
    secondRightAttackFrameW_ = 380;
    secondRightAttackFrameH_ = kHeight_;
    secondLeftSlashTextureHandle_ = 0;
    secondRightSlashTextureHandle_ = 0;
    secondLeftSlashFrameW_ = 380;
    secondLeftSlashFrameH_ = kHeight_;
    secondRightSlashFrameW_ = 380;
    secondRightSlashFrameH_ = kHeight_;
    leftStompTextureHandle_ = 0;
    rightStompTextureHandle_ = 0;
    leftStompFrameW_ = kWidth_;
    leftStompFrameH_ = kHeight_;
    rightStompFrameW_ = kWidth_;
    rightStompFrameH_ = kHeight_;
    leftAttackTextureHandle_ = 0;
    rightAttackTextureHandle_ = 0;
    leftSlashSheetHandle_ = 0;
    rightSlashSheetHandle_ = 0;
    leftSlashTextureHandle_ = 0;
    rightSlashTextureHandle_ = 0;
    deadTextureHandle_ = 0;
    secondLeftDeadTextureHandle_ = 0;
    secondRightDeadTextureHandle_ = 0;
    secondLeftDeadFrameW_ = kWidth_;
    secondLeftDeadFrameH_ = kHeight_;
    secondRightDeadFrameW_ = kWidth_;
    secondRightDeadFrameH_ = kHeight_;
    stepSeHandle_ = -1;
    secondStepSeHandle_ = -1;
    stepPlayHandle_ = -1;
    damageSeHandle_ = -1;
    damagePlayHandle_ = -1;
    attackSeHandle_ = -1;
    attackPlayHandle_ = -1;
    secondAttackSeHandle_ = -1;
    secondAttackPlayHandle_ = -1;
    slashSeHandle_ = -1;
    slashPlayHandle_ = -1;
    slashShotSeHandle_ = -1;
    slashShotPlayHandle_ = -1;
    phase2BgmHandle_ = -1;
    phase2BgmPlayHandle_ = -1;
    gameOverBgmHandle_ = -1;
    gameOverBgmPlayHandle_ = -1;
    isPrewarmed_ = false;
    weakPointTimer_ = 0;
    orbTakenCountInWeakPoint_ = 0;
    meleeCooldown_ = 0;
    slashCount_ = 0;
    slashBurstCooldown_ = 0;
    phase_ = 1;
    isTransforming_ = false;
    justEnteredPhase2_ = false;
    isDeathOverlay_ = false;
    deathOverlayCenterX_ = 0.0f;
    deathOverlayIsLeft_ = true;
    phase2NextIsSlash_ = false;
    isStomped_ = false;
    stompFrame_ = 0;
    stompTimer_ = 0;
    stompHoldTimer_ = 0;
    stompCooldown_ = 0;
    stompBouncePending_ = false;
    prevPlayerBottom_ = 0.0f;
    hasPrevPlayerBottom_ = false;
    lungeVx_ = 0.0f;
}

void Boss::StopStepSe() {
    if (stepPlayHandle_ != -1) {
        Novice::StopAudio(stepPlayHandle_);
        stepPlayHandle_ = -1;
    }
}

void Boss::StopPhase2Bgm() {
    if (phase2BgmPlayHandle_ != -1) {
        Novice::StopAudio(phase2BgmPlayHandle_);
        phase2BgmPlayHandle_ = -1;
    }
}

void Boss::StopGameOverBgm() {
    if (gameOverBgmPlayHandle_ != -1) {
        Novice::StopAudio(gameOverBgmPlayHandle_);
        gameOverBgmPlayHandle_ = -1;
    }
}

void Boss::StopAllAudio() {
    StopStepSe();
    StopPhase2Bgm();
    StopGameOverBgm();
    if (slashPlayHandle_ != -1) {
        Novice::StopAudio(slashPlayHandle_);
        slashPlayHandle_ = -1;
    }
    if (slashShotPlayHandle_ != -1) {
        Novice::StopAudio(slashShotPlayHandle_);
        slashShotPlayHandle_ = -1;
    }
}

void Boss::OnPlayerDead() {
    StopStepSe();
    StopPhase2Bgm();

    if (gameOverBgmHandle_ != -1) {
        if (gameOverBgmPlayHandle_ == -1 || !Novice::IsPlayingAudio(gameOverBgmPlayHandle_)) {
            gameOverBgmPlayHandle_ = Novice::PlayAudio(gameOverBgmHandle_, true, 0.7f);
        }
    }
}

void Boss::Initialize(float playerY, int playerHeight) {
    StopAllAudio();

    if (leftTextureHandle_ == 0) {
        leftTextureHandle_ = Novice::LoadTexture("./Resources/images/BossMoveLeft.png");
        rightTextureHandle_ = Novice::LoadTexture("./Resources/images/BossMoveRight.png");
        secondLeftTextureHandle_ = Novice::LoadTexture("./Resources/images/BossSecondMoveLeft.png");
        secondRightTextureHandle_ = Novice::LoadTexture("./Resources/images/BossSecondMoveRight.png");

        // 第二形態突進シート（画像のキャラ向きと末尾スペースに合わせて読み込み）
        secondLeftAttackTextureHandle_ = Novice::LoadTexture("./Resources/images/BossSecondAttackRight.png");
        secondRightAttackTextureHandle_ = Novice::LoadTexture("./Resources/images/BossSecondAttackLeft .png");

        // 第二形態斬撃シート（画像のキャラ向きに合わせて読み込み）
        secondLeftSlashTextureHandle_ = Novice::LoadTexture("./Resources/images/BossSecondSlashRight.png");
        secondRightSlashTextureHandle_ = Novice::LoadTexture("./Resources/images/BossSecondSlashLeft.png");

        // 頭踏みアニメーション（_2付き・スペースあり・なし全対応）
        const char* leftStompCandidates[] = {
            "./Resources/images/BossLeftStanp   _2.png",
            "./Resources/images/BossLeftStanp_2.png",
            "./Resources/images/BossLeftStanp   .png",
            "./Resources/images/BossLeftStanp .png",
            "./Resources/images/BossLeftStanp.png"
        };
        for (const char* path : leftStompCandidates) {
            int texW = 0, texH = 0;
            if (GetPngDimensions(path, texW, texH)) {
                leftStompFrameW_ = texW / kStompFrameCount_;
                leftStompFrameH_ = texH;
                leftStompTextureHandle_ = Novice::LoadTexture(path);
                break;
            }
        }
        if (leftStompTextureHandle_ == 0) {
            leftStompTextureHandle_ = Novice::LoadTexture("./Resources/images/BossLeftStanp   _2.png");
        }

        const char* rightStompCandidates[] = {
            "./Resources/images/BossRightStanp   _2.png",
            "./Resources/images/BossRightStanp_2.png",
            "./Resources/images/BossRightStanp   .png",
            "./Resources/images/BossRightStanp .png",
            "./Resources/images/BossRightStanp.png"
        };
        for (const char* path : rightStompCandidates) {
            int texW = 0, texH = 0;
            if (GetPngDimensions(path, texW, texH)) {
                rightStompFrameW_ = texW / kStompFrameCount_;
                rightStompFrameH_ = texH;
                rightStompTextureHandle_ = Novice::LoadTexture(path);
                break;
            }
        }
        if (rightStompTextureHandle_ == 0) {
            rightStompTextureHandle_ = Novice::LoadTexture("./Resources/images/BossRightStanp   _2.png");
        }

        leftAttackTextureHandle_ = Novice::LoadTexture("./Resources/images/BossattackLeft.png");
        rightAttackTextureHandle_ = Novice::LoadTexture("./Resources/images/BossattackRight.png");
        leftSlashSheetHandle_ = Novice::LoadTexture("./Resources/images/BossSlashLeft.png");
        rightSlashSheetHandle_ = Novice::LoadTexture("./Resources/images/BossSlashRight.png");
        leftSlashTextureHandle_ = Novice::LoadTexture("./Resources/images/slashLeft.png");
        rightSlashTextureHandle_ = Novice::LoadTexture("./Resources/images/slashRight.png");
        deadTextureHandle_ = Novice::LoadTexture("./Resources/images/BossDead.png");
        // 第二形態・死亡アニメーション（9コマ）
        secondLeftDeadTextureHandle_ = Novice::LoadTexture("./Resources/images/BossSecondDeadLeft.png");
        secondRightDeadTextureHandle_ = Novice::LoadTexture("./Resources/images/BossSecondDeadRight.png");

        stepSeHandle_ = Novice::LoadAudio("./Resources/sounds/BossFootMark.mp3");
        secondStepSeHandle_ = Novice::LoadAudio("./Resources/sounds/LastBossFootMark.mp3");
        damageSeHandle_ = Novice::LoadAudio("./Resources/sounds/BossDamage.mp3");
        attackSeHandle_ = Novice::LoadAudio("./Resources/sounds/BossAttack2.mp3");
        secondAttackSeHandle_ = Novice::LoadAudio("./Resources/sounds/LastBossAttack.mp3");
        slashSeHandle_ = Novice::LoadAudio("./Resources/sounds/BossSlashCharge.mp3");
        slashShotSeHandle_ = Novice::LoadAudio("./Resources/sounds/BossAttack2.mp3");
        phase2BgmHandle_ = Novice::LoadAudio("./Resources/sounds/LastBossBattle.mp3");
        gameOverBgmHandle_ = Novice::LoadAudio("./Resources/sounds/gameOver.mp3");

        int texW = 0, texH = 0;
        if (GetPngDimensions("./Resources/images/BossSecondMoveLeft.png", texW, texH)) {
            secondLeftFrameW_ = texW / kWalkFrameCount_;
            secondLeftFrameH_ = texH;
        }
        if (GetPngDimensions("./Resources/images/BossSecondMoveRight.png", texW, texH)) {
            secondRightFrameW_ = texW / kWalkFrameCount_;
            secondRightFrameH_ = texH;
        }
        if (GetPngDimensions("./Resources/images/BossSecondAttackRight.png", texW, texH)) {
            secondLeftAttackFrameW_ = texW / kSecondAttackFrameCount_;
            secondLeftAttackFrameH_ = texH;
        }
        if (GetPngDimensions("./Resources/images/BossSecondAttackLeft .png", texW, texH)) {
            secondRightAttackFrameW_ = texW / kSecondAttackFrameCount_;
            secondRightAttackFrameH_ = texH;
        }
        if (GetPngDimensions("./Resources/images/BossSecondSlashRight.png", texW, texH)) {
            secondLeftSlashFrameW_ = texW / kSecondSlashFrameCount_;
            secondLeftSlashFrameH_ = texH;
        }
        if (GetPngDimensions("./Resources/images/BossSecondSlashLeft.png", texW, texH)) {
            secondRightSlashFrameW_ = texW / kSecondSlashFrameCount_;
            secondRightSlashFrameH_ = texH;
        }
        // 第二形態・死亡アニメーションの1コマの大きさ（画像の横幅 ÷ 9コマ）
        if (GetPngDimensions("./Resources/images/BossSecondDeadLeft.png", texW, texH)) {
            secondLeftDeadFrameW_ = texW / kSecondDeadFrameCount_;
            secondLeftDeadFrameH_ = texH;
        }
        if (GetPngDimensions("./Resources/images/BossSecondDeadRight.png", texW, texH)) {
            secondRightDeadFrameW_ = texW / kSecondDeadFrameCount_;
            secondRightDeadFrameH_ = texH;
        }

        BuildFallbackSilhouette(leftMoveAlpha_, leftMoveSheetW_, leftMoveSheetH_, kWidth_, kHeight_, kWalkFrameCount_);
        BuildFallbackSilhouette(rightMoveAlpha_, rightMoveSheetW_, rightMoveSheetH_, kWidth_, kHeight_, kWalkFrameCount_);
        BuildFallbackSilhouette(playerMoveAlpha_, playerMoveSheetW_, playerMoveSheetH_, 64, 64, 4);
        BuildFallbackSilhouette(playerCatchAlpha_, playerCatchSheetW_, playerCatchSheetH_, 64, 64, 1);
    }

    // 第一形態から開始
    phase_ = 1;
    isTransforming_ = false;
    justEnteredPhase2_ = false;
    phase2NextIsSlash_ = false;
    hp_ = kMaxHp_;
    isDead_ = false;
    isDeadFinished_ = false;
    deadFrame_ = 0;
    deadTimer_ = 0;
    isDeathOverlay_ = false;
    deathOverlayCenterX_ = 0.0f;
    deathOverlayIsLeft_ = true;

    isStomped_ = false;
    stompFrame_ = 0;
    stompTimer_ = 0;
    stompHoldTimer_ = 0;
    stompCooldown_ = 0;
    stompBouncePending_ = false;
    prevPlayerBottom_ = playerY + playerHeight;
    hasPrevPlayerBottom_ = false;

    x_ = 1500.0f;
    y_ = (playerY + playerHeight) - kHeight_;

    lungeVx_ = 0.0f;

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
    orbTakenCountInWeakPoint_ = 0;
}

float Boss::GetAttackHitLeft() const {
    if (attackPattern_ == 3) {
        int frameW = isLeft_ ? secondLeftAttackFrameW_ : secondRightAttackFrameW_;
        float drawX = x_ + kWidth_ * 0.5f - frameW * 0.5f;
        return isLeft_ ? drawX : (drawX + frameW * 0.45f);
    }
    if (attackPattern_ == 4) {
        int frameW = isLeft_ ? secondLeftSlashFrameW_ : secondRightSlashFrameW_;
        float drawX = x_ + kWidth_ * 0.5f - frameW * 0.5f;
        return isLeft_ ? drawX : (drawX + frameW * 0.65f);
    }
    return attackDrawX_ + (isLeft_ ? kAttackFrameWidth_ - kAttackHitRight_ : kAttackHitLeft_);
}

float Boss::GetAttackHitRight() const {
    if (attackPattern_ == 3) {
        int frameW = isLeft_ ? secondLeftAttackFrameW_ : secondRightAttackFrameW_;
        float drawX = x_ + kWidth_ * 0.5f - frameW * 0.5f;
        return isLeft_ ? (drawX + frameW * 0.55f) : (drawX + frameW);
    }
    if (attackPattern_ == 4) {
        int frameW = isLeft_ ? secondLeftSlashFrameW_ : secondRightSlashFrameW_;
        float drawX = x_ + kWidth_ * 0.5f - frameW * 0.5f;
        return isLeft_ ? (drawX + frameW * 0.35f) : (drawX + frameW);
    }
    return attackDrawX_ + (isLeft_ ? kAttackFrameWidth_ - kAttackHitLeft_ : kAttackHitRight_);
}

float Boss::GetAttackHitTop() const {
    if (attackPattern_ == 3) {
        int frameH = isLeft_ ? secondLeftAttackFrameH_ : secondRightAttackFrameH_;
        float drawY = y_ + kHeight_ - frameH;
        return drawY + frameH * 0.15f;
    }
    if (attackPattern_ == 4) {
        int frameH = isLeft_ ? secondLeftSlashFrameH_ : secondRightSlashFrameH_;
        float drawY = y_ + kHeight_ - frameH;
        return drawY + frameH * 0.05f;
    }
    return y_ + kHeight_ - kAttackFrameHeight_ + kAttackHitTop_;
}

float Boss::GetAttackHitBottom() const {
    if (attackPattern_ == 3) {
        int frameH = isLeft_ ? secondLeftAttackFrameH_ : secondRightAttackFrameH_;
        float drawY = y_ + kHeight_ - frameH;
        return drawY + frameH * 0.90f;
    }
    if (attackPattern_ == 4) {
        int frameH = isLeft_ ? secondLeftSlashFrameH_ : secondRightSlashFrameH_;
        float drawY = y_ + kHeight_ - frameH;
        return drawY + frameH * 0.95f;
    }
    return y_ + kHeight_ - kAttackFrameHeight_ + kAttackHitBottom_;
}

bool Boss::IsBodyPointHit(float worldX, float worldY) const {
    if (isDead_ || isTransforming_) {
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
    if (isDead_ || isTransforming_ || isStomped_ || otherAlpha.empty()) {
        return false;
    }
    if (phase_ == 2 && (otherY + otherH) <= (y_ + kHeight_ * 0.45f)) {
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

        // 第二形態の死亡演出中も、通常の移動・攻撃と同じようにプレイヤーの位置に合わせて向きを変える
        // （向きが変わると、Draw 側で左向き／右向きのシートが自動で切り替わる）
        // ボスとプレイヤーの中心X座標の差（正ならプレイヤーが右側、負なら左側にいる）
        float bossCenterX = x_ + kWidth_ * 0.5f;
        float playerCenterX = playerX + playerWidth * 0.5f;
        float diffX = playerCenterX - bossCenterX;

        // 通常移動時と同じ判定（±5px 以内は真上・真下とみなして向きを変えない）
        if (diffX < -5.0f) {
            isLeft_ = true;    // プレイヤーが左側 → 左向きのシートを使う
        }
        else if (diffX > 5.0f) {
            isLeft_ = false;   // プレイヤーが右側 → 右向きのシートを使う
        }

        deadTimer_++;
        if (deadTimer_ >= kSecondDeadFrameTime_) {
            deadTimer_ = 0;
            if (deadFrame_ < kSecondDeadFrameCount_ - 1) {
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
    (void)playerAlpha;
    (void)playerSheetW;
    (void)playerSheetH;
    (void)playerSrcX;
    (void)playerSrcY;
    (void)playerFlipX;

    float playerBottom = playerY + playerHeight;
    float prevBottom = hasPrevPlayerBottom_ ? prevPlayerBottom_ : playerBottom;
    prevPlayerBottom_ = playerBottom;
    hasPrevPlayerBottom_ = true;

    if (isDead_) {
        StopStepSe();
        deadTimer_++;
        if (deadTimer_ >= kSecondDeadFrameTime_) {
            deadTimer_ = 0;
            if (deadFrame_ < kSecondDeadFrameCount_ - 1) {
                deadFrame_++;
            }
            else {
                isDeadFinished_ = true;
            }
        }
        return;
    }

    // 死亡アニメーション5枚目(index 4)到達で第二形態へ移行
    if (isTransforming_) {
        StopStepSe();
        if (hitTimer_ > 0) {
            hitTimer_--;
        }

        deadTimer_++;
        if (deadTimer_ >= kDeadFrameTime_) {
            deadTimer_ = 0;
            deadFrame_++;

            if (deadFrame_ >= kTransformTriggerFrame_) {
                isTransforming_ = false;
                isDeathOverlay_ = true;
                deathOverlayCenterX_ = x_ + kWidth_ * 0.5f;
                deathOverlayIsLeft_ = isLeft_;
                phase_ = 2;
                justEnteredPhase2_ = true;
                hp_ = kPhase2MaxHp_;
                // deadFrame_ はリセットせず(index 4のまま)後半コマへ引き継ぐ
                animationFrame_ = 0;
                animationTimer_ = 0;

                // 第二形態BGM（LastBossBattle.mp3）をループ再生
                if (phase2BgmHandle_ != -1) {
                    StopPhase2Bgm();
                    phase2BgmPlayHandle_ = Novice::PlayAudio(phase2BgmHandle_, true, 0.7f);
                }

                // 移行直後の行動リセット
                attackCooldown_ = 60;
                meleeCooldown_ = 0;
                slashBurstCooldown_ = 0;
                slashCount_ = 0;
                phase2NextIsSlash_ = false;
            }
        }
        return;
    }

    // 第一形態の死亡演出の残りコマ（index 4〜8）を再生
    if (isDeathOverlay_) {
        deadTimer_++;
        if (deadTimer_ >= kDeadFrameTime_) {
            deadTimer_ = 0;
            if (deadFrame_ < kDeadFrameCount_ - 1) {
                deadFrame_++;
            }
            else {
                isDeathOverlay_ = false;
                deadFrame_ = 0;
            }
        }
    }

    if (hitTimer_ > 0) {
        hitTimer_--;
    }

    if (weakPointTimer_ > 0) {
        weakPointTimer_--;
    }

    if (stompCooldown_ > 0) {
        stompCooldown_--;
    }

    if (meleeCooldown_ > 0) {
        meleeCooldown_--;
    }

    if (slashBurstCooldown_ > 0) {
        slashBurstCooldown_--;
    }

    // 第二形態：頭を踏まれた後のアニメーション・硬直処理
    if (isStomped_) {
        StopStepSe();
        if (stompFrame_ < kStompFrameCount_ - 1) {
            stompTimer_++;
            if (stompTimer_ >= kStompFrameTime_) {
                stompTimer_ = 0;
                stompFrame_++;
            }
        }
        else {
            // 踏ん張り構え（2コマ目）を一定時間維持
            stompHoldTimer_++;
            if (stompHoldTimer_ >= kStompHoldTime_) {
                isStomped_ = false;
                stompFrame_ = 0;
                stompTimer_ = 0;
                stompHoldTimer_ = 0;
                stompCooldown_ = kStompCooldown_;
                phase2NextIsSlash_ = false;
                attackCooldown_ = 45;
            }
        }
        return;
    }

    // 第二形態：突進しているときだけ、プレイヤーが上からボスの頭を踏んだかの判定
    bool isLunging = isAttacking_ && (attackPattern_ == 3) && (attackFrame_ == kSecondAttackHitFrame_);
    if (phase_ == 2 && isLunging && !playerHooked && stompCooldown_ <= 0) {
        float headTop = y_;
        float headBottom = y_ + kHeight_ * 0.52f;
        float headLeft = x_ + kWidth_ * 0.15f;
        float headRight = x_ + kWidth_ * 0.90f;

        float pLeft = playerX;
        float pRight = playerX + playerWidth;

        bool overlapX = (pRight >= headLeft) && (pLeft <= headRight);
        bool inHeadZone = (playerBottom >= headTop) && (playerBottom <= headBottom);
        bool comingFromAbove = (prevBottom <= headBottom) && (playerBottom >= prevBottom - 1.0f);

        if (overlapX && inHeadZone && comingFromAbove) {
            StopStepSe();
            isStomped_ = true;
            stompFrame_ = 0;
            stompTimer_ = 0;
            stompHoldTimer_ = 0;
            stompBouncePending_ = true;

            // 進行中の攻撃があれば中断してひるませる
            isAttacking_ = false;
            attackFrame_ = 0;
            attackTimer_ = 0;
            lungeVx_ = 0.0f;

            // 1コマ目のよろけ時間 + 2コマ目の弱点表示時間（この弱点露出で回収できるオーブは2個まで）
            weakPointTimer_ = kStompFrameTime_ + kStompWeakPointDuration_;
            orbTakenCountInWeakPoint_ = 0;

            if (damageSeHandle_ != -1) {
                if (damagePlayHandle_ != -1 && Novice::IsPlayingAudio(damagePlayHandle_)) {
                    Novice::StopAudio(damagePlayHandle_);
                }
                damagePlayHandle_ = Novice::PlayAudio(damageSeHandle_, false, 0.85f);
            }
            return;
        }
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

        // 第二形態：斬撃攻撃（attackPattern_ == 4 / 約1秒）
        if (attackPattern_ == 4) {
            // 1〜3コマ目の振りかぶり中はプレイヤーの方を向く
            if (attackFrame_ < kSecondSlashHitFrame_) {
                if (diffX < -5.0f) isLeft_ = true;
                else if (diffX > 5.0f) isLeft_ = false;
            }

            attackTimer_++;
            if (attackTimer_ >= kSecondSlashFrameTime_) {
                attackTimer_ = 0;
                attackFrame_++;

                // 4コマ目に入った瞬間に斬撃発射SE再生＆斬撃波を発射
                if (attackFrame_ == kSecondSlashHitFrame_) {
                    int frameW = isLeft_ ? secondLeftSlashFrameW_ : secondRightSlashFrameW_;
                    int frameH = isLeft_ ? secondLeftSlashFrameH_ : secondRightSlashFrameH_;
                    float drawX = x_ + kWidth_ * 0.5f - frameW * 0.5f;
                    float drawY = y_ + kHeight_ - frameH;

                    slashX_ = drawX + (isLeft_ ? frameW * 0.15f : frameW * 0.85f);
                    slashY_ = drawY + frameH * 0.50f;

                    // 第一形態と同じように、発射瞬間のプレイヤー中心に向かって角度と速度を計算
                    float toPlayerX = (playerX + playerWidth * 0.5f) - slashX_;
                    float toPlayerY = (playerY + playerHeight * 0.5f) - slashY_;
                    slashAngle_ = std::atan2(toPlayerY, toPlayerX);
                    slashVx_ = std::cos(slashAngle_) * kSlashSpeed_;
                    slashVy_ = std::sin(slashAngle_) * kSlashSpeed_;
                    isSlashActive_ = true;

                    if (slashShotSeHandle_ != -1) {
                        if (slashShotPlayHandle_ != -1 && Novice::IsPlayingAudio(slashShotPlayHandle_)) {
                            Novice::StopAudio(slashShotPlayHandle_);
                        }
                        slashShotPlayHandle_ = Novice::PlayAudio(slashShotSeHandle_, false, 0.85f);
                    }
                }

                if (attackFrame_ >= kSecondSlashFrameCount_) {
                    isAttacking_ = false;
                    attackFrame_ = 0;
                    phase2NextIsSlash_ = false;
                    attackCooldown_ = kSecondSlashAfterCooldown_;
                }
            }
            return;
        }

        // 第二形態：地上突進攻撃（attackPattern_ == 3）
        if (attackPattern_ == 3) {
            int frameTime = (attackFrame_ == kSecondAttackHitFrame_) ? kSecondAttackLungeFrameTime_ : kSecondAttackFrameTime_;

            // 1〜3コマ目の溜め中はプレイヤーの方を向き続ける
            if (attackFrame_ < kSecondAttackHitFrame_) {
                if (diffX < -5.0f) isLeft_ = true;
                else if (diffX > 5.0f) isLeft_ = false;
            }

            // 4コマ目（突進）の間、地面の上を横方向（X軸）にプレイヤーの位置まで一気に滑走
            if (attackFrame_ == kSecondAttackHitFrame_) {
                x_ += lungeVx_;

                // マップ左右端の壁を超えないように制限
                float minX = static_cast<float>(kTileSize);
                float maxX = static_cast<float>((kMapWidth - 1) * kTileSize - kWidth_);
                if (x_ < minX) x_ = minX;
                if (x_ > maxX) x_ = maxX;
            }

            attackTimer_++;
            if (attackTimer_ >= frameTime) {
                attackTimer_ = 0;
                attackFrame_++;

                // 4コマ目に入った瞬間に、今のプレイヤーのX座標まで到達する速度を計算＆攻撃SE再生
                if (attackFrame_ == kSecondAttackHitFrame_) {
                    if (diffX < -5.0f) isLeft_ = true;
                    else if (diffX > 5.0f) isLeft_ = false;

                    float targetX = playerCenterX - kWidth_ * 0.5f;
                    float dx = targetX - x_;
                    float frames = static_cast<float>(kSecondAttackLungeFrameTime_);
                    lungeVx_ = dx / frames;

                    if (lungeVx_ > kSecondAttackMaxSpeed_) lungeVx_ = kSecondAttackMaxSpeed_;
                    if (lungeVx_ < -kSecondAttackMaxSpeed_) lungeVx_ = -kSecondAttackMaxSpeed_;

                    if (secondAttackSeHandle_ != -1) {
                        if (secondAttackPlayHandle_ != -1 && Novice::IsPlayingAudio(secondAttackPlayHandle_)) {
                            Novice::StopAudio(secondAttackPlayHandle_);
                        }
                        secondAttackPlayHandle_ = Novice::PlayAudio(secondAttackSeHandle_, false, 0.85f);
                    }
                }

                if (attackFrame_ >= kSecondAttackFrameCount_) {
                    isAttacking_ = false;
                    attackFrame_ = 0;
                    lungeVx_ = 0.0f;
                    attackCooldown_ = kSecondAttackCooldown_;
                    phase2NextIsSlash_ = true; // 突進クールタイムが終わったら斬撃攻撃へ
                }
            }
            return;
        }

        // 第一形態の攻撃処理（pattern 1 / 2）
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

                // 斬撃発射音を再生
                if (slashShotSeHandle_ != -1) {
                    if (slashShotPlayHandle_ != -1 && Novice::IsPlayingAudio(slashShotPlayHandle_)) {
                        Novice::StopAudio(slashShotPlayHandle_);
                    }
                    slashShotPlayHandle_ = Novice::PlayAudio(slashShotSeHandle_, false, 0.85f);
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

    // プレイヤーが地面に着地しているか判定（ボスの足元高さとほぼ同じ高さでフック中でない）
    float groundFootY = y_ + kHeight_;
    float playerFootY = playerY + playerHeight;
    bool isPlayerOnGround = (!playerHooked) && (std::abs(playerFootY - groundFootY) <= 8.0f);

    int nextPattern = 0;
    if (phase_ == 2) {
        if (phase2NextIsSlash_) {
            // 突進クールタイム完了後、斬撃アニメーション（約1秒）を発動
            nextPattern = 4;
        }
        else if (isPlayerOnGround && std::abs(diffX) <= kSecondAttackRange_) {
            // クールタイム後、プレイヤーが地面についている時に突進攻撃を開始
            nextPattern = 3;
        }
    }
    else {
        // 第一形態：近接斬撃 or 遠距離スラッシュ
        if (!playerHooked && meleeCooldown_ <= 0 && std::abs(diffX) <= kAttackRange_) {
            nextPattern = 1;
        }
        else if (slashBurstCooldown_ <= 0) {
            nextPattern = 2;
        }
    }

    if (nextPattern != 0 && attackCooldown_ <= 0) {
        StopStepSe();
        attackPattern_ = nextPattern;
        if (diffX < -5.0f) {
            isLeft_ = true;
        }
        else if (diffX > 5.0f) {
            isLeft_ = false;
        }
        isAttacking_ = true;
        attackFrame_ = 0;
        attackTimer_ = 0;

        if (nextPattern == 1) {
            meleeCooldown_ = kMeleeCooldown_;
            attackDrawX_ = isLeft_
                ? (x_ + kWidth_ - kAttackFrameWidth_)
                : x_;
        }
        else if (nextPattern == 2 || nextPattern == 4) {
            if (nextPattern == 2) {
                attackDrawX_ = isLeft_
                    ? (x_ + kWidth_ + kSlashOffsetLeft_ - kSlashFrameWidth_)
                    : (x_ - kSlashOffsetRight_);
            }

            // チャージ音をモーション開始時（0コマ目）から再生する
            if (slashSeHandle_ != -1) {
                if (slashPlayHandle_ != -1 && Novice::IsPlayingAudio(slashPlayHandle_)) {
                    Novice::StopAudio(slashPlayHandle_);
                }
                slashPlayHandle_ = Novice::PlayAudio(slashSeHandle_, false, 1.0f);
            }
        }
        return;
    }

    // 通常歩行移動・向き更新
    bool isMoving = false;
    float moveSpeed = (phase_ == 2) ? kPhase2Speed_ : kSpeed_;

    if (diffX < -5.0f) {
        isLeft_ = true;
    }
    else if (diffX > 5.0f) {
        isLeft_ = false;
    }

    if (std::abs(diffX) > kStopDistance_) {
        x_ += (diffX < 0.0f) ? -moveSpeed : moveSpeed;
        float minX = static_cast<float>(kTileSize);
        float maxX = static_cast<float>((kMapWidth - 1) * kTileSize - kWidth_);
        if (x_ < minX) x_ = minX;
        if (x_ > maxX) x_ = maxX;
        isMoving = true;
    }

    if (isMoving) {
        animationTimer_++;
        if (animationTimer_ >= kAnimationSpeed_) {
            animationTimer_ = 0;
            animationFrame_ = (animationFrame_ + 1) % kWalkFrameCount_;
        }

        // 第一形態・第二形態で足音SEを切り替え
        int currentStepSe = (phase_ == 2 && secondStepSeHandle_ != -1) ? secondStepSeHandle_ : stepSeHandle_;

        if (currentStepSe != -1) {
            if (stepPlayHandle_ == -1 || !Novice::IsPlayingAudio(stepPlayHandle_)) {
                stepPlayHandle_ = Novice::PlayAudio(currentStepSe, true, 0.5f);
            }
        }
    }
    else {
        StopStepSe();
        animationFrame_ = 0;
        animationTimer_ = 0;
    }
}

void Boss::DrawDeathAnimation(float centerX, bool isLeft) {
    if (deadTextureHandle_ == 0) return;

    int drawX = static_cast<int>(centerX - kDeadFrameWidth_ * 0.5f);
    int drawY = static_cast<int>(y_) + kHeight_ - kDeadFrameHeight_;

    if (isLeft) {
        Novice::DrawQuad(
            drawX, drawY,
            drawX + kDeadFrameWidth_, drawY,
            drawX, drawY + kDeadFrameHeight_,
            drawX + kDeadFrameWidth_, drawY + kDeadFrameHeight_,
            deadFrame_ * kDeadFrameWidth_, 0,
            kDeadFrameWidth_, kDeadFrameHeight_,
            deadTextureHandle_,
            0xFFFFFFFF
        );
    }
    else {
        Novice::DrawQuad(
            drawX + kDeadFrameWidth_, drawY,
            drawX, drawY,
            drawX + kDeadFrameWidth_, drawY + kDeadFrameHeight_,
            drawX, drawY + kDeadFrameHeight_,
            deadFrame_ * kDeadFrameWidth_, 0,
            kDeadFrameWidth_, kDeadFrameHeight_,
            deadTextureHandle_,
            0xFFFFFFFF
        );
    }
}

void Boss::Draw() {
    if (!isPrewarmed_) {
        int preloadHandles[] = {
            secondLeftTextureHandle_, secondRightTextureHandle_,
            secondLeftAttackTextureHandle_, secondRightAttackTextureHandle_,
            secondLeftSlashTextureHandle_, secondRightSlashTextureHandle_,
            leftStompTextureHandle_, rightStompTextureHandle_,
            leftAttackTextureHandle_, rightAttackTextureHandle_,
            leftSlashSheetHandle_, rightSlashSheetHandle_,
            leftSlashTextureHandle_, rightSlashTextureHandle_,
            deadTextureHandle_,
            secondLeftDeadTextureHandle_, secondRightDeadTextureHandle_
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

    // 死亡アニメーション・形態移行アニメーション
    if (isDead_ || isTransforming_) {
        if (isDead_) {
            // 第二形態の死亡アニメーション（他の第二形態の描画と同じ位置合わせ）
            int handle = isLeft_ ? secondLeftDeadTextureHandle_ : secondRightDeadTextureHandle_;
            int frameW = isLeft_ ? secondLeftDeadFrameW_ : secondRightDeadFrameW_;
            int frameH = isLeft_ ? secondLeftDeadFrameH_ : secondRightDeadFrameH_;
            int drawX = static_cast<int>(x_ + kWidth_ * 0.5f - frameW * 0.5f);
            int drawY = static_cast<int>(y_ + kHeight_ - frameH);

            Novice::DrawQuad(
                drawX, drawY,
                drawX + frameW, drawY,
                drawX, drawY + frameH,
                drawX + frameW, drawY + frameH,
                deadFrame_ * frameW, 0,
                frameW, frameH,
                handle,
                0xFFFFFFFF
            );
            return;
        }
        DrawDeathAnimation(x_ + kWidth_ * 0.5f, isLeft_);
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
            cornerX[0], cornerY[0],
            cornerX[1], cornerY[1],
            cornerX[2], cornerY[2],
            cornerX[3], cornerY[3],
            0, 0,
            kSlashSize_, kSlashSize_,
            slashHandle,
            0xFFFFFFFF
        );
    }

    unsigned int color = (hitTimer_ > 0) ? 0xFF6666FF : 0xFFFFFFFF;

    // 第二形態（phase_ == 2）の描画
    if (phase_ == 2) {
        if (isStomped_) {
            int handle = isLeft_ ? leftStompTextureHandle_ : rightStompTextureHandle_;
            int frameW = isLeft_ ? leftStompFrameW_ : rightStompFrameW_;
            int frameH = isLeft_ ? leftStompFrameH_ : rightStompFrameH_;
            int drawX = static_cast<int>(x_ + kWidth_ * 0.5f - frameW * 0.5f);
            int drawY = static_cast<int>(y_ + kHeight_ - frameH);

            Novice::DrawQuad(
                drawX, drawY,
                drawX + frameW, drawY,
                drawX, drawY + frameH,
                drawX + frameW, drawY + frameH,
                stompFrame_ * frameW, 0,
                frameW, frameH,
                handle,
                color
            );
        }
        else if (isAttacking_ && attackPattern_ == 3) {
            int handle = isLeft_ ? secondLeftAttackTextureHandle_ : secondRightAttackTextureHandle_;
            int frameW = isLeft_ ? secondLeftAttackFrameW_ : secondRightAttackFrameW_;
            int frameH = isLeft_ ? secondLeftAttackFrameH_ : secondRightAttackFrameH_;
            int drawX = static_cast<int>(x_ + kWidth_ * 0.5f - frameW * 0.5f);
            int drawY = static_cast<int>(y_ + kHeight_ - frameH);

            Novice::DrawQuad(
                drawX, drawY,
                drawX + frameW, drawY,
                drawX, drawY + frameH,
                drawX + frameW, drawY + frameH,
                attackFrame_ * frameW, 0,
                frameW, frameH,
                handle,
                color
            );
        }
        else if (isAttacking_ && attackPattern_ == 4) {
            int handle = isLeft_ ? secondLeftSlashTextureHandle_ : secondRightSlashTextureHandle_;
            int frameW = isLeft_ ? secondLeftSlashFrameW_ : secondRightSlashFrameW_;
            int frameH = isLeft_ ? secondLeftSlashFrameH_ : secondRightSlashFrameH_;
            int drawX = static_cast<int>(x_ + kWidth_ * 0.5f - frameW * 0.5f);
            int drawY = static_cast<int>(y_ + kHeight_ - frameH);

            Novice::DrawQuad(
                drawX, drawY,
                drawX + frameW, drawY,
                drawX, drawY + frameH,
                drawX + frameW, drawY + frameH,
                attackFrame_ * frameW, 0,
                frameW, frameH,
                handle,
                color
            );
        }
        else {
            int handle = isLeft_ ? secondLeftTextureHandle_ : secondRightTextureHandle_;
            int frameW = isLeft_ ? secondLeftFrameW_ : secondRightFrameW_;
            int frameH = isLeft_ ? secondLeftFrameH_ : secondRightFrameH_;
            int drawX = static_cast<int>(x_ + kWidth_ * 0.5f - frameW * 0.5f);
            int drawY = static_cast<int>(y_ + kHeight_ - frameH);

            Novice::DrawQuad(
                drawX, drawY,
                drawX + frameW, drawY,
                drawX, drawY + frameH,
                drawX + frameW, drawY + frameH,
                animationFrame_ * frameW, 0,
                frameW, frameH,
                handle,
                color
            );
        }
    }
    // 第一形態（phase_ == 1）の描画
    else {
        int handle = isLeft_ ? leftTextureHandle_ : rightTextureHandle_;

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
    }

    // 弱点（ピンク円）の描画（第二形態の頭踏み時は左の赤い爪の位置に小さいサイズで表示）
    if (IsWeakPointActive()) {
        int wpX = static_cast<int>(GetWeakPointX());
        int wpY = static_cast<int>(GetWeakPointY());
        int wpR = static_cast<int>(GetWeakPointRadius());
        int outerOffset = (phase_ == 2) ? 2 : 4;
        Novice::DrawEllipse(wpX, wpY, wpR + outerOffset, wpR + outerOffset, 0.0f, 0xFF88CC88, kFillModeSolid);
        Novice::DrawEllipse(wpX, wpY, wpR, wpR, 0.0f, 0xFF3399FF, kFillModeSolid);
    }

    // 第一形態の死亡演出は第二形態より手前に重ねる
    if (isDeathOverlay_) {
        DrawDeathAnimation(deathOverlayCenterX_, deathOverlayIsLeft_);
    }
}

void Boss::OnHitBullet() {
    if (isDead_ || isTransforming_) {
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
            StopStepSe();
            isAttacking_ = false;
            isStomped_ = false;
            isSlashActive_ = false;
            weakPointTimer_ = 0;

            if (phase_ == 1) {
                isTransforming_ = true;
                deadFrame_ = 0;
                deadTimer_ = 0;
            }
            else {
                // 第二形態：BGMを止めて、死亡アニメーションを再生する
                StopPhase2Bgm();
                isDead_ = true;
                deadFrame_ = 0;            // 1コマ目から始める
                deadTimer_ = 0;
                isDeathOverlay_ = false;   // 第一形態の演出が裏に残っていたら消す（deadFrame_ を共用しているため）
            }
        }
    }
}

float Boss::GetWeakPointX() const {
    if (isStomped_) {
        int frameW = isLeft_ ? leftStompFrameW_ : rightStompFrameW_;
        float drawX = x_ + kWidth_ * 0.5f - frameW * 0.5f;
        // 2コマ目の赤い爪のX位置（右向き画像は48%、左向き画像は52%付近）
        float ratioX = isLeft_ ? 0.48f : 0.52f;
        return drawX + frameW * ratioX;
    }
    if (phase_ == 2) {
        float ratioX = isLeft_ ? 0.40f : 0.60f;
        return x_ + kWidth_ * ratioX;
    }
    float ratioX = isLeft_ ? 0.42f : 0.58f;
    return x_ + kWidth_ * ratioX;
}

float Boss::GetWeakPointY() const {
    if (isStomped_) {
        int frameH = isLeft_ ? leftStompFrameH_ : rightStompFrameH_;
        float drawY = y_ + kHeight_ - frameH;
        // 2コマ目の赤い爪のY位置（上端から64%付近）
        return drawY + frameH * 0.64f;
    }
    if (phase_ == 2) {
        return y_ + kHeight_ * 0.52f;
    }
    return y_ + kHeight_ * 0.22f;
}

bool Boss::IsWeakPointHit(float worldX, float worldY) const {
    if (!IsWeakPointActive()) {
        return false;
    }
    float r = GetWeakPointRadius();
    float dx = worldX - GetWeakPointX();
    float dy = worldY - GetWeakPointY();
    return (dx * dx + dy * dy) <= (r * r);
}