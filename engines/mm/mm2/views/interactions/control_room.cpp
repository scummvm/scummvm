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

#include "common/algorithm.h"
#include "common/endian.h"
#include "common/str.h"
#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/control_puzzle.h"
#include "mm/mm2/gfx/images.h"
#include "mm/mm2/gfx/text.h"
#include "mm/mm2/gfx/text_window.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/utils/random.h"
#include "mm/mm2/views/interactions/control_room.h"
#include "mm/mm2/views/play/map_view.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/rest.h"

namespace MM {
namespace MM2 {
namespace Views {

namespace {

enum ControlRoomField {
	kCipherMessageLines = 0x5846,
	kEndingTitleLines = 0x5868,
	kScoreLines = 0x587e,
	kCipherInstructions = 0x5892,
	kGuardMessages = 0x58b8,
	kPasswordPromptLines = 0x58c0
};

using Game::kCipherTimeRemaining;
static const uint16 kMessageTables[] = {
	kGuardMessages, kPasswordPromptLines, kCipherInstructions, kCipherMessageLines, kEndingTitleLines,
	kScoreLines
};
static const byte kMessageCounts[] = {4, 4, 14, 4, 11, 10};

} // namespace

bool ControlRoom::startDialog() {
	byte *state = g_engine->playResidentState().data();
	state[Data::kAnimationFrameCommand] = Data::kLoopAnimation;
	Game::enterControlRoom(state);
	_phase = kEntrance;
	present();
	waitMonster();
	return tick();
}

void ControlRoom::draw() {
	ScriptServices &services = scripts();
	const byte *state = g_engine->playResidentState().data();
	switch (_phase) {
	case kEntrance:
		services.clearTrainingRegion(0);
		for (uint i = 0; i < 4; ++i) {
			services.setTrainingCursor(1, (byte)(19 + i));
			services.writeResidentText(READ_LE_UINT16(state + kGuardMessages + i * 2));
		}
		return;
	case kBattle:
		return;
	case kArrive: {
		const Gfx::ImageFrame *frame = _image.find(0);
		services.engine.getScreen()->drawImageFrame(*frame, 0x40, 0x20);
		services.clearTrainingRegion(0);
		services.engine.getScreen()->drawText(3, 20, "A vaccuum tube sucks the party into", state[Data::kNormalTextColor], false);
		services.engine.getScreen()->drawText(3, 21, "        the control room...", state[Data::kNormalTextColor], false);
		break;
	}
	case kPassword:
		services.drawTrainingJunctions();
		services.clearTrainingRegion(2);
		for (uint i = 0; i < 4; ++i) {
			services.setTrainingCursor(1, (byte)(17 + i));
			services.writeResidentText(READ_LE_UINT16(state + kPasswordPromptLines + i * 2));
		}
		return;
	case kAccepted:
		services.clearTrainingRegion(2);
		services.engine.getScreen()->drawText(5, 18, "         Thank you.", state[Data::kNormalTextColor], false);
		services.engine.getScreen()->drawText(5, 19, "Recalculating trajectory now...", state[Data::kNormalTextColor], false);
		break;
	case kOverride:
		services.engine.getScreen()->drawText(2, 21, "Error, Error!  Computer malfunction.", state[Data::kNormalTextColor], false);
		services.engine.getScreen()->drawText(2, 22, "    Internal program override...", state[Data::kNormalTextColor], false);
		break;
	case kRejected:
		services.engine.getScreen()->drawText(15, 22, "Incorrect!", state[Data::kNormalTextColor], false);
		break;
	case kCode:
		drawCipher();
		break;
	case kEnding: {
		const Gfx::ImageFrame *frame = _image.find(_frame);
		if (frame)
			g_engine->getScreen()->drawSurface(frame->_surface, 0x10, _frame ? 0x23 : 0x0d, &frame->_mask, false);
		break;
	}
	}
	g_engine->updateScreen();
}

void ControlRoom::drawCipher() {
	auto *screen = g_engine->getScreen();
	const byte color = g_engine->playResidentState()[Data::kNormalTextColor];
	screen->drawText(15, 0, Common::String::format(" %02u:%02u:%02u ", _timeLeft / 60000,
		(_timeLeft % 60000) / 1000, (_timeLeft % 1000) / 10), color, false);
	screen->clearMenu2Cells(28, 22, 38, 22);
	for (uint i = 0; i < _length; ++i)
		screen->drawText(28 + i, 22, Gfx::glyphString(_answer[i]), color, false);
	screen->drawText(28 + _length, 22, Gfx::glyphString(_cursor), color, false);
}

void ControlRoom::drawScore() {
	ScriptServices &services = scripts();
	const byte *state = g_engine->playResidentState().data();
	g_engine->getScreen()->selectPage(1);
	services.engine.getScreen()->drawCharacterFrame(state[Data::kMenuTextColor]);
	services.clearTrainingRegion(3);
	for (uint i = 0; i < 11; ++i) {
		services.setTrainingCursor(15, (byte)(i + 1));
		services.writeResidentText(READ_LE_UINT16(state + kEndingTitleLines + i * 2));
	}
	for (uint i = 0; i < 10; ++i) {
		services.setTrainingCursor(1, (byte)(i + 13));
		services.writeResidentText(READ_LE_UINT16(state + kScoreLines + i * 2));
	}
	services.setTrainingCursor(13, 13);
	services.writeTrainingNumber(READ_LE_UINT16(state + Data::kBattlesWon));
	services.setTrainingCursor(25, 13);
	services.writeTrainingNumber(READ_LE_UINT16(state + Data::kBattleRetreatCount));
	services.setTrainingCursor(21, 14);
	services.writeTrainingGold(_score);
	const byte border = state[Data::kFrameColor];
	services.engine.getScreen()->drawText(1, 1, Gfx::glyphString(Gfx::kBorderTopLeft), border, false);
	services.engine.getScreen()->drawText(14, 1, Gfx::glyphString(Gfx::kBorderTopRight), border, false);
	services.engine.getScreen()->drawText(1, 12, Gfx::glyphString(Gfx::kBorderBottomLeft), border, false);
	services.engine.getScreen()->drawText(14, 12, Gfx::glyphString(Gfx::kBorderBottomRight), border, false);
	for (uint column = 2; column < 14; ++column) {
		services.engine.getScreen()->drawText(column, 1, Gfx::glyphString(Gfx::kBorderTop), border, false);
		services.engine.getScreen()->drawText(column, 12, Gfx::glyphString(Gfx::kBorderBottom), border, false);
	}
	for (uint row = 2; row < 12; ++row) {
		services.engine.getScreen()->drawText(1, row, Gfx::glyphString(Gfx::kBorderLeft), border, false);
		services.engine.getScreen()->drawText(14, row, Gfx::glyphString(Gfx::kBorderRight), border, false);
	}
	g_engine->getScreen()->copyPage(1, 0);
	g_engine->getScreen()->selectPage(0);
}

bool ControlRoom::beginCipher() {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	if (!Game::shuffleCipher(state))
		return false;
	services.clearTrainingRegion(4);
	services.engine.getScreen()->drawCharacterFrame(state[Data::kMenuTextColor]);
	for (uint i = 0; i < 14; ++i) {
		services.setTrainingCursor(1, (byte)(i + 2));
		services.writeResidentText(READ_LE_UINT16(state + kCipherInstructions + i * 2));
	}
	for (uint i = 0; i < 4; ++i) {
		uint16 text = READ_LE_UINT16(state + kCipherMessageLines + i * 2);
		services.setTrainingCursor(1, (byte)(i + 17));
		while (state[text]) {
			services.writeTrainingCharacter(Game::encodeCipherLetter(state, state[text]));
			++text;
		}
	}
	services.engine.getScreen()->drawText(1, 22, "Answer= Preamble     Code=", state[Data::kNormalTextColor], false);
	Game::startCipherClock(state);
	_length = 0;
	_phase = kCode;
	_cursor = ' ';
	_timeLeft = READ_LE_UINT32(state + kCipherTimeRemaining);
	present();
	return waitTicks(0);
}

bool ControlRoom::checkPassword() {
	byte *state = g_engine->playResidentState().data();
	const Game::GuardReply reply = Game::checkGuardPassword(state, _answer, _length);
	if (reply == Game::GuardReply::invalid)
		return false;
	if (reply == Game::GuardReply::accepted) {
		_phase = kAccepted;
		present();
		return waitKeyboard(300);
	}
	_phase = kRejected;
	present();
	return waitKeyboard(200);
}

bool ControlRoom::handleInput(uint16 key) {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	switch (_phase) {
	case kEntrance: {
		Game::setupControlGuards(state);
		_phase = kBattle;
		waitChild();
		return services.startPlayEncounter();
	}
	case kBattle:
		if (state[Data::kEncounterSucceeded])
			return visit(services);
		Game::leaveControlRoom(state, Game::kGuardDefeat);
		return leave();
	case kArrive:
		services.centeredWindow = Gfx::TextWindowState{0, 0, 39, 24, 1, 21, true};
		_length = 0;
		_phase = kPassword;
		present();
		return waitCursor(1, 21);
	case kPassword: {
		bool ended;
		if (!services.editScriptText(key, _answer, 10, _length, ended))
			return false;
		if (ended && _length)
			return checkPassword();
		return waitCursor(services.centeredWindow.column, services.centeredWindow.row);
	}
	case kAccepted:
		_phase = kOverride;
		present();
		return waitKeyboard(300);
	case kOverride:
		return beginCipher();
	case kCode:
		return pollCipher();
	case kEnding:
		if (!pollKey()) {
			_frame = (_frame + 1) % 12;
			return showFrame();
		}
		if (!services.syncControlRoster())
			return false;
		Game::leaveControlRoom(state, Game::kGameCompleted);
		return leave();
	case kRejected:
		Game::ejectControlParty(state);
		services.refreshBoundary();
		state[Data::kDirtyRegions] = (Data::kRedrawStatus | Data::kRedrawParty | Data::kRedrawMap);
		if (!services.redrawRegions(state, services.engine.playResidentState().size()))
			return false;
		g_engine->getScreen()->selectPage(0);
		if (state[Data::kPanelMode] == Data::kProtectionPanel)
			services.engine.mapView().drawAutomapPanel();
		Game::stopCipherClock(state);
		return leave();
	}
	return false;
}

bool ControlRoom::leave() {
	_image.clear();
	return endDialog();
}

bool ControlRoom::pollCipher() {
	byte *state = g_engine->playResidentState().data();
	uint16 polled = pollKey();
	_timeLeft = READ_LE_UINT32(state + kCipherTimeRemaining);
	if (!Game::tickCipherClock(state))
		polled = 13;
	if (!polled) {
		uint16 spinner = READ_LE_UINT16(state + Data::kPromptFrameIndex);
		if (spinner >= 8)
			return false;
		_cursor = state[Data::kPromptFrames + spinner];
		WRITE_LE_UINT16(state + Data::kPromptFrameIndex, (spinner + 1) == 8 ? 0 : spinner + 1);
		present();
		return waitTicks(50);
	}
	_cursor = ' ';
	const byte key = (byte)polled;
	if ((key == 8 || key == 0xf0) && _length) {
		--_length;
	} else if (key >= 0x20 && key <= 0x7f && _length < 8) {
		_answer[_length] = key;
		++_length;
	}
	present();
	if (key != 0x1b && key != 13)
		return waitTicks(0);
	if (key == 0x1b)
		_length = 0;
	const bool timeout = READ_LE_UINT32(state + kCipherTimeRemaining) == 0;
	const bool matched = Game::matchesCipher(state, _answer, _length);
	if (timeout) {
		Game::leaveControlRoom(state, Game::kCipherTimeout);
		return leave();
	}
	if (matched)
		return showScore();
	_length = 0;
	present();
	return waitTicks(0);
}

bool ControlRoom::showFrame() {
	if (!_image.find(_frame))
		return false;
	present();
	return waitTicks(75);
}

bool ControlRoom::showScore() {
	byte *state = g_engine->playResidentState().data();
	if (!Game::awardEndingScore(state, _score))
		return false;
	drawScore();
	_frame = 0;
	_phase = kEnding;
	return showFrame();
}

bool ControlRoom::visit(ScriptServices &services) {
	byte *state = services.engine.playResidentState().data();
	g_engine->getScreen()->selectPage(0);
	if (!Resources::loadStringBank(state, services.engine.playResidentState().size(), Resources::kControlRoomStrings))
		return false;
	uint16 cursor = 0;
	for (uint group = 0; group < ARRAYSIZE(kMessageTables); ++group) {
		for (uint i = 0; i < kMessageCounts[group]; ++i) {
			if (cursor >= Data::kStringBankSize)
				return false;
			WRITE_LE_UINT16(state + kMessageTables[group] + i * 2, Data::kDecodedStringBank + cursor);
			while (cursor < Data::kStringBankSize && state[Data::kDecodedStringBank + cursor++]) {}
		}
	}
	WRITE_LE_UINT16(state + Data::kDecodedStringCursor, cursor);
	if (!services.engine.resources().loadImage("endgame", _image))
		return false;
	if (!_image.find(0))
		return false;
	_phase = kArrive;
	present();
	return waitKeyboard(300);
}

} // namespace Views
} // namespace MM2
} // namespace MM
