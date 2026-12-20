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

#include "common/translation.h"
#include "gui/message.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

const Room kScene7010 = {kIroningRoom, 1280, 1440, 36, "RESOURCE.E01", 0, 1, 3};

void RunawayEngine::enterIroningRoom() {
	enter(kIroningRoom, Common::Point(356, 428), 3);
	_state.items.push_back(kCuffs);
	_state.items.push_back(kTiePin);
	playMovie("DATAVD30.000");
	animate(10, 14, 11);
	animate(10, 1, 9);
	animate(10, 1, 9);
	playMovie("DATAVD17.000");
	animate(10, 17, 41);
	say(0, 0);
	playMovie("DATAVE00.000", 1231, lineId(0, 1));
	playMovie("DATAVE00.000", 1329, lineId(0, 2));
	say(0, 3);
	say(0, 4);
	say(0, 5);
}

void RunawayEngine::drawIroningRoom() {
	// The lower half is the view from the window and has no walk mask.
	if (_camera.y) {
		drawAnimation(26, 0);
		drawAnimation(28, 0);
		drawAnimation(27, _animation == 27 ? _frame : 8);
		return;
	}
	// The shelf is painted into the background. These patches erase objects.
	if (hasItem(kIron) || _state.flags[kMarkedScarf])
		drawAnimation(5, 0);
	if (hasItem(kBucket) || _state.flags[kBucketOnWindow])
		drawAnimation(6, 0);
	drawAnimation(7, _state.flags[kFullBucket] ? 2 : hasItem(kJuice) ? 1 : 0);
	drawAnimation(18, _animation == 17 && _frame <= 21 ? _frame : _state.flags[kWindowOpen] ? 21 : 0);
	if (_state.flags[kBucketOnWindow])
		drawAnimation(24, 1);
	if (_state.flags[kMarkedScarf] && _animation != 19)
		drawAnimation(25, 1);
	if (_animation == 14)
		drawAnimation(16, 0);
	drawActor();
	if (_animation == 21)
		drawAnimation(23, 0, true);
	drawAnimation(4, 0, true);
}

void RunawayEngine::lookOutside() {
	walkTo(537, 366, 0);
	if (!_state.flags[kWindowOpen]) {
		animate(17, 0, 21);
		_state.flags[kWindowOpen] = 1;
		updateAmbience();
	}
	animate(17, 23, 28);
	_camera.y = kHeight;
	animate(27, 0, 8);
	if (!_state.flags[kSeenStreet]) {
		say(1, 0);
		say(1, 1);
		say(1, 2);
		_state.flags[kSeenStreet] = 1;
	} else {
		say(1, _random.getRandomBit() ? 3 : 4);
	}
	animate(27, 8, 0);
	_camera.y = 0;
	animate(17, 28, 23);
}

void RunawayEngine::tryWindow(byte item) {
	byte *flags = _state.flags;
	if (!flags[kWindowOpen]) {
		say(item == kBucket || item == kJuice ? 3 : 4, 0);
		return;
	}
	if (item == kBucket || item == kJuice) {
		if (!flags[kFullBucket]) {
			say(3, 1);
			return;
		}
		say(3, 2);
		removeItem(kBucket);
		walkTo(537, 366, 0);
		animate(17, 31, 41);
		_camera.y = kHeight;
		animate(27, 30, 46);
		flags[kBucketOnWindow] = 1;
		if (flags[kMarkedScarf]) {
			finishChapter5();
			return;
		}
		say(3, 3);
		animate(27, 8, 0);
		_camera.y = 0;
		animate(17, 28, 23);
		say(3, 4);
	} else if (item == kScarf) {
		if (!flags[kMarkedScarf]) {
			say(4, 1);
			if (!flags[kTriedScarf])
				say(4, 2);
			flags[kTriedScarf] = 1;
		} else if (!flags[kBucketOnWindow]) {
			say(4, 4);
		} else {
			walkTo(537, 366, 0);
			animate(17, 23, 28);
			_camera.y = kHeight;
			animate(27, 0, 8);
			finishChapter5();
		}
	} else {
		say(6, 0);
	}
}

void RunawayEngine::ironingAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (spot == 1 || spot == 6)
			tryWindow(item);
		else if (spot == 11)
			say(48, 0);
		else if (spot == 13 && item == kIron)
			say(53, 0);
		else if (spot == 2)
			say(9, 0);
		else if (spot == 3 || spot == 5 || spot == 7)
			say(13, 0);
		else
			refuse();
		return;
	}

	switch (spot) {
	case 1:
		if (verb == kGo)
			say(2, _random.getRandomBit());
		else
			lookOutside();
		break;
	case 2:
		walkTo(795, 480, 1);
		if (look || !flags[kSeenBasket]) {
			say(7, flags[kSeenBasket] ? _random.getRandomBit() : 0);
			flags[kSeenBasket] = 1;
		}
		if (!look) {
			if (hasItem(kScarf)) {
				say(8, 2 + _random.getRandomBit());
			} else {
				say(8, 0);
				animate(11);
				take(kScarf, lineId(8, 1));
			}
		}
		break;
	case 3:
		if (look) {
			say(10, hasItem(kIron) || flags[kMarkedScarf] ? 1 + _random.getRandomBit() : 0);
		} else if (hasItem(kIron) || flags[kMarkedScarf]) {
			refuse();
		} else {
			walkTo(367, 542, 7);
			take(kIron, lineId(11, 0));
		}
		break;
	case 4:
		say(look ? 14 : 15, 0);
		break;
	case 5:
		if (look) {
			say(16, hasItem(kBucket) || flags[kBucketOnWindow]);
		} else if (hasItem(kBucket) || flags[kBucketOnWindow]) {
			refuse();
		} else {
			walkTo(367, 542, 7);
			take(kBucket, lineId(17, 0));
		}
		break;
	case 6:
		if (look)
			say(20, 0);
		else if (flags[kMarkedScarf])
			tryWindow(kScarf);
		else
			say(21, 0);
		break;
	case 7:
		if (look) {
			say(23, flags[kFullBucket] ? 2 : hasItem(kJuice) ? 1 : 0);
		} else if (flags[kFullBucket]) {
			refuse();
		} else if (hasItem(kJuice)) {
			say(24, 2);
		} else {
			walkTo(367, 542, 7);
			say(24, 0);
			take(kJuice, lineId(24, 1));
		}
		break;
	case 10:
		if (look) {
			say(37, 0);
			say(37, 1);
		} else {
			if (!flags[kListened] || !_random.getRandomNumber(3)) {
				walkTo(773, 401, 1);
				animate(14, 0, 8, 15);
				const uint32 start = _system->getMillis();
				const uint duration = 800 + _random.getRandomNumber(49) * 10;
				_animation = 14;
				_companion = 15;
				_frame = 8;
				while (running() && _system->getMillis() - start < duration && !poll(false))
					tick();
				animate(14, 8, 0, 15);
				flags[kListened] = 1;
			}
			say(38, 0);
		}
		break;
	case 11:
		if (look) {
			say(43, flags[kSeenChute] ? 1 + _random.getRandomBit() : 0);
		} else {
			walkTo(890, 574, 1);
			animate(21, 0, 26, 22);
			animate(29, 0, 9, 30);
			_animation = 29;
			_companion = 30;
			_frame = 9;
			say(44, flags[kSeenChute] ? 2 + _random.getRandomBit() : 0);
			animate(29, 9, 0, 30);
			animate(21, 26, 0, 22);
			if (!flags[kSeenChute])
				say(44, 1);
			flags[kSeenChute] = 1;
		}
		break;
	case 12:
		say(look ? 49 : 50, look ? _random.getRandomBit() : 0);
		break;
	case 13:
		if (look)
			say(51, _random.getRandomBit());
		else
			say(52, flags[kMarkedScarf] ? 2 : _random.getRandomBit());
		break;
	case 14:
		if (look)
			say(59, _random.getRandomNumber(2));
		else {
			say(60, flags[kTriedSwitch]);
			flags[kTriedSwitch] = 1;
		}
		break;
	}
}

void RunawayEngine::finishChapter5() {
	removeItem(kScarf);
	say(4, 5);
	_music.stop();
	_ambience[0].stop();
	playMovie("DATAVD05.000");
	if (running()) {
		GUI::MessageDialog dialog(_("Chapter 5 completed. Chapter 6 is not yet supported."));
		dialog.runModal();
		_done = true;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
