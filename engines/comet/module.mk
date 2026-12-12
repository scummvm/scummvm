MODULE := engines/comet

MODULE_OBJS = \
	actor.o \
	animationmgr.o \
	comet.o \
	comet_gui.o \
	console.o \
	dialog.o \
	graphics.o \
	input.o \
	inventory.o \
	metaengine.o \
	music.o \
	resource.o \
	resourcemgr.o \
	saveload.o \
	scene.o \
	screen.o \
	script.o \
	shadow.o \
	talktext.o \
	unpack.o

# This module can be built as a plugin
ifeq ($(ENABLE_COMET), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
