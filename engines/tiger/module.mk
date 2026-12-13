MODULE := engines/tiger

MODULE_OBJS = \
	metaengine.o \
	resource.o \
	tiger.o

# This module can be built as a plugin
ifeq ($(ENABLE_TIGER), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
