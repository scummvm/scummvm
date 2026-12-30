/* ScummVM - Graphic Adventure AweEngine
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

#include "audio/mixer.h"
#include "common/config-manager.h"
#include "common/rendermode.h"
#include "common/stream.h"
#include "common/translation.h"
#include "awe/awe.h"
#include "awe/engine.h"
#include "awe/gfx.h"
#include "awe/resource.h"
#include "awe/script.h"
#include "awe/system_stub.h"
#include "awe/video.h"

namespace Awe {

AweEngine *g_engine;


/* unused
static const struct {
	const char *name;
	int type;
} GRAPHICS[] = {
	{ "original", GRAPHICS_ORIGINAL },
	{ "software", GRAPHICS_SOFTWARE },
	{ "gl", GRAPHICS_GL },
	{ nullptr,  -1 }
};

static const struct {
	const char *name;
	int difficulty;
} DIFFICULTIES[] = {
	{ "easy", DIFFICULTY_EASY },
	{ "normal", DIFFICULTY_NORMAL },
	{ "hard", DIFFICULTY_HARD },
	{ nullptr,  -1 }
};
*/

// Initial window size when using OpenGL
static const int GL_WINDOW_W = 1280;
static const int GL_WINDOW_H = 800;

static Gfx *createGraphics(int type) {
	switch (type) {
	case GRAPHICS_ORIGINAL:
	case GRAPHICS_SOFTWARE: {
		debugC(kDebugInfo, "Using software graphics");
		Gfx *graphics = GraphicsSoft_create();
		graphics->_is1991 = (type == GRAPHICS_ORIGINAL);
		return graphics;
	}
	case GRAPHICS_GL:
		debugC(kDebugInfo, "Using GL graphics");
		return GraphicsGL_create();
	default:
		break;

	}

	return nullptr;
}

static int getGraphicsType(DataType type) {
	switch (type) {
	case DT_15TH_EDITION:
	case DT_20TH_EDITION:
	case DT_3DO:
		return GRAPHICS_GL;
	default:
		return GRAPHICS_ORIGINAL;
	}
}

AweEngine::AweEngine(OSystem *syst, const Awe::AweGameDescription *gameDesc)
		: Engine(syst), _gameDescription(gameDesc),
		_random("Awe") {
	g_engine = this;
}

AweEngine::~AweEngine() {
}

bool AweEngine::hasFeature(EngineFeature f) const {
	return f == kSupportsReturnToLauncher ||
		(f == kSupportsArbitraryResolutions && getGraphicsType(getDataType()) == GRAPHICS_GL);
}

void AweEngine::pauseEngineIntern(bool pause) {
	::Engine::pauseEngineIntern(pause);
	if (_sound)
		_sound->pauseMidi(pause);
}

void AweEngine::syncSoundSettings() {
	::Engine::syncSoundSettings();
	if (_sound)
		_sound->syncMidiVolume();
}

Common::Error AweEngine::run() {
	// Setup mixer
	if (!_mixer->isReady()) {
		warning("Sound initialization failed.");
	}

	const int part = 16001;
	const Language lang = getLanguage();
	const DataType dataType = getDataType();
	int graphicsType = GRAPHICS_SOFTWARE;

	DisplayMode dm;
	dm.mode = DisplayMode::WINDOWED;
	dm.width = GFX_W;
	dm.height = GFX_H;
	dm.opengl = (graphicsType == GRAPHICS_GL);

	const bool defaultGraphics = true;
	const bool demo3JoyInputs = false;

	Sound snd(_mixer);
	Awe::Engine *e = new Awe::Engine(&snd, dataType, part);

	if (ConfMan.hasKey("render_mode") && !ConfMan.get("render_mode").empty())
		e->_vid._useEGA = Common::parseRenderMode(ConfMan.get("render_mode")) == Common::kRenderEGA;

	if (defaultGraphics) {
		// if not set, use original software graphics for 199x editions and GL for the anniversary and 3DO versions
		graphicsType = getGraphicsType(dataType);
		dm.opengl = (graphicsType == GRAPHICS_GL);
	}

	if (dm.opengl) {
		dm.width = GL_WINDOW_W;
		dm.height = GL_WINDOW_H;
	}

	if (graphicsType != GRAPHICS_GL && dataType == DT_3DO) {
		graphicsType = GRAPHICS_SOFTWARE;
	}

	Gfx *graphics = createGraphics(graphicsType);

	if (!graphics) {
		delete e;
		return Common::Error(Common::kUnknownError, _s("This game requires OpenGL, which is not supported on your system"));
	}

	if (graphicsType != GRAPHICS_GL && dataType == DT_3DO) {
		// TODO: Select the best pixel format at runtime
		graphics->_format = Graphics::PixelFormat(2, 5, 5, 5, 0, 10, 5, 0, 0);
	}

	if (dataType == DT_20TH_EDITION) {
		ConfMan.registerDefault("difficulty", (int)DIFFICULTY_NORMAL);
		ConfMan.registerDefault("remastered_audio", true);
		ConfMan.registerDefault("dos_graphics", false);
		ConfMan.registerDefault("reached_checkpoints", "");
		ConfMan.registerDefault("last_checkpoint", 0);
		e->applySettings();

		switch (e->_script._difficulty) {
		case DIFFICULTY_EASY:
			debugC(kDebugInfo, "Using easy difficulty");
			break;
		case DIFFICULTY_NORMAL:
			debugC(kDebugInfo, "Using normal difficulty");
			break;
		case DIFFICULTY_HARD:
			debugC(kDebugInfo, "Using hard difficulty");
			break;
		}
	}

	if (dataType == DT_15TH_EDITION || dataType == DT_20TH_EDITION) {
		if (e->_res._useRemasteredAudio) {
			debugC(kDebugInfo, "Using remastered audio");
		} else {
			debugC(kDebugInfo, "Using original audio");
		}
	}

	SystemStub *stub = SystemStub_create(
		dataType == DT_15TH_EDITION ||
		dataType == DT_20TH_EDITION
	);
	stub->init(dm, graphics->_format);

	if (!graphics->isSupported()) {
		delete e;
		stub->fini();
		delete stub;
		delete graphics;
		return Common::Error(Common::kUnknownError, _s("This game requires OpenGL Framebuffer Objects, which are not supported on your system"));
	}

	_sound = &snd;
	e->setSystemStub(stub, graphics);

	if (demo3JoyInputs && dataType == DT_DOS) {
		e->_res.readDemo3Joy();
	}

	e->_res._copyProtection = ConfMan.getBool("copy_protection");
	e->setup(lang, graphicsType);

	while (!stub->_pi.quit) {
		e->run();
	}

	e->finish();
	_sound = nullptr;
	delete e;
	stub->fini();
	delete stub;
	delete graphics;

	return Common::kNoError;
}

DataType AweEngine::getDataType() const {
	return (DataType)_gameDescription->_gameType;
}

Common::Language AweEngine::getLanguage() const {
	return _gameDescription->desc.language;
}

} // namespace Awe
