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

#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

const Room kScene1010 = {kCemeteryPath, 1650, 720, 17, "RESOURCE.A01", 0, 1, 3};

void RunawayEngine::enterPath() {
	if (_state.room == kGallery) {
		enter(kCemeteryPath, Common::Point(442, 519), 4);
		animate(12);
		return;
	}
	if (_state.room == kCemeteryEntrance) {
		enter(kCemeteryPath, Common::Point(60, 588), 3);
		walkTo(153, 579, 3);
		return;
	}
	const bool grave = _state.room == kGrave;
	enter(kCemeteryPath, grave ? Common::Point(1285, 339) : Common::Point(1390, 353), 3);
	walkTo(grave ? 1326 : 1393, grave ? 370 : 350, 3);
	if (!_state.flags[kSeenPath]) {
		say(0, 0);
		_state.flags[kSeenPath] = 1;
	}
}

void RunawayEngine::advanceCemeteryPath() {
	// In the distance the raven has separate poses on the headstone and slab.
	switch (_npcFrame) {
	case 0:
	case 75: {
		static const byte headstone[] = {1, 20, 51, 38, 58};
		static const byte slab[] = {76, 108, 96, 114};
		const uint pose = _random.getRandomNumber(99);
		if (_npcFrame == 0 && pose < ARRAYSIZE(headstone))
			_npcFrame = headstone[pose];
		else if (_npcFrame == 75 && pose < ARRAYSIZE(slab))
			_npcFrame = slab[pose];
		break;
	}
	case 18:
	case 36:
	case 49:
	case 56:
	case 137:
		_npcFrame = 0;
		break;
	case 94:
	case 106:
	case 112:
		_npcFrame = 75;
		break;
	default:
		++_npcFrame;
		break;
	}
}

void RunawayEngine::drawCemeteryPath() {
	if (_animation == 15) {
		drawAnimation(15, 0, false, _camera.x);
		return;
	}
	if (_state.flags[kTookRibbon])
		drawAnimation(13, 0);
	if (_state.flags[kRavenFrame])
		drawAnimation(14, _npcFrame);
	drawActor();
	const byte zone = walkZone();
	if (zone == 6 || zone == 7 || zone == 9 || zone == 10)
		drawAnimation(4, 0, true);
	if (zone == 12 || zone == 14 || zone == 15)
		drawAnimation(5, 0, true);
	if (zone == 16)
		drawAnimation(6, 0, true);
	drawAnimation(7, 0, true);
	// The three foreground trees scroll independently of the graves.
	drawAnimation(9, 0, false, (20 - _camera.x) * 2);
	drawAnimation(8, 0, false, (60 - _camera.x) * 4);
	drawAnimation(10, 0, false, (461 - _camera.x) * 3);
}

void RunawayEngine::cemeteryPathAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	const uint roll = _random.getRandomNumber(99);
	if (item) {
		if (spot == 6 && item == kManual)
			say(15, 0);
		else if (spot == 6 && roll < 80)
			say(14, roll < 40 ? 0 : 1);
		else if (spot == 6 || ((spot <= 4 || spot == 8) && roll < 35))
			speak(17000);
		else if (spot <= 4 || spot == 8)
			speak(10000 + _random.getRandomBit() * 10);
		else
			refuse();
		return;
	}
	switch (spot) {
	case 1:
		if (look)
			say(2, !flags[kMetAgatha] ? 0 : _restoredContent && flags[kAgathaOutside] ? 1 : 2);
		else {
			walkTo(1330, 296);
			enterExterior();
		}
		break;
	case 2:
		if (look || !flags[kSeenCrypt]) {
			say(4, !flags[kVisitedCrypt] ? 0 : roll < 65 ? 1 : 2);
			flags[kSeenCrypt] = 1;
		}
		if (!look) {
			walkTo(1224, 266, 7);
			enterCrypt();
		}
		break;
	case 3:
		if (look)
			say(6, chapter1Variant(kSeenGrave, 3, roll < 40 ? 0 : roll < 80 ? 1 : 2));
		else {
			walkTo(1169, 315);
			enterGrave(false);
		}
		break;
	case 4:
	case 5:
	case 8:
		if (look) {
			if (spot == 5) {
				// The original only mentions Ernie waiting after he has left.
				const bool waiting = _restoredContent ? flags[kMetErnie] && !flags[kLuanneLeft] : flags[kLuanneLeft];
				say(10, !flags[kVisitedEntrance] ? 0 : waiting && roll < 50 ? 1 : 2);
			} else if (!flags[kVisitedGallery]) {
				say(8, 0);
			} else {
				say(8, 1 + chapter1Variant(kSeenGallery, 2, roll < 65 ? 0 : 1));
			}
		} else if (spot == 5) {
			walkTo(0, 591, 5);
			if (!flags[kVisitedEntrance])
				say(9, 0);
			enterCemeteryEntrance();
		} else {
			walkTo(442, 519, 0);
			animate(11);
			enterGallery();
		}
		break;
	case 6: {
		// The Windows game never sets the flag for the replies about the ghost.
		const bool ghost = _restoredContent && flags[kTranslatedManual];
		if (!look) {
			say(12, ghost);
		} else {
			if (!flags[kReadHolmgren] || roll < 20) {
				walkTo(1313, 421, 1);
				_animation = 15;
			}
			say(11, ghost);
			_animation = -1;
			flags[kReadHolmgren] = 1;
		}
		break;
	}
	case 7:
		if (look) {
			if (!flags[kSeenFarCemetery] || roll < 20)
				say(17, 0);
			else if (roll < 50)
				say(17, 1);
			else if (roll < 70)
				speak(18000);
			else
				say(17, 2);
		} else if (flags[kSeenFarCemetery] && roll < 75) {
			say(16, roll < 40 ? 1 : 2);
		} else {
			if (!flags[kSeenFarCemetery])
				speak(5000);
			walkTo(1649, 301, 1);
			say(16, flags[kSeenFarCemetery] ? 3 : 0);
			walkTo(1579, 317, 5);
			flags[kSeenFarCemetery] = 1;
		}
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
