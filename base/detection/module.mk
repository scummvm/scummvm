MODULE := base/detection

MODULE_OBJS := detection.o
# Keep the same target paths as the engine plugins for parallel builds.
MODULE_SHARED_OBJS := $(DETECT_OBJS)

# Reset detect objects, so none of them build into the executable.
DETECT_OBJS :=

PLUGIN := 1

# Include common rules
include $(srcdir)/rules.mk
