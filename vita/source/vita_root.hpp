#pragma once
// The game folder of the PS Vita build (platform_api.cpp): ux0:app/ORUN20060 (the application's own
// folder) when it holds the game, else ux0:data/outrun2 when that one does (installs made before
// R18o), else ux0:app/ORUN20060. Decided at the first call; every path the Vita layer opens is under it.
const char* vita_root();
