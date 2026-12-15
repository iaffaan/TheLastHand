#include "enemy_system.hpp"

#include <algorithm>
#include <cmath>

void UpdateEnemies(GameState& state, float dt) {
    if (state.phase != Phase::Wave) return;

    auto& enemies = state.enemies;
    for (auto& enemy : enemies) enemy.Update(dt);

    // Reaching the exit takes precedence over a kill in the same frame.
    const auto removed = std::remove_if(enemies.begin(), enemies.end(), [&](const Enemy& enemy) {
        if (enemy.ReachedEnd()) {
            state.lives = std::max(0, state.lives - 1);
            return true;
        }
        if (!enemy.IsDead()) return false;
        state.coins += static_cast<int>(std::lround(enemy.Def().coins * state.coinMult));
        return true;
    });
    enemies.erase(removed, enemies.end());
}
