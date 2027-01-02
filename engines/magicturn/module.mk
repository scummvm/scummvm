MODULE := engines/magicturn

MODULE_OBJS := \
	camera.o \
	collision.o \
	console.o \
	flight.o \
	font.o \
	game.o \
	gfx.o \
	house.o \
	interpreter.o \
	kernel.o \
	lightmanager.o \
	lightmaps.o \
	magicturn.o \
	materialmanager.o \
	metaengine.o \
	model.o \
	nresarchive.o \
	object.o \
	objparammanager.o \
	overlay.o \
	pathmanager.o \
	player.o \
	scene.o \
	script.o \
	soundmanager.o \
	textmanager.o \
	world.o

ifdef USE_TINYGL
MODULE_OBJS += \
	gfx_tinygl.o \
	gfx_tinygl_texture.o
endif

ifdef USE_OPENGL_SHADERS
MODULE_OBJS += \
	gfx_opengl_shaders.o \
	gfx_opengl_texture.o
endif

# This module can be built as a plugin
ifeq ($(ENABLE_MAGICTURN), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
