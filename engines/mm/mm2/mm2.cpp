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
#include "mm/mm2/formats/event_script.h"
#include "mm/mm2/formats/images.h"
#include "mm/mm2/formats/monster_record.h"
#include "mm/mm2/formats/sound_effect.h"
#include "mm/mm2/formats/spellcasting.h"
#include "mm/mm2/formats/text_input.h"
#include "mm/mm2/formats/wrapped_text.h"
#include "mm/mm2/formats/text_window.h"
#include "mm/mm2/gfx/gfx.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/views.h"
#include "mm/mm2/views/play/play_services.h"
#include <functional>
#include "common/endian.h"
#include "common/random.h"
#include "common/savefile.h"
#include "mm/mm2/formats/resident_random.h"
#include "mm/mm2/internal.h"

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
	Common::String filename(name);
	filename += (_renderMode == Common::kRenderCGA) ? ".4" : ".16";
	return Common::Path(filename);
}

bool MM2Engine::loadFont() {
	Common::File f;
	if (!f.open("mm2.ch") || f.size() < 128 * kTextCellHeight) {
		GUIErrorMessage(_("Could not load the game font MM2.CH"));
		return false;
	}

	_fontData.resize(f.size());
	return f.read(_fontData.data(), _fontData.size()) == _fontData.size();
}

bool MM2Engine::delayWithInput(uint32 millis) {
	const uint32 endTime = g_system->getMillis() + millis;
	Common::Event event;

	while (!shouldQuit() && g_system->getMillis() < endTime) {
		while (g_engine->pollEngineEvent(event)) {
			if (event.type == Common::EVENT_QUIT)
				return false;
			if (event.type == Common::EVENT_KEYDOWN ||
					event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START ||
					event.type == Common::EVENT_LBUTTONDOWN)
				return false;
		}

		g_engine->sleepMillis(10);
	}

	return !shouldQuit();
}

bool MM2Engine::delayTimerTicks(uint32 ticks) {
	return delayWithInput(timerTicksToMillis(ticks));
}

void MM2Engine::waitTimerTicks(uint16 ticks) {
	if (!ticks)
		return;
	const uint64 now = uint64(g_system->getMillis() - _timerOrigin) * 1000;
	const uint64 currentTick = now * 1193182 / (1024 * 1000000ULL);
	const uint64 deadline = ((currentTick + ticks) * 1024 * 1000000ULL + 1193181) / 1193182;
	while (!shouldQuit() && uint64(g_system->getMillis() - _timerOrigin) * 1000 < deadline)
		g_engine->sleepMillis(1);
}

KeybindingAction MM2Engine::waitMenuFrame(uint32 ticks) {
	const uint32 millis = timerTicksToMillis(ticks);
	const uint32 endTime = g_system->getMillis() + millis;
	Common::Event event;

	while (!shouldQuit() && g_system->getMillis() < endTime) {
		while (g_engine->pollEngineEvent(event)) {
			if (event.type == Common::EVENT_QUIT)
				return KEYBIND_ESCAPE;
			if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START)
				return (KeybindingAction)event.customType;
		}

		g_engine->sleepMillis(10);
	}

	return KEYBIND_NONE;
}

KeybindingAction MM2Engine::pollMenuAction() {
	Common::Event event;
	while (g_engine->pollEngineEvent(event)) {
		if (event.type == Common::EVENT_QUIT)
			return KEYBIND_ESCAPE;
		if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START)
			return (KeybindingAction)event.customType;
	}
	return KEYBIND_NONE;
}

KeybindingAction MM2Engine::waitForEscape() {
	Common::Event event;

	while (!shouldQuit()) {
		while (g_engine->pollEngineEvent(event)) {
			if (event.type == Common::EVENT_QUIT)
				return KEYBIND_ESCAPE;
			if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START &&
					event.customType == KEYBIND_ESCAPE) {
				mixResidentSeedWithClock();
				return KEYBIND_ESCAPE;
			}
		}

		g_engine->sleepMillis(10);
	}

	return KEYBIND_ESCAPE;
}

void MM2Engine::mixResidentSeedWithClock() {
	TimeDate time;
	g_system->getTimeAndDate(time);
	const uint16 cx = uint16((time.tm_hour << 8) | time.tm_min);
	const uint16 dx = uint16((time.tm_sec << 8) | ((g_system->getMillis() / 10) % 100));
	Formats::ResidentRandom seedMixer(_residentSeed);
	seedMixer.mixDosTime(dx, cx);
	_residentSeed = seedMixer.seed();
}

Common::String MM2Engine::rosterSaveName() const {
	return Common::String::format("%s-roster.dat", _targetName.c_str());
}

void MM2Engine::loadSpellMetadata() {
	Common::File spells;
	if (!spells.open("spells.dat"))
		error("MM2: Could not open spells.dat");
	_spellMetadata.resize(0xc0);
	if (spells.read(_spellMetadata.data(), _spellMetadata.size()) != _spellMetadata.size())
		error("MM2: Could not read spell metadata");
}

bool MM2Engine::pollEngineEvent(Common::Event &event) {
	if (_engineEvents.empty())
		pumpViewEvents();

	if (!_engineEvents.empty()) {
		event = _engineEvents.pop();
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
			_playResidentState.size() > 0x4a15 ? READ_LE_UINT16(&_playResidentState[0x4a14]) : 0,
			Formats::WorldData::getAnimationRandomDraws(), Formats::WorldData::isAnimationActive() ? 1 : 0,
			_playResidentState.size() > 0x3ce ? _playResidentState[0x3ce] : 0);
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
			const bool play = _playSessionActive && _playResidentState.size() > 0x4a15;
			const uint16 current = play ? READ_LE_UINT16(&_playResidentState[0x4a14]) : _residentSeed;
			const uint16 native = _seedResync[index];
			if (current != native) {
				debugC(1, kDebugLevelEventRec, "mm2:seed-resync read=%u engine=%04x native=%04x", index + 1, current, native);
				if (play)
					WRITE_LE_UINT16(&_playResidentState[0x4a14], native);
				else
					_residentSeed = native;
			}
		}
	}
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
	if (!Data::setupResidentData(name, _playResidentState.data(), _playResidentState.size()))
		error("MM2: Could not set up resident data %s", name);
}

bool MM2Engine::initializeWindows() {
	_displayDriver.reset(new Gfx::DisplayDriver(_renderMode == Common::kRenderCGA));
	_windows.reset(new Gfx::Windows(*_displayDriver));
	Gfx::Windows &w = windows();
	w.setCachedFile(0, _fontData.data());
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
	Gfx::GFX::setPalette(_renderMode);
	mixResidentSeedWithClock();
	if (!loadFont() || !initializeWindows())
		return Common::kNoError;
	setDebugger(new Console());

	MetaEngine::setKeybindingMode(KBMODE_MENUS);

	_sound = new Sound();
	_sound->init();
	Gfx::GFX::setPalette(_renderMode);

	_views = new Views::ScreenViews();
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
		loadSpellMetadata();
	addView(loadAtStartup ? "Play" : "Intro");
	runGame();

	delete _views;
	_views = nullptr;

	return Common::kNoError;
}

} // namespace MM2
} // namespace MM
