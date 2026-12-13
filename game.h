#ifndef GAME_H
#define GAME_H

#include <random>
#include <vector>

struct Point {
    double x = 0;
    double y = 0;
};

struct Input {
    bool left = false;
    bool right = false;
    bool up = false;
    bool down = false;
    bool fire = false;
};

struct HitEffect {
    Point position;
    int remainingMs;
};

enum class Screen { Menu, Playing, Paused, GameOver };

struct GameOptions {
    int difficulty = 1;  // 0 简单，1 普通，2 困难
    int movement = 1;
    int fireRate = 1;
};

class Game {
public:
    // 在这里调整规则。画面坐标以 A 的 1440 × 900 画板为准。
    static constexpr int Width = 1440;
    static constexpr int Height = 900;
    static constexpr int PointsPerEnemy = 100;
    static constexpr int EnergyNeeded = 3;
    static constexpr int BeaconDurationMs = 4000;
    static constexpr int PlayerWidth = 132;
    static constexpr int PlayerHeight = 138;
    static constexpr int EnemyWidth = 101;
    static constexpr int EnemyHeight = 88;
    static constexpr int BulletWidth = 18;
    static constexpr int BulletHeight = 27;
    static constexpr int EffectDurationMs = 220;

    explicit Game(unsigned seed = std::random_device{}());
    void setOptions(GameOptions values);
    GameOptions options() const { return preferences; }
    void startRound();
    void pause();
    void resume();
    void returnToMenu();
    void advance(int elapsedMs, const Input &input);
    void fire();
    void deployBeacon();

    Screen screen() const { return currentScreen; }
    const Point &player() const { return playerPosition; }
    Point muzzle() const;
    int score() const { return currentScore; }
    int energy() const { return energyCells; }
    const Point &beacon() const { return beaconPosition; }
    int beaconMs() const { return beaconRemainingMs; }
    const std::vector<Point> &bullets() const { return bulletList; }
    const std::vector<Point> &enemies() const { return enemyList; }
    const std::vector<HitEffect> &effects() const { return effectList; }

private:
    void step(int ms, const Input &input);
    void movePlayer(double seconds, const Input &input);
    void spawnEnemy();
    void resolveHits();

    GameOptions preferences;
    std::mt19937 random;
    Screen currentScreen = Screen::Menu;
    Point playerPosition;
    Point beaconPosition;
    int currentScore = 0;
    int energyCells = 0;
    int beaconRemainingMs = 0;
    int fireWaitMs = 0;
    int spawnWaitMs = 0;
    int enemiesSpawned = 0;
    std::vector<Point> bulletList;
    std::vector<Point> enemyList;
    std::vector<HitEffect> effectList;
};

#endif
