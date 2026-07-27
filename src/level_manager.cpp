#include "level_manager.h"

LevelManager::LevelManager()
{

}

levels_t LevelManager::GetLevel(int score)
{
    // Walk down from the hardest level and take the first threshold the score clears.
    // Replaces a hardcoded if/else ladder that had to be edited in step with the table.
    for (int level = MAX_LEVELS - 1; level > 0; level--)
    {
        if (score >= _levelThreshold[level])
            return static_cast<levels_t>(level);
    }

    return LEVEL_1;
}

float LevelManager::GetValue(variables_t variable, levels_t level)
{
    if (level < LEVEL_1 || level >= MAX_LEVELS || variable >= MAX_VARIABLES)
        return 0.0f;

    return _lookUpTable[level][variable];
}
