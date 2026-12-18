MODULE := engines/blueice

MODULE_OBJS = \
	blueice.o \
	metaengine.o \
	mouse.o \
	screen.o

# This module can be built as a plugin
ifeq ($(ENABLE_BLUEICE), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
