MODULE := engines/castlx

MODULE_OBJS = \
	castlx.o \
	console.o \
	fonts.o \
	graphics.o \
	logic.o \
	logic_room00.o \
	logic_room01.o \
	logic_room02.o \
	logic_room03.o \
	logic_room04.o \
	logic_room05.o \
	logic_room06.o \
	logic_room07.o \
	logic_room08.o \
	logic_room09.o \
	logic_room10.o \
	logic_room11.o \
	logic_room12.o \
	logic_room13.o \
	messages.o \
	metaengine.o \
	sound.o

# This module can be built as a plugin
ifeq ($(ENABLE_CASTLX), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
