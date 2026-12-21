MODULE := engines/ww

MODULE_OBJS := \
	detection.o \
	game.o \
	gamelogic.o \
	gamemap.o \
	gxlarchive.o \
	graphics.o \
	helper.o \
	metaengine.o \
	sound.o \
	staticdata.o \
	ww.o \
	darkhalf/dh_dialogs.o \
	darkhalf/dh_ending.o \
	darkhalf/dh_game.o \
	darkhalf/dh_intro.o \
	darkhalf/dh_pathfinding.o \
	darkhalf/dh_rooms.o \
	darkhalf/dh_savegame.o \
	darkhalf/dh_staticdata.o \
	darkhalf/dh_townmap.o \
	darkhalf/dh_verbs.o \
	waynesworld/ww_game.o \
	waynesworld/ww_intro.o \
	waynesworld/ww_intro_demo.o \
	waynesworld/ww_intro_full.o \
	waynesworld/ww_pathfinding.o
	

# This module can be built as a plugin
ifeq ($(ENABLE_WW), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
