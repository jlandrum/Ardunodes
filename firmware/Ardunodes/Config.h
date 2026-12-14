#pragma once
// Override with compiler.cpp.extra_flags=-DARDUNODES_SCREEN=0 for headless.
#define ARDUNODES_SCREEN_NONE 0
#define ARDUNODES_SCREEN_DIYABLES 1
#ifndef ARDUNODES_SCREEN
#define ARDUNODES_SCREEN ARDUNODES_SCREEN_DIYABLES
#endif
