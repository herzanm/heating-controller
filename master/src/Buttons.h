#pragma once

enum class Button
{
    None,
    Up,
    Down,
    Ok,
    Back
};

class Keypad;

class Buttons
{
public:
    void Initialize();
    void Update();
    Button ConsumePressed();

private:
    Keypad* keypad = nullptr;
    Button lastPressed = Button::None;
};
