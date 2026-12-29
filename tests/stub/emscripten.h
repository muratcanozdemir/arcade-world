// Lets the robots compile natively: nothing is drawn and nothing sleeps.
#pragma once
#define EM_JS(type, name, arguments, ...) static inline type name arguments { return type(); }
inline void emscripten_sleep(int) {}
