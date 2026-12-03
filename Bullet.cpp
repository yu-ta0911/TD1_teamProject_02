#include "Bullet.h"

void Bullet::Initialize() {
    // 画像のパスはプロジェクトのフォルダ構成に合わせて変更してください
    textureHandle_ = Novice::LoadTexture("./Resources/images/bullet.png");
    isActive_ = false;
}

void Bullet::Shoot(float startX, float startY, bool isFacingRight) {
    // すでに発射中なら撃てない（単発仕様の場合）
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

    // 向きに応じて移動
    if (isFacingRight_) {
        x_ += speed_;
    }
    else {
        x_ -= speed_;
    }

    // 画面外に出たら消す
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
        // 左向きの場合は画像を左右反転させて描画（座標をwidth分ずらす）
        Novice::DrawSprite((int)(x_ + width_), (int)y_, textureHandle_, -1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
    }
}