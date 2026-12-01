#ifndef OR2_MATCHING_H
#define OR2_MATCHING_H

// The original link was whole-program optimised: a function whose address is
// never taken may get a register calling convention. Functions the game
// reaches through pointers (vtables, callback tables, non-LTCG callers) keep
// the standard convention; KEEP_* records that until the real table exists.
#define KEEP_FUNCTION(fn) void *keep_##fn = (void *)&fn;
#define KEEP_METHOD(ret, cls, fn, args) ret (cls::*keep_##cls##_##fn) args = &cls::fn;

#endif
