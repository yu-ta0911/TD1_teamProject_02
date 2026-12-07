#pragma once
#include <Novice.h>

class Bullet {
public:
    void Initialize();
    void Shoot(float startX, float startY, bool isFacingRight);
    void Update(int windowWidth);
    void Draw();

    void SetTexture(int textureHandle) { textureHandle_ = textureHandle; }

    bool IsActive() const { return isActive_; }
    void Deactivate() { isActive_ = false; }

    float GetX() const { return x_; }
    float GetY() const { return y_; }
    int GetWidth() const { return width_; }
    int GetHeight() const { return height_; }

private:
    float x_ = 0.0f;
    float y_ = 0.0f;
    float speed_ = 16.0f;
    int width_ = 32;
    int height_ = 32;

    bool isFacingRight_ = true;
    bool isActive_ = false;
    int textureHandle_ = 0;
};