#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <SFML/Graphics.hpp>

typedef enum
{
    NOTHING_PRESSED,
    KEY_UP_PRESS,
    KEY_DOWN_PRESS,
    KEY_LEFT_PRESS,
    KEY_RIGHT_PRESS,
    KEY_UP_RELEASE,
    KEY_DOWN_RELEASE,
    KEY_LEFT_RELEASE,
    KEY_RIGHT_RELEASE,
    KEY_PAUSE_PRESS,
    KEY_ENTER_PRESS,
    KEY_ENTER_RELEASE,
    KEY_SPACE,
    KEY_ESCAPE_PRESS
} keys_t;

/*
 * Gameplay input for one frame.
 *
 * Movement and firing are sampled as held state rather than reconstructed from
 * press/release events. The old scheme returned a single keys_t per call and Player kept
 * its own _playerMovingLeft/Right/Up/Down booleans in sync with it, which broke as soon as
 * an event was missed -- and one was missed constantly, because the main loop polled twice
 * per frame and each poll consumed events the other needed. A dropped release left the
 * aircraft drifting.
 *
 * Sampling held state makes that class of bug impossible: nothing has to stay in sync.
 */
typedef struct
{
    bool up = false;
    bool down = false;
    bool left = false;
    bool right = false;

    // Held, so the cannon can fire continuously on a cooldown.
    bool firing = false;

    // Edge triggered: one launch per press, however long the key is held.
    bool launchMissile = false;

    bool pausePressed = false;
} input_t;

class Controller
{
public:
    Controller(void);

    // Edge-based input for the menu, which wants discrete presses.
    keys_t HandleInput(sf::RenderWindow* window);

    // Gameplay input. Drains the whole event queue exactly once per frame.
    input_t PollGameInput(sf::RenderWindow* window);
};

#endif // CONTROLLER_H
