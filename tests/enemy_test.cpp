#include "enemy_system.hpp"

#include <cmath>
#include <iostream>

namespace {
int failures = 0;

void Check(bool ok, const char* name) {
    std::cout << (ok ? "[PASS] " : "[FAIL] ") << name << '\n';
    if (!ok) ++failures;
}

bool Near(float a, float b) {
    return std::abs(a - b) < 0.0001f;
}

void TestDamage() {
    const Path path({{0, 0}, {100, 0}});
    EnemyDef def;
    def.hp = 50;
    def.armor = 3;
    def.resist = {{"ice", 0.5f}, {"fire", -0.5f}};
    Enemy enemy(def, path);
    enemy.TakeDamage(0, "ice");
    enemy.TakeDamage(-5, "fire");
    Check(enemy.Hp() == 50, "Ignore nonpositive hits");
    enemy.TakeDamage(10, "ice");
    Check(enemy.Hp() == 48, "Resistance before armor");
    enemy.TakeDamage(10, "fire");
    Check(enemy.Hp() == 36, "Negative resistance");
    enemy.TakeDamage(10, "other");
    Check(enemy.Hp() == 29, "Armor alone");
    enemy.TakeDamage(1, "ice");
    Check(enemy.Hp() == 28, "Minimum damage");
}

void TestMovement() {
    const Path path({{0, 0}, {1, 0}, {1, 0}, {1, 2}, {5, 2}});
    EnemyDef def;
    def.speed = 100;
    Enemy runner(def, path);
    runner.Update(0.05f);
    Check(Near(runner.Position().x, 3) && Near(runner.Position().y, 2) &&
          Near(runner.DistanceTravelled(), 5), "Multiple corners in one frame");
    runner.Update(0.05f);
    runner.Update(0.05f);
    Check(runner.ReachedEnd() && runner.Position().x == 5 && runner.Position().y == 2 &&
          Near(runner.DistanceTravelled(), 7), "Stop at exit");

    const Path straight({{0, 0}, {100, 0}});
    Enemy slow(def, straight);
    slow.ApplySlow(0.5f, 0.1f);
    slow.ApplySlow(0.2f, 1);
    slow.ApplySlow(0.9f, 0);
    slow.Update(0.05f);
    Check(Near(slow.Position().x, 2.5f), "Ignore weak and invalid slows");
    slow.ApplySlow(0.5f, 0.1f);
    slow.Update(0.05f);
    slow.Update(0.05f);
    Check(Near(slow.Position().x, 7.5f), "Equal slow refreshes");
    slow.Update(0.05f);
    Check(Near(slow.Position().x, 12.5f), "Resume normal speed");
    slow.ApplySlow(0.3f, 1);
    slow.ApplySlow(0.8f, 0.025f);
    slow.Update(0.05f);
    Check(Near(slow.Position().x, 15.5f), "Stronger slow expires mid-frame");
}

void TestUpkeep() {
    GameData data;
    LevelDef level;
    level.id = "test";
    level.path = {{0, 0}, {10, 0}};
    data.levels.push_back(level);
    RunDef run;
    run.levels = {level.id};
    GameState state(data, run, 42);
    state.lives = 1;
    state.coinMult = 1.5f;
    EnemyDef first, last, killed, fast;
    first.speed = 20;
    last.speed = 40;
    killed.coins = 3;
    fast.speed = 200;
    for (const auto* def : {&first, &killed, &fast, &last, &fast, &killed})
        state.enemies.emplace_back(*def, state.path);
    for (int i : {1, 2, 5}) state.enemies[i].TakeDamage(100, "fire");

    UpdateEnemies(state, 0.05f);
    Check(state.enemies.size() == 6 && state.coins == 0, "Wait for wave");
    state.phase = Phase::Wave;
    UpdateEnemies(state, 0.05f);
    Check(state.lives == 0 && state.phase == Phase::Wave, "Clamp lives without changing phase");
    Check(state.coins == 10, "Round each kill and exclude exits");
    Check(state.enemies.size() == 2 && &state.enemies[0].Def() == &first &&
          &state.enemies[1].Def() == &last && Near(state.enemies[1].Position().x, 2),
          "Preserve survivor order");
    UpdateEnemies(state, 0.05f);
    Check(state.coins == 10, "No duplicate payout");
}
}  // namespace

int main() {
    TestDamage();
    TestMovement();
    TestUpkeep();
    return failures == 0 ? 0 : 1;
}
