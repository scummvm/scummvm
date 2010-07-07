MODULE := engines/comet

MODULE_OBJS = \
	actor.o \
	animation.o \
	animationmgr.o \
	book.o \
	comet.o \
	metaengine.o \
	dialog.o \
	font.o \
	inventory.o \
	map.o \
	music.o \
	pak.o \
	puzzle.o \
	saveload.o \
	screen.o \
	scene.o \
	script.o \
	shadow.o \
	speech.o \
	text.o \
	unpack.o \
	resource.o \
	resourcemgr.o

# This module can be built as a plugin
ifeq ($(ENABLE_COMET), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
