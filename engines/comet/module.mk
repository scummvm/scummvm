MODULE := engines/comet

MODULE_OBJS = \
	actor.o \
	animationmgr.o \
	comet.o \
	comet_gui.o \
	metaengine.o \
	dialog.o \
	font.o \
	music.o \
	pak.o \
	resource.o \
	resourcemgr.o \
	saveload.o \
	screen.o \
	scene.o \
	script.o \
	shadow.o \
	speech.o \
	unpack.o

# This module can be built as a plugin
ifeq ($(ENABLE_COMET), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
