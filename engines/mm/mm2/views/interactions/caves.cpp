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
#include "common/str.h"
#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/equipment.h"
#include "mm/mm2/data/messages.h"
#include "mm/mm2/data/monsters.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/cave_rules.h"
#include "mm/mm2/gfx/text_window.h"
#include "mm/mm2/maps/event_script.h"
#include "mm/mm2/maps/navigation.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/utils/random.h"
#include "mm/mm2/views/interactions/caves.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/rest.h"
#include "mm/mm2/views/text_entry.h"

namespace MM {
namespace MM2 {
namespace Views {

namespace {

enum { kCaveMessagePointers = 0x55c6 };
using Game::kQuestLord;

static const char *const kCircusIntro[] = {
	"Children's laughter, merry music and", "growls of vicious animals emulate from",
	"cheerfully striped tents.  Game booths", "line the circus grounds.  Play (y/n)?"
};

static const char *const kCircusMenu[] = {
	"Select one:", "", " 1) Test of Strength  5) Sack Race",
	" 2) Kissing Booth     6) Lucky Dice", " 3) Horseshoes        7) Shell Game", " 4) Head Dunk"
};

static const char *const kBoothResults[] = {
	"  You rang the bell!  Win +10 might.", "  You scored!  Win +10 personality!",
	" You got a ringer!  Win +10 accuracy.", "  You survived!  Win +10 endurance.",
	"         You won!  +10 speed.", "    You rolled a 7!  Win +10 luck!",
	"Incredible memory!  Win +10 intellect.", "      Your feeble attempt failed.",
	"           You were denied!", "              You missed.",
	"            You passed out.", "        You fell on your face.",
	"   You didn't roll the lucky seven.", "     You picked the wrong shell.",
	"         You won a cupie doll!"
};

static const char *const kTradeMessages[] = {
	"Come back real soon.", "", "This fountain does not recognize", "hirelings.",
	"You have no gold", "", "Your experience has multiplied", "three-fold.",
	"Was it worth your while?  A gem was", "worth ten experience points to me.",
	"You have no gems.", ""
};

} // namespace

uint32 Caves::keymaps() const {
	if (_phase == kX || _phase == kY)
		return KBMODE_TEXT;
	if (_phase == kQuestOffer || _phase == kCircus)
		return KBMODE_CONFIRM;
	return _phase == kTrade ? KBMODE_PARTY : KBMODE_NONE;
}
void Caves::drawTextAt(uint column, uint row, const char *text) {
	scripts().setTrainingCursor(column, row);
	scripts().writeText(text);
}

bool Caves::leave() {
	Common::Array<byte> &state = g_engine->playResidentState();
	_monsters.clear();
	return scripts().redrawRegions(state.data(), state.size()) && endDialog();
}

void Caves::writeMonsterName(byte id) {
	char name[15] = {};
	for (uint i = 0; i < 14; ++i)
		name[i] = _monsters[id * 26 + i] & 0x7f;
	scripts().writeText(name);
}

bool Caves::visit(byte service) {
	_service = service;
	return beginDialog();
}

bool Caves::startDialog() {
	switch (_service) {
	case Maps::kServiceJoke:
		return visitJoke(scripts());
	case Maps::kServiceHoardall:
	case Maps::kServiceSlayer:
		return visitQuest(scripts(), _service - Maps::kServiceHoardall);
	case Maps::kServiceCircus:
		return visitCircus(scripts());
	case Maps::kServiceWayback:
		return visitWayback(scripts());
	case Maps::kServiceTeleport:
		return visitTeleport();
	case Maps::kServiceSlide:
		return visitSlide(scripts());
	case Maps::kServiceFirstRack:
	case Maps::kServiceSecondRack:
	case Maps::kServiceLastRack:
		return visitItem(scripts(), _service - Maps::kServiceFirstRack);
	case Maps::kServiceTradeGold:
	case Maps::kServiceTradePartyGold:
	case Maps::kServiceDonateGems:
	case Maps::kServiceRaiseMaxHp:
		return visitTrade(_service);
	default:
		return false;
	}
}

bool Caves::visitQuest(ScriptServices &services, byte lord) {
	byte *state = services.engine.playResidentState().data();
	const int16 count = READ_LE_INT16(state + Data::kPartyCount);
	if (count < 0 || count > 8 || lord > 1 || !g_engine->resources().loadItemRecords(state, services.engine.playResidentState().size()))
		return false;
	if (!Resources::loadMonsterRecords(_monsters))
		return false;
	state[Data::kAnimationFrameCommand] = Data::kLoopAnimation;
	state[Data::kDirtyRegions] = (Data::kRedrawStatus | Data::kRedrawParty | Data::kRedrawMap);
	services.drawServiceJunctions();
	services.clearTrainingRegion(2);
	_lord = lord;
	_questMessage = kVisit;
	_quest = Game::QuestVisit();
	Game::QuestVisit &result = _quest;
	if (!Game::visitQuestLord(state, lord, g_engine->resources().itemPrices(), result) ||
			!Game::prepareQuestTargets(state, services.engine.playResidentState().size(), _monsters.data(), _monsters.size(), lord, result)) return false;
	if (!result.completion && !result.count && !result.reminder) {
		_phase = kQuestOffer;
		present();
		waitMonster();
		return tick();
	}
	return showQuestResult() && tick();
}

bool Caves::showQuestResult() {
	_phase = kSpace;
	present();
	return waitMonster();
}

void Caves::drawQuestResult() {
	ScriptServices &services = scripts();
	const Game::QuestVisit &result = _quest;
	if (_questMessage == kAssigned) {
		services.clearTrainingRegion(2);
		drawTextAt(1, 18, "The quest I have decided upon for your");
		drawTextAt(3, 19, " party, is to seek the ");
		if (_lord)
			writeMonsterName(_target);
		else
			services.writeResidentText(Data::itemRecordOffset(_target));
		for (uint line = 0; line < 2; ++line)
			drawTextAt(2, 20 + line, Data::kQuestFarewells[_lord][line]);
		return;
	}
	if (_questMessage == kFinal) {
		services.clearTrainingRegion(2);
		for (uint line = 0; line < 4; ++line)
			drawTextAt(1, 18 + line, Data::kFinalQuests[_lord][line]);
		return;
	}
	if (result.completion) {
		drawTextAt(1, 18, "You have done everyone a great service");
		drawTextAt(2, 19, "and you shall be rewarded. ");
		services.writeTrainingGold(result.completion);
		drawTextAt(9, 20, "  experience points!");
	}
	for (uint i = 0; i < result.count; ++i) {
		drawTextAt(2, 18, Data::kQuestReward[0]);
		drawTextAt(4, 19, Data::kQuestReward[1]);
		if (_lord)
			writeMonsterName(result.rewards[i].target);
		else
			services.writeResidentText(Data::itemRecordOffset(result.rewards[i].target));
		drawTextAt(3, 20, Data::kQuestReward[2]);
		drawTextAt(3, 21, Data::kQuestReward[3]);
		services.writeTrainingGold(result.rewards[i].experience);
	}
	if (result.reminder) {
		const byte flags = result.flags;
		uint16 nameOffset = 0;
		if (!(flags & 4)) {
			if (!(flags & 1))
				nameOffset = Data::itemRecordOffset(result.target);
			else
				nameOffset = Data::kDecodedMonsterWorkBuffer;
		}
		drawTextAt(2, 18, Data::kQuestReminder[0]);
		drawTextAt(4, 19, Data::kQuestReminder[1]);
		if (flags & 4)
			services.writeText(flags & 1 ? "three beasts." : "three swords.");
		else
			services.writeResidentText(nameOffset);
		drawTextAt(5, 20, "Begone until you have completed");
		drawTextAt(14, 21, "your quest!");
	}
}

bool Caves::questChoice(uint16 key) {
	byte *state = g_engine->playResidentState().data();
	const byte lord = state[kQuestLord];
	if (state[(uint16)(Data::kCharacterClassification + key)] & 2)
		key -= 0x20;
	if ((_phase == kQuestOffer && key == 'N') || (_phase == kQuestChoice && key == 0x1b)) {
		_phase = kDecline;
		present();
		return waitKeyboard(100);
	}
	if (_phase == kQuestOffer) {
		if (key != 'Y')
			return waitMonster();
		_phase = kQuestChoice;
		present();
		return waitMonster();
	}
	if (key < 'A' || key > 'D')
		return waitMonster();
	const uint choice = key - 'A';
	byte target = 0;
	bool changed = false;
	if (!Game::acceptCaveQuest(state, lord, choice, target, changed))
		return false;
	if (choice < 3) {
		if (lord && !Game::loadQuestMonster(state, g_engine->playResidentState().size(), _monsters.data(), _monsters.size(), target))
			return false;
		_target = target;
		_questMessage = kAssigned;
		return showQuestResult();
	}
	if (changed) {
		_questMessage = kFinal;
		return showQuestResult();
	}
	g_engine->updateScreen();
	return waitMonster();
}

bool Caves::visitCircus(ScriptServices &services) {
	byte *state = services.engine.playResidentState().data();
	const int16 count = READ_LE_INT16(state + Data::kPartyCount);
	if (count > 8)
		return false;
	state[Data::kDirtyRegions] |= Data::kRedrawParty;
	state[Data::kActionResult] = 0;
	_phase = kCircus;
	present();
	if (state[Data::kOutdoors])
		waitKey();
	else
		waitIndoor();
	return tick();
}

bool Caves::visitJoke(ScriptServices &services) {
	byte *state = services.engine.playResidentState().data();
	if (!Resources::loadStringBank(state, services.engine.playResidentState().size(), Resources::kCaveStrings))
		return false;
	uint16 cursor = 0;
	for (uint i = 0; i < 88; ++i) {
		if (cursor >= Data::kStringBankSize)
			return false;
		WRITE_LE_UINT16(state + kCaveMessagePointers + i * 2, Data::kDecodedStringBank + cursor);
		while (cursor < Data::kStringBankSize && state[Data::kDecodedStringBank + cursor++]) {}
	}
	WRITE_LE_UINT16(state + Data::kDecodedStringCursor, cursor);
	state[Data::kDirtyRegions] |= (Data::kRedrawParty | Data::kRedrawMap);
	const int16 century = READ_LE_INT16(state + Data::kCalendarIndex);
	const uint16 dayAddress = (uint16)(Data::kCalendarDays + century * 2);
	if (dayAddress == 0xffff)
		return false;
	const int16 day = READ_LE_INT16(state + dayAddress);
	_joke = (uint16)(kCaveMessagePointers + (day % 22) * 8);
	_phase = kSpace;
	present();
	waitMonster();
	return tick();
}

bool Caves::playBooth(byte booth) {
	byte *state = g_engine->playResidentState().data();
	uint message;
	if (!Game::playCircusBooth(state, booth, _eligible, message))
		return false;
	_notice = message;
	_phase = kPrize;
	present();
	return waitKey();
}

bool Caves::showBooths() {
	byte *state = g_engine->playResidentState().data();
	if (!Game::checkCircusBooth(state, _eligible))
		return false;
	_phase = kBooth;
	present();
	return waitKey();
}

bool Caves::visitWayback(ScriptServices &services) {
	byte *state = services.engine.playResidentState().data();
	state[Data::kDirtyRegions] |= (Data::kRedrawStatus | Data::kRedrawParty);
	services.clearTrainingRegion(0);
	bool permitted;
	if (!Game::checkEraTravel(state, permitted))
		return false;
	_phase = permitted ? kEra : kNotice;
	present();
	return waitKey();
}

bool Caves::selectEra(uint16 key) {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	if (key != 0x1b && (key < '1' || key > '8'))
		return waitKey();
	services.drawPlayStatusSeparator();
	if ((byte)key == 0x1b)
		return endDialog();
	const byte index = (byte)key - '1';
	const byte map = Game::selectCaveEra(state, index);
	if (!services.transitionPlayMap(map, state[Data::kPlayX], state[Data::kPlayY],
			state, services.engine.playResidentState().size())) return false;
	state[Data::kDirtyRegions] = 0;
	return leave();
}

bool Caves::visitSlide(ScriptServices &services) {
	byte *state = services.engine.playResidentState().data();
	if (!Game::enterCaveSlide(state))
		return endDialog();
	Game::finishCaveArrival(state, services);
	state[Data::kDirtyRegions] |= (Data::kRedrawStatus | Data::kRedrawMap);
	_phase = kSlide;
	present();
	return waitKey();
}

bool Caves::visitTeleport() {
	byte *state = g_engine->playResidentState().data();
	state[Data::kDirtyRegions] |= (Data::kRedrawParty | Data::kRedrawMap);
	scripts().clearTrainingRegion(0);
	_phase = kX;
	present();
	_coordinate = Gfx::TextWindowState{0, 0, 39, 24, 25, 21, true};
	waitNumber(_coordinate, 2);
	return tick();
}

bool Caves::finishSlide() {
	byte *state = g_engine->playResidentState().data();
	if (!Game::applySlidePenalty(state))
		return false;
	return leave();
}

bool Caves::visitItem(ScriptServices &services, byte rack) {
	byte *state = services.engine.playResidentState().data();
	byte item;
	bool found;
	if (!Game::takeRackItem(state, rack, item, found))
		return false;
	if (found) {
		state[Data::kDirtyRegions] |= Data::kRedrawParty;
		services.clearTrainingRegion(0);
		if (!g_engine->resources().loadItemRecords(state, services.engine.playResidentState().size()))
			return false;
		const uint16 itemOffset = Data::itemRecordOffset(item);
		_itemMessage = Common::String("You have found a ") + reinterpret_cast<const char *>(state + itemOffset);
		_phase = kItem;
		present();
		return waitKey();
	}
	return leave();
}

bool Caves::visitTrade(byte command) {
	byte *resident = g_engine->playResidentState().data();
	const int16 count = READ_LE_INT16(resident + Data::kPartyCount);
	if (count < 0 || count > 8)
		return false;
	resident[Data::kDirtyRegions] |= Data::kRedrawParty;
	if (command == Maps::kServiceTradePartyGold) {
		if (!Game::exchangePartyGold(resident))
			return false;
	} else {
		if (!count)
			return false;
		_phase = kTrade;
		present();
		return waitKey();
	}
	return tradeMessage(6);
}

bool Caves::tradeMember(uint16 key) {
	byte *resident = g_engine->playResidentState().data();
	const int16 count = READ_LE_INT16(resident + Data::kPartyCount);
	if (key < '1' || key > '0' + count)
		return waitKey();
	uint message;
	if (!Game::tradeCaveMember(resident, _service, (byte)key - '1', message))
		return false;
	if (_service == Maps::kServiceRaiseMaxHp)
		return endDialog();
	return tradeMessage(message);
}

bool Caves::tradeMessage(uint message) {
	_notice = message;
	_phase = kNotice;
	present();
	return waitKey();
}

void Caves::draw() {
	ScriptServices &services = scripts();
	const byte *state = g_engine->playResidentState().data();
	auto *screen = g_engine->getScreen();
	auto drawLine = [&](uint col, uint row, const char *text, byte alignment) {
		if (!screen->drawPlayWrappedText(text, 0, 0, 39, 24, col, row, alignment, services.textColor, 0))
			error("MM2: Could not draw cave message");
	};
	switch (_phase) {
	case kQuestOffer:
		for (uint line = 0; line < 4; ++line)
			drawTextAt(1, 17 + line, Data::kQuestGreetings[_lord][line]);
		break;
	case kQuestChoice:
		services.clearTrainingRegion(2);
		services.drawEscapePrompt();
		for (uint line = 0; line < 3; ++line)
			drawTextAt(2, 18 + line, Data::kQuestDifficultyPrompt[line]);
		drawTextAt(2, 21, _lord ? "Slayer (A-D)?" : "Hoardall (A-D)?");
		services.engine.getScreen()->clearMenu2Cells(21, 18, 38, 21);
		for (uint line = 0; line < 4; ++line)
			drawTextAt(21, 18 + line, Data::kQuestRanks[line]);
		break;
	case kDecline:
		services.clearTrainingRegion(2);
		drawTextAt(10, 19, "Then begone, knave!");
		break;
	case kSpace:
		if (_service != Maps::kServiceJoke) {
			drawQuestResult();
			services.drawPlayStatusSeparator();
			services.drawPressSpacePrompt();
			return;
		}
		services.clearTrainingRegion(0);
		for (uint i = 0; i < 4; ++i) {
			const uint16 pointerAddress = (uint16)(_joke + i * 2);
			if (pointerAddress == 0xffff)
				error("MM2: Invalid joke line");
			const uint16 line = READ_LE_UINT16(state + pointerAddress);
			if (!services.engine.getScreen()->drawPlayWrappedText(reinterpret_cast<const char *>(state + line), 0, 0, 39, 24,
					1, (byte)(19 + i), 0, services.textColor, 0)) error("MM2: Invalid joke line");
		}
		services.drawPressSpacePrompt();
		return;
	case kCircus:
		services.clearTrainingRegion(0);
		for (uint i = 0; i < ARRAYSIZE(kCircusIntro); ++i)
			drawLine(1, 19 + i, kCircusIntro[i], 0);
		break;
	case kBooth:
		services.clearTrainingRegion(2);
		for (uint i = 0; i < ARRAYSIZE(kCircusMenu); ++i)
			drawLine(2, 17 + i, kCircusMenu[i], 0);
		break;
	case kPrize:
		services.clearTrainingRegion(2);
		drawLine(1, 19, kBoothResults[_notice], 0);
		break;
	case kX:
	case kY:
		screen->drawText(5, 19, "What is the magical location:", services.textColor, false);
		screen->drawText(5, 21, "       X ( 0-15 ) ?", services.textColor, false);
		screen->drawText(5, 22, "       Y ( 0-15 ) ?", services.textColor, false);
		break;
	case kSlide:
		services.drawCenteredMessage("Magical slide trap!");
		return;
	case kItem:
		drawLine(7, 20, _itemMessage.c_str(), 0);
		break;
	case kTrade: {
		services.clearTrainingRegion(0);
		const char *first = _service == Maps::kServiceTradeGold ? "Which character shall trade gold" : "Which character shall donate all";
		const char *second = _service == Maps::kServiceTradeGold ? "    for experience (1-8) ?" : "   his or her gems (1-8) ?";
		if (_service == Maps::kServiceRaiseMaxHp)
			services.engine.getScreen()->drawText(9, 20, "Which character (1-8) ?", services.textColor, false);
		else {
			services.engine.getScreen()->drawText(4, 20, first, services.textColor, false);
			services.engine.getScreen()->drawText(4, 21, second, services.textColor, false);
		}
		break;
	}
	case kNotice:
		if (_service == Maps::kServiceWayback) {
			drawLine(0, 20, "If you wish to use the wayback machine", 2);
			drawLine(0, 21, "see Lord Peabody.", 2);
			break;
		}
		services.clearTrainingRegion(0);
		for (uint line = 0; line < 2; ++line)
			drawLine(0, 20 + line, kTradeMessages[_notice + line], 2);
		break;
	case kEra:
		screen->drawText(4, 20, "What era do you desire (1-8)?", services.textColor, false);
		services.drawEscapePrompt();
		break;
	}
	g_engine->updateScreen();
}

bool Caves::handleInput(uint16 key) {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	switch (_phase) {
	case kQuestOffer:
	case kQuestChoice:
		return questChoice(key);
	case kDecline: {
		Game::leaveQuestLord(state);
		Game::finishCaveArrival(state, services);
		services.drawPlayStatusSeparator();
		return leave();
	}
	case kSpace:
		if (key != ' ')
			return waitMonster();
		services.drawPlayStatusSeparator();
		return leave();
	case kCircus:
		if (state[(uint16)(Data::kCharacterClassification + key)] & 2)
			key -= 0x20;
		if (key == 'N')
			return leave();
		if (key != 'Y')
			return state[Data::kOutdoors] ? waitKey() : waitIndoor();
		state[Data::kActionResult] = 1;
		services.drawEscapePrompt();
		state[Data::kDirtyRegions] |= Data::kRedrawStatus;
		services.drawServiceJunctions();
		return showBooths();
	case kBooth:
		if (key == 0x1b) {
			services.drawPlayStatusSeparator();
			return leave();
		}
		return key >= '1' && key <= '7' ? playBooth(key - '1') : waitKey();
	case kPrize:
		return showBooths();
	case kEra:
		return selectEra(key);
	case kX:
	case kY:
		if (key > 15)
			return waitNumber(_coordinate, 2);
		if (_phase == kX) {
			_x = key;
			_phase = kY;
			_coordinate = Gfx::TextWindowState{0, 0, 39, 24, 25, 22, true};
			return waitNumber(_coordinate, 2);
		}
		Game::setCavePosition(state, _x, (byte)key);
		if (!Game::finishCaveArrival(state, services, true))
			return false;
		return endDialog();
	case kSlide:
		return finishSlide();
	case kItem:
		Game::clearCaveEvent(state);
		return leave();
	case kTrade:
		return tradeMember(key);
	case kNotice:
		return leave();
	}
	return false;
}

} // namespace Views
} // namespace MM2
} // namespace MM
