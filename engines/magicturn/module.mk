MODULE := engines/magicturn

MODULE_OBJS := \
	magicturn.o \
	metaengine.o \
	nresarchive.o

# This module can be built as a plugin
ifeq ($(ENABLE_MAGICTURN), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
