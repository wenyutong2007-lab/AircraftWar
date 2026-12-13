#include "game.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr double PlayerSpeed[] = {340.0, 485.0, 650.0}; // 像素 / 秒
constexpr double BulletSpeed = 820.0;
constexpr double EnemySpeed[] = {165.0, 225.0, 310.0};
constexpr int ShotIntervalMs[] = {240, 155, 100};
constexpr int SpawnIntervalMs[] = {1150, 850, 600};

// 坐标都是中心点。投影在横、纵两个方向都重叠时，两个矩形相交。
bool overlaps(Point a, double aw, double ah, Point b, double bw, double bh)
{
    return std::abs(a.x - b.x) * 2 < aw + bw
        && std::abs(a.y - b.y) * 2 < ah + bh;
}
}

Game::Game(unsigned seed) : random(seed) {}

void Game::setOptions(GameOptions values)
{
    auto validIndex = [](int value) { return value >= 0 && value <= 2 ? value : 1; };
    preferences = {validIndex(values.difficulty), validIndex(values.movement),
                   validIndex(values.fireRate)};
    fireWaitMs = std::min(fireWaitMs, ShotIntervalMs[preferences.fireRate]);
    spawnWaitMs = std::min(spawnWaitMs, SpawnIntervalMs[preferences.difficulty]);
}

void Game::startRound()
{
    playerPosition = {Width / 2.0, 720.0};
    beaconPosition = {};
    currentScore = 0;
    energyCells = 0;
    beaconRemainingMs = 0;
    fireWaitMs = 0;
    spawnWaitMs = 200;
    enemiesSpawned = 0;
    bulletList.clear();
    enemyList.clear();
    effectList.clear();
    currentScreen = Screen::Playing;
}

void Game::pause()
{
    if (currentScreen == Screen::Playing)
        currentScreen = Screen::Paused;
}

void Game::resume()
{
    if (currentScreen == Screen::Paused)
        currentScreen = Screen::Playing;
}

void Game::returnToMenu()
{
    currentScreen = Screen::Menu;
}

Point Game::muzzle() const
{
    return {playerPosition.x, playerPosition.y - PlayerHeight / 2.0};
}

void Game::deployBeacon()
{
    if (currentScreen != Screen::Playing || energyCells < EnergyNeeded || beaconRemainingMs > 0)
        return;
    beaconPosition = muzzle();
    beaconRemainingMs = BeaconDurationMs;
    energyCells = 0;
}

void Game::fire()
{
    if (currentScreen != Screen::Playing || fireWaitMs > 0)
        return;
    // 只选择新子弹的起点。已经在飞的子弹继续沿原轨迹移动。
    const Point origin = beaconRemainingMs > 0 ? beaconPosition : muzzle();
    bulletList.push_back({origin.x, origin.y - BulletHeight / 2.0});
    fireWaitMs = ShotIntervalMs[preferences.fireRate];
}

void Game::advance(int elapsedMs, const Input &input)
{
    // 分成小步检测碰撞，避免窗口卡顿时高速子弹一下穿过敌机。
    while (elapsedMs > 0 && currentScreen == Screen::Playing) {
        const int ms = std::min(10, elapsedMs);
        step(ms, input);
        elapsedMs -= ms;
    }
}

void Game::movePlayer(double seconds, const Input &input)
{
    const int dx = int(input.right) - int(input.left);
    const int dy = int(input.down) - int(input.up);
    const double distance = PlayerSpeed[preferences.movement] * seconds / (dx && dy ? std::sqrt(2.0) : 1.0);
    const double side = PlayerWidth / 2.0 + 12.0;
    const double end = PlayerHeight / 2.0 + 12.0;
    playerPosition.x = std::clamp(playerPosition.x + dx * distance, side, Width - side);
    playerPosition.y = std::clamp(playerPosition.y + dy * distance, end, Height - end);
}

void Game::spawnEnemy()
{
    // 前三架走中路，第一次试玩时在起点就能攒满信标。之后横坐标随机。
    double x = Width / 2.0;
    if (enemiesSpawned >= 3) {
        std::uniform_int_distribution<int> lane(66, Width - 66);
        x = lane(random);
    }
    enemyList.push_back({x, -EnemyHeight / 2.0});
    ++enemiesSpawned;
    spawnWaitMs += SpawnIntervalMs[preferences.difficulty];
}

void Game::resolveHits()
{
    for (auto shot = bulletList.begin(); shot != bulletList.end();) {
        const auto hit = std::find_if(enemyList.begin(), enemyList.end(), [&](Point enemy) {
            return overlaps(*shot, BulletWidth * 0.65, BulletHeight,
                            enemy, EnemyWidth * 0.82, EnemyHeight * 0.8);
        });
        if (hit == enemyList.end()) {
            ++shot;
            continue;
        }
        effectList.push_back({*hit, EffectDurationMs});
        enemyList.erase(hit);
        shot = bulletList.erase(shot);
        currentScore += PointsPerEnemy;
        if (beaconRemainingMs == 0)
            energyCells = std::min(EnergyNeeded, energyCells + 1);
    }

    // 机身判定框略小于素材，擦过机翼时还有躲避空间。
    for (const Point enemy : enemyList) {
        if (overlaps(playerPosition, PlayerWidth * 0.54, PlayerHeight * 0.62,
                     enemy, EnemyWidth * 0.72, EnemyHeight * 0.68)) {
            currentScreen = Screen::GameOver;
            return;
        }
    }
}

void Game::step(int ms, const Input &input)
{
    const double seconds = ms / 1000.0;
    beaconRemainingMs = std::max(0, beaconRemainingMs - ms);
    fireWaitMs = std::max(0, fireWaitMs - ms);
    movePlayer(seconds, input);
    if (input.fire)
        fire();

    spawnWaitMs -= ms;
    if (spawnWaitMs <= 0)
        spawnEnemy();
    for (Point &enemy : enemyList)
        enemy.y += EnemySpeed[preferences.difficulty] * seconds;
    for (Point &bullet : bulletList)
        bullet.y -= BulletSpeed * seconds;
    for (HitEffect &effect : effectList)
        effect.remainingMs -= ms;

    bulletList.erase(std::remove_if(bulletList.begin(), bulletList.end(), [](Point shot) {
        return shot.y + BulletHeight / 2.0 < 0;
    }), bulletList.end());
    enemyList.erase(std::remove_if(enemyList.begin(), enemyList.end(), [](Point enemy) {
        return enemy.y - EnemyHeight / 2.0 > Height;
    }), enemyList.end());
    effectList.erase(std::remove_if(effectList.begin(), effectList.end(), [](const HitEffect &fx) {
        return fx.remainingMs <= 0;
    }), effectList.end());
    resolveHits();
}
