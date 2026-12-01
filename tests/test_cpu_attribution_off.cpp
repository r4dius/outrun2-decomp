// Compile the same contract without diagnostic state, independently of the
// configured gameplay diagnostic target and its global compile definitions.
#undef OR2_GAMEPLAY_DIAGNOSTICS
#define OR2_GAMEPLAY_DIAGNOSTICS 0
#include "test_cpu_attribution.cpp"
