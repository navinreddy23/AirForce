#include "controller.h"

Controller::Controller(void)
{

}

keys_t Controller::HandleInput(sf::RenderWindow *window)
{
    sf::Event event;
    while (window->pollEvent(event))
    {
        if (event.type == sf::Event::KeyPressed)
        {
            if (event.key.code == sf::Keyboard::Right)
              return KEY_RIGHT_PRESS;

            if (event.key.code == sf::Keyboard::Left)
               return KEY_LEFT_PRESS;

            if (event.key.code == sf::Keyboard::Up)
               return KEY_UP_PRESS;

            if (event.key.code == sf::Keyboard::Down)
               return KEY_DOWN_PRESS;

            if (event.key.code == sf::Keyboard::Space)
               return KEY_SPACE;

            if (event.key.code == sf::Keyboard::P)
               return KEY_PAUSE_PRESS;

            if (event.key.code == sf::Keyboard::Return)
               return KEY_ENTER_PRESS;

            if (event.key.code == sf::Keyboard::Escape)
                return KEY_ESCAPE_PRESS;
        }
        else if (event.type == sf::Event::KeyReleased)
        {
            if (event.key.code == sf::Keyboard::Right)
              return KEY_RIGHT_RELEASE;

            if (event.key.code == sf::Keyboard::Left)
               return KEY_LEFT_RELEASE;

            if (event.key.code == sf::Keyboard::Up)
               return KEY_UP_RELEASE;

            if (event.key.code == sf::Keyboard::Down)
               return KEY_DOWN_RELEASE;

            if (event.key.code == sf::Keyboard::Return)
               return KEY_ENTER_RELEASE;
        }
        else if (event.type == sf::Event::Closed)
        {
            window->close();
        }

        // Any other event type is ignored and the queue keeps draining. Returning
        // NOTHING_PRESSED here (as this used to) threw away every event queued behind a
        // mouse move or focus change, so menu keypresses were dropped.
    }

    return NOTHING_PRESSED;
}

input_t Controller::PollGameInput(sf::RenderWindow* window)
{
    input_t input;

    sf::Event event;
    while (window->pollEvent(event))
    {
        if (event.type == sf::Event::Closed)
        {
            window->close();
        }
        else if (event.type == sf::Event::KeyPressed)
        {
            // Edge-triggered actions have to come from events; held state cannot tell a
            // fresh press from a key that was already down last frame.
            if (event.key.code == sf::Keyboard::X || event.key.code == sf::Keyboard::LControl)
                input.launchMissile = true;

            if (event.key.code == sf::Keyboard::Escape || event.key.code == sf::Keyboard::P)
                input.pausePressed = true;
        }
    }

    // Ignore held keys while another window has focus, otherwise the aircraft keeps flying
    // when the player alt-tabs away.
    if (!window->hasFocus())
        return input;

    using sf::Keyboard;

    input.up    = Keyboard::isKeyPressed(Keyboard::Up)    || Keyboard::isKeyPressed(Keyboard::W);
    input.down  = Keyboard::isKeyPressed(Keyboard::Down)  || Keyboard::isKeyPressed(Keyboard::S);
    input.left  = Keyboard::isKeyPressed(Keyboard::Left)  || Keyboard::isKeyPressed(Keyboard::A);
    input.right = Keyboard::isKeyPressed(Keyboard::Right) || Keyboard::isKeyPressed(Keyboard::D);

    input.firing = Keyboard::isKeyPressed(Keyboard::Space);

    return input;
}
