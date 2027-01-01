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
#include "common/endian.h"
#include "common/events.h"
#include "common/random.h"
#include "common/rendermode.h"
#include "common/str.h"
#include "common/system.h"
#include "common/translation.h"
#include "engines/util.h"
#include "graphics/framelimiter.h"
#include "graphics/managed_surface.h"
#include "mm/mm2/console.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/gfx/animation.h"
#include "mm/mm2/gfx/palette.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/utils/random.h"
#include "mm/mm2/views/play/monster_animation.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/views.h"

namespace MM {
namespace MM2 {

static const char *const kPlayTables[] = {
	"character_classes", "map_view",
	"arena", "caves", "attribute_thresholds", "terrain_images", "monster_tables"
};

static const byte kCgaColors[] = { 2, 2, 1, 1, 0, 3, 0, 3, 3 };

MM2Engine *g_engine = nullptr;

bool MM2Engine::shouldQuit() const {
	return Engine::shouldQuit() || _menuLoadInterrupt;
}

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

Views::CharacterSheet &MM2Engine::characterSheet() {
	return _views->_characterSheet;
}

Views::MapView &MM2Engine::mapView() {
	return _views->_play._mapView;
}

void MM2Engine::mixResidentSeedWithClock() {
	TimeDate time;
	g_system->getTimeAndDate(time);
	const uint16 cx = (uint16)((time.tm_hour << 8) | time.tm_min);
	const uint16 dx = (uint16)((time.tm_sec << 8) | ((g_system->getMillis() / 10) % 100));
	ResidentRandom seedMixer(_residentSeed);
	seedMixer.mixDosTime(dx, cx);
	_residentSeed = seedMixer.seed();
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

Views::PlayPanelsView &MM2Engine::panelsView() {
	return _views->_play._panels;
}

Views::PlayView &MM2Engine::playView() {
	return _views->_play;
}

Common::String MM2Engine::rosterSaveName() const {
	return Common::String::format("%s-roster.dat", _targetName.c_str());
}

uint64 MM2Engine::timerTicks() const {
	return millisToTimerTicks(g_system->getMillis() - _timerOrigin);
}

void MM2Engine::noteActionConsumed(int action) {
	Common::Event event;
	event.type = Common::EVENT_CUSTOM_ENGINE_ACTION_START;
	event.customType = action;
	noteInputConsumed(event);
}

void MM2Engine::noteKeyConsumed(const Common::KeyState &key) {
	Common::Event event;
	event.type = Common::EVENT_KEYDOWN;
	event.kbd = key;
	noteInputConsumed(event);
}

uint32 MM2Engine::timerTickDeadline(uint16 ticks) const {
	return _timerOrigin + timerWaitEnd(g_system->getMillis() - _timerOrigin, ticks);
}

void MM2Engine::pauseEngineIntern(bool pause) {
	if (pause && _views)
		_views->_inn.setPartyModifier(false);
	MMEngine::pauseEngineIntern(pause);
}

MM2Engine::PollResult MM2Engine::pollViewEvents() {
	using namespace Graphics::Views;
	uint32 groups = KBMODE_COMMON;
	if (const auto *play = dynamic_cast<const MM2::Views::PlayInput *>(focusedView()))
		groups |= play->keymaps();
	else if (const auto *roster = dynamic_cast<const MM2::Views::RosterMenu *>(focusedView()))
		groups |= roster->editingText() ? (uint32)KBMODE_TEXT : roster->keymaps();
	else if (focusedView() == &_views->_mainMenu)
		groups |= KBMODE_MENUS;
	if (groups & KBMODE_TEXT)
		groups = KBMODE_NONE;
	if (groups != _keymaps) {
		_views->_inn.setPartyModifier(false);
		MetaEngine::setKeybindingMode(groups);
		_keymaps = groups;
	}

	Common::Event event;
	while (g_system->getEventManager()->pollEvent(event)) {
		switch (event.type) {
		case Common::EVENT_QUIT:
		case Common::EVENT_RETURN_TO_LAUNCHER:
			return PollResult::quit;
		case Common::EVENT_KEYDOWN:
			if (event.kbd.keycode < Common::KEYCODE_NUMLOCK)
				msgKeypress(KeypressMessage(event.kbd));
			break;
		case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
		case Common::EVENT_CUSTOM_ENGINE_ACTION_END:
			if (event.customType == KEYBIND_PARTY_MODIFIER)
				_views->_inn.setPartyModifier(event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START);
			else if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START)
				msgAction(ActionMessage(event.customType));
			break;
		default:
			if (Common::isMouseEvent(event))
				continue;
			break;
		}
		return PollResult::received;
	}
	return PollResult::idle;
}

void MM2Engine::updateViewFrame(uint32 &nextFrame) {
	const uint32 now = g_system->getMillis();
	if (nextFrame && (int32)(now - nextFrame) < 0)
		return;
	nextFrame = now + 1000 / getFrameRate();
	tick();
	drawElements();
	updateScreen();
}

// The fixed frame loop cannot wake at individual note boundaries or input polls.
// Keep those deadlines separate from the 50 Hz display refresh.
void MM2Engine::runViewLoop() {
	enum class Resume { poll, afterEvent, afterTick };
	Resume resume = Resume::poll;
	uint32 nextFrame = 0;
	while (focusedView() && !Engine::shouldQuit()) {
		auto *view = dynamic_cast<Views::PlayInput *>(focusedView());
		const bool playing = view && view->effectPending();
		if (playing && (int32)(g_system->getMillis() - view->effectDeadline()) >= 0) {
			view->tick();
			if (focusedView() != view || !view->effectPending())
				continue;
		}

		if (playing || resume == Resume::poll) {
			const PollResult event = pollViewEvents();
			if (event == PollResult::quit || !focusedView())
				break;
			view = dynamic_cast<Views::PlayInput *>(focusedView());
			if (!playing && view && view->effectPending()) {
				resume = Resume::afterEvent;
				continue;
			}
			if (event == PollResult::received)
				nextFrame = 0;
		} else if (resume == Resume::afterEvent) {
			nextFrame = 0;
		}

		if (playing) {
			updateViewFrame(nextFrame);
			g_system->delayMillis(1);
			continue;
		}

		uint32 deadline;
		if (resume != Resume::afterTick) {
			if (_menuLoadInterrupt && !Engine::shouldQuit()) {
				_menuLoadInterrupt = false;
				_sound->stop();
				replaceView(&_views->_play, true);
				view = &playView();
			}
			if (view && view->nextInputPoll(deadline) && (int32)(g_system->getMillis() - deadline) >= 0) {
				view->tick();
				resume = Resume::afterTick;
				continue;
			}
		}

		resume = Resume::poll;
		uint32 delay = 10;
		if (view && view->nextInputPoll(deadline)) {
			const int32 remaining = (int32)(deadline - g_system->getMillis());
			delay = remaining > 0 ? MIN<uint32>(delay, remaining) : 1;
		}
		g_system->delayMillis(delay);
		updateViewFrame(nextFrame);
	}
	clearViews();
}

void MM2Engine::applyPlayColors() {
	applyResidentTable("colors_ega");
	if (renderMode() == Common::kRenderCGA)
		Common::copy(kCgaColors, kCgaColors + sizeof(kCgaColors), _playState.resident.begin() + Data::kFrameColor);
}

void MM2Engine::applyResidentTable(const char *name) {
	if (!Data::setupResidentData(name, _playState.resident.data(), _playState.resident.size()))
		error("MM2: Could not set up resident data %s", name);
}

void MM2Engine::initializePlayState() {
	if (hasPendingRestore())
		prepareRestore();

	initializeResident();
	syncPlayRoster();
	preparePlayMap();
	_playSessionActive = true;
}

void MM2Engine::initializeResident() {
	_playState.resident.resize(0x10000);
	Common::fill(_playState.resident.begin(), _playState.resident.end(), 0);
	applyResidentTable("initial_state");
	WRITE_LE_UINT16(&_playState.resident[Data::kRandomSeed], _residentSeed);
	WRITE_LE_UINT16(&_playState.resident[Data::kRosterDiskReady], 1);

	_resources.loadSpells();
	const Common::Array<byte> &spells = _resources.spellMetadata();
	Common::copy(spells.begin(), spells.end(), _playState.resident.begin() + Data::kSpellMetadata);

	applyResidentTable("prompt_cursor");
	applyResidentTable("animation");
	WRITE_LE_UINT16(&_playState.resident[Data::kTextCursorAdvanceEnabled], 1);
	for (const char *table : kPlayTables)
		applyResidentTable(table);
}

void MM2Engine::preparePlayMap() {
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

void MM2Engine::prepareRestore() {
	// Load the saved map and party instead of using the inn's entry point.
	// PlayView restores the full payload after the map resources are ready.
	Common::Array<byte> &resident = _pendingRestore.resident;
	const byte *saved = resident.data();
	_playState.mapId = saved[Data::kCurrentMapId];
	_playState.x = saved[Data::kPlayX];
	_playState.y = saved[Data::kPlayY];
	_playState.facing = saved[Data::kPlayFacing];
	if (!roster().readResident(resident, true))
		error("MM2: Could not initialize saved state");
}

void MM2Engine::syncPlayRoster() {
	if (!roster().writeState(_playState.resident))
		error("MM2: Could not initialize play state");
	applyResidentTable("terrain_classes");
	applyResidentTable("outdoor_terrain");
	if (!roster().writeRecords(_playState.resident) ||
			!roster().writeParty(_playState.resident))
		error("MM2: Could not initialize play roster");
}

void MM2Engine::initializePath(const Common::FSNode &gamePath) {
	SearchMan.addDirectory(gamePath);
}

Common::Error MM2Engine::run() {
	initRenderMode();
	initGraphics(320, 200);
	_timerOrigin = g_system->getMillis();
	Gfx::setPalette(renderMode());
	mixResidentSeedWithClock();
	if (!_resources.loadFont())
		return Common::kNoError;
	_viewScreen.reset(new DisplayPages(_resources));
	setDebugger(new Console());

	_sound = new Sound();
	_sound->init();
	Gfx::setPalette(renderMode());

	_views = new Views::Views();
	bool loadAtStartup = false;
	if (ConfMan.hasKey("save_slot")) {
		const int slot = ConfMan.getInt("save_slot");
		if (slot >= 0) {
			loadAtStartup = loadGameState(slot).getCode() == Common::kNoError;
			if (!loadAtStartup)
				warning("MM2: Could not load save slot %d", slot);
		}
	}
	_views->openStartingView(loadAtStartup);
	runViewLoop();
	_playSessionActive = false;

	delete _views;
	_views = nullptr;

	return Common::kNoError;
}

} // namespace MM2
} // namespace MM
