#pragma once

#ifndef OR2_NATIVE_SCENE_SERVICES
#if defined(__SWITCH__) && !defined(OUTRUN_SWITCH_STUB) && OR2_NATIVE_RENDERER
#define OR2_NATIVE_SCENE_SERVICES 1
#else
#define OR2_NATIVE_SCENE_SERVICES 0
#endif
#endif

namespace outrun::platform {
class PcD3D9Device;
class PcNativeSceneServices;
class PcD3DXSprite;
namespace typed_2d { class TypedSprite; }
#if OR2_NATIVE_SCENE_SERVICES
using PcSceneServices=PcNativeSceneServices;
using PcSceneSprite=typed_2d::TypedSprite;
#else
using PcSceneServices=PcD3D9Device;
using PcSceneSprite=PcD3DXSprite;
#endif
}
