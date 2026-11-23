MODULE := engines/snatcher

MODULE_OBJS := \
	action.o \
	animator_scd.o \
	fantranslations.o \
	fantranslations_detection.o \
	graphics.o \
	input.o \
	input_scd.o \
	memory.o \
	mem_mapping.o \
	metaengine.o \
	palette.o \
	palette_scd.o \
	resource.o \
	saveload.o \
	scene_d0.o \
	scene_d1.o \
	scene_d2.o \
	scene_y16.o \
	script.o \
	snatcher.o \
	sound.o \
	sound_device_scd.o \
	staticres.o \
	text_scd.o \
	transition_scd.o \
	ui.o \
	util.o

# This module can be built as a plugin
ifeq ($(ENABLE_SNATCHER), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o

# Skip building the following objects if a static
# module is enabled, because it already has the contents.
ifneq ($(ENABLE_SNATCHER), STATIC_PLUGIN)
# External dependencies for detection.
DETECT_OBJS += $(MODULE)/fantranslations_detection.o
endif
