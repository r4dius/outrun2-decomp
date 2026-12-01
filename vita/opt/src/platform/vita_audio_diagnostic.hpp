#pragma once
namespace outrun::platform {
// Set once at startup, before audio/render threads start. This skips streamed
// music requests before file reads/decoder creation; PCM effects remain active.
inline bool& vita_bgm_disabled(){static bool disabled=false;return disabled;}
}
