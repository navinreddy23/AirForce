#ifndef GAME_H
#define GAME_H

#include <SFML/Graphics.hpp>
#include <memory>
#include <vector>

#include "boss.h"
#include "bullet.h"
#include "coin.h"
#include "enemy.h"
#include "explosion.h"
#include "hud.h"
#include "level_manager.h"
#include "missile.h"
#include "particles.h"
#include "player.h"
#include "sky.h"

typedef struct
{
    bool showInitMenu = true;
    int highScore = 0;
    bool pause = false;
    bool newGame = false;
    bool gameOver = false;
} game_menu_interface_t;

typedef game_menu_interface_t interface_t;


class Game : LevelManager
{
public:
    Game();
    void Run(void);

private:
    void Init(sf::RenderWindow* window);
    void ResetGame(Player& Player);

    // One fixed logic step.
    void Update(Player& Player, const input_t& input, sf::Time step);
    void Render(Player& Player, sf::RenderWindow* window);

    void HandleBullets(Player& Player, sf::Time step);
    void HandleMissiles(Player& Player, sf::Time step);
    void HandleEnemy(sf::Time step, Player& Player);
    void HandleBoss(sf::Time step, Player& Player);
    void HandleCoins(Player& Player);

    void HandleEnemyBulletCollision(void);
    void HandlePlayerEnemyCollision(Player& Player);
    void HandlePlayerBulletCollison(Player& Player);
    void HandlePlayerCoinCollision(Player& Player);
    void HandleMissileCollisions(Player& Player);

    // Single pass that drops everything marked dead. Replaces seven erase(begin() + i)
    // loops that never decremented i, so each removal skipped the following element --
    // silently missing collisions and leaking spent bullets.
    void SweepDeadEntities(void);

    void AddExplosion(sf::FloatRect bounds, float scale = 1.0f);
    void SpawnEnemy(void);
    void SpawnCoins(void);
    void SpawnBoss(void);

    bool CheckCollision(const sf::Sprite& first, const sf::Sprite& second) const;

    // Nearest enemy (or the boss) to a point, for missile homing.
    bool FindMissileTarget(sf::Vector2f from, sf::Vector2f& target) const;

    void CheckEnemyLives(void);
    bool IsGameOver(Player& Player);

    void UpdateHighScore(void);
    void UpdateLevel(void);

    // Score routed through the combo multiplier, with the earned amount floating up from
    // where it happened.
    void Award(int basePoints, sf::Vector2f at);
    void RegisterKill(sf::Vector2f at);
    void UpdateCombo(void);
    void BreakCombo(void);

    void TriggerScreenShake(float magnitude, int ticks);

    int LoadHighScore(void) const;
    void SaveHighScore(void) const;

    void ClearEntities(void);

    int _score = 0;
    int _highScore = 0;
    interface_t* _gameState = nullptr;

    sf::Vector2f _viewSize;
    sf::VideoMode _vm;

    // Both need the view size, so they are built in Init rather than at construction.
    std::unique_ptr<Hud> _hud;
    std::unique_ptr<Sky> _sky;

    ParticleField _particles;

    std::vector <std::unique_ptr<Bullet>> _bulletList;
    std::vector <std::unique_ptr<Enemy>> _enemyList;
    std::vector <std::unique_ptr<Explosion>> _explosionList;
    std::vector <std::unique_ptr<Coin>> _coinList;
    std::vector <std::unique_ptr<Missile>> _missileList;

    // At most one boss at a time.
    std::unique_ptr<Boss> _boss;

    levels_t _currentLevel = LEVEL_1;

    // MAX_LEVELS is used as "none yet", so the level 1 banner fires on the first update.
    levels_t _bannerLevel = MAX_LEVELS;
    levels_t _bossSpawnedForLevel = MAX_LEVELS;

    // Spawn timing. These were function-level statics, so a new game inherited the
    // previous game's part-elapsed timers.
    sf::Clock _enemySpawnClock;
    sf::Clock _coinSpawnClock;
    sf::Int32 _enemySpawnIntervalMs = 0;
    sf::Int32 _coinSpawnIntervalMs = 0;
    bool _enemyClockStarted = false;
    bool _coinClockStarted = false;

    bool _deathSequenceStarted = false;

    int _shakeTicks = 0;
    float _shakeMagnitude = 0;

    // Kill streak. Consecutive kills raise the multiplier; letting an enemy past, or simply
    // going quiet for a while, drops it back to 1.
    int _comboKills = 0;
    int _comboTicks = 0;
};

#endif // GAME_H
