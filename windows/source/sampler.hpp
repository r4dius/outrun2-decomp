#pragma once
// Development sampling profiler (OR2_WINDOWS_SAMPLE=<file>): a thread suspends the game
// thread about every millisecond and records its call stack (return addresses) with the
// current frame number; the file is written at exit for work/windows/sample_report.py
// (llvm-symbolizer with the PDB). Off unless the variable is set.
namespace outrun::windows_runtime {
void sampler_start();
void sampler_frame(unsigned frame);   // the frame now being made (overlay_frame)
void sampler_stop();
// OR2_WINDOWS_SAMPLE_RENDER=1: the thread calling this (the render thread) is sampled instead.
void sampler_target_this_thread();
}
