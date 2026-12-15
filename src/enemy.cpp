#include "enemy.hpp"

#include <algorithm>
#include <cmath>

// Try it with:  ./build/the_last_hand --preview meadow   (the enemy should walk the path)

Enemy::Enemy(const EnemyDef& def, const Path& path)
    : def_(&def), path_(&path), pos_(path.Points().front()), hp_(static_cast<float>(def.hp)) {}

void Enemy::Update(float dt) {
    if (reachedEnd_ || dt <= 0.0f) return;

    // A slow may expire partway through this frame.
    const float slowed = std::min(dt, slowTimeLeft_);
    float remaining = def_->speed * (dt - slowed * slowFactor_);
    slowTimeLeft_ -= slowed;
    if (slowTimeLeft_ == 0.0f) slowFactor_ = 0.0f;

    const auto& points = path_->Points();
    while (nextPoint_ < points.size()) {
        const Vector2 target = points[nextPoint_];
        const float dx = target.x - pos_.x;
        const float dy = target.y - pos_.y;
        const float distance = std::hypot(dx, dy);
        if (remaining < distance) {
            const float fraction = remaining / distance;
            pos_.x += dx * fraction;
            pos_.y += dy * fraction;
            travelled_ += remaining;
            return;
        }

        // Carry unused distance around the corner, including repeated points.
        pos_ = target;
        travelled_ += distance;
        remaining -= distance;
        ++nextPoint_;
    }
    reachedEnd_ = true;
}

void Enemy::TakeDamage(float amount, const std::string& damageType) {
    (void)amount; (void)damageType;
    // TODO(enemy): lower hp_ using armor and resist (formula in enemy.hpp).
}

void Enemy::ApplySlow(float factor, float duration) {
    (void)factor; (void)duration;
    // TODO(enemy): see the comment in enemy.hpp (a stronger slow replaces a weaker one).
}

void Enemy::Draw(const Assets& assets) const {
    if (assets.DrawSprite("enemy_" + def_->id, pos_, def_->radius * 2.0f)) return;
    Color c{(unsigned char)def_->color[0], (unsigned char)def_->color[1],
            (unsigned char)def_->color[2], 255};
    DrawCircleV(pos_, def_->radius, c);
}
