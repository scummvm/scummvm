MODULE := engines/ngi

MODULE_OBJS = \
	anihandler.o \
	behavior.o \
	console.o \
	determinism.o \
	fader.o \
	font.o \
	gameloader.o \
	gfx.o \
	guimanager.o \
	init.o \
	input.o \
	interaction.o \
	inventory.o \
	messagehandlers.o \
	messages.o \
	metaengine.o \
	modal.o \
	motion.o \
	ngi.o \
	ngiarchive.o \
	physics.o \
	preloadmanager.o \
	region.o \
	scene.o \
	scenecontroller.o \
	sceneobjects.o \
	sound.o \
	stateloader.o \
	statesaver.o \
	statics.o \
	utils.o \
	xmlnode.o \
	xmlproject.o \
	zcontroller.o \
	box2d/Collision/Shapes/b2ChainShape.o \
	box2d/Collision/Shapes/b2CircleShape.o \
	box2d/Collision/Shapes/b2EdgeShape.o \
	box2d/Collision/Shapes/b2PolygonShape.o \
	box2d/Collision/b2BroadPhase.o \
	box2d/Collision/b2CollideCircle.o \
	box2d/Collision/b2CollideEdge.o \
	box2d/Collision/b2CollidePolygon.o \
	box2d/Collision/b2Collision.o \
	box2d/Collision/b2Distance.o \
	box2d/Collision/b2DynamicTree.o \
	box2d/Collision/b2TimeOfImpact.o \
	box2d/Common/b2BlockAllocator.o \
	box2d/Common/b2Draw.o \
	box2d/Common/b2Math.o \
	box2d/Common/b2Settings.o \
	box2d/Common/b2StackAllocator.o \
	box2d/Common/b2Timer.o \
	box2d/Dynamics/Contacts/b2ChainAndCircleContact.o \
	box2d/Dynamics/Contacts/b2ChainAndPolygonContact.o \
	box2d/Dynamics/Contacts/b2CircleContact.o \
	box2d/Dynamics/Contacts/b2Contact.o \
	box2d/Dynamics/Contacts/b2ContactSolver.o \
	box2d/Dynamics/Contacts/b2EdgeAndCircleContact.o \
	box2d/Dynamics/Contacts/b2EdgeAndPolygonContact.o \
	box2d/Dynamics/Contacts/b2PolygonAndCircleContact.o \
	box2d/Dynamics/Contacts/b2PolygonContact.o \
	box2d/Dynamics/Joints/b2DistanceJoint.o \
	box2d/Dynamics/Joints/b2FrictionJoint.o \
	box2d/Dynamics/Joints/b2GearJoint.o \
	box2d/Dynamics/Joints/b2Joint.o \
	box2d/Dynamics/Joints/b2MouseJoint.o \
	box2d/Dynamics/Joints/b2PrismaticJoint.o \
	box2d/Dynamics/Joints/b2PulleyJoint.o \
	box2d/Dynamics/Joints/b2RevoluteJoint.o \
	box2d/Dynamics/Joints/b2RopeJoint.o \
	box2d/Dynamics/Joints/b2WeldJoint.o \
	box2d/Dynamics/Joints/b2WheelJoint.o \
	box2d/Dynamics/b2Body.o \
	box2d/Dynamics/b2ContactManager.o \
	box2d/Dynamics/b2Fixture.o \
	box2d/Dynamics/b2Island.o \
	box2d/Dynamics/b2World.o \
	box2d/Dynamics/b2WorldCallbacks.o \
	box2d/Rope/b2Rope.o \
	debugger/testmode.o \
	fullpipe/achievements.o \
	fullpipe/arcadeinterface.o \
	fullpipe/chaptercontroller.o \
	fullpipe/chaptermanager.o \
	fullpipe/controllerhelpers.o \
	fullpipe/exitmanager.o \
	fullpipe/floaters.o \
	fullpipe/fpcontroller.o \
	fullpipe/fpguicontroller.o \
	fullpipe/help.o \
	fullpipe/hintmanager.o \
	fullpipe/highlight.o \
	fullpipe/inventorycontroller.o \
	fullpipe/lift.o \
	fullpipe/liftcontroller.o \
	fullpipe/mainmenucontroller.o \
	fullpipe/map.o \
	fullpipe/mapwindowcontroller.o \
	fullpipe/noactionlogger.o \
	fullpipe/notebook.o \
	fullpipe/objhelper.o \
	fullpipe/sc01controller.o \
	fullpipe/sc02controller.o \
	fullpipe/sc03controller.o \
	fullpipe/sc04controller.o \
	fullpipe/sc05controller.o \
	fullpipe/sc06controller.o \
	fullpipe/sc07controller.o \
	fullpipe/sc08controller.o \
	fullpipe/sc09controller.o \
	fullpipe/sc10controller.o \
	fullpipe/sc11controller.o \
	fullpipe/sc12controller.o \
	fullpipe/sc13controller.o \
	fullpipe/sc14controller.o \
	fullpipe/sc15controller.o \
	fullpipe/sc17controller.o \
	fullpipe/sc27controller.o \
	fullpipe/sc29controller.o \
	fullpipe/sc38controller.o \
	fullpipe/scene01.o \
	fullpipe/scene02.o \
	fullpipe/scene03.o \
	fullpipe/scene04.o \
	fullpipe/scene05.o \
	fullpipe/scene06.o \
	fullpipe/scene07.o \
	fullpipe/scene08.o \
	fullpipe/scene09.o \
	fullpipe/scene10.o \
	fullpipe/scene11.o \
	fullpipe/scene12.o \
	fullpipe/scene13.o \
	fullpipe/scene14.o \
	fullpipe/scene15.o \
	fullpipe/scene16.o \
	fullpipe/scene17.o \
	fullpipe/scene18and19.o \
	fullpipe/scene20.o \
	fullpipe/scene21.o \
	fullpipe/scene22.o \
	fullpipe/scene23.o \
	fullpipe/scene24.o \
	fullpipe/scene25.o \
	fullpipe/scene26.o \
	fullpipe/scene27.o \
	fullpipe/scene28.o \
	fullpipe/scene29.o \
	fullpipe/scene30.o \
	fullpipe/scene31.o \
	fullpipe/scene32.o \
	fullpipe/scene33.o \
	fullpipe/scene34.o \
	fullpipe/scene35.o \
	fullpipe/scene36.o \
	fullpipe/scene37.o \
	fullpipe/scene38.o \
	fullpipe/sceneDbg.o \
	fullpipe/sceneFinal.o \
	fullpipe/sceneIntro.o \
	fullpipe/sceneIntroDemo.o \
	fullpipe/scenecontrollers.o \
	fullpipe/scenes.o \
	fullpipe/statemanager.o \
	fullpipe/taskmanager.o \
	fullpipe/tremble.o \
	fullpipe/tutorialcontroller.o \
	fullpipe/tutorialmanager.o \
	fullpipe/waitscreen.o

ifdef USE_IMGUI
MODULE_OBJS += \
	debugger/debugtools.o
endif

# This module can be built as a plugin
ifeq ($(ENABLE_NGI), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
