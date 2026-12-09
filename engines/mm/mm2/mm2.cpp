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

#include "common/config-manager.h"
#include "common/debug.h"
#include "common/events.h"
#include "common/file.h"
#include "common/stream.h"
#include "common/fs.h"
#include "common/rendermode.h"
#include "common/str.h"
#include "common/system.h"
#include "common/translation.h"
#include "engines/util.h"
#include "graphics/managed_surface.h"
#include "graphics/framelimiter.h"
#include "mm/mm2/console.h"
#include "mm/mm2/gfx/animation.h"
#include "mm/mm2/utils/random.h"
#include "mm/mm2/gfx/palette.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/dialogs.h"
#include "mm/mm2/views/play/monster_animation.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "mm/mm2/views/play/script_services.h"
#include <functional>
#include "common/endian.h"
#include "common/random.h"
#include "common/savefile.h"

namespace MM {
namespace MM2 {

MM2Engine *g_engine = nullptr;

MM2Engine::MM2Engine(OSystem *syst, const MightAndMagicGameDescription *gameDesc) :
		MMEngine(syst, gameDesc), Graphics::Views::Events("mm2", 50) {
	g_engine = this;
}

MM2Engine::~MM2Engine() {
	g_engine = nullptr;
	delete _sound;
}

void MM2Engine::initRenderMode() {
	_renderMode = Common::kRenderEGA;

	const Common::RenderMode configRenderMode =
		Common::parseRenderMode(ConfMan.get("render_mode"));

	if (configRenderMode == Common::kRenderCGA || configRenderMode == Common::kRenderEGA)
		_renderMode = configRenderMode;
}

Common::Path MM2Engine::getImageResourceName(const char *name) const {
	return _resources.imageName(name, _renderMode);
}

void MM2Engine::waitTimerTicks(uint16 ticks) {
	if (!ticks)
		return;
	const uint64 currentTick = timerTicks();
	const uint64 deadline = timerTicksToMicros(currentTick + ticks);
	while (!shouldQuit() && uint64(g_system->getMillis() - _timerOrigin) * 1000 < deadline)
		g_engine->sleepMillis(1);
}

void MM2Engine::mixResidentSeedWithClock() {
	TimeDate time;
	g_system->getTimeAndDate(time);
	const uint16 cx = uint16((time.tm_hour << 8) | time.tm_min);
	const uint16 dx = uint16((time.tm_sec << 8) | ((g_system->getMillis() / 10) % 100));
	ResidentRandom seedMixer(_residentSeed);
	seedMixer.mixDosTime(dx, cx);
	_residentSeed = seedMixer.seed();
}

Common::String MM2Engine::rosterSaveName() const {
	return Common::String::format("%s-roster.dat", _targetName.c_str());
}

bool MM2Engine::pollEngineEvent(Common::Event &event, bool pump) {
	bool found = _views->_play.takeEvent(event);
	if (!found && pump) {
		pumpViewEvents();
		found = _views->_play.takeEvent(event);
	}

	if (found) {
		if (!_peekingInput)
			noteInputConsumed(event);
		return true;
	}

	if (shouldQuit()) {
		event = Common::Event();
		event.type = Common::EVENT_QUIT;
		return true;
	}

	return false;
}

void MM2Engine::noteInputConsumed(const Common::Event &event) {
	if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START ||
			(event.type == Common::EVENT_KEYDOWN && !event.kbdRepeat &&
			event.kbd.keycode != Common::KEYCODE_LCTRL && event.kbd.keycode != Common::KEYCODE_RCTRL &&
			event.kbd.keycode != Common::KEYCODE_LSHIFT && event.kbd.keycode != Common::KEYCODE_RSHIFT &&
			event.kbd.keycode != Common::KEYCODE_LALT && event.kbd.keycode != Common::KEYCODE_RALT))
	{
		debugC(1, kDebugLevelEventRec, "mm2:input-consumed seed=%04x play=%04x anim=%u animating=%d mode=%02x", _residentSeed,
			_playState.resident.size() > 0x4a15 ? READ_LE_UINT16(&_playState.resident[0x4a14]) : 0,
			Gfx::getAnimationRandomDraws(), (Gfx::isAnimationActive() || _serviceAnimationPoll || (_views &&
				(_views->_tilePrompt.isAnimating() || _views->_tavern.isAnimating()))) ? 1 : 0,
			_playState.resident.size() > 0x3ce ? _playState.resident[0x3ce] : 0);
		if (!_seedResyncLoaded) {
			_seedResyncLoaded = true;
			if (ConfMan.hasKey("mm2_seed_file")) {
				Common::FSNode node(ConfMan.getPath("mm2_seed_file"));
				Common::SeekableReadStream *stream = node.createReadStream();
				if (stream) {
					while (!stream->eos()) {
						const Common::String line = stream->readLine();
						if (!line.empty())
							_seedResync.push_back(uint16(strtol(line.c_str(), nullptr, 16)));
					}
					delete stream;
				}
			}
		}
		const uint index = _consumedInputs++;
		if (index < _seedResync.size()) {
			const bool play = _playSessionActive && _playState.resident.size() > 0x4a15;
			const uint16 current = play ? READ_LE_UINT16(&_playState.resident[0x4a14]) : _residentSeed;
			const uint16 native = _seedResync[index];
			if (current != native) {
				debugC(1, kDebugLevelEventRec, "mm2:seed-resync read=%u engine=%04x native=%04x", index + 1, current, native);
				if (play)
					WRITE_LE_UINT16(&_playState.resident[0x4a14], native);
				else
					_residentSeed = native;
			}
		}
	}
}

Views::MapView &MM2Engine::mapView() {
	return _views->_play._mapView;
}

Views::PlayPanels &MM2Engine::panels() {
	return _views->_play._panels;
}

uint64 MM2Engine::timerTicks() const {
	return millisToTimerTicks(g_system->getMillis() - _timerOrigin);
}

uint32 MM2Engine::timerTickDeadline(uint16 ticks) const {
	return _timerOrigin + timerWaitEnd(g_system->getMillis() - _timerOrigin, ticks);
}

void MM2Engine::noteKeyConsumed(const Common::KeyState &key) {
	Common::Event event;
	event.type = Common::EVENT_KEYDOWN;
	event.kbd = key;
	noteInputConsumed(event);
}

void MM2Engine::noteActionConsumed(int action) {
	Common::Event event;
	event.type = Common::EVENT_CUSTOM_ENGINE_ACTION_START;
	event.customType = action;
	noteInputConsumed(event);
}

void MM2Engine::sleepMillis(uint32 millis) {
	pumpViewEvents();
	g_system->delayMillis(millis);
}

void MM2Engine::pumpViewEvents() {
	if (!pumpEvents() && !shouldQuit())
		quitGame();
}

void MM2Engine::applyResidentTable(const char *name) {
	if (!Data::setupResidentData(name, _playState.resident.data(), _playState.resident.size()))
		error("MM2: Could not set up resident data %s", name);
}

bool MM2Engine::initializeWindows() {
	_displayDriver.reset(new Gfx::DisplayDriver(_renderMode == Common::kRenderCGA));
	_windows.reset(new Gfx::Windows(*_displayDriver));
	Gfx::Windows &w = windows();
	w.setCachedFile(0, _resources.font());
	_mainTextWindow = w.createTextWindow(0, 0, 39, 23);
	_mainGraphicsWindow = w.createGraphicsWindow(0, 0, 319, 199);
	w.activateGraphicsWindow(_mainGraphicsWindow);
	w.activateTextWindow(_mainTextWindow);
	w.setTextWindowCachedFile(0);
	return true;
}

Gfx::Windows &MM2Engine::windows() {
	_displayDriver->setTarget(_activeDisplayPage ? &_playDisplayPage : g_engine->getScreen());
	return *_windows;
}

Common::Error MM2Engine::run() {
	initRenderMode();
	initGraphics(320, 200);
	_timerOrigin = g_system->getMillis();
	Gfx::setPalette(_renderMode);
	mixResidentSeedWithClock();
	if (!_resources.loadFont() || !initializeWindows())
		return Common::kNoError;
	setDebugger(new Console());

	MetaEngine::setKeybindingMode(KBMODE_MENUS);

	_sound = new Sound();
	_sound->init();
	Gfx::setPalette(_renderMode);

	_views = new Views::Dialogs();
	bool loadAtStartup = false;
	if (ConfMan.hasKey("save_slot")) {
		const int slot = ConfMan.getInt("save_slot");
		if (slot >= 0) {
			loadAtStartup = loadGameState(slot).getCode() == Common::kNoError;
			if (!loadAtStartup)
				warning("MM2: Could not load save slot %d", slot);
		}
	}
	if (loadAtStartup)
		_spellData.load();
	_views->openStartingView(loadAtStartup);
	runGame();
	if (_playSessionActive) {
		_residentSeed = READ_LE_UINT16(&_playState.resident[0x4a14]);
		_playSessionActive = false;
		_activeDisplayPage = 0;
	}

	delete _views;
	_views = nullptr;

	return Common::kNoError;
}

} // namespace MM2
} // namespace MM
