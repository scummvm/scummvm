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

#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {
namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"DOWNHILL", {0, 540}, {130, 540}, 301, 302, 0, -1, 4, 4, "GO DOWNHILL"},
	{"BOTTLE", {350, 495}, {365, 455}, 303, 304, 0, 0, 1, 2, nullptr},
	{"SHELTER", {1465, 749}, {1580, 310}, 305, 306, 0, -1, 4, 4, nullptr},
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"BACKPACK", {433, 493}, {390, 475}, 309, 310, 0, 0, 1, 2, nullptr},
	{"SURVEILLANCE KIT", {418, 531}, {230, 535}, 311, 312, 0, 0, 1, 2, nullptr},
	{"WAZOWSKI", {418, 531}, {295, 505}, 313, 314, 0, 1, 1, 3, nullptr},
	{"BEAR CLAWS", {433, 493}, {390, 475}, 315, 316, 0, 0, 1, 2, nullptr},
	{"BOTTLE", {451, 499}, {390, 475}, 317, 318, 0, 0, 1, 2, nullptr},
	{"MOOSE HEAD", {0, 0}, {390, 475}, 319, 320, 0, 0, 1, 2, nullptr},
};

const ItemAction kItems[] = {
	{kPhone, 5, 325, "PUT # IN THE BACKPACK"},
	{kPhone, 7, 328, "GIVE # TO WAZOWSKI"},
	{kWallet, 5, 325, "PUT # IN THE BACKPACK"},
	{kWallet, 7, 328, "GIVE # TO WAZOWSKI"},
	{kClaw, 5, 325, "PUT # IN THE BACKPACK"},
	{kStick, 5, 325, "PUT # IN THE BACKPACK"},
	{kStick, 7, 330, "GIVE # TO WAZOWSKI"},
	{kChainsaw, 5, 325, "PUT # IN THE BACKPACK"},
	{kChainsaw, 7, 328, "GIVE # TO WAZOWSKI"},
	{kMooseHead, 5, 323, "PUT THE MOOSE HEAD IN THE BACKPACK"},
	{kMooseHead, 7, 326, "GIVE # TO WAZOWSKI"},
	{kAntlers, 5, 325, "PUT # IN THE BACKPACK"},
	{kAntlers, 7, 328, "GIVE # TO WAZOWSKI"},
	{kBottle, 5, 329, "PUT # IN THE BACKPACK"},
	{kBottle, 7, 327, "GIVE # TO WAZOWSKI"},
	{kBottle, 9, 324, "TRADE BOTTLES"},
	{kKnife, 5, 325, "PUT # IN THE BACKPACK"},
	{kKnife, 7, 328, "GIVE # TO WAZOWSKI"},
	{kOilCan, 5, 325, "PUT # IN THE BACKPACK"},
	{kOilCan, 7, 328, "GIVE # TO WAZOWSKI"},
	{kFirewood, 5, 325, "PUT # IN THE BACKPACK"},
	{kFirewood, 7, 328, "GIVE # TO WAZOWSKI"},
	{kBleach, 5, 325, "PUT # IN THE BACKPACK"},
	{kBleach, 7, 328, "GIVE # TO WAZOWSKI"},
};

const Response kResponses[] = {
	{301, 1}, {303, 52}, {304, 53}, {305, 5}, {309, 9}, {310, 10},
	{311, 11}, {312, 12}, {313, 13}, {314, 14}, {315, 15}, {316, 16},
	{317, 17}, {318, 18}, {319, 19}, {320, 20}, {322, 22}, {323, 23},
	{324, 24}, {325, 25}, {326, 26}, {327, 27}, {328, 28}, {329, 29},
	{330, 27},
};

const Topic kTopics[] = {
	{0, 0, 10, 0, 0, true, true},
	{0, 1, 15, 1, 1, false, true},
	{0, 4, 12, 4, 4, true, true},
	{0, 5, 22, 5, 5, false, true},
	{0, 9, 255, 9, 9, true, false},
	{10, 0, 10, 10, 10, true, true},
	{10, 1, 10, 11, 11, true, true},
	{10, 2, 10, 13, 13, true, true},
	{10, 3, 21, 14, 14, true, true},
	{10, 4, 22, 15, 15, true, true},
	{10, 5, 0, 16, 16, true, false},
	{12, 0, 12, 22, 22, true, true},
	{12, 1, 12, 23, 73, true, true},
	{12, 2, 0, 24, 24, true, false},
	{15, 0, 255, 55, 55, true, true},
	{15, 1, 255, 58, 58, true, true},
	{15, 2, 255, 62, 62, true, true},
	{15, 3, 0, 65, 65, true, false},
	{21, 0, 21, 36, 36, true, true},
	{21, 1, 21, 37, 37, true, true},
	{21, 2, 21, 38, 38, true, true},
	{21, 3, 21, 39, 39, true, true},
	{21, 4, 21, 40, 74, true, true},
	{21, 5, 10, 41, 41, true, false},
	{22, 0, 22, 42, 42, true, true},
	{22, 1, 22, 43, 43, true, true},
	{22, 2, 10, 44, 44, true, false},
};

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 302:
		if (!vm.flag(kVisitedRiver))
			vm.say(2);
		vm.approach(0, 540, 0xff);
		vm.goTo(2031);
		break;
	case 304:
		if (!vm.flag(kWazowskiAway)) {
			vm.say(18);
			break;
		}
		vm.say(53);
		vm.approach(350, 495, 1);
		vm.reach(5, 4);
		vm.changeFlag(kTookBottle);
		vm.showItem(kBottle, 3);
		vm.say(53, 1);
		vm.say(53, 2);
		vm.hideItem();
		break;
	case 306:
		vm.say(6);
		vm.approach(1465, 749, 0xff);
		vm.goTo(2071);
		break;
	case 311:
		if (!vm.flag(kExaminedKit)) {
			vm.say(11);
			vm.approach(418, 531, 7);
			vm.say(11, 1);
			vm.setFlag(kExaminedKit);
		} else if (!vm.flag(kExaminedKitAgain)) {
			vm.say(11, 2);
			vm.setFlag(kExaminedKitAgain);
		} else {
			vm.say(11, 3);
		}
		break;
	case 328:
		vm.say(28, 1);
		break;
	case 314:
		if (!vm.flag(kMetWazowski)) {
			for (uint i = 0; i < 24; i += 2) {
				vm.say(14, i);
				vm.reply(14, i + 1);
			}
			vm.setFlag(kMetWazowski);
		}
		vm.say(14, 24);
		vm.reply(14, 25);
		vm.converse();
		break;
	case 324:
		if (vm.flag(kSwitchedBottles)) {
			vm.say(24, 4);
		} else if (!vm.flag(kKnowsBearScent)) {
			vm.say(24);
		} else if (!vm.flag(kWazowskiAway)) {
			vm.say(24, 1);
		} else {
			vm.say(24, 2);
			vm.approach(451, 499, 7);
			vm.animate(28, 0, 61);
			vm.setFlag(kSwitchedBottles);
			vm.say(24, 3);
		}
		break;
	case 326:
		if (!vm.flag(kHeadBleached)) {
			vm.say(26);
		} else if (!vm.flag(kHeadCut)) {
			vm.say(26, 1);
		} else {
			vm.say(26, 2);
			vm.approach(451, 499, 7);
			vm.animate(26, 0, 50);
			vm.take(kMooseHead);
			vm.setFlag(kGaveDisguise);
			vm.say(26, 3);
			vm.say(23, 1);
			vm.reply(23, 2);
			vm.say(23, 3);
			vm.reply(23, 4);
			vm.reply(23, 5);
			vm.say(23, 6);
			vm.reply(23, 7);
			vm.say(23, 8);
			if (vm.flag(kMadeHole)) {
				vm.say(23, 9);
				vm.reply(23, 10);
				vm.sendWazowskiFishing();
			} else {
				vm.reply(23, 17);
			}
		}
		break;
	case 329:
		vm.sayGlobal(11, 2);
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

void RunawayEngine::sendWazowskiFishing() {
	_returnWait = (30 + randomVariant(15)) * 1000;
	animate(47, 0, 0);
	changeFlag(kWazowskiAway);
	animate(47, 1, 23, true);
	say(23, 11);
	animate(47, 24, 69, true);
	reply(23, 12);
	animate(47, 70, 197, true);
	reply(23, 13);
	changeFlag(kKnowsBearScent);
	if (flag(kSwitchedBottles)) {
		say(29, 1);
		movie(19);
		say(29);
		changeFlag(kBearGone);
	}
}

const Room kScene2080 = {
	kLookout, 1672, 750, 51, {110, 10, 638, 10},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics), performAction
};

void RunawayEngine::wazowskiCues(uint first, uint last) {
	static const uint16 footsteps[] = {3, 11, 148, 154, 160, 165, 173, 180, 187, 194,
		203, 210, 217, 224, 231, 238, 245, 250, 278, 284, 290, 295};
	for (uint frame : footsteps) {
		if (first <= frame && frame <= last)
			_audio.playAmbientEffect(8 + randomVariant(4));
	}
	if (first <= 28 && last >= 28)
		_audio.playAmbientEffect(117);
	// The separate equipment animations continue after Wazowski leaves the screen.
	if ((first <= 1 && last >= 1) || (first <= 216 && last >= 216)) {
		_overlay = first <= 1 ? 49 : 50;
		_overlayFrame = 0;
	}
}

void RunawayEngine::advanceWazowski() {
	const uint frame = _npcFrame;
	if (!_overlay && (frame == 61 || frame == 127 || frame == 142 || frame == 157 || frame == 230)) {
		_overlay = frame == 61 ? 40 : frame == 127 ? 41 : frame == 142 ? 42 : frame == 157 ? 43 : 44;
		_overlayFrame = 0;
	}
	if (frame == 30 || frame == 38 || frame == 66 || frame == 125 || frame == 163 || frame == 168 || frame == 235 || frame == 240)
		_audio.playAmbientEffect(8 + randomVariant(4));
	if (frame == 78)
		_audio.playAmbientEffect(108 + randomVariant(3));
	switch (frame) {
	case 0: {
		const uint choice = randomVariant(100);
		_npcFrame = choice < 50 ? 1 : choice < 70 ? 20 : choice < 80 ? 39 : choice < 90 ? 58 : choice < 95 ? 127 : 141;
		_npcDirection = 1;
		if (_npcFrame >= 127)
			_npcHold = 5 + randomVariant(_npcFrame == 127 ? 50 : 60);
		break;
	}
	case 19: case 38: case 57: case 126: case 247:
		_npcFrame = 0;
		break;
	case 127: case 141:
		_npcFrame = _npcDirection < 0 ? 0 : frame + 1;
		break;
	case 140: case 150:
		if (_npcHold) {
			--_npcHold;
		} else {
			_npcDirection = -1;
			--_npcFrame;
		}
		break;
	case 170:
		if (!_npcTalking) {
			_npcFrame = 229;
		} else if (_speechIndex < 0 || !_npcSpeaking) {
			if (_npcHold)
				--_npcHold;
			else if (!randomVariant(25))
				_npcHold = 1;
			else if (!randomVariant(160))
				_npcFrame = randomVariant(2) ? 190 : 206;
		}
		break;
	case 205: case 228:
		_npcFrame = 170;
		break;
	default:
		_npcFrame += _npcDirection;
		break;
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
