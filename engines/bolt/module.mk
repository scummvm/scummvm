MODULE := engines/bolt

MODULE_OBJS = \
	anim.o \
	av.o \
	bolt.o \
	carnival/barker.o \
	carnival/booth.o \
	carnival/booths/fred.o \
	carnival/booths/george.o \
	carnival/booths/huck.o \
	carnival/booths/scooby.o \
	carnival/booths/topcat.o \
	carnival/booths/yogi.o \
	carnival/carnival.o \
	carnival/cdi_audio.o \
	carnival/cdi_boot.o \
	carnival/cdi_booth.o \
	carnival/cdi_display.o \
	carnival/cdi_draw.o \
	carnival/cdi_ds.o \
	carnival/cdi_graphics.o \
	carnival/cdi_letter.o \
	carnival/cdi_mpeg.o \
	carnival/cdi_pointer.o \
	carnival/cdi_rla.o \
	carnival/cdi_stream.o \
	carnival/cdi_system.o \
	carnival/resource.o \
	crete/crete.o \
	merlin/merlin.o \
	metaengine.o \
	resource.o \
	resource_cdi.o \
	rtf.o \
	ssprite.o \
	state.o \
	swap.o \
	utils.o \
	xplib/blit.o \
	xplib/cursor.o \
	xplib/display.o \
	xplib/events.o \
	xplib/file.o \
	xplib/palette.o \
	xplib/random.o \
	xplib/sound.o \
	xplib/timer.o \
	xplib/xplib.o

# This module can be built as a plugin
ifeq ($(ENABLE_BOLT), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
