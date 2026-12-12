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

#include "common/archive.h"
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/events.h"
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

namespace MM {
namespace MM2 {

bool MM2Engine::shouldQuit() const {
	return Engine::shouldQuit() || _menuLoadInterrupt;
}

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
	_resources.setRenderMode(Common::parseRenderMode(ConfMan.get("render_mode")));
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

void MM2Engine::noteInputConsumed(const Common::Event &event) {
	if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START ||
			(event.type == Common::EVENT_KEYDOWN && !event.kbdRepeat &&
			event.kbd.keycode != Common::KEYCODE_LCTRL && event.kbd.keycode != Common::KEYCODE_RCTRL &&
			event.kbd.keycode != Common::KEYCODE_LSHIFT && event.kbd.keycode != Common::KEYCODE_RSHIFT &&
			event.kbd.keycode != Common::KEYCODE_LALT && event.kbd.keycode != Common::KEYCODE_RALT))
	{
		debugC(1, kDebugLevelEventRec, "mm2:input-consumed seed=%04x play=%04x anim=%u animating=%d mode=%02x", _residentSeed,
			_playState.resident.size() > 0x4a15 ? READ_LE_UINT16(&_playState.resident[Data::kRandomSeed]) : 0,
			Gfx::getAnimationRandomDraws(), (Gfx::isAnimationActive() || _serviceAnimationPoll || (_views && _views->isAnimating())) ? 1 : 0,
			_playState.resident.size() > Data::kPanelMode ? _playState.resident[Data::kPanelMode] : 0);
		if (!_seedResyncLoaded) {
			_seedResyncLoaded = true;
			if (ConfMan.hasKey("mm2_seed_file"))
				Resources::readReplaySeeds(ConfMan.getPath("mm2_seed_file"), _seedResync);
		}
		const uint index = _consumedInputs++;
		if (index < _seedResync.size()) {
			const bool play = _playSessionActive && _playState.resident.size() > 0x4a15;
			const uint16 current = play ? READ_LE_UINT16(&_playState.resident[Data::kRandomSeed]) : _residentSeed;
			const uint16 native = _seedResync[index];
			if (current != native) {
				debugC(1, kDebugLevelEventRec, "mm2:seed-resync read=%u engine=%04x native=%04x", index + 1, current, native);
				if (play)
					WRITE_LE_UINT16(&_playState.resident[Data::kRandomSeed], native);
				else
					_residentSeed = native;
			}
		}
	}
}

Views::CharacterSheet &MM2Engine::characterSheet() {
	return _views->_characterSheet;
}

Views::MapView &MM2Engine::mapView() {
	return _views->_play._mapView;
}

Views::Play &MM2Engine::play() {
	return _views->_play;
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

bool MM2Engine::pollViewEvents(bool duringEffect) {
	using namespace Graphics::Views;
	Common::Event event;
	while (g_system->getEventManager()->pollEvent(event)) {
		switch (event.type) {
		case Common::EVENT_QUIT:
		case Common::EVENT_RETURN_TO_LAUNCHER:
			return false;
		case Common::EVENT_KEYDOWN:
			if (event.kbd.keycode < Common::KEYCODE_NUMLOCK)
				msgKeypress(KeypressMessage(event.kbd));
			break;
		case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
			msgAction(ActionMessage(event.customType));
			break;
		default:
			if (Common::isMouseEvent(event))
				continue;
			break;
		}
		auto *view = dynamic_cast<Views::PlayInput *>(focusedView());
		if (duringEffect || !view || !view->effectPending())
			_nextViewFrame = 0;
		break;
	}
	return true;
}

void MM2Engine::updateViewFrame() {
	const uint32 now = g_system->getMillis();
	if (_nextViewFrame && int32(now - _nextViewFrame) < 0)
		return;
	_nextViewFrame = now + 1000 / getFrameRate();
	tick();
	drawElements();
	updateScreen();
}

void MM2Engine::runViewLoop() {
	enum Stage { kPoll, kCheckDeadline, kSleep };
	Stage stage = kPoll;
	bool resumeEvent = false;
	while (focusedView() && !Engine::shouldQuit()) {
		auto *view = dynamic_cast<Views::PlayInput *>(focusedView());
		if (view && view->effectPending()) {
			if (int32(g_system->getMillis() - view->effectDeadline()) >= 0) {
				view->tick();
				if (focusedView() != view || !view->effectPending())
					continue;
			}
			if (!pollViewEvents(true) || !focusedView())
				break;
			updateViewFrame();
			g_system->delayMillis(1);
			continue;
		}
		if (stage == kPoll) {
			stage = kCheckDeadline;
			if (!pollViewEvents() || !focusedView())
				break;
			view = dynamic_cast<Views::PlayInput *>(focusedView());
			if (view && view->effectPending()) {
				resumeEvent = true;
				continue;
			}
		}
		uint32 deadline;
		if (stage == kCheckDeadline) {
			if (resumeEvent) {
				_nextViewFrame = 0;
				resumeEvent = false;
			}
			if (_menuLoadInterrupt && !Engine::shouldQuit()) {
				_menuLoadInterrupt = false;
				_sound->stop();
				_resources.loadSpells();
				replaceView(&_views->_play, true);
				view = &play();
			}
			stage = kSleep;
			if (view && view->nextInputPoll(deadline) && int32(g_system->getMillis() - deadline) >= 0) {
				view->tick();
				continue;
			}
		}
		uint32 delay = 10;
		if (view && view->nextInputPoll(deadline)) {
			const int32 remaining = int32(deadline - g_system->getMillis());
			delay = remaining > 0 ? MIN<uint32>(delay, remaining) : 1;
		}
		stage = kPoll;
		g_system->delayMillis(delay);
		updateViewFrame();
	}
	clearViews();
}

static const char *const kPlayTables[] = {
	"character_classes", "map_view",
	"arena", "caves", "attribute_thresholds", "terrain_images", "monster_tables"
};

static const byte kCgaColors[] = {2, 2, 1, 1, 0, 3, 0, 3, 3};

void MM2Engine::applyPlayColors() {
	applyResidentTable("colors_ega");
	if (renderMode() == Common::kRenderCGA)
		Common::copy(kCgaColors, kCgaColors + sizeof(kCgaColors), _playState.resident.begin() + Data::kFrameColor);
}

void MM2Engine::initializePlayState() {
	if (hasPendingSave()) {
		Common::Array<byte> &resident = _pendingSave.resident;
		const byte *saved = resident.data();
		_playState.mapId = saved[Data::kCurrentMapId];
		_playState.x = saved[Data::kPlayX];
		_playState.y = saved[Data::kPlayY];
		_playState.facing = saved[Data::kPlayFacing];
		if (!roster().readResident(resident, true))
			error("MM2: Could not initialize saved state");
	}
	_playState.resident.resize(0x10000);
	Common::fill(_playState.resident.begin(), _playState.resident.end(), 0);
	applyResidentTable("initial_state");
	WRITE_LE_UINT16(&_playState.resident[Data::kRandomSeed], _residentSeed);
	WRITE_LE_UINT16(&_playState.resident[Data::kRosterDiskReady], 1);
	_playSessionActive = true;
	const Common::Array<byte> &spells = _resources.spellMetadata();
	if (spells.empty())
		error("MM2: Spell metadata was not initialized");
	Common::copy(spells.begin(), spells.end(), _playState.resident.begin() + Data::kSpellMetadata);
	applyResidentTable("prompt_cursor");
	applyResidentTable("animation");
	WRITE_LE_UINT16(&_playState.resident[Data::kTextCursorAdvanceEnabled], 1);
	for (const char *table : kPlayTables)
		applyResidentTable(table);
	if (!roster().writeState(_playState.resident))
		error("MM2: Could not initialize play state");
	applyResidentTable("terrain_classes");
	applyResidentTable("outdoor_terrain");
	if (!roster().writeRecords(_playState.resident) ||
			!roster().writeParty(_playState.resident))
		error("MM2: Could not initialize play roster");
	_playState.resident[Data::kCurrentMapId] = _playState.mapId;
	_playState.resident[Data::kPlayX] = _playState.x;
	_playState.resident[Data::kPlayY] = _playState.y;
	_playState.resident[Data::kPlayFacing] = _playState.facing;
	applyPlayColors();
	applyResidentTable("event_facing_masks");
	applyResidentTable("outdoor_draw");
	WRITE_LE_UINT16(&_playState.resident[Data::kEventBlockEnd], 0xffff);
	if (!_mapData.load() || !_mapData.attributesForMap(_playState.mapId))
		error("MM2: Could not load map data for screen %u", _playState.mapId);

}

void MM2Engine::applyResidentTable(const char *name) {
	if (!Data::setupResidentData(name, _playState.resident.data(), _playState.resident.size()))
		error("MM2: Could not set up resident data %s", name);
}

bool MM2Engine::initializeWindows() {
	_displayDriver.reset(new Gfx::DisplayDriver(renderMode() == Common::kRenderCGA));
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
	_displayDriver->setTarget(&getScreen()->activeSurface());
	return *_windows;
}

void MM2Engine::initializePath(const Common::FSNode &gamePath) {
	SearchMan.addDirectory(gamePath);
}

Common::Error MM2Engine::run() {
	initRenderMode();
	initGraphics(320, 200);
	_viewScreen.reset(new DisplayPages());
	_timerOrigin = g_system->getMillis();
	Gfx::setPalette(renderMode());
	mixResidentSeedWithClock();
	if (!_resources.loadFont() || !initializeWindows())
		return Common::kNoError;
	setDebugger(new Console());

	MetaEngine::setKeybindingMode(KBMODE_MENUS);

	_sound = new Sound();
	_sound->init();
	Gfx::setPalette(renderMode());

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
		_resources.loadSpells();
	_views->openStartingView(loadAtStartup);
	runViewLoop();
	if (_playSessionActive) {
		_residentSeed = READ_LE_UINT16(&_playState.resident[Data::kRandomSeed]);
		_playSessionActive = false;
		getScreen()->selectPage(0);
	}

	delete _views;
	_views = nullptr;

	return Common::kNoError;
}

} // namespace MM2
} // namespace MM
