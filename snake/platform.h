// What the game needs from its host: a delay and the arrow keys.
#pragma once

enum Key { keyLeftArrow = 37, keyUpArrow = 38, keyRightArrow = 39, keyDownArrow = 40 };

void Sleep(int milliseconds);
bool IsPressed(int key);   // consumes the latched key press
