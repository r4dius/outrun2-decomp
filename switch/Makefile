# Nintendo Switch build: make -C switch (devkitPro). Based on the
# switch-examples application template.
.SUFFIXES:

ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment. export DEVKITPRO=<path to>/devkitpro")
endif

TOPDIR ?= $(CURDIR)
include $(DEVKITPRO)/libnx/switch_rules

TARGET      := OutRun2006-NX
BUILD       := build
NATIVE_RENDERER ?= 1
ifeq ($(NATIVE_RENDERER),0)
TARGET      := OutRun2006-NX-Compatibility
endif
# Every generated file goes under work/ (git-ignored), never into switch/: the objects and the RomFS in
# work/switch/build/<BUILD>[-native], the NRO/ELF/NACP in work/switch/nro. SWITCH_WORK may point elsewhere.
SWITCH_WORK ?= ../work/switch
BUILD_DIR   := $(SWITCH_WORK)/build/$(BUILD)$(if $(filter 1,$(NATIVE_RENDERER)),-native)
NRO_DIR     := $(SWITCH_WORK)/nro
SOURCES     := source ../src/driving ../src/platform ../src/runtime ../src/system ../src/enhancements ../src/ports
# Shared CPU producers only; desktop GPU backends in src/render are excluded.
COMMON_RENDER_CPP := native_mesh_source.cpp native_material_source.cpp native_model_submission.cpp native_model_asset.cpp native_model_parameters.cpp native_sprite_geometry.cpp native_sprite_submission.cpp pmt_texture_source.cpp texture_decode.cpp
SHADERS     := shaders
DATA        :=
INCLUDES    := ../src
ROMFS       := romfs
ifeq ($(NATIVE_RENDERER),1)
override ROMFS := $(BUILD_DIR)/romfs
endif
OUT_SHADERS := shaders
APP_TITLE   := OutRun 2006: Coast 2 Coast
APP_AUTHOR  := OutRunSwitch
APP_VERSION := r155

ARCH := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
# Optimisation (port performance): -O3 with link-time optimisation; the FP
# semantics stay strict (-ffp-contract=off -fno-fast-math below).
OPTIMISE ?= -O3 -flto=8
NOBULK ?= 0
# NOTR=1 (default): the shipped NRO without the x86tr translations (*_tr.cpp): every function has a
# native version; the translations stay in the host tests as the reference of the original.
NOTR ?= 1
CFLAGS := -g -Wall $(OPTIMISE) -ffunction-sections -fdata-sections $(ARCH) $(DEFINES)
CFLAGS += $(INCLUDE) -D__SWITCH__ -DOR2_HAVE_VORBIS -DOUTRUN_WITH_FFMPEG
ifeq ($(NATIVE_RENDERER),1)
CFLAGS += -DOR2_NATIVE_RENDERER=1
endif
ifeq ($(NOBULK),1)
CFLAGS += -DOR2_NO_BULK
endif
ifeq ($(NOTR),1)
CFLAGS += -DOR2_NO_TRANSLATIONS
endif
# OR2_ENHANCEMENTS=0: the original game (src/enhancements/config.hpp).
OR2_ENHANCEMENTS ?= 1
CFLAGS += -DOR2_ENHANCEMENTS=$(OR2_ENHANCEMENTS)
# The renderer's own x87 arithmetic (matrices, lights, materials) as plain float-rounded double
# operations, without the fast model's exactness tests (driving/pc_x87.hpp X87Render; the Vita's
# setting, 2026-11-02 for the Switch's CPU). The game logic keeps the exact model.
CFLAGS += -DOR2_X87_CHEAP_RENDER=1
# The extra traversal queue reduced the main-thread counter but regressed
# sustained frame time on hardware. Keep it out of normal Switch builds.
TRAVERSAL_WORKER ?= 0
ifeq ($(TRAVERSAL_WORKER),1)
CFLAGS += -DOR2_SWITCH_TRAVERSAL_WORKER=1
else
CFLAGS += -DOR2_RENDER_WORKER_DISABLED=1
endif
# RELEASE=1 (work/distribution/switchdist.sh): without the per-draw development diagnostics of the
# D3D9 device (draw timers, state census, draw counters, the Minus diagnostic modes).
RELEASE ?= 0
DIAGNOSTICS ?= 0
ifeq ($(DIAGNOSTICS),1)
CFLAGS += -DOR2_GAMEPLAY_DIAGNOSTICS=1
endif
ifeq ($(RELEASE),1)
CFLAGS += -DOR2_SWITCH_RELEASE=1
endif
# REPLAY=1 (default but with RELEASE=1): race replays, sdmc:/switch/outrun2/replay.txt
# (src/runtime/race_replay.hpp). A development tool: never in a distributed NRO.
ifeq ($(RELEASE),1)
REPLAY ?= 0
else
REPLAY ?= 1
endif
ifeq ($(REPLAY),1)
CFLAGS += -DOR2_DEV_REPLAY=1
endif
# Reconstructed code still uses checked exceptions; do not inherit the template's -fno-exceptions.
CXXFLAGS := $(CFLAGS) -std=gnu++17 -fno-rtti -ffp-contract=off -fno-fast-math
ASFLAGS := -g $(ARCH)
LDFLAGS = -specs=$(DEVKITPRO)/libnx/switch.specs -g $(ARCH) $(OPTIMISE) -Wl,-Map,$(notdir $*.map)
LIBS := -ldeko3d -lvorbisfile -lvorbis -logg -lavformat -lavcodec -lswscale -lswresample -lavutil -ldav1d -lbz2 -ljpeg -lnx -lz -lm
LIBDIRS := $(PORTLIBS) $(LIBNX)

ifneq ($(notdir $(BUILD_DIR)),$(notdir $(CURDIR)))
export OUTPUT := $(abspath $(CURDIR)/$(NRO_DIR)/$(TARGET))
export TOPDIR := $(CURDIR)
export VPATH := $(foreach dir,$(SOURCES) $(SHADERS),$(CURDIR)/$(dir)) $(CURDIR)/../src $(CURDIR)/../src/render $(foreach dir,$(DATA),$(CURDIR)/$(dir))
export DEPSDIR := $(CURDIR)/$(BUILD_DIR)

CFILES   := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
# Not in the Switch build (user, 2026-10-08): the Vulkan upscalers (FSR 2/3/4, frame generation) of the other ports;
# Shared headers provide inert settings/motion hooks; no temporal upscaler,
# frame generation, jitter history or per-draw motion TLS is linked on Switch.
# Both optional Xbox bonus-course modules are required; avoid duplicate objects from the glob.
XBOX_BONUS_CPP := xbox_course_slot.cpp xbox_stages.cpp
CPPFILES := $(filter-out %_vulkan.cpp,$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))) asset_views.cpp pc_pmt.cpp $(COMMON_RENDER_CPP)
CPPFILES := $(filter-out $(XBOX_BONUS_CPP),$(CPPFILES)) $(XBOX_BONUS_CPP)
CPPFILES := $(filter-out fsr.cpp fsr_motion.cpp,$(CPPFILES))
ifeq ($(NATIVE_RENDERER),1)
# The native presenter owns the scene and effects without the PC device,
# its relay, or the prepared-draw experiments attached to that device.
COMPAT_RENDER_CPP := switch_d3d9%.cpp switch_ffp_observed_up.cpp switch_pixel_uniform_usage.cpp switch_world_early.cpp
COMPAT_RENDER_CPP += switch_native_course.cpp switch_native_pass_backend.cpp switch_native_vs96.cpp switch_prepared_pass.cpp switch_surface_batch.cpp pc_soft_d3d9.cpp
CPPFILES := $(filter-out $(COMPAT_RENDER_CPP),$(CPPFILES))
endif
# NOBULK=1: without the bulk translation (bulk_tr.cpp, 2100 functions never called in play).
# The console faults in libnx consoleInit when the image (text + data + bss) reaches ~57 MB
# (2026-10-06; 51.9 MB boots): the cold translated modules are compiled -Os (pragma at the
# top of each *_tr.cpp) to stay under it.
ifeq ($(NOBULK),1)
CPPFILES := $(filter-out bulk_tr.cpp,$(CPPFILES))
endif
ifeq ($(NOTR),1)
CPPFILES := $(filter-out %_tr.cpp,$(CPPFILES))
endif
# OR2_ENHANCEMENTS=0: src/enhancements left out but the display layer.
ifeq ($(OR2_ENHANCEMENTS),0)
CPPFILES := $(filter-out $(filter-out video.cpp gpu_backend.cpp,$(notdir $(wildcard ../src/enhancements/*.cpp))),$(CPPFILES))
endif
SFILES   := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
GLSLFILES:= $(notdir $(wildcard $(SHADERS)/*.glsl))
ifeq ($(NATIVE_RENDERER),1)
# The frame services share these four programs with the older renderer.
NATIVE_FRAME_GLSL := pc_glow_capture_fsh.glsl pc_particle_comp_vsh.glsl pc_particle_comp_fsh.glsl pc_particle_depth_fsh.glsl
GLSLFILES := $(filter-out $(filter-out $(NATIVE_FRAME_GLSL),$(filter pc_%,$(GLSLFILES))),$(GLSLFILES))
endif
ifneq ($(DIAGNOSTICS),1)
GLSLFILES:= $(filter-out pc_world_early_generic_fsh.glsl pc_world_early_8017_fsh.glsl,$(GLSLFILES))
endif
BINFILES := $(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*)))

ifneq ($(strip $(ROMFS)),)
ROMFS_TARGETS :=
ROMFS_TARGETS += $(ROMFS)/licenses/antialiasing.txt
ifeq ($(NATIVE_RENDERER),1)
ROMFS_TARGETS += $(patsubst romfs/%,$(ROMFS)/%,$(filter-out romfs/licenses/antialiasing.txt,$(wildcard romfs/licenses/*.txt)))
endif
ROMFS_FOLDERS :=
ifneq ($(strip $(OUT_SHADERS)),)
ROMFS_SHADERS := $(ROMFS)/$(OUT_SHADERS)
ROMFS_TARGETS += $(patsubst %.glsl,$(ROMFS_SHADERS)/%.dksh,$(GLSLFILES))
ifneq ($(NATIVE_RENDERER),1)
# Port (transparency_supersampling): per-sample variants of the ubershaders (*_ss_fsh.dksh).
SS_SHADERS := pc_ffp pc_ffp_vsin pc_ps11_uber pc_ps14_uber
ROMFS_TARGETS += $(foreach s,$(SS_SHADERS),$(ROMFS_SHADERS)/$(s)_ss_fsh.dksh)
ND_SHADERS := pc_ffp pc_ffp_vsin
ROMFS_TARGETS += $(foreach s,$(ND_SHADERS),$(ROMFS_SHADERS)/$(s)_nd_fsh.dksh)
endif
ROMFS_FOLDERS += $(ROMFS_SHADERS)
# Read the native typed stages from one pack with an index instead of opening each stage at startup.
TYPED_DKSH := $(filter $(ROMFS_SHADERS)/typed_% $(ROMFS_SHADERS)/compact_%,$(ROMFS_TARGETS))
TYPED_PACK := $(ROMFS_SHADERS)/typed_stages.pack
TYPED_PACK_INDEX := $(ROMFS_SHADERS)/typed_stages.idx
ROMFS_TARGETS += $(TYPED_PACK) $(TYPED_PACK_INDEX)
endif
# The sub-make's NRO depends on one stamp, touched after every RomFS file is up to date: the list
# of 4000+ shader paths exported (400 KB) overflowed the Windows environment, and every compiler
# start failed with "No such file or directory" (2026-11-20).
export ROMFS_DEPS := $(CURDIR)/$(BUILD_DIR)/romfs.stamp
endif

ifeq ($(strip $(CPPFILES)),)
export LD := $(CC)
else
export LD := $(CXX)
endif

export OFILES_BIN := $(addsuffix .o,$(BINFILES))
export OFILES_SRC := $(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.s=.o)
export OFILES := $(OFILES_BIN) $(OFILES_SRC)
export HFILES_BIN := $(addsuffix .h,$(subst .,_,$(BINFILES)))
export INCLUDE := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) $(foreach dir,$(LIBDIRS),-I$(dir)/include) -I$(CURDIR)/$(BUILD_DIR)
export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

ifeq ($(strip $(ICON)),)
icons := $(wildcard *.jpg)
ifneq (,$(findstring $(TARGET).jpg,$(icons)))
export APP_ICON := $(TOPDIR)/$(TARGET).jpg
else
ifneq (,$(findstring icon.jpg,$(icons)))
export APP_ICON := $(TOPDIR)/icon.jpg
endif
endif
else
export APP_ICON := $(TOPDIR)/$(ICON)
endif

ifeq ($(strip $(NO_ICON)),)
export NROFLAGS += --icon=$(APP_ICON)
endif
ifeq ($(strip $(NO_NACP)),)
export NROFLAGS += --nacp=$(OUTPUT).nacp
endif
ifneq ($(ROMFS),)
export NROFLAGS += --romfsdir=$(CURDIR)/$(ROMFS)
endif

.PHONY: $(BUILD_DIR) clean all
all: $(ROMFS_TARGETS) | $(BUILD_DIR)

.PHONY: audit-shaders
# Diagnostic packaging also needs every changed shader, without rebuilding or
# overwriting the independently managed normal executable.
audit-shaders: $(ROMFS_TARGETS)

$(BUILD_DIR): $(ROMFS_TARGETS)
	@[ -d $@ ] || mkdir -p $@
	@mkdir -p $(NRO_DIR)
	@touch $(CURDIR)/$(BUILD_DIR)/romfs.stamp
	@$(MAKE) --no-print-directory -C $(BUILD_DIR) -f $(CURDIR)/Makefile

ifneq ($(strip $(ROMFS_TARGETS)),)
$(ROMFS_TARGETS): | $(ROMFS_FOLDERS)

$(ROMFS_FOLDERS):
	@mkdir -p $@

ifneq ($(ROMFS),romfs)
$(ROMFS)/licenses/%.txt: romfs/licenses/%.txt
	@mkdir -p $(@D)
	@cp $< $@
endif

romfs/licenses/antialiasing.txt: shaders/third_party/CMAA2-LICENSE.txt shaders/third_party/SMAA-LICENSE.txt shaders/third_party/Fxaa3_11.h ../tools/generate_switch_morphological_aa.py
	@python ../tools/generate_switch_morphological_aa.py --licenses-only

# uam has no include/define command-line interface. The checked-in GLSL is
# generated from an immutable licensed FXAA source with explicit adaptations.
shaders/fxaa_early_fsh.glsl: shaders/fxaa_fsh.glsl ../tools/generate_switch_fxaa_early.py
	@python ../tools/generate_switch_fxaa_early.py

shaders/pc_world_early_generic_fsh.glsl shaders/pc_world_early_8017_fsh.glsl &: shaders/pc_spec_ps14_163_fsh.glsl shaders/pc_spec_ps14_163_k8017_fsh.glsl ../tools/generate_switch_world_early.py
	@python ../tools/generate_switch_world_early.py

shaders/pc_ffp_observed_up_fsh.glsl source/pc_ffp_observed_up_states.inc &: shaders/pc_ffp_fsh.glsl ../tools/generate_switch_ffp_observed_up.py ../tools/generate_pc_spec_shaders.py ../tools/pc_ffp_observed_up_states.json
	@python ../tools/generate_switch_ffp_observed_up.py

shaders/fxaa_tight_fsh.glsl: shaders/fxaa_early_fsh.glsl ../tools/generate_switch_fxaa_tight.py
	@python ../tools/generate_switch_fxaa_tight.py

shaders/fxaa_console_fsh.glsl: shaders/third_party/Fxaa3_11.h ../tools/generate_switch_fxaa_console.py
	@python ../tools/generate_switch_fxaa_console.py

shaders/fxaa_quality10_fsh.glsl shaders/fxaa_quality12_fsh.glsl &: shaders/third_party/Fxaa3_11.h ../tools/generate_switch_fxaa_quality.py
	@python ../tools/generate_switch_fxaa_quality.py

# This family has an expression-preserving authored no-discard companion.
# Prefer it to the generic suffix rule which derives an FFP variant.
$(ROMFS_SHADERS)/pc_surface_batch_nd_fsh.dksh: shaders/pc_surface_batch_nd_fsh.glsl
	@uam -s frag -o $@ $<

# Write the pack and index together so a missing index triggers a rebuild.
ifneq ($(strip $(TYPED_PACK)),)
$(TYPED_PACK) $(TYPED_PACK_INDEX) &: $(TYPED_DKSH) Makefile
	$(file >$(BUILD_DIR)/typed_stages.list,$(TYPED_DKSH))
	@set -e; pack=$(BUILD_DIR)/typed_stages.pack.tmp; index=$(BUILD_DIR)/typed_stages.idx.tmp; \
	 : > $$pack; : > $$index; at=0; \
	 for f in $$(cat $(BUILD_DIR)/typed_stages.list); do n=$$(stat -c %s $$f); \
	   echo "romfs:/shaders/$$(basename $$f) $$at $$n" >> $$index; cat $$f >> $$pack; at=$$((at+n)); done; \
	 mv $$pack $(TYPED_PACK); mv $$index $(TYPED_PACK_INDEX); \
	 echo "packed $$(wc -l < $(TYPED_PACK_INDEX)) typed stages"
endif

$(ROMFS_SHADERS)/%_vsh.dksh: %_vsh.glsl
	@echo {vert} $(notdir $<)
	@uam -s vert -o $@ $<

$(ROMFS_SHADERS)/%_fsh.dksh: %_fsh.glsl
	@echo {frag} $(notdir $<)
	@uam -s frag -o $@ $<

$(ROMFS_SHADERS)/%_csh.dksh: %_csh.glsl
	@echo {compute} $(notdir $<)
	@uam -s comp -o $@ $<

# The source with OR2_SAMPLE_SHADING defined after its #version line (uam has no -D).
$(ROMFS_SHADERS)/%_ss_fsh.dksh: %_fsh.glsl
	@echo {frag ss} $(notdir $<)
	@mkdir -p $(BUILD_DIR)
	@sed '/^#version/a #define OR2_SAMPLE_SHADING' $< > $(BUILD_DIR)/$*_ss_fsh.glsl
	@uam -s frag -o $@ $(BUILD_DIR)/$*_ss_fsh.glsl

$(ROMFS_SHADERS)/%_nd_fsh.dksh: %_fsh.glsl
	@echo {frag no alpha test} $(notdir $<)
	@mkdir -p $(BUILD_DIR)
	@python $(TOPDIR)/../tools/generate_switch_ffp_early.py $< $(BUILD_DIR)/$*_nd_fsh.glsl
	@uam -s frag -o $@ $(BUILD_DIR)/$*_nd_fsh.glsl
endif

clean:
	@echo clean ...
	@rm -fr $(BUILD_DIR) $(ROMFS_FOLDERS) $(OUTPUT).nro $(OUTPUT).nacp $(OUTPUT).elf

else
.PHONY: all
DEPENDS := $(OFILES:.o=.d)

all: $(OUTPUT).nro

ifeq ($(strip $(NO_NACP)),)
$(OUTPUT).nro: $(OUTPUT).elf $(OUTPUT).nacp $(ROMFS_DEPS)
else
$(OUTPUT).nro: $(OUTPUT).elf $(ROMFS_DEPS)
endif

$(OUTPUT).elf: $(OFILES)
$(OFILES_SRC): $(HFILES_BIN)

%.bin.o %_bin.h: %.bin
	@echo $(notdir $<)
	@$(bin2o)

-include $(DEPENDS)
endif
