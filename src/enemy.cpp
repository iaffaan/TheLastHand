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
    if (amount <= 0.0f) return;
    const auto it = def_->resist.find(damageType);
    const float resist = it == def_->resist.end() ? 0.0f : it->second;
    hp_ -= std::max(kMinDamageDealt, amount * (1.0f - resist) - def_->armor);
}

void Enemy::ApplySlow(float factor, float duration) {
    if (factor <= 0.0f || duration <= 0.0f || factor < slowFactor_) return;
    slowFactor_ = std::min(factor, 1.0f);
    slowTimeLeft_ = duration;
}

void Enemy::Draw(const Assets& assets) const {
    if (assets.DrawSprite("enemy_" + def_->id, pos_, def_->radius * 2.0f)) return;
    Color c{(unsigned char)def_->color[0], (unsigned char)def_->color[1],
            (unsigned char)def_->color[2], 255};
    DrawCircleV(pos_, def_->radius, c);
}
