#include "Bullet.h"

void Bullet::Initialize() {
    if (textureHandle_ == 0) {
        textureHandle_ = Novice::LoadTexture("./Resources/images/bullet.png");
    }
    isActive_ = false;
}

void Bullet::Shoot(float startX, float startY, bool isFacingRight) {
    if (isActive_) {
        return;
    }

    x_ = startX;
    y_ = startY;
    isFacingRight_ = isFacingRight;
    isActive_ = true;
}

void Bullet::Update(int windowWidth) {
    if (!isActive_) {
        return;
    }

    if (isFacingRight_) {
        x_ += speed_;
    }
    else {
        x_ -= speed_;
    }

    if (x_ > windowWidth || x_ < -width_) {
        isActive_ = false;
    }
}

void Bullet::Draw() {
    if (!isActive_) {
        return;
    }

    if (isFacingRight_) {
        Novice::DrawSprite((int)x_, (int)y_, textureHandle_, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
    }
    else {
        Novice::DrawSprite((int)(x_ + width_), (int)y_, textureHandle_, -1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
    }
}