MODULE := engines/lasthalf

MODULE_OBJS := \
	detection.o \
	command.o \
	gamestate.o \
	graphics.o \
	lasthalf.o \
	metaengine.o \
	pix.o \
	room.o \
	rooms.o \
	sound.o

# This module can be built as a plugin
ifeq ($(ENABLE_LASTHALF), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
