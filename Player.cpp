#include "Player.h"
#include "Map.h"
#include "Boss.h"
#include <Novice.h>
#include <Windows.h>
#include <gdiplus.h>
#include <vector>
#include <cmath>

#pragma comment(lib, "gdiplus.lib")

namespace {
    struct PlayerAlphaData {
        std::vector<unsigned char> moveAlpha;
        int moveW = 0, moveH = 0;
        std::vector<unsigned char> catchAlpha;
        int catchW = 0, catchH = 0;
        bool loaded = false;
    };

    void BuildPlayerFallback(std::vector<unsigned char>& outAlpha, int& outW, int& outH, int frameW, int frameH, int frames) {
        outW = frameW * frames;
        outH = frameH;
        outAlpha.assign(static_cast<size_t>(outW) * static_cast<size_t>(outH), 0);
        for (int f = 0; f < frames; f++) {
            for (int y = 4; y < frameH; y++) {
                for (int x = 10; x < frameW - 10; x++) {
                    outAlpha[static_cast<size_t>(y) * outW + (f * frameW + x)] = 255;
                }
            }
        }
    }

    bool LoadPlayerPngAlpha(const wchar_t* path, std::vector<unsigned char>& outAlpha, int& outW, int& outH) {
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

    PlayerAlphaData& GetPlayerAlphaData(int frameW, int frameH) {
        static PlayerAlphaData data;
        if (!data.loaded) {
            if (!LoadPlayerPngAlpha(L"./Resources/images/playermove.png", data.moveAlpha, data.moveW, data.moveH)) {
                BuildPlayerFallback(data.moveAlpha, data.moveW, data.moveH, frameW, frameH, 4);
            }
            if (!LoadPlayerPngAlpha(L"./Resources/images/playerCatch.png", data.catchAlpha, data.catchW, data.catchH)) {
                BuildPlayerFallback(data.catchAlpha, data.catchW, data.catchH, frameW, frameH, 1);
            }
            data.loaded = true;
        }
        return data;
    }
}

void Player::Initialize() {
    textureHandle_ = Novice::LoadTexture("./Resources/images/playermove.png");
    catchTextureHandle_ = Novice::LoadTexture("./Resources/images/playerCatch.png");
    bulletTextureHandle_ = Novice::LoadTexture("./Resources/images/bullet.png");
    bulletSecondTextureHandle_ = Novice::LoadTexture("./Resources/images/BulletSecond.png");
    wireAttachSeHandle_ = Novice::LoadAudio("./Resources/sounds/wire.mp3");
    wireDetachSeHandle_ = Novice::LoadAudio("./Resources/sounds/wireCut.mp3");
    footMarkSeHandle_ = Novice::LoadAudio("./Resources/sounds/playerFootMark.mp3");
    bulletSeHandle_ = Novice::LoadAudio("./Resources/sounds/playerBullet.mp3");
    damageSeHandle_ = Novice::LoadAudio("./Resources/sounds/playerDamage.mp3");
    GetPlayerAlphaData(kWidth_, kHeight_);

    x_ = 100.0f;
    y_ = kGroundY_;
    velocityX_ = 0.0f;
    velocityY_ = 0.0f;
    isGrounded_ = true;

    hp_ = 200;
    invincibleTimer_ = 0;

    animationFrame_ = 0;
    animationTimer_ = 0;
    isLeft_ = false;

    hoveredHookIndex_ = -1;
    hookTarget_ = 0;
    orbStock_ = 0;
    isBossPhase2_ = false;
    for (int i = 0; i < kMaxBullets_; i++) {
        bullets_[i].Initialize();
        bullets_[i].SetTexture(bulletTextureHandle_);
    }
}

void Player::GetWireOrigin(float& outX, float& outY) const {
    if (isLeft_) {
        outX = x_ + kWidth_ * (1.0f - 0.84f);
    }
    else {
        outX = x_ + kWidth_ * 0.84f;
    }
    outY = y_ + kHeight_ * 0.14f;
}

void Player::UpdateTutorial(const char* keys, const char* preKeys, int windowWidth) {
    (void)preKeys;
    bool isMoving = false;
    isBossPhase2_ = false;

    if (isGrounded_) {
        if (keys[DIK_A]) {
            velocityX_ = -kSpeed_;
            isMoving = true;
            isLeft_ = true;
        }
        else if (keys[DIK_D]) {
            velocityX_ = kSpeed_;
            isMoving = true;
            isLeft_ = false;
        }
        else {
            velocityX_ *= 0.8f;
        }
    }
    else {
        if (keys[DIK_A] && velocityX_ > -kSpeed_) {
            velocityX_ -= kAirControl_;
            if (velocityX_ < -kSpeed_) {
                velocityX_ = -kSpeed_;
            }
            isLeft_ = true;
        }
        if (keys[DIK_D] && velocityX_ < kSpeed_) {
            velocityX_ += kAirControl_;
            if (velocityX_ > kSpeed_) {
                velocityX_ = kSpeed_;
            }
            isLeft_ = false;
        }
    }

    int mouseX = 0;
    int mouseY = 0;
    Novice::GetMousePosition(&mouseX, &mouseY);

    hoveredHookIndex_ = -1;
    isHoveringBoss_ = false;
    if (hookTarget_ == 0) {
        float closestDist = hookPointRadius_;
        for (int i = 0; i < kNumHookPoints_; i++) {
            float toMouseX = static_cast<float>(mouseX) - hookPointX_[i];
            float toMouseY = static_cast<float>(mouseY) - hookPointY_[i];
            float mouseDist = sqrtf(toMouseX * toMouseX + toMouseY * toMouseY);
            if (mouseDist <= closestDist) {
                closestDist = mouseDist;
                hoveredHookIndex_ = i;
            }
        }
    }

    if (Novice::IsTriggerMouse(0) != 0 && hookTarget_ == 0) {
        if (hoveredHookIndex_ != -1) {
            anchorX_ = static_cast<int>(hookPointX_[hoveredHookIndex_]);
            anchorY_ = static_cast<int>(hookPointY_[hoveredHookIndex_]);
            hookTarget_ = 1;
            Novice::PlayAudio(wireAttachSeHandle_, false, 0.5f);
        }
    }

    if (hookTarget_ == 1 && Novice::IsPressMouse(0) == 0) {
        hookTarget_ = 0;
        Novice::PlayAudio(wireDetachSeHandle_, false, 0.5f);
    }

    float centerX = x_ + kWidth_ * 0.5f;
    float centerY = y_ + kHeight_ * 0.5f;

    if (hookTarget_ == 1) {
        float dx = static_cast<float>(anchorX_) - centerX;
        float dy = static_cast<float>(anchorY_) - centerY;
        float distance = sqrtf(dx * dx + dy * dy);

        isLeft_ = (dx < 0.0f);

        if (distance > 1.0f) {
            float dirX = dx / distance;
            float dirY = dy / distance;
            velocityX_ += dirX * hookAccel_;
            velocityY_ += dirY * hookAccel_;
        }

        velocityX_ *= 0.95f;
        velocityY_ *= 0.95f;

        if (velocityY_ < 0.0f) {
            isGrounded_ = false;
        }
    }
    else {
        velocityX_ *= 0.99f;
    }

    velocityY_ += kGravity_;
    x_ += velocityX_;
    y_ += velocityY_;

    isGrounded_ = false;

    if (y_ >= kGroundY_) {
        y_ = kGroundY_;
        velocityY_ = 0.0f;
        isGrounded_ = true;
    }
    if (y_ < 0.0f) {
        y_ = 0.0f;
        if (velocityY_ < 0.0f) {
            velocityY_ = 0.0f;
        }
    }
    if (x_ < 0.0f) {
        x_ = 0.0f;
        if (velocityX_ < 0.0f) {
            velocityX_ = 0.0f;
        }
    }
    float maxRight = static_cast<float>(windowWidth - kWidth_ - kTileSize);
    if (x_ > maxRight) {
        x_ = maxRight;
        if (velocityX_ > 0.0f) {
            velocityX_ = 0.0f;
        }
    }

    if (isMoving && isGrounded_) {
        animationTimer_++;
        if (animationTimer_ >= kAnimationSpeed_) {
            animationTimer_ = 0;
            animationFrame_++;
            if (animationFrame_ >= 4) {
                animationFrame_ = 0;
            }
            if (footMarkSeHandle_ != -1) {
                if (footMarkPlayHandle_ != -1 && Novice::IsPlayingAudio(footMarkPlayHandle_)) {
                    Novice::StopAudio(footMarkPlayHandle_);
                }
                footMarkPlayHandle_ = Novice::PlayAudio(footMarkSeHandle_, false, 0.5f);
            }
        }
    }
    else {
        animationFrame_ = 0;
        animationTimer_ = 0;
    }
}

void Player::Update(const char* keys, const char* preKeys, Boss& boss, int windowWidth) {
    bool isMoving = false;
    PlayerAlphaData& pData = GetPlayerAlphaData(kWidth_, kHeight_);
    isBossPhase2_ = boss.IsPhase2();

    if (invincibleTimer_ > 0) {
        invincibleTimer_--;
    }

    if (isGrounded_) {
        if (keys[DIK_A]) {
            velocityX_ = -kSpeed_;
            isMoving = true;
            isLeft_ = true;
        }
        else if (keys[DIK_D]) {
            velocityX_ = kSpeed_;
            isMoving = true;
            isLeft_ = false;
        }
        else {
            velocityX_ *= 0.8f;
        }
    }
    else {
        if (keys[DIK_A] && velocityX_ > -kSpeed_) {
            velocityX_ -= kAirControl_;
            if (velocityX_ < -kSpeed_) {
                velocityX_ = -kSpeed_;
            }
            isLeft_ = true;
        }
        if (keys[DIK_D] && velocityX_ < kSpeed_) {
            velocityX_ += kAirControl_;
            if (velocityX_ > kSpeed_) {
                velocityX_ = kSpeed_;
            }
            isLeft_ = false;
        }
    }

    // 弾発射（ストックがあればいつでも撃てる）
    if (preKeys[DIK_SPACE] == 0 && keys[DIK_SPACE] != 0 && orbStock_ > 0) {
        for (int i = 0; i < kMaxBullets_; i++) {
            if (!bullets_[i].IsActive()) {
                float startX = isLeft_ ? (x_ - bullets_[i].GetWidth()) : (x_ + kWidth_);
                float startY = y_ + kHeight_ * 0.5f - bullets_[i].GetHeight() * 0.5f;
                bullets_[i].SetTexture(isBossPhase2_ ? bulletSecondTextureHandle_ : bulletTextureHandle_);
                bullets_[i].Shoot(startX, startY, !isLeft_);
                orbStock_--;
                if (bulletSeHandle_ != -1) {
                    Novice::PlayAudio(bulletSeHandle_, false, 0.6f);
                }
                break;
            }
        }
    }

    // 弾とボスの当たり判定（ピンク円の有無にかかわらずいつでもダメージ）
    for (int i = 0; i < kMaxBullets_; i++) {
        if (bullets_[i].IsActive()) {
            bullets_[i].Update(windowWidth);

            if (!bullets_[i].IsActive()) {
                continue;
            }

            float bx = bullets_[i].GetX() + bullets_[i].GetWidth() * 0.5f;
            float by = bullets_[i].GetY() + bullets_[i].GetHeight() * 0.5f;
            float bRadius = bullets_[i].GetWidth() * 0.5f;

            bool bodyHit = boss.IsBodyPointHit(bx, by) || boss.IsWeakPointHit(bx, by);
            if (!bodyHit) {
                for (int dir = 0; dir < 8; dir++) {
                    float ang = dir * 0.785398f;
                    float checkX = bx + std::cos(ang) * bRadius;
                    float checkY = by + std::sin(ang) * bRadius;
                    if (boss.IsBodyPointHit(checkX, checkY) || boss.IsWeakPointHit(checkX, checkY)) {
                        bodyHit = true;
                        break;
                    }
                }
            }

            if (bodyHit) {
                bullets_[i].Initialize();
                boss.OnHitBullet();
            }
        }
    }

    // マウス座標とターゲット判定
    int mouseX = 0;
    int mouseY = 0;
    Novice::GetMousePosition(&mouseX, &mouseY);

    hoveredHookIndex_ = -1;
    isHoveringBoss_ = false;
    if (hookTarget_ == 0) {
        float closestDist = hookPointRadius_;
        for (int i = 0; i < kNumHookPoints_; i++) {
            float toMouseX = static_cast<float>(mouseX) - hookPointX_[i];
            float toMouseY = static_cast<float>(mouseY) - hookPointY_[i];
            float mouseDist = sqrtf(toMouseX * toMouseX + toMouseY * toMouseY);
            if (mouseDist <= closestDist) {
                closestDist = mouseDist;
                hoveredHookIndex_ = i;
            }
        }

        // ピンクの円が出ている時だけオーブ回収ターゲットとして反応する
        isHoveringBoss_ = boss.IsWeakPointHit(static_cast<float>(mouseX), static_cast<float>(mouseY));
    }

    // 左クリックでワイヤー発射
    if (Novice::IsTriggerMouse(0) != 0 && hookTarget_ == 0) {
        if (hoveredHookIndex_ != -1) {
            anchorX_ = static_cast<int>(hookPointX_[hoveredHookIndex_]);
            anchorY_ = static_cast<int>(hookPointY_[hoveredHookIndex_]);
            hookTarget_ = 1;
            Novice::PlayAudio(wireAttachSeHandle_, false, 0.5f);
        }
        else if (isHoveringBoss_ && boss.IsWeakPointActive()) {
            orbX_ = boss.GetWeakPointX();
            orbY_ = boss.GetWeakPointY();
            hookTarget_ = 2;
            Novice::PlayAudio(wireAttachSeHandle_, false, 0.5f);
        }
    }

    if (hookTarget_ == 1 && Novice::IsPressMouse(0) == 0) {
        hookTarget_ = 0;
        Novice::PlayAudio(wireDetachSeHandle_, false, 0.5f);
    }

    float centerX = x_ + kWidth_ * 0.5f;
    float centerY = y_ + kHeight_ * 0.5f;

    if (hookTarget_ == 1) {
        float dx = static_cast<float>(anchorX_) - centerX;
        float dy = static_cast<float>(anchorY_) - centerY;
        float distance = sqrtf(dx * dx + dy * dy);

        isLeft_ = (dx < 0.0f);

        if (distance > 1.0f) {
            float dirX = dx / distance;
            float dirY = dy / distance;
            velocityX_ += dirX * hookAccel_;
            velocityY_ += dirY * hookAccel_;
        }

        velocityX_ *= 0.95f;
        velocityY_ *= 0.95f;

        if (velocityY_ < 0.0f) {
            isGrounded_ = false;
        }
    }
    else if (hookTarget_ == 2) {
        float wireStartX = 0.0f;
        float wireStartY = 0.0f;
        GetWireOrigin(wireStartX, wireStartY);

        float dx = wireStartX - orbX_;
        float dy = wireStartY - orbY_;
        float distance = sqrtf(dx * dx + dy * dy);

        if (distance <= 24.0f) {
            if (orbStock_ < kMaxOrbStock_) {
                orbStock_++;
            }
            boss.OnOrbCollected();
            hookTarget_ = 0;
            Novice::PlayAudio(wireDetachSeHandle_, false, 0.5f);
        }
        else {
            float dirX = dx / distance;
            float dirY = dy / distance;
            orbX_ += dirX * orbSpeed_;
            orbY_ += dirY * orbSpeed_;
        }

        velocityX_ *= 0.99f;
    }
    else {
        velocityX_ *= 0.99f;
    }

    // ボスの頭を踏んだ瞬間にちょっと上へ跳ねる
    if (boss.ConsumeStompBounce()) {
        velocityY_ = -14.0f;
        isGrounded_ = false;
    }

    // 重力と座標更新
    float prevX = x_;
    velocityY_ += kGravity_;
    x_ += velocityX_;
    y_ += velocityY_;

    isGrounded_ = false;

    if (y_ >= kGroundY_) {
        y_ = kGroundY_;
        velocityY_ = 0.0f;
        isGrounded_ = true;
    }
    if (y_ < 0.0f) {
        y_ = 0.0f;
        if (velocityY_ < 0.0f) {
            velocityY_ = 0.0f;
        }
    }

    // プレイヤーとボス本体の接触判定
    const std::vector<unsigned char>& curPlayerAlpha = (hookTarget_ == 1) ? pData.catchAlpha : pData.moveAlpha;
    int curSheetW = (hookTarget_ == 1) ? pData.catchW : pData.moveW;
    int curSheetH = (hookTarget_ == 1) ? pData.catchH : pData.moveH;
    int curSrcX = (hookTarget_ == 1) ? 0 : (animationFrame_ * kWidth_);
    int curSrcY = 0;

    if (boss.CheckBodyPixelOverlap(curPlayerAlpha, curSheetW, curSheetH, curSrcX, curSrcY, kWidth_, kHeight_, x_, y_, isLeft_)) {
        float prevPlayerCenterX = prevX + kWidth_ * 0.5f;
        float pushDir = (prevPlayerCenterX < boss.GetVisualCenterX()) ? -1.0f : 1.0f;

        // 横方向のみ押し出して、ボスの輪郭に引っかかって登れないようにする
        int safety = 0;
        while (boss.CheckBodyPixelOverlap(curPlayerAlpha, curSheetW, curSheetH, curSrcX, curSrcY, kWidth_, kHeight_, x_, y_, isLeft_) && safety < 500) {
            x_ += pushDir;
            safety++;
        }
        if ((pushDir < 0.0f && velocityX_ > 0.0f) || (pushDir > 0.0f && velocityX_ < 0.0f)) {
            velocityX_ = 0.0f;
        }
    }

    // 画面端クランプ
    if (x_ < 0.0f) {
        x_ = 0.0f;
        if (velocityX_ < 0.0f) {
            velocityX_ = 0.0f;
        }
    }
    float maxRight = static_cast<float>(windowWidth - kWidth_ - kTileSize);
    if (x_ > maxRight) {
        x_ = maxRight;
        if (velocityX_ > 0.0f) {
            velocityX_ = 0.0f;
        }
    }

    // 攻撃の当たり判定
    const float kPadX = 12.0f;
    const float kPadTop = 10.0f;
    float pLeft = x_ + kPadX;
    float pRight = x_ + kWidth_ - kPadX;
    float pTop = y_ + kPadTop;
    float pBottom = y_ + kHeight_;

    // ボスの近接斬撃ダメージ判定
    if (invincibleTimer_ == 0 && hp_ > 0 && boss.IsMeleeAttackActive()) {
        if (pRight > boss.GetAttackHitLeft() &&
            pLeft < boss.GetAttackHitRight() &&
            pBottom > boss.GetAttackHitTop() &&
            pTop < boss.GetAttackHitBottom()) {
            hp_ -= 20;
            invincibleTimer_ = kMaxInvincibleTime_;
            if (damageSeHandle_ != -1) {
                Novice::PlayAudio(damageSeHandle_, false, 0.7f);
            }
        }
    }

    // ボスが飛ばした斬撃ダメージ判定
    if (invincibleTimer_ == 0 && hp_ > 0 && boss.IsSlashActive()) {
        float nearX = fmaxf(pLeft, fminf(boss.GetSlashX(), pRight));
        float nearY = fmaxf(pTop, fminf(boss.GetSlashY(), pBottom));
        float distX = boss.GetSlashX() - nearX;
        float distY = boss.GetSlashY() - nearY;

        if (distX * distX + distY * distY < boss.GetSlashRadius() * boss.GetSlashRadius()) {
            hp_ -= 20;
            invincibleTimer_ = kMaxInvincibleTime_;
            boss.OnSlashHitPlayer();
            if (damageSeHandle_ != -1) {
                Novice::PlayAudio(damageSeHandle_, false, 0.7f);
            }
        }
    }

    if (isMoving && isGrounded_) {
        animationTimer_++;
        if (animationTimer_ >= kAnimationSpeed_) {
            animationTimer_ = 0;
            animationFrame_++;
            if (animationFrame_ >= 4) {
                animationFrame_ = 0;
            }
            if (footMarkSeHandle_ != -1) {
                if (footMarkPlayHandle_ != -1 && Novice::IsPlayingAudio(footMarkPlayHandle_)) {
                    Novice::StopAudio(footMarkPlayHandle_);
                }
                footMarkPlayHandle_ = Novice::PlayAudio(footMarkSeHandle_, false, 0.5f);
            }
        }
    }
    else {
        animationFrame_ = 0;
        animationTimer_ = 0;
    }
}

void Player::Draw() {
    for (int i = 0; i < kNumHookPoints_; i++) {
        unsigned int hookColor = (hoveredHookIndex_ == i) ? 0xFFFF00FF : 0x00FFFFFF;
        int radius = (hoveredHookIndex_ == i) ? 6 : 4;
        Novice::DrawEllipse(
            static_cast<int>(hookPointX_[i]), static_cast<int>(hookPointY_[i]),
            radius, radius, 0.0f, hookColor, kFillModeSolid
        );
    }

    float wireStartX = 0.0f;
    float wireStartY = 0.0f;
    GetWireOrigin(wireStartX, wireStartY);

    if (hookTarget_ == 1) {
        Novice::DrawLine(static_cast<int>(wireStartX), static_cast<int>(wireStartY), anchorX_, anchorY_, 0xFFFFFFFF);
    }
    else if (hookTarget_ == 2) {
        Novice::DrawLine(static_cast<int>(wireStartX), static_cast<int>(wireStartY), static_cast<int>(orbX_), static_cast<int>(orbY_), 0xFFFFFFFF);
        // ボスから引き寄せ中の弾を描画（第二形態時はBulletSecond.png）
        int orbTex = isBossPhase2_ ? bulletSecondTextureHandle_ : bulletTextureHandle_;
        Novice::DrawSprite(
            static_cast<int>(orbX_ - 16.0f),
            static_cast<int>(orbY_ - 16.0f),
            orbTex,
            1.0f, 1.0f, 0.0f, 0xFFFFFFFF
        );
    }

    bool isVisible = (invincibleTimer_ == 0) || ((invincibleTimer_ / 4) % 2 == 0);
    if (isVisible) {
        if (hookTarget_ == 1) {
            if (isLeft_) {
                Novice::DrawQuad(
                    static_cast<int>(x_) + kWidth_, static_cast<int>(y_),
                    static_cast<int>(x_), static_cast<int>(y_),
                    static_cast<int>(x_) + kWidth_, static_cast<int>(y_) + kHeight_,
                    static_cast<int>(x_), static_cast<int>(y_) + kHeight_,
                    0, 0,
                    kWidth_, kHeight_,
                    catchTextureHandle_,
                    0xFFFFFFFF
                );
            }
            else {
                Novice::DrawQuad(
                    static_cast<int>(x_), static_cast<int>(y_),
                    static_cast<int>(x_) + kWidth_, static_cast<int>(y_),
                    static_cast<int>(x_), static_cast<int>(y_) + kHeight_,
                    static_cast<int>(x_) + kWidth_, static_cast<int>(y_) + kHeight_,
                    0, 0,
                    kWidth_, kHeight_,
                    catchTextureHandle_,
                    0xFFFFFFFF
                );
            }
        }
        else {
            if (isLeft_) {
                Novice::DrawQuad(
                    static_cast<int>(x_) + kWidth_, static_cast<int>(y_),
                    static_cast<int>(x_), static_cast<int>(y_),
                    static_cast<int>(x_) + kWidth_, static_cast<int>(y_) + kHeight_,
                    static_cast<int>(x_), static_cast<int>(y_) + kHeight_,
                    animationFrame_ * kWidth_, 0,
                    kWidth_, kHeight_,
                    textureHandle_,
                    0xFFFFFFFF
                );
            }
            else {
                Novice::DrawQuad(
                    static_cast<int>(x_), static_cast<int>(y_),
                    static_cast<int>(x_) + kWidth_, static_cast<int>(y_),
                    static_cast<int>(x_), static_cast<int>(y_) + kHeight_,
                    static_cast<int>(x_) + kWidth_, static_cast<int>(y_) + kHeight_,
                    animationFrame_ * kWidth_, 0,
                    kWidth_, kHeight_,
                    textureHandle_,
                    0xFFFFFFFF
                );
            }
        }
    }

    if (orbStock_ > 0) {
        float spacing = 22.0f;
        float startX = -((orbStock_ - 1) * spacing) / 2.0f;
        float stackY = y_ - 15.0f;
        float centerX = x_ + kWidth_ * 0.5f;
        int stockTex = isBossPhase2_ ? bulletSecondTextureHandle_ : bulletTextureHandle_;

        for (int i = 0; i < orbStock_; i++) {
            float stackX = centerX + startX + i * spacing;
            Novice::DrawSprite(
                static_cast<int>(stackX - 10.0f),
                static_cast<int>(stackY - 10.0f),
                stockTex,
                0.625f, 0.625f, 0.0f, 0xFFFFFFFF
            );
        }
    }

    for (int i = 0; i < kMaxBullets_; i++) {
        bullets_[i].Draw();
    }
}