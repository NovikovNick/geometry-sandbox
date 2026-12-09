#include "trackball_sample.h"

#include <emscripten/emscripten.h>

int main()
{
	gs::init();
	emscripten_set_main_loop(&gs::drawNextFrame, 0, false);
}
