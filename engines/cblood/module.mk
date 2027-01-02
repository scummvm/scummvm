MODULE := engines/cblood

MODULE_OBJS := \
	alien_transfer.o \
	cblood.o \
	cockpit_panel.o \
	cockpit_screen.o \
	flight_control.o \
	flight_curve.o \
	flight_descent.o \
	flight_generator.o \
	flight_indicators.o \
	flight_input.o \
	flight_loop.o \
	flight_model.o \
	flight_noise.o \
	flight_scenery.o \
	flight_terrain.o \
	galaxy_map_screen.o \
	game_clock.o \
	game_state.o \
	hand.o \
	input.o \
	landing.o \
	metaengine.o \
	native_clock.o \
	native_save.o \
	planar.o \
	planet.o \
	planet_destruction.o \
	planet_flight.o \
	planet_geophoto.o \
	planet_hyperspace.o \
	planet_scene.o \
	planet_screen.o \
	planet_terrain.o \
	planet_window.o \
	readout.o \
	renderer.o \
	resources.o \
	saves.o \
	screen_controller.o \
	sound.o \
	sound_stream.o \
	startup.o \
	startup_screen.o \
	upcom_controller.o \
	upcom_draw.o \
	upcom_gate.o \
	upcom_panel.o \
	upcom_presenter.o \
	upcom_save.o \
	upcom_script.o \
	upcom_session.o \
	upcom_visual.o \
	upcom_vocabulary.o

MODULE_DIRS += \
	engines/cblood

# This module can be built as a plugin
ifeq ($(ENABLE_CBLOOD), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
