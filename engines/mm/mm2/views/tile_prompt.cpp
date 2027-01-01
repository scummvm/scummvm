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

#include "common/endian.h"
#include "common/system.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/messages.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/control_puzzle.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/tile_prompt.h"
#include "mm/mm2/views/views.h"

namespace MM {
namespace MM2 {
namespace Views {

uint32 TilePrompt::keymaps() const {
	const Maps::ScriptPrompt &prompt = _tile.prompt;
	if (prompt.kind == Maps::ScriptPrompt::kText)
		return KBMODE_TEXT;
	if (prompt.kind == Maps::ScriptPrompt::kMember)
		return KBMODE_PARTY;
	if (prompt.kind == Maps::ScriptPrompt::kYesNo ||
			(prompt.kind == Maps::ScriptPrompt::kOverlay && prompt.overlay == Maps::kServiceInn))
		return KBMODE_CONFIRM;
	return KBMODE_NONE;
}
void TilePrompt::draw() {
	if (_tile.prompt.kind != Maps::ScriptPrompt::kOverlay || _tile.prompt.overlay != Maps::kServiceInn ||
			!_townOpened || _innChoosing)
		return;

	const byte *state = g_engine->playResidentState().data();
	scripts().clearTrainingRegion(0);
	for (uint i = 0; i < ARRAYSIZE(Data::kInnGreetings[0]); ++i) {
		scripts().setTrainingCursor(1, 19 + i);
		scripts().writeText(Data::kInnGreetings[state[Data::kCurrentMapId]][i]);
	}
	g_engine->updateScreen();
}

bool TilePrompt::msgFocus(const Graphics::Views::FocusMessage &msg) {
	if (!_starting)
		return true;
	_starting = false;
	startInput();
	return tick();
}

bool TilePrompt::startTileEvent() {
	assert(!isWaiting());
	const byte *events;
	uint size;
	if (!scripts().eventBlocks().getPlayEventBlock(events, size)) {
		g_engine->playView()._playServices->missing = "play event block";
		return false;
	}
	Common::Array<byte> &resident = g_engine->playResidentState();
	_character = {};
	_character.roster = resident.data() + Data::kRoster;
	_character.rosterSize = Roster::kRosterBytes;
	for (uint i = 0; i < ARRAYSIZE(_partySlots); ++i)
		_partySlots[i] = Data::partyRosterSlot(resident.data(), i);
	_character.partySlots = _partySlots;
	_character.partySlotCount = ARRAYSIZE(_partySlots);
	_character.partyCount = READ_LE_UINT16(resident.data() + Data::kPartyCount);
	scripts().missing = nullptr;
	const Maps::ScriptStepResult result = Maps::processTileEvent(_character, events, size, resident.data(),
		resident.size(), scripts(), &_tile);
	if (result == Maps::kScriptStepContinue)
		return true;
	if (result != Maps::kScriptStepWaiting) {
		g_engine->playView()._playServices->missing = scripts().missing ? scripts().missing : "tile-event opcode or service";
		return false;
	}
	_starting = true;
	addView();
	return true;
}

uint32 TilePrompt::delayClock() const {
	const uint32 elapsed = g_engine->getTotalPlayTime() - _delayStartTime;
	const uint64 originMillis = _nextPollMillis - g_engine->_timerOrigin;
	return (uint32)(millisToTimerTicks(originMillis + elapsed)) - _delayStartTick;
}

void TilePrompt::startInput() {
	_nextPollMillis = g_system->getMillis();
	_sceneKey.start(_nextPollMillis);
	_textLength = 0;
	if (_tile.prompt.kind == Maps::ScriptPrompt::kSound)
		_effect.start(_tile.prompt.sound, _nextPollMillis);
	if (_tile.prompt.kind == Maps::ScriptPrompt::kDelay) {
		_delayStartTime = g_engine->getTotalPlayTime();
		_delayStartTick = (uint32)(millisToTimerTicks(_nextPollMillis - g_engine->_timerOrigin));
	}
}

bool TilePrompt::nextInputPoll(uint32 &deadline) const {
	if (_tile.prompt.kind != Maps::ScriptPrompt::kSound)
		return false;
	deadline = _effect.deadline();
	return true;
}

bool TilePrompt::advance() {
	Common::Array<byte> &resident = g_engine->playResidentState();
	while (!g_engine->shouldQuit() && g_engine->focusedView() == this) {
		Maps::ScriptStepResult result;
		if (_tile.prompt.kind == Maps::ScriptPrompt::kEncounter) {
			if (!_townOpened) {
				_townOpened = true;
				if (!scripts().startPlayEncounter())
					return false;
				if (g_engine->focusedView() != this)
					return true;
			}
			_townOpened = false;
			result = Maps::finishTileEncounter(_tile, _character, resident.data(), resident.size(), scripts());
		} else if (_tile.prompt.kind == Maps::ScriptPrompt::kOverlay) {
			if (_tile.prompt.overlay == Maps::kServiceInn) {
				byte *state = resident.data();
				if (!_townOpened) {
					_townOpened = true;
					if (state[Data::kCurrentMapId] >= ARRAYSIZE(Data::kInnGreetings))
						return false;
					state[Data::kDirtyRegions] = (Data::kRedrawParty | Data::kRedrawMap);
					redraw();
					g_engine->drawElements();
					state[Data::kAnimationFrameCommand] = Data::kLoopAnimation;
					state[Data::kActionResult] = 0;
				}
				if (_innChoosing) {
					_innChoosing = false;
					if (!g_engine->playView().finishInnSelection(g_engine->_views->_inn.selectedParty()))
						return false;
				} else {
					uint16 key;
					if (!_sceneKey.poll(true, key, g_system->getMillis()))
						return false;
					if (!key)
						return true;
					if (state[(uint16)(Data::kCharacterClassification + key)] & 2)
						key -= 0x20;
					if (key != 'Y' && key != 'N') {
						_sceneKey.start(g_system->getMillis());
						continue;
					}
					if (key == 'Y') {
						if (!Data::checkPartyIntoInn(state))
							return false;
						_innChoosing = true;
						return g_engine->playView().openInnSelection(0);
					}
					if (!scripts().redrawScriptRegions(state, resident.size()))
						return false;
				}
			} else if (!_townOpened) {
				_townOpened = true;
				if (!scripts().runScriptOverlay(_tile.prompt.overlay))
					return false;
				if (g_engine->focusedView() != this)
					return true;
			}
			if (_tile.prompt.overlay == Maps::kServiceControlRoom) {
				if (_innChoosing) {
					_innChoosing = false;
					if (!g_engine->playView().finishInnSelection(g_engine->_views->_inn.selectedParty()))
						return false;
				} else if (_resumingDeath) {
					_resumingDeath = false;
				} else {
					switch (Game::resumeControlRoom(resident.data())) {
					case Game::ControlReturn::inn:
						_innChoosing = true;
						return g_engine->playView().openInnSelection(2);
					case Game::ControlReturn::death:
						_resumingDeath = true;
						return scripts().resumeControlDeath();
					case Game::ControlReturn::play:
						break;
					}
				}
			}
			_townOpened = false;
			result = Maps::finishTownVisit(_tile, _character, resident.data(), resident.size(), scripts());
		} else if (_tile.prompt.kind == Maps::ScriptPrompt::kSound) {
			if (!_effect.advance(g_system->getMillis()))
				return true;
			result = Maps::finishTileSound(_tile, _character, resident.data(), resident.size(), scripts());
		} else if (_tile.prompt.kind == Maps::ScriptPrompt::kDelay) {
			if (!advanceDelay(delayClock()))
				return true;
			result = Maps::finishTileDelay(_tile, _character, resident.data(), resident.size(), scripts());
		} else {
			uint16 key;
			if (!readAnswer(key))
				return false;
			if (!key)
				return true;
			if (_tile.prompt.kind != Maps::ScriptPrompt::kText) {
				result = Maps::resumeTilePrompt(_tile, key, _character, resident.data(), resident.size(), scripts());
			} else {
				bool ended;
				if (!scripts().editScriptText(key, resident.data() + Data::kScriptInput, 10, _textLength, ended))
					return false;
				_nextPollMillis = g_system->getMillis();
				if (!ended)
					continue;
				result = Maps::submitTileText(_tile, _textLength, _character, resident.data(), resident.size(), scripts());
			}
		}
		if (result == Maps::kScriptStepContinue) {
			close();
			return true;
		}
		if (result != Maps::kScriptStepWaiting)
			return false;
		startInput();
	}
	return true;
}

bool TilePrompt::advanceDelay(uint32 elapsedTicks) {
	Maps::ScriptDelay &delay = _tile.prompt.delay;
	while (elapsedTicks >= delay.dueTick()) {
		if (delay.action() == Maps::ScriptDelay::kDone)
			return true;
		delay.advance(delay.action() == Maps::ScriptDelay::kPoll && pollKey() != 0);
	}
	return false;
}

void TilePrompt::queueInput(const Common::Event &event) {
	if (!_stepping && isWaiting() && _tile.prompt.kind == Maps::ScriptPrompt::kDelay) {
		const uint32 elapsed = delayClock();
		if (elapsed)
			advanceDelay(elapsed - 1);
	}
	PlayInput::queueInput(event);
}

bool TilePrompt::readAnswer(uint16 &key) {
	key = 0;
	if (_tile.prompt.kind == Maps::ScriptPrompt::kText)
		return pollCursorKey(_nextPollMillis, key);
	if (_tile.prompt.mode == Maps::kPromptOutdoorPoll) {
		key = pollKey();
		return true;
	}
	const bool monster = _tile.prompt.mode == Maps::kPromptAnimationStep;
	const bool ok = _sceneKey.poll(monster, key, g_system->getMillis());
	if (monster && _tile.prompt.kind == Maps::ScriptPrompt::kMember && key == 0xff)
		key = 0;
	return ok;
}

bool TilePrompt::tick() {
	if (_stepping || g_engine->focusedView() != this)
		return false;
	_stepping = true;
	const bool ok = advance();
	_stepping = false;
	if (!ok && !g_engine->shouldQuit())
		error("MM2: %s", scripts().missing ? scripts().missing : "failed to resume tile script");
	if (ok && !isWaiting() && !g_engine->shouldQuit())
		g_engine->_views->_play.tick();
	return true;
}

} // namespace Views
} // namespace MM2
} // namespace MM
