/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#define FORBIDDEN_SYMBOL_EXCEPTION_mkdir
#define FORBIDDEN_SYMBOL_EXCEPTION_time_h	// sys/stat.h includes sys/time.h
#define FORBIDDEN_SYMBOL_EXCEPTION_printf	// used by sceClibPrintf()

#include "common/scummsys.h"
#include "common/config-manager.h"
#include "common/debug-channels.h"
#include "common/translation.h"
#include "common/textconsole.h"
#include "backends/platform/sdl/psp2/psp2.h"
#include "backends/saves/default/default-saves.h"
#include "backends/fs/posix-drives/posix-drives-fs-factory.h"
#include "backends/events/psp2sdl/psp2sdl-events.h"
#include "backends/keymapper/hardware-input.h"
#include <sys/stat.h>

#include <psp2/io/stat.h>
#include <psp2/kernel/clib.h>


static const Common::HardwareInputTableEntry psp2JoystickButtons[] = {
	// I18N: Hardware key on controller
	{ "JOY_A",              Common::JOYSTICK_BUTTON_A,              _s("Cross")       },
	// I18N: Hardware key on controller
	{ "JOY_B",              Common::JOYSTICK_BUTTON_B,              _s("Circle")      },
	// I18N: Hardware key on controller
	{ "JOY_X",              Common::JOYSTICK_BUTTON_X,              _s("Square")      },
	// I18N: Hardware key on controller
	{ "JOY_Y",              Common::JOYSTICK_BUTTON_Y,              _s("Triangle")    },
	// I18N: Hardware key on controller
	{ "JOY_BACK",           Common::JOYSTICK_BUTTON_BACK,           _s("Select")      },
	// I18N: Hardware key on controller
	{ "JOY_START",          Common::JOYSTICK_BUTTON_START,          _s("Start")       },
	{ "JOY_LEFT_SHOULDER",  Common::JOYSTICK_BUTTON_LEFT_SHOULDER,  _s("L")           },
	{ "JOY_RIGHT_SHOULDER", Common::JOYSTICK_BUTTON_RIGHT_SHOULDER, _s("R")           },
	{ "JOY_UP",             Common::JOYSTICK_BUTTON_DPAD_UP,        _s("D-pad up")    },
	{ "JOY_DOWN",           Common::JOYSTICK_BUTTON_DPAD_DOWN,      _s("D-pad down")  },
	{ "JOY_LEFT",           Common::JOYSTICK_BUTTON_DPAD_LEFT,      _s("D-pad left")  },
	{ "JOY_RIGHT",          Common::JOYSTICK_BUTTON_DPAD_RIGHT,     _s("D-pad right") },
	{ nullptr,              0,                                      nullptr           }
};

static const Common::AxisTableEntry psp2JoystickAxes[] = {
	{ "JOY_LEFT_STICK_X",  Common::JOYSTICK_AXIS_LEFT_STICK_X,  Common::kAxisTypeFull, _s("Left stick X")  },
	{ "JOY_LEFT_STICK_Y",  Common::JOYSTICK_AXIS_LEFT_STICK_Y,  Common::kAxisTypeFull, _s("Left stick Y")  },
	{ "JOY_RIGHT_STICK_X", Common::JOYSTICK_AXIS_RIGHT_STICK_X, Common::kAxisTypeFull, _s("Right stick X") },
	{ "JOY_RIGHT_STICK_Y", Common::JOYSTICK_AXIS_RIGHT_STICK_Y, Common::kAxisTypeFull, _s("Right stick Y") },
	{ nullptr,             0,                                   Common::kAxisTypeFull, nullptr             }
};

int access(const char *pathname, int mode) {
	struct stat sb;

	if (stat(pathname, &sb) == -1) {
		return -1;
	}

	return 0;
}

void OSystem_PSP2::init() {
	// Initialize File System Factory
	sceIoMkdir("ux0:data", 0755);
	sceIoMkdir("ux0:data/scummvm", 0755);
	sceIoMkdir("ux0:data/scummvm/saves", 0755);

	DrivesPOSIXFilesystemFactory *fsFactory = new DrivesPOSIXFilesystemFactory();
	fsFactory->addDrive("ux0:");
	fsFactory->addDrive("uma0:");

	_fsFactory = fsFactory;

	// Invoke parent implementation of this method
	OSystem_SDL::init();
}

void OSystem_PSP2::initBackend() {

	ConfMan.set("joystick_num", 0);
	ConfMan.registerDefault("fullscreen", true);
	ConfMan.registerDefault("aspect_ratio", false);
	ConfMan.registerDefault("gfx_mode", "2x");
	ConfMan.registerDefault("filtering", true);
	ConfMan.registerDefault("kbdmouse_speed", 3);
	ConfMan.registerDefault("joystick_deadzone", 2);
	ConfMan.registerDefault("touchpad_mouse_mode", false);
	ConfMan.registerDefault("frontpanel_touchpad_mode", false);

	ConfMan.setBool("fullscreen", true);

	if (!ConfMan.hasKey("aspect_ratio")) {
		ConfMan.setBool("aspect_ratio", false);
	}
	if (!ConfMan.hasKey("gfx_mode")) {
		ConfMan.set("gfx_mode", "2x");
	}
	if (!ConfMan.hasKey("filtering")) {
		ConfMan.setBool("filtering", true);
	}
	if (!ConfMan.hasKey("touchpad_mouse_mode")) {
		ConfMan.setBool("touchpad_mouse_mode", false);
	}
	if (!ConfMan.hasKey("frontpanel_touchpad_mode")) {
		ConfMan.setBool("frontpanel_touchpad_mode", false);
	}


	// Create the savefile manager
	if (_savefileManager == 0)
		_savefileManager = new DefaultSaveFileManager("ux0:data/scummvm/saves");

	// Controller mappings for Vita, various names have been used in various SDL versions
	SDL_GameControllerAddMapping("50535669746120436f6e74726f6c6c65,PSVita Controller,y:b0,b:b1,a:b2,x:b3,leftshoulder:b4,rightshoulder:b5,dpdown:b6,dpleft:b7,dpup:b8,dpright:b9,back:b10,start:b11,leftx:a0,lefty:a1,rightx:a2,righty:a3,");
	SDL_GameControllerAddMapping("50535669746120636f6e74726f6c6c65,PSVita controller,y:b0,b:b1,a:b2,x:b3,leftshoulder:b4,rightshoulder:b5,dpdown:b6,dpleft:b7,dpup:b8,dpright:b9,back:b10,start:b11,leftx:a0,lefty:a1,rightx:a2,righty:a3,");
	SDL_GameControllerAddMapping("50535669746120636f6e74726f6c6c65,PSVita controller 2,y:b0,b:b1,a:b2,x:b3,leftshoulder:b4,rightshoulder:b5,dpdown:b6,dpleft:b7,dpup:b8,dpright:b9,back:b10,start:b11,leftx:a0,lefty:a1,rightx:a2,righty:a3,");
	SDL_GameControllerAddMapping("50535669746120636f6e74726f6c6c65,PSVita controller 3,y:b0,b:b1,a:b2,x:b3,leftshoulder:b4,rightshoulder:b5,dpdown:b6,dpleft:b7,dpup:b8,dpright:b9,back:b10,start:b11,leftx:a0,lefty:a1,rightx:a2,righty:a3,");
	SDL_GameControllerAddMapping("50535669746120636f6e74726f6c6c65,PSVita controller 4,y:b0,b:b1,a:b2,x:b3,leftshoulder:b4,rightshoulder:b5,dpdown:b6,dpleft:b7,dpup:b8,dpright:b9,back:b10,start:b11,leftx:a0,lefty:a1,rightx:a2,righty:a3,");
	SDL_GameControllerAddMapping("505356697461206275696c74696e206a,PSVita builtin joypad,y:b0,b:b1,a:b2,x:b3,leftshoulder:b4,rightshoulder:b5,dpdown:b6,dpleft:b7,dpup:b8,dpright:b9,back:b10,start:b11,leftx:a0,lefty:a1,rightx:a2,righty:a3,");

	// Event source
	if (_eventSource == 0)
		_eventSource = new PSP2EventSource();

#ifdef USE_OPENGL
	// vitaGL compiles shaders at runtime with libshacccg.suprx, at the paths it searches
	SceIoStat stat;
	_glAvailable = sceIoGetstat("ur0:data/libshacccg.suprx", &stat) >= 0 ||
	               sceIoGetstat("ur0:data/external/libshacccg.suprx", &stat) >= 0;
#endif

	// SurfaceSDL uses SDL's GXM renderer. SDL's GLES renderers on top of vitaGL
	// are much slower (no RGB565 textures, so every update is converted), and
	// SDL then only starts vitaGL when the OpenGL manager creates its context.
	const char *renderDriver = nullptr;
	for (int i = 0; i < SDL_GetNumRenderDrivers(); i++) {
		SDL_RendererInfo info;
		if (SDL_GetRenderDriverInfo(i, &info) == 0 && !scumm_stricmp(info.name, "VITA gxm"))
			renderDriver = "VITA gxm";
	}
	// Without shaders, SDL's GLES renderer can't work either
	if (!renderDriver && !_glAvailable)
		renderDriver = "software";
	if (renderDriver)
		SDL_SetHint(SDL_HINT_RENDER_DRIVER, renderDriver);

	if (!_glAvailable) {
		warning("libshacccg.suprx not found, OpenGL is disabled");

		// Don't start in an OpenGL mode from the config file. The session
		// domain is not saved, so the setting is kept for when OpenGL works.
		if (ConfMan.get("gfx_mode").equalsIgnoreCase("opengl"))
			ConfMan.set("gfx_mode", "normal", Common::ConfigManager::kSessionDomain);
	}

	// Invoke parent implementation of this method
	OSystem_SDL::initBackend();

#if defined(USE_OPENGL_GAME) || defined(USE_OPENGL_SHADERS)
	if (!_glAvailable) {
		// 3D engines fall back to their software renderer (TinyGL)
		_oglType = OpenGL::kContextNone;
		_supportsShaders = false;
	}
#endif
}

#if defined(USE_MULTIPLE_RENDERERS) && defined(USE_OPENGL)
// Once vitaGL owns GXM, SDL's GXM renderer can no longer start, so SurfaceSDL
// would fail and ScummVM would quit. Stay on the OpenGL manager until the next
// restart instead. The SurfaceSDL choice is still written to the config file,
// so it takes effect after restarting.
bool OSystem_PSP2::setGraphicsMode(int mode, uint flags) {
	static bool glUsed = false;
	static int lastRequested = -1;

	if (!_glAvailable && ((flags & kGfxModeRender3d) ||
	    (mode >= _firstMode[GraphicsManagerOpenGL] && mode <= _lastMode[GraphicsManagerOpenGL])))
		return false;

	// Also covers starting up directly in OpenGL mode
	if (_graphicsMode >= _firstMode[GraphicsManagerOpenGL] && _graphicsMode <= _lastMode[GraphicsManagerOpenGL])
		glUsed = true;

	const bool render3d = (flags & kGfxModeRender3d) != 0;
	const bool toSurface = !render3d &&
		mode >= _firstMode[GraphicsManagerSurfaceSDL] && mode <= _lastMode[GraphicsManagerSurfaceSDL];

	// Going from SurfaceSDL straight into a 3D game crashes on "Return to
	// Launcher". Switch to 2D OpenGL first, as if OpenGL had been selected.
	if (render3d && _glAvailable &&
	    _graphicsMode >= _firstMode[GraphicsManagerSurfaceSDL] && _graphicsMode <= _lastMode[GraphicsManagerSurfaceSDL]) {
		if (!OSystem_SDL::setGraphicsMode(_defaultMode[GraphicsManagerOpenGL], kGfxModeNoFlags))
			return false;
		glUsed = true;
	}

	const int requested = mode;
	if (glUsed && toSurface) {
		// Only tell the user when they picked a different mode. Starting a game
		// or returning to the launcher requests the configured mode again.
		if (requested != lastRequested)
			displayMessageOnOSD(_("Restart ScummVM to switch back from OpenGL"));
		mode = _defaultMode[GraphicsManagerOpenGL];
	}

	const bool result = OSystem_SDL::setGraphicsMode(mode, flags);

	if (render3d || (mode >= _firstMode[GraphicsManagerOpenGL] && mode <= _lastMode[GraphicsManagerOpenGL]))
		glUsed = true;
	if (!render3d)
		lastRequested = requested;

	return result;
}

const OSystem::GraphicsMode *OSystem_PSP2::getSupportedGraphicsModes() const {
	if (_glAvailable || _graphicsModes.empty())
		return OSystem_SDL::getSupportedGraphicsModes();

	// Without OpenGL, only list the SurfaceSDL modes (they come first)
	if (_surfaceModes.empty()) {
		for (int i = _firstMode[GraphicsManagerSurfaceSDL]; i <= _lastMode[GraphicsManagerSurfaceSDL]; i++)
			_surfaceModes.push_back(_graphicsModes[i]);
		GraphicsMode nullMode;
		memset(&nullMode, 0, sizeof(nullMode));
		_surfaceModes.push_back(nullMode);
	}
	return _surfaceModes.begin();
}
#endif

bool OSystem_PSP2::hasFeature(Feature f) {
	if (f == kFeatureFullscreenMode)
		return false;
	return (f == kFeatureKbdMouseSpeed ||
		f == kFeatureJoystickDeadzone ||
		f == kFeatureTouchpadMode ||
		OSystem_SDL::hasFeature(f));
}

void OSystem_PSP2::logMessage(LogMessageType::Type type, const char *message) {
	sceClibPrintf(message);

	// Log only error messages to file
	if (type == LogMessageType::kError && _logger)
		_logger->print(message);
}

Common::Path OSystem_PSP2::getDefaultConfigFileName() {
	return "ux0:data/scummvm/scummvm.ini";
}

Common::Path OSystem_PSP2::getDefaultLogFileName() {
	return "ux0:data/scummvm/scummvm.log";
}

void OSystem_PSP2::addSysArchivesToSearchSet(Common::SearchSet &s, int priority) {
#ifdef DATA_PATH
	// Add the global DATA_PATH to the directory search list
	// FIXME: We use depth = 4 for now, to match the old code. May want to change that
	Common::FSNode dataNode(DATA_PATH);
	if (dataNode.exists() && dataNode.isDirectory()) {
		s.add(DATA_PATH, new Common::FSDirectory(dataNode, 4), priority);
	}
#endif

	// Don't add current working directory: there is none
}

Common::HardwareInputSet *OSystem_PSP2::getHardwareInputSet() {
	using namespace Common;

	CompositeHardwareInputSet *inputSet = new CompositeHardwareInputSet();

	// Users may use USB / bluetooth mice and keyboards
	inputSet->addHardwareInputSet(new MouseHardwareInputSet(defaultMouseButtons));
	inputSet->addHardwareInputSet(new KeyboardHardwareInputSet(defaultKeys, defaultModifiers));
	inputSet->addHardwareInputSet(new JoystickHardwareInputSet(psp2JoystickButtons, psp2JoystickAxes));

	return inputSet;
}
