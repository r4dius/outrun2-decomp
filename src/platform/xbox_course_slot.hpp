#pragma once
// Port enhancement (enhancements/xbox_stages.hpp): the bonus sections of OutRun 2 Xbox raced in the
// slots of PC courses. A host's descriptor takes its section's values (in the image, where every
// reader finds it, and in the course pack's copy), the section's route table goes to the image's port
// area, and the host's stage folder is read as the section's files. Undone when other courses are raced.
#include "driving/pc_common_control.hpp"
#include <cstdint>
namespace outrun::platform {
struct NativeRuntimeContext;
// The PC course whose slot section s takes: Deep Lake .. Ghost Forest (1..7), stages no pack builder
// treats apart (Palm Beach has its variants, Beach feeds the world source). One host per section, so
// a whole bonus course (Scud Race 6A..6D, Daytona USA 2 7A..7C) is served at once.
constexpr int xbox_course_slot_host(int section){return 1+section;}
// The sections served (bit s: section s), 0 for the hosts' own courses again. False when one cannot
// be served (no disc file): none is then.
bool xbox_course_slot_apply(NativeRuntimeContext& c,unsigned sections);

// Whether a bonus section or course is served now (the records and ghosts of its hosts' courses are left
// alone: race_end_runtime.cpp).
bool xbox_course_slot_any();
// A whole bonus course raced in OutRun mode: 0 Scud Race (6A 6B 6C 6D), 1 Daytona USA 2 (7B 7C 7A, the
// Xbox's order), -1 none. Its sections in their hosts' slots, its junctions (BK_1N / BK_1Q) and its goal
// in the secondary slots 72..74 (descriptors in the port area, the BK files of the goals TULI / METR
// read as the junctions'), and its 44D720 records, which the next 44DA00 course load takes
// (xbox_course_slot_records). False when it cannot be served: none is then.
constexpr int XboxCourseCount=2;
bool xbox_course_slot_course(NativeRuntimeContext& c,int course);
// The course's records for the 44D720 category lookup when one is served (else the course file's).
bool xbox_course_slot_records_active();
driving::PcCourseRecordSource44d720 xbox_course_slot_records(void* user,const char* category);
}
