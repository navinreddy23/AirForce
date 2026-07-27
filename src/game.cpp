#include "game.h"

#include <algorithm>
#include <cmath>
#include <fstream>

#include "assets.h"
#include "menu.h"
#include "rng.h"

#define RESOLUTION_X 1280
#define RESOLUTION_Y 720

#define FPS 60.0f

// Score awarded for a hit, and the bonus for finishing an enemy off.
#define SCORE_PER_HIT   1
#define SCORE_PER_KILL  5

// Longest catch-up the fixed-step loop will attempt in one frame. Without this, returning
// from the menu (or dragging the window) queues seconds of elapsed time and the game
// fast-forwards through it.
#define MAX_CATCHUP_MS  250

#define SHAKE_HIT_MAGNITUDE     7.0f
#define SHAKE_HIT_TICKS         14
#define SHAKE_MISSILE_MAGNITUDE 9.0f
#define SHAKE_MISSILE_TICKS     18
#define SHAKE_BOSS_MAGNITUDE    16.0f
#define SHAKE_BOSS_TICKS        40

// Missile damage. The direct hit clears the highest regular enemy health in the level
// table (7), so a missile that connects always destroys a normal aircraft; splash is a
// serious wound rather than a kill. Ammunition is scarce, so a missile has to be decisive.
#define MISSILE_DIRECT_DAMAGE   8
#define MISSILE_SPLASH_DAMAGE   3

// Kill streak. Every COMBO_KILLS_PER_STEP consecutive kills adds 1x, up to COMBO_MAX. The
// window is generous enough to survive a gap between spawns, but not idling.
#define COMBO_WINDOW_TICKS   170
#define COMBO_KILLS_PER_STEP 3
#define COMBO_MAX            4

#define HIGHSCORE_FILE "highscore.txt"

Game::Game()
{

}

void Game::Init(sf::RenderWindow* window)
{
    _viewSize.x = RESOLUTION_X;
    _viewSize.y = RESOLUTION_Y;

    _vm.width = _viewSize.x;
    _vm.height = _viewSize.y;

    window->create(_vm, "AirForce");
    window->setFramerateLimit(FPS);

    _hud = std::make_unique<Hud>(_viewSize);
    _sky = std::make_unique<Sky>(_viewSize);
    _sky->SetLevel(_currentLevel);
}

void Game::Run(void)
{
    sf::RenderWindow window;
    Init(&window);

    interface_t gameState;
    _gameState = &gameState;

    _highScore = LoadHighScore();
    gameState.highScore = _highScore;

    //Game objects
    Menu Menu(&window, _viewSize);
    Controller Controller;
    Player Player(_viewSize);

    //Initial menu
    gameState.showInitMenu = true;
    Menu.Run(&gameState);
    gameState.showInitMenu = false;

    // Fixed logic step. Deliberately 60 Hz so step.asMilliseconds() is 16, exactly the
    // value the movement constants were tuned against -- the timing is now driven by a
    // real clock instead of assuming every frame took precisely one sixtieth of a second.
    const sf::Time step = sf::seconds(1.0f / FPS);
    sf::Clock clock;
    sf::Time accumulator;

    while (window.isOpen())
    {
        // Exactly one poll per frame. The old loop polled twice and called Player::Update
        // twice, so half the key events were consumed by the poll that ignored them.
        input_t input = Controller.PollGameInput(&window);

        if (input.pausePressed)
            gameState.pause = true;

        if (gameState.newGame)
        {
            ResetGame(Player);
            gameState.newGame = false;
        }

        accumulator += clock.restart();

        if (accumulator > sf::milliseconds(MAX_CATCHUP_MS))
            accumulator = sf::milliseconds(MAX_CATCHUP_MS);

        input_t stepInput = input;

        while (accumulator >= step)
        {
            if (!gameState.pause)
                Update(Player, stepInput, step);

            // One press must not launch a missile once per catch-up step.
            stepInput.launchMissile = false;

            accumulator -= step;
        }

        Render(Player, &window);

        // Losing the last life plays out on screen -- the wreck is shown while the loop
        // keeps rendering -- and only then does the menu appear. DisplayDead() used to
        // block in a spin loop here with the window frozen.
        if (Player.GetLivesCount() < 1 && !gameState.pause)
        {
            if (!_deathSequenceStarted)
            {
                _deathSequenceStarted = true;
                Player.PlayGameOverSound();
                Player.StartDeathSequence();

                // The aircraft used to simply swap to the wreck sprite. It now goes down
                // properly: a cluster of blasts across the hull, a shower of debris and a
                // heavy shake.
                const sf::FloatRect hull = Player.GetSprite().getGlobalBounds();
                const sf::Vector2f centre(hull.left + hull.width / 2.0f,
                                          hull.top + hull.height / 2.0f);

                for (int i = 0; i < 4; i++)
                {
                    sf::FloatRect fragment;
                    fragment.left = hull.left + rng::Float(0, hull.width);
                    fragment.top = hull.top + rng::Float(0, hull.height);
                    fragment.width = 0;
                    fragment.height = 0;
                    AddExplosion(fragment, 1.7f);
                }

                _particles.Emit(centre, PARTICLE_DEBRIS, 45);
                TriggerScreenShake(SHAKE_BOSS_MAGNITUDE, SHAKE_BOSS_TICKS);
                BreakCombo();
            }

            if (Player.IsDeathSequenceComplete())
            {
                _deathSequenceStarted = false;
                SaveHighScore();

                IsGameOver(Player);
                gameState.newGame = true;

                Menu.Run(&gameState);

                // Time spent in the menu is not game time.
                clock.restart();
                accumulator = sf::Time::Zero;
            }
        }
        else if (gameState.pause)
        {
            Menu.Run(&gameState);

            // Note: Player::ResetState() is deliberately not called here. The old code
            // called it after every pause, which reset _moveDistance and quietly threw
            // away every speed upgrade the player had collected. Held-state input means
            // there is no stale movement flag left to clear.
            clock.restart();
            accumulator = sf::Time::Zero;
        }
    }

    SaveHighScore();

    // Release cached textures while the window -- and so the GL context -- is still alive.
    ClearEntities();
    assets::Clear();
}

void Game::Update(Player& Player, const input_t& input, sf::Time step)
{
    _sky->Update(step);

    Player.Update(input, step);

    // Engine wash, so the aircraft looks driven rather than dragged along.
    if (Player.GetLivesCount() > 0)
    {
        const sf::FloatRect hull = Player.GetSprite().getGlobalBounds();
        _particles.Emit(sf::Vector2f(hull.left + hull.width * 0.18f,
                                     hull.top + hull.height * 0.62f),
                        PARTICLE_EXHAUST, 2);
    }

    HandleBullets(Player, step);
    HandleMissiles(Player, step);
    HandleEnemy(step, Player);
    HandleBoss(step, Player);
    HandleCoins(Player);

    SweepDeadEntities();

    _particles.Update(step);

    UpdateCombo();
    UpdateLevel();
    UpdateHighScore();

    if (_shakeTicks > 0)
        _shakeTicks--;

    _hud->Update();
    _hud->SetCombo(1 + std::min(_comboKills / COMBO_KILLS_PER_STEP, COMBO_MAX - 1));
    _hud->SetStats(Player.GetLivesCount(), _score, _highScore,
                   static_cast<int>(_currentLevel) + 1, Player.GetMissileAmmo());
}

void Game::Render(Player& Player, sf::RenderWindow* window)
{
    window->clear(sf::Color::White);

    // The world is drawn through an offset view when shaking; the HUD is drawn through the
    // default view afterwards so the readouts stay still.
    sf::View worldView = window->getDefaultView();

    if (_shakeTicks > 0)
    {
        worldView.move(rng::Float(-_shakeMagnitude, _shakeMagnitude),
                       rng::Float(-_shakeMagnitude, _shakeMagnitude));
    }

    window->setView(worldView);

    _sky->Draw(window);

    for (auto &coinIterator : _coinList)
        coinIterator->Draw(window);

    Player.Draw(window);

    for (auto &bulletIterator : _bulletList)
        bulletIterator->Draw(window);

    for (auto &missileIterator : _missileList)
        missileIterator->Draw(window);

    for (auto &enemyIterator : _enemyList)
        enemyIterator->Draw(window);

    if (_boss)
        _boss->Draw(window);

    // Drawn last so blasts and sparks sit on top of whatever produced them.
    for (auto &explosionIterator : _explosionList)
        explosionIterator->Draw(window);

    _particles.Draw(window);

    window->setView(window->getDefaultView());
    _hud->Draw(window);

    window->display();
}

void Game::ClearEntities(void)
{
    _bulletList.clear();
    _missileList.clear();
    _explosionList.clear();
    _enemyList.clear();
    _coinList.clear();
    _boss.reset();
    _particles.Clear();
}

void Game::ResetGame(Player& Player)
{
    ClearEntities();

    Player.ResetLives();
    Player.ResetState();

    _gameState->gameOver = false;
    _score = 0;
    _currentLevel = LEVEL_1;

    // Re-show the level banner and let the level 4 boss appear again on a fresh run.
    _bannerLevel = MAX_LEVELS;
    _bossSpawnedForLevel = MAX_LEVELS;

    // Spawn timers restart with the game. They were function-level statics, so a new game
    // began with whatever fraction of an interval was left over from the previous one.
    _enemyClockStarted = false;
    _coinClockStarted = false;

    _shakeTicks = 0;
    _deathSequenceStarted = false;

    _comboKills = 0;
    _comboTicks = 0;

    _hud->Clear();
    _sky->SetLevel(_currentLevel);
}

void Game::UpdateHighScore(void)
{
    if (_score > _highScore)
    {
        _highScore = _score;
        _gameState->highScore = _highScore;
    }
}

bool Game::IsGameOver(Player& Player)
{
    if (Player.GetLivesCount() < 1)
    {
        _gameState->gameOver = true;
        return true;
    }

    return false;
}

void Game::UpdateLevel(void)
{
    _currentLevel = LevelManager::GetLevel(_score);

    if (_bannerLevel != _currentLevel)
    {
        _bannerLevel = _currentLevel;
        _hud->ShowLevelBanner(static_cast<int>(_currentLevel) + 1);
        _sky->SetLevel(_currentLevel);
    }

    SpawnBoss();
}

void Game::Award(int basePoints, sf::Vector2f at)
{
    const int multiplier = 1 + std::min(_comboKills / COMBO_KILLS_PER_STEP, COMBO_MAX - 1);
    const int points = basePoints * multiplier;

    _score += points;

    // Only worth a popup for meaningful amounts; a stream of "+1"s from individual bullet
    // hits would bury the screen in text.
    if (basePoints >= SCORE_PER_KILL)
    {
        _hud->AddPopup(at, "+" + std::to_string(points),
                       multiplier > 1 ? sf::Color(255, 190, 80) : sf::Color(255, 255, 255));
    }
}

void Game::RegisterKill(sf::Vector2f at)
{
    _comboKills++;
    _comboTicks = COMBO_WINDOW_TICKS;

    Award(SCORE_PER_KILL, at);
}

void Game::UpdateCombo(void)
{
    if (_comboTicks > 0 && --_comboTicks == 0)
        _comboKills = 0;
}

void Game::BreakCombo(void)
{
    _comboKills = 0;
    _comboTicks = 0;
}

void Game::SpawnBoss(void)
{
    if (_boss || _bossSpawnedForLevel == _currentLevel)
        return;

    if (GetValue(BOSS_HP, _currentLevel) <= 0.0f)
        return;

    _bossSpawnedForLevel = _currentLevel;
    _boss = std::make_unique<Boss>(_viewSize, _currentLevel);
}

void Game::TriggerScreenShake(float magnitude, int ticks)
{
    // Keep the strongest shake currently in flight rather than replacing it with a weaker one.
    if (ticks > _shakeTicks)
        _shakeTicks = ticks;

    if (magnitude > _shakeMagnitude || _shakeTicks == 0)
        _shakeMagnitude = magnitude;
}

void Game::HandleBullets(Player& Player, sf::Time step)
{
    for (auto &bulletIterator : _bulletList)
        bulletIterator->Update(step, _currentLevel);

    if (Player.IsTriggerPressed())
    {
        std::unique_ptr<Bullet> BulletPtr = std::make_unique<Bullet>();
        BulletPtr->SetPosition(Player.GetPosition());
        BulletPtr->SetOwner(PLAYERS_BULLET);
        _bulletList.emplace_back(std::move(BulletPtr));
        Player.BulletFired();
    }

    if (Player.IsMissileRequested())
    {
        std::unique_ptr<Missile> MissilePtr =
            std::make_unique<Missile>(Player.GetPosition(), PLAYERS_MISSILE, _viewSize);
        _missileList.emplace_back(std::move(MissilePtr));
        Player.MissileFired();
    }

    for (auto &bulletIterator : _bulletList)
    {
        if (bulletIterator->GetPosition().x >= _viewSize.x || bulletIterator->GetPosition().x < 0)
            bulletIterator->Invalidate();
    }

    HandlePlayerBulletCollison(Player);
}

void Game::HandleMissiles(Player& Player, sf::Time step)
{
    // Enemy missiles chase the middle of the aircraft, not its muzzle.
    const sf::FloatRect playerBounds = Player.GetSprite().getGlobalBounds();
    const sf::Vector2f playerCentre(playerBounds.left + playerBounds.width / 2.0f,
                                    playerBounds.top + playerBounds.height / 2.0f);

    for (auto &missileIterator : _missileList)
    {
        if (missileIterator->GetOwner() == PLAYERS_MISSILE)
        {
            sf::Vector2f target;
            const bool hasTarget = FindMissileTarget(missileIterator->GetPosition(), target);
            missileIterator->Update(step, target, hasTarget);
        }
        else
        {
            missileIterator->Update(step, playerCentre, Player.GetLivesCount() > 0);
        }
    }

    HandleMissileCollisions(Player);
}

bool Game::FindMissileTarget(sf::Vector2f from, sf::Vector2f& target) const
{
    bool found = false;
    float bestDistanceSquared = 0;

    auto consider = [&](sf::Vector2f candidate)
    {
        const float dx = candidate.x - from.x;
        const float dy = candidate.y - from.y;
        const float distanceSquared = dx * dx + dy * dy;

        if (!found || distanceSquared < bestDistanceSquared)
        {
            found = true;
            bestDistanceSquared = distanceSquared;
            target = candidate;
        }
    };

    for (const auto &enemyIterator : _enemyList)
    {
        if (enemyIterator->IsDead())
            continue;

        const sf::FloatRect bounds = enemyIterator->GetSprite().getGlobalBounds();
        consider(sf::Vector2f(bounds.left + bounds.width / 2.0f,
                              bounds.top + bounds.height / 2.0f));
    }

    if (_boss)
    {
        const sf::FloatRect bounds = _boss->GetSprite().getGlobalBounds();
        consider(sf::Vector2f(bounds.left + bounds.width / 2.0f,
                              bounds.top + bounds.height / 2.0f));
    }

    return found;
}

void Game::HandleMissileCollisions(Player& Player)
{
    for (auto &missileIterator : _missileList)
    {
        if (missileIterator->IsDead())
            continue;

        if (missileIterator->GetOwner() == ENEMYS_MISSILE)
        {
            if (CheckCollision(missileIterator->GetSprite(), Player.GetSprite()))
            {
                if (!Player.IsInvulnerable())
                {
                    Player.ReduceLife();
                    TriggerScreenShake(SHAKE_HIT_MAGNITUDE, SHAKE_HIT_TICKS);
                }

                AddExplosion(missileIterator->GetSprite().getGlobalBounds());
                missileIterator->Detonate();
            }

            continue;
        }

        // Player missile: find what it struck first.
        Enemy* struckEnemy = nullptr;
        bool struckBoss = false;

        for (auto &enemyIterator : _enemyList)
        {
            if (enemyIterator->IsDead())
                continue;

            if (CheckCollision(missileIterator->GetSprite(), enemyIterator->GetSprite()))
            {
                struckEnemy = enemyIterator.get();
                break;
            }
        }

        if (!struckEnemy && _boss &&
            CheckCollision(missileIterator->GetSprite(), _boss->GetSprite()))
        {
            struckBoss = true;
        }

        if (!struckEnemy && !struckBoss)
            continue;

        // The blast is centred on what was hit, not on the missile.
        //
        // This is the fix for missiles feeling useless. Detonation happens the instant the
        // sprites' boxes overlap, which on a head-on approach is ~127px from the centre of a
        // 182px-wide aircraft -- outside the old 90px radius. So the missile exploded at its
        // nose, the radius check found nothing within range, and a direct hit dealt no
        // damage whatsoever. Centring on the target means the thing you hit is always inside
        // the blast, and neighbours are measured from the point of impact rather than from
        // wherever the missile happened to stop.
        const sf::FloatRect struckBounds = struckEnemy
            ? struckEnemy->GetSprite().getGlobalBounds()
            : _boss->GetSprite().getGlobalBounds();

        const sf::Vector2f centre(struckBounds.left + struckBounds.width / 2.0f,
                                  struckBounds.top + struckBounds.height / 2.0f);
        const float radius = missileIterator->GetSplashRadius();

        AddExplosion(struckBounds, 2.0f);
        missileIterator->Detonate();
        TriggerScreenShake(SHAKE_MISSILE_MAGNITUDE, SHAKE_MISSILE_TICKS);

        // Direct hit, applied unconditionally to whatever was struck. Enough to destroy any
        // regular enemy outright at any level, which is what makes a scarce, ammo-limited
        // weapon worth firing instead of just holding the cannon down.
        _particles.Emit(centre, PARTICLE_SPARK, 22);

        if (struckEnemy)
            struckEnemy->ReduceLife(MISSILE_DIRECT_DAMAGE);
        else
            _boss->ReduceLife(MISSILE_DIRECT_DAMAGE);

        Award(SCORE_PER_HIT, centre);

        // Splash onto everything else caught in the blast, so firing into a cluster pays.
        auto withinBlast = [&](const sf::FloatRect& bounds)
        {
            const float dx = (bounds.left + bounds.width / 2.0f) - centre.x;
            const float dy = (bounds.top + bounds.height / 2.0f) - centre.y;
            return std::sqrt(dx * dx + dy * dy) <= radius;
        };

        for (auto &enemyIterator : _enemyList)
        {
            if (enemyIterator->IsDead() || enemyIterator.get() == struckEnemy)
                continue;

            if (!withinBlast(enemyIterator->GetSprite().getGlobalBounds()))
                continue;

            enemyIterator->ReduceLife(MISSILE_SPLASH_DAMAGE);
            Award(SCORE_PER_HIT, centre);
        }

        if (_boss && !struckBoss && withinBlast(_boss->GetSprite().getGlobalBounds()))
        {
            _boss->ReduceLife(MISSILE_SPLASH_DAMAGE);
            Award(SCORE_PER_HIT, centre);
        }

        // The blast also clears incoming fire, which gives a missile a defensive use.
        for (auto &bulletIterator : _bulletList)
        {
            if (bulletIterator->IsDead() || bulletIterator->GetOwner() != ENEMYS_BULLET)
                continue;

            if (withinBlast(bulletIterator->GetSprite().getGlobalBounds()))
                bulletIterator->Invalidate();
        }
    }
}

void Game::HandlePlayerBulletCollison(Player& Player)
{
    for (auto &bulletIterator : _bulletList)
    {
        if (bulletIterator->IsDead() || bulletIterator->GetOwner() != ENEMYS_BULLET)
            continue;

        if (!CheckCollision(bulletIterator->GetSprite(), Player.GetSprite()))
            continue;

        if (!Player.IsInvulnerable())
        {
            Player.ReduceLife();
            TriggerScreenShake(SHAKE_HIT_MAGNITUDE, SHAKE_HIT_TICKS);
        }

        bulletIterator->Invalidate();
    }
}

void Game::HandleCoins(Player& Player)
{
    HandlePlayerCoinCollision(Player);
    SpawnCoins();
}

void Game::SpawnCoins(void)
{
    if (!_coinClockStarted)
    {
        _coinSpawnClock.restart();
        _coinClockStarted = true;
        _coinSpawnIntervalMs = rng::Int(5000, 10000);
    }

    if (_coinSpawnClock.getElapsedTime().asMilliseconds() < _coinSpawnIntervalMs)
        return;

    _coinClockStarted = false;

    if (_coinList.size() < static_cast<size_t>(GetValue(MEDAL_COUNT, _currentLevel)))
        _coinList.push_back(std::make_unique<Coin>(_viewSize));
}

void Game::HandlePlayerCoinCollision(Player& Player)
{
    for (auto &coinIterator : _coinList)
    {
        if (coinIterator->IsDead())
            continue;

        if (!CheckCollision(coinIterator->GetSprite(), Player.GetSprite()))
            continue;

        Player.PlayCoinSound();

        const sf::FloatRect coinBounds = coinIterator->GetSprite().getGlobalBounds();
        const sf::Vector2f coinCentre(coinBounds.left + coinBounds.width / 2.0f,
                                      coinBounds.top + coinBounds.height / 2.0f);
        _particles.Emit(coinCentre, PARTICLE_SPARKLE, 16);

        // Coins now also stock the missile launcher, which is what makes missiles a
        // resource worth going out of your way for.
        if (coinIterator->GetCoinType() == SILVER_COIN)
        {
            Award(2, coinCentre);
            Player.IncreaseSpeed();
            Player.AddMissiles(1);
        }
        else
        {
            Award(3, coinCentre);
            Player.IncreaseLife();
            Player.AddMissiles(2);
        }

        coinIterator->Invalidate();
    }
}

void Game::HandleEnemy(sf::Time step, Player& Player)
{
    for (auto &enemyIterator : _enemyList)
    {
        enemyIterator->Update(step, Player.GetPosition(), _currentLevel);

        if (!enemyIterator->Fire())
            continue;

        if (enemyIterator->WantsMissile())
        {
            _missileList.push_back(std::make_unique<Missile>(
                enemyIterator->GetPosition(), ENEMYS_MISSILE, _viewSize));
        }
        else
        {
            std::unique_ptr<Bullet> BulletPtr = std::make_unique<Bullet>();
            BulletPtr->SetPosition(enemyIterator->GetPosition());
            BulletPtr->SetOwner(ENEMYS_BULLET);
            _bulletList.emplace_back(std::move(BulletPtr));
        }

        enemyIterator->HasFired();
    }

    SpawnEnemy();

    HandlePlayerEnemyCollision(Player);
    HandleEnemyBulletCollision();

    // An enemy that reaches the left edge got past the player.
    for (auto &enemyIterator : _enemyList)
    {
        if (enemyIterator->IsDead() || enemyIterator->GetPosition().x >= 0)
            continue;

        enemyIterator->Invalidate();
        BreakCombo();

        if (!Player.IsInvulnerable())
            Player.ReduceLife();
    }

    CheckEnemyLives();
}

void Game::SpawnEnemy(void)
{
    // The boss fight is a set piece: regular spawns pause until it is destroyed.
    if (_boss)
        return;

    if (!_enemyClockStarted)
    {
        _enemySpawnClock.restart();
        _enemyClockStarted = true;

        _enemySpawnIntervalMs = rng::Int(
            static_cast<int>(GetValue(ENEMY_SPAWN_MIN, _currentLevel)),
            static_cast<int>(GetValue(ENEMY_SPAWN_MAX, _currentLevel)));
    }

    if (_enemySpawnClock.getElapsedTime().asMilliseconds() < _enemySpawnIntervalMs)
        return;

    _enemyClockStarted = false;

    if (_enemyList.size() < static_cast<size_t>(GetValue(ENEMY_COUNT, _currentLevel)))
        _enemyList.emplace_back(std::make_unique<Enemy>(_viewSize, _currentLevel));
}

void Game::HandleBoss(sf::Time step, Player& Player)
{
    if (!_boss)
        return;

    _boss->Update(step, Player.GetPosition(), _currentLevel);

    if (_boss->Fire())
    {
        std::unique_ptr<Bullet> BulletPtr = std::make_unique<Bullet>();
        BulletPtr->SetPosition(_boss->GetPosition());
        BulletPtr->SetOwner(ENEMYS_BULLET);
        _bulletList.emplace_back(std::move(BulletPtr));
    }

    if (_boss->WantsMissile())
    {
        _missileList.push_back(std::make_unique<Missile>(
            _boss->GetPosition(), ENEMYS_MISSILE, _viewSize));
    }

    if (_boss->Fire() || _boss->WantsMissile())
        _boss->HasFired();

    // Player bullets damage the boss.
    for (auto &bulletIterator : _bulletList)
    {
        if (bulletIterator->IsDead() || bulletIterator->GetOwner() != PLAYERS_BULLET)
            continue;

        if (!CheckCollision(bulletIterator->GetSprite(), _boss->GetSprite()))
            continue;

        Award(SCORE_PER_HIT, bulletIterator->GetPosition());
        _particles.Emit(bulletIterator->GetPosition(), PARTICLE_SPARK, 5);
        _boss->ReduceLife();
        bulletIterator->Invalidate();
    }

    // Ramming the boss costs a life but does not destroy it.
    if (CheckCollision(_boss->GetSprite(), Player.GetSprite()) && !Player.IsInvulnerable())
    {
        Player.ReduceLife();
        TriggerScreenShake(SHAKE_HIT_MAGNITUDE, SHAKE_HIT_TICKS);
    }

    if (!_boss->IsDefeated())
        return;

    // Going down in style: several overlapping blasts across the hull.
    const sf::FloatRect bounds = _boss->GetSprite().getGlobalBounds();

    for (int i = 0; i < 5; i++)
    {
        sf::FloatRect fragment = bounds;
        fragment.left = bounds.left + rng::Float(0, bounds.width);
        fragment.top = bounds.top + rng::Float(0, bounds.height);
        fragment.width = 0;
        fragment.height = 0;
        AddExplosion(fragment, 2.2f);
    }

    const sf::Vector2f bossCentre(bounds.left + bounds.width / 2.0f,
                                  bounds.top + bounds.height / 2.0f);
    _particles.Emit(bossCentre, PARTICLE_DEBRIS, 60);

    Award(_boss->GetScoreBonus(), bossCentre);
    TriggerScreenShake(SHAKE_BOSS_MAGNITUDE, SHAKE_BOSS_TICKS);

    _boss.reset();
}

void Game::HandleEnemyBulletCollision(void)
{
    for (auto &bulletIterator : _bulletList)
    {
        if (bulletIterator->IsDead() || bulletIterator->GetOwner() != PLAYERS_BULLET)
            continue;

        for (auto &enemyIterator : _enemyList)
        {
            if (enemyIterator->IsDead())
                continue;

            if (!CheckCollision(bulletIterator->GetSprite(), enemyIterator->GetSprite()))
                continue;

            Award(SCORE_PER_HIT, bulletIterator->GetPosition());
            _particles.Emit(bulletIterator->GetPosition(), PARTICLE_SPARK, 5);
            enemyIterator->ReduceLife();
            bulletIterator->Invalidate();

            // One bullet, one target.
            break;
        }
    }
}

void Game::CheckEnemyLives(void)
{
    for (auto &enemyIterator : _enemyList)
    {
        if (enemyIterator->IsDead() || enemyIterator->GetLivesCount() > 0)
            continue;

        const sf::FloatRect wreck = enemyIterator->GetSprite().getGlobalBounds();
        const sf::Vector2f centre(wreck.left + wreck.width / 2.0f,
                                  wreck.top + wreck.height / 2.0f);

        AddExplosion(wreck);
        _particles.Emit(centre, PARTICLE_DEBRIS, 14);
        RegisterKill(centre);
        enemyIterator->Invalidate();
    }
}

void Game::HandlePlayerEnemyCollision(Player& Player)
{
    for (auto &enemyIterator : _enemyList)
    {
        if (enemyIterator->IsDead())
            continue;

        if (!CheckCollision(enemyIterator->GetSprite(), Player.GetSprite()))
            continue;

        if (!Player.IsInvulnerable())
        {
            Player.ReduceLife();
            TriggerScreenShake(SHAKE_HIT_MAGNITUDE, SHAKE_HIT_TICKS);
        }

        AddExplosion(enemyIterator->GetSprite().getGlobalBounds());
        enemyIterator->Invalidate();
    }
}

void Game::AddExplosion(sf::FloatRect rect, float scale)
{
    // Centre of the rectangle. This used to pass the top-left corner into a sprite whose
    // origin was also top-left, so blasts appeared down and to the right of the wreck.
    const sf::Vector2f position(rect.left + rect.width / 2.0f,
                                rect.top + rect.height / 2.0f);

    _explosionList.push_back(std::make_unique<Explosion>(position, scale));
}

void Game::SweepDeadEntities(void)
{
    auto dropDead = [](auto& list)
    {
        list.erase(std::remove_if(list.begin(), list.end(),
                                  [](const auto& entity) { return entity->IsDead(); }),
                   list.end());
    };

    dropDead(_bulletList);
    dropDead(_missileList);
    dropDead(_enemyList);
    dropDead(_coinList);

    _explosionList.erase(
        std::remove_if(_explosionList.begin(), _explosionList.end(),
                       [](const std::unique_ptr<Explosion>& explosion)
                       { return explosion->IsExplodeComplete(); }),
        _explosionList.end());
}

bool Game::CheckCollision(const sf::Sprite& first, const sf::Sprite& second) const
{
    // Taken by reference; these used to be by-value sf::Sprite copies, made twice for
    // every pair tested every frame.
    return first.getGlobalBounds().intersects(second.getGlobalBounds());
}

int Game::LoadHighScore(void) const
{
    std::ifstream input(assets::DataPath(HIGHSCORE_FILE));
    int stored = 0;

    if (input >> stored && stored >= 0)
        return stored;

    return 0;
}

void Game::SaveHighScore(void) const
{
    std::ofstream output(assets::DataPath(HIGHSCORE_FILE), std::ios::trunc);

    if (output)
        output << _highScore << std::endl;
}
