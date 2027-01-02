MODULE := engines/blueice

MODULE_OBJS = \
	blueice.o \
	code.o \
	effects.o \
	console.o \
	game.o \
	intro.o \
	menu.o \
	metaengine.o \
	mouse.o \
	room.o \
	savegame.o \
	screen.o \
	sound.o \
	sparks.o \
	tables.o \
	text.o \
	thought.o

# This module can be built as a plugin
ifeq ($(ENABLE_BLUEICE), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
