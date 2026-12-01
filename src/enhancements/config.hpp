#pragma once
// OR2_ENHANCEMENTS (CMake option, ON by default): 0 builds the original game. Then no file of
// src/enhancements is compiled; each enhancement header gives inline stand-ins with the PC's
// behaviour (no tweak, 60 fps, 4:3 HUD, no options.ini), so the hook sites need no #if.
#ifndef OR2_ENHANCEMENTS
#define OR2_ENHANCEMENTS 1
#endif
