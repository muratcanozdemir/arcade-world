// The page's side of the games. All the rules are in ../src.
#include <emscripten.h>
#include "games.hpp"

using namespace arcade;

static std::unique_ptr<Game> game;
static Frame frame;

extern "C" {

EMSCRIPTEN_KEEPALIVE void start(const char *name, int size, unsigned seed)
{
	game = makeGame(name, size, seed);
}
EMSCRIPTEN_KEEPALIVE void tick(int key) { game->tick(Dir(key)); }
EMSCRIPTEN_KEEPALIVE void act() { game->act(); }
EMSCRIPTEN_KEEPALIVE void rotate() { game->rotate(); }
EMSCRIPTEN_KEEPALIVE void toggleMode() { game->mode(); }
EMSCRIPTEN_KEEPALIVE void setOverlay(int on) { game->overlay = on != 0; }
EMSCRIPTEN_KEEPALIVE void build() { game->frame(frame); }
EMSCRIPTEN_KEEPALIVE const uint8_t *floorData() { return frame.floor.data(); }
EMSCRIPTEN_KEEPALIVE const uint8_t *wallData() { return frame.walls.data(); }
EMSCRIPTEN_KEEPALIVE const float *spriteData() { return frame.sprites.data(); }
EMSCRIPTEN_KEEPALIVE int spriteLength() { return int(frame.sprites.size()); }
EMSCRIPTEN_KEEPALIVE const float *markData() { return frame.marks.data(); }
EMSCRIPTEN_KEEPALIVE int markLength() { return int(frame.marks.size()); }
EMSCRIPTEN_KEEPALIVE int width() { return game->grid.width(); }
EMSCRIPTEN_KEEPALIVE int height() { return game->grid.height(); }
EMSCRIPTEN_KEEPALIVE int focusCell() { return game->focus; }
EMSCRIPTEN_KEEPALIVE int result() { return game->result; }
EMSCRIPTEN_KEEPALIVE const char *statusText() { return game->status.c_str(); }

}
