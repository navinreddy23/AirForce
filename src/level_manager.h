#ifndef LEVELMANAGER_H
#define LEVELMANAGER_H

typedef enum
{
    LEVEL_1,
    LEVEL_2,
    LEVEL_3,
    LEVEL_4,
    LEVEL_5,
    LEVEL_6,
    LEVEL_7,
    LEVEL_8,
    LEVEL_9,
    LEVEL_10,
    MAX_LEVELS
} levels_t;

typedef enum
{
    BULLET_SPEED,
    ENEMY_SPEED_X,
    ENEMY_SPEED_Y,
    ENEMY_COUNT,
    MEDAL_COUNT,
    BULLET_SPAWN_MIN,       // was misspelled BULLET_SPWAWN_MIN
    BULLET_SPAWN_MAX,
    ENEMY_SPAWN_MIN,
    ENEMY_SPAWN_MAX,
    ENEMY_HP,               // hits needed to down a regular enemy
    ENEMY_MISSILE_CHANCE,   // 0..1 probability an enemy shot is a homing missile
    BOSS_HP,                // 0 means no boss guards this level
    BACKGROUND_ID,          // which Background_N.png to fly over
    MAX_VARIABLES
} variables_t;

class LevelManager
{
public:
    LevelManager();

protected:
    // Static so derived classes can reach them without an instance. The table below is
    // static too: it used to be a per-object member, and because Game, Bullet, Enemy and
    // now Missile all inherit LevelManager, every single bullet and enemy in flight
    // carried its own copy of the whole difficulty table.
    static levels_t GetLevel(int score);
    static float GetValue(variables_t variable, levels_t level);

    // Level a player reaches at each score. Kept next to the table it indexes.
    static constexpr int _levelThreshold[MAX_LEVELS] =
    {
        0, 15, 40, 75, 120, 180, 260, 360, 480, 620
    };

private:
    //                    bullet  enemy   enemy   enemy  medal  bullet spawn   enemy spawn   enemy  missile  boss   bg
    //                     speed  spd X   spd Y   count  count   min    max     min    max     hp    chance   hp    id
    static constexpr float _lookUpTable[MAX_LEVELS][MAX_VARIABLES] =
    {
        { 0.60f, 0.050f, 0.050f,   1,     1,    1000,  3000,   1500,  3000,    3,   0.00f,    0,    1 },
        { 0.70f, 0.100f, 0.100f,   1,     1,     800,  2500,   1500,  2500,    3,   0.00f,    0,    1 },
        { 0.80f, 0.125f, 0.125f,   2,     2,     800,  2200,   1500,  2000,    3,   0.00f,    0,    1 },
        { 0.85f, 0.129f, 0.129f,   2,     2,     700,  2000,   1300,  1900,    4,   0.00f,   40,    1 },
        { 0.90f, 0.135f, 0.135f,   3,     2,     600,  1700,   1200,  1800,    4,   0.00f,    0,    1 },
        { 0.95f, 0.145f, 0.145f,   3,     2,     550,  1500,   1100,  1700,    5,   0.00f,    0,    2 },
        { 1.00f, 0.155f, 0.155f,   4,     3,     500,  1300,   1000,  1600,    5,   0.20f,   60,    2 },
        { 1.05f, 0.165f, 0.165f,   4,     3,     450,  1200,    950,  1500,    6,   0.28f,    0,    2 },
        { 1.10f, 0.175f, 0.175f,   5,     3,     400,  1100,    900,  1400,    6,   0.35f,    0,    2 },
        { 1.20f, 0.190f, 0.190f,   5,     4,     350,  1000,    800,  1300,    7,   0.45f,   90,    2 },
    };
};

#endif // LEVELMANAGER_H
