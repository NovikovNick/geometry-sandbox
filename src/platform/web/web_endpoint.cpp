#include "sample.h"

#include <emscripten/emscripten.h>

int main()
{
	gs::init();
	emscripten_set_main_loop(&gs::drawNextFrame, /*fps*/ 0, /*simulate_infinite_loop*/ false);
}
