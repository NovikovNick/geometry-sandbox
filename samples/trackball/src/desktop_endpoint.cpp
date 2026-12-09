#include "trackball_sample.h"

#include <exception>

int main()
{
	try
	{
		gs::init();
		gs::startInfiniteLoop();
		return 0;
	}
	catch (const std::exception&)
	{
		return 1;
	}
	catch (...)
	{
		return 2;
	}
}
