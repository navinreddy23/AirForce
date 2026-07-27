#include "player.h"

#include "assets.h"

#define SCALE_HERO          0.36f
#define FLY_SPRITE_COUNT    2
#define SHOOT_SPRITE_COUNT  5

// Animation pacing, in logic ticks (60 per second).
#define ANIMATE_SPEED       6
#define SHOOT_ANIMATION_LEN 12

// ~7 shots per second while the fire key is held.
#define FIRE_COOLDOWN_TICKS 9

// One second of grace after being hit.
#define INVULNERABLE_TICKS  60

// Milliseconds the wreck is shown before the game-over menu appears.
#define DEATH_SEQUENCE_MS   2000

// Muzzle offset from the aircraft's origin, which sits at its left edge, vertically centred.
#define MUZZLE_OFFSET_X     100
#define MUZZLE_OFFSET_Y     10

Player::Player(sf::Vector2f viewSize) : _viewSize(viewSize)
{
    LoadSprites();
    LoadSounds();
}

Player::~Player()
{

}

void Player::LoadSounds(void)
{
    _soundFire.setBuffer(*assets::SoundBuffer("Sounds/Cannon.wav"));
    _soundClink.setBuffer(*assets::SoundBuffer("Sounds/Coin.wav"));
    _soundGameOver.setBuffer(*assets::SoundBuffer("Sounds/Gameover.wav"));
}

void Player::LoadSprites(void)
{
    assets::LoadFrames(_flyFrames, "Graphics/Plane", "Fly", FLY_SPRITE_COUNT);
    assets::LoadFrames(_shootFrames, "Graphics/Plane", "Shoot", SHOOT_SPRITE_COUNT);
    _deadFrame = assets::Texture("Graphics/Plane/Dead.png");

    _sprite.setTexture(*_flyFrames[0]);
    _sprite.scale(SCALE_HERO, SCALE_HERO);

    // Origin at the left edge, vertically centred -- matches the original placement and
    // the bounds arithmetic below.
    _sprite.setOrigin(0, _flyFrames[0]->getSize().y / 2.0f);
    _sprite.setPosition(sf::Vector2f(0, _viewSize.y / 2));
}

void Player::Draw(sf::RenderWindow* window)
{
    Animate();
    window->draw(_sprite);
}

void Player::Animate(void)
{
    if (_lives <= 0)
    {
        // Was "_lives == 0", so a player who lost two lives in one frame and went negative
        // kept flying the intact aircraft through the death sequence.
        _sprite.setTexture(*_deadFrame);
        _sprite.setColor(sf::Color::White);
        return;
    }

    if (++_animateTick > ANIMATE_SPEED)
    {
        _animateTick = 0;

        if (++_flyFrameIndex > (FLY_SPRITE_COUNT - 1))
            _flyFrameIndex = 0;

        if (++_shootFrameIndex > (SHOOT_SPRITE_COUNT - 1))
            _shootFrameIndex = 0;
    }

    if (_shootingAnimation)
        _sprite.setTexture(*_shootFrames[_shootFrameIndex]);
    else
        _sprite.setTexture(*_flyFrames[_flyFrameIndex]);

    // Blink while invulnerable, so the grace period is legible to the player.
    if (_invulnerableTicks > 0 && (_invulnerableTicks / 4) % 2 == 0)
        _sprite.setColor(sf::Color(255, 255, 255, 110));
    else
        _sprite.setColor(sf::Color::White);
}

void Player::Update(const input_t& input, sf::Time frameRate)
{
    if (_invulnerableTicks > 0)
        _invulnerableTicks--;

    if (_shootAnimationTicks > 0 && --_shootAnimationTicks == 0)
        _shootingAnimation = false;

    if (_fireCooldown > 0)
        _fireCooldown--;

    // Held trigger, gated by the cooldown. Previously a bullet spawned only on the
    // discrete key-press event, so continuous fire was impossible.
    if (input.firing && _fireCooldown == 0 && _lives > 0)
    {
        _spawnBullet = true;
        _fireCooldown = FIRE_COOLDOWN_TICKS;
        _shootingAnimation = true;
        _shootAnimationTicks = SHOOT_ANIMATION_LEN;
        _soundFire.play();
    }

    if (input.launchMissile && _missileAmmo > 0 && _lives > 0)
        _spawnMissile = true;

    UpdateMovement(input, frameRate);
}

void Player::UpdateMovement(const input_t& input, sf::Time frameRate)
{
    sf::Vector2f moveDistance(0, 0);
    const float dt = frameRate.asMilliseconds();

    if (input.right)
        moveDistance.x += _moveDistance * dt;

    if (input.left)
        moveDistance.x -= _moveDistance * dt;

    if (input.up)
        moveDistance.y -= _moveDistance * dt;

    if (input.down)
        moveDistance.y += _moveDistance * dt;

    CheckAndSetBounds(moveDistance);
    _sprite.move(moveDistance.x, moveDistance.y);
}

void Player::CheckAndSetBounds(sf::Vector2f& moveDistance)
{
    const sf::Vector2f position = _sprite.getPosition();
    const sf::FloatRect bounds = _sprite.getGlobalBounds();

    if (moveDistance.x + position.x >= _viewSize.x - bounds.width)
        moveDistance.x = 0;
    else if (position.x + moveDistance.x <= 0)
        moveDistance.x = 0;

    if (moveDistance.y + position.y <= bounds.height / 2)
        moveDistance.y = 0;
    else if (moveDistance.y + position.y >= _viewSize.y - bounds.height / 2)
        moveDistance.y = 0;
}

void Player::BulletFired(void)
{
    _spawnBullet = false;
}

bool Player::IsTriggerPressed(void) const
{
    return _spawnBullet;
}

bool Player::IsMissileRequested(void) const
{
    return _spawnMissile;
}

void Player::MissileFired(void)
{
    _spawnMissile = false;

    if (_missileAmmo > 0)
        _missileAmmo--;
}

int Player::GetMissileAmmo(void) const
{
    return _missileAmmo;
}

void Player::AddMissiles(int count)
{
    _missileAmmo += count;
}

sf::Vector2f Player::GetPosition(void) const
{
    sf::Vector2f position = _sprite.getPosition();

    position.x += MUZZLE_OFFSET_X;
    position.y += MUZZLE_OFFSET_Y;

    return position;
}

sf::Sprite& Player::GetSprite(void)
{
    return _sprite;
}

void Player::PlayCoinSound(void)
{
    _soundClink.play();
}

void Player::PlayGameOverSound(void)
{
    _soundGameOver.play();
}

void Player::ResetLives(void)
{
    _lives = 3;
}

void Player::ResetState(void)
{
    _moveDistance = DEFAULT_PLAYER_SPEED;
    _missileAmmo = 0;
    _fireCooldown = 0;
    _invulnerableTicks = 0;
    _shootingAnimation = false;
    _shootAnimationTicks = 0;
    _spawnBullet = false;
    _spawnMissile = false;
    _dying = false;

    _sprite.setColor(sf::Color::White);
    _sprite.setPosition(sf::Vector2f(0, _viewSize.y / 2));
}

void Player::ReduceLife(void)
{
    if (_invulnerableTicks > 0)
        return;

    _lives -= 1;
    _invulnerableTicks = INVULNERABLE_TICKS;
}

void Player::IncreaseLife(void)
{
    _lives += 1;
}

void Player::IncreaseSpeed(void)
{
    _moveDistance += SPEED_INCREMENT;

    if (_moveDistance > MAX_PLAYER_SPEED)
        _moveDistance = MAX_PLAYER_SPEED;
}

int Player::GetLivesCount(void) const
{
    return _lives;
}

bool Player::IsInvulnerable(void) const
{
    return _invulnerableTicks > 0;
}

void Player::StartDeathSequence(void)
{
    if (_dying)
        return;

    _dying = true;
    _deathClock.restart();
}

bool Player::IsDeathSequenceComplete(void) const
{
    return _dying && _deathClock.getElapsedTime().asMilliseconds() >= DEATH_SEQUENCE_MS;
}
