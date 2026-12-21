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

const Topic kTopics[] = {
	{0, 0, 0, 40, 40, true, true},
	{0, 1, 255, 41, 41, true, false},
	{0, 2, 0, 44, 44, true, true},
	{0, 3, 255, 50, 50, true, false},
	{0, 4, 255, 53, 53, true, false},
	{0, 5, 10, 56, 56, false, true},
	{0, 6, 10, 58, 56, false, true},
	{10, 0, 10, 60, 60, true, true},
	{10, 1, 10, 62, 62, true, true},
	{10, 2, 255, 63, 63, true, false},
	{10, 3, 10, 66, 66, true, true},
};

} // End of anonymous namespace

const Room kScene7120 = {
	kCove, 1024, 600, 23, {0, 0, 0, 0},
	nullptr, 0, nullptr, 0, nullptr, 0,
	kTopics, ARRAYSIZE(kTopics), nullptr
};

void RunawayEngine::enterCove() {
	switch (flag(kCoveVisits)) {
	case 0:
		_npcFrame = 71;
		movie(44);
		effect(100);
		animate(7, 12, 12);
		reply(90, 2);
		delay(500);
		animate(7, 13, 61);
		animate(7, 62, 92, true);
		say(80, 3);
		animate(9, 83, 86);
		animate(9, 87, 100, true);
		reply(90, 3);
		animate(9, 101, 127, true);
		reply(90, 4);
		say(80, 4);
		for (uint i = 5; i <= 8; ++i) {
			reply(90, i);
			say(80, i);
		}
		break;
	case 1:
		animate(21, 12, 12);
		delay(500);
		effect(101);
		animate(21, 116, 141);
		say(80, 10);
		animate(11, 28, 35, true);
		reply(90, 10);
		for (uint i = 11; i <= 12; ++i) {
			say(80, i);
			reply(90, i);
		}
		animate(11, 34, 28);
		delay(250);
		animate(21, 153, 158);
		changeFlag(kCoveVisits, 2);
		goTo(7062);
		return;
	default:
		if (flag(kCoveQuestion)) {
			_npcFrame = 128;
			animate(7, 116, 130, true);
			reply(90, 13 + 2 * flag(kCoveQuestion));
			reply(90, 14 + 2 * flag(kCoveQuestion));
			for (uint i = 25; i <= 26; ++i) {
				say(80, i);
				reply(90, i);
			}
			setFlag(kCoveQuestion, 0);
		} else {
			_npcFrame = 71;
			animate(7, 13, 92);
			say(80, 4);
			animate(9, 83, 100);
			animate(9, 101, 127, true);
			reply(90, 30);
			reply(90, 31);
		}
		break;
	}
	converse();
}

void RunawayEngine::talkAtCove(const Topic &topic) {
	say(80, topic.question);
	reply(90, topic.answer);
	switch (topic.question) {
	case 41: case 50: case 53: {
		const byte question = topic.question == 41 ? 1 : topic.question == 50 ? 2 : 3;
		const byte bit = 1 << (question - 1);
		if (!(flag(kCoveReplies) & bit)) {
			reply(90, topic.question + 1);
			animate(7, 104, 109, true);
			reply(90, topic.question + 2);
			setFlag(kCoveQuestion, question);
			setFlag(kCoveReplies, flag(kCoveReplies) | bit);
		}
		break;
	}
	case 44:
		reply(90, 46);
		say(80, 45);
		reply(90, 45);
		break;
	case 56: case 58:
		reply(90, 57);
		setFlag(kAskedDemon);
		break;
	case 60:
		reply(90, 61);
		say(80, 61);
		break;
	case 63:
		say(80, 64);
		reply(90, 64);
		say(80, 65);
		reply(90, 65);
		animate(19, 0, 23);
		animate(17, 0, 22);
		changeFlag(kGotProbes);
		break;
	default:
		break;
	}
	if (topic.next == 255) {
		leaveCove(false);
	} else {
		_page = topic.next;
		converse(255);
	}
}

void RunawayEngine::leaveCove(bool cancelled) {
	if (cancelled)
		animate(7, 104, 109);
	changeFlag(kCoveVisits, flag(kCoveVisits) ? 3 : 1);
	goTo(7062);
}

void RunawayEngine::advanceCove() {
	// Joshua turns from his patient to Brian, then returns to work.
	if (_animation == 9 || _animation == 11)
		return;
	if (flag(kCoveVisits) == 1) {
		if (_npcFrame < 28) {
			_npcFrame = (_npcFrame + 1) % 28;
		} else {
			_npcFrame += _npcDirection;
			if (_npcFrame == 35 || _npcFrame == 45)
				_npcDirection = -_npcDirection;
		}
	} else if (_npcFrame >= 128) {
		if (_speechIndex >= 0 && _npcSpeaking)
			_npcFrame = 128;
		else
			_npcFrame = _npcFrame == 128 || _npcFrame == 153 ? 139 : _npcFrame + 1;
	}
}

void RunawayEngine::drawCove() {
	const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	const uint tick = _roomTime / 80;
	const bool operation = flag(kCoveVisits) == 1;
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const bool throwing = anim == 19 || anim == 17;
	const uint opening = flag(kCoveVisits) ? 0 : 39;
	drawGraphic(5, tick < opening ? tick : 39 + oscillatingFrame(tick - opening, 38));
	if (_animation == 7 || _animation == 17 || _animation == 21)
		drawGraphic(_animation, frame);
	else if ((anim == 7 && (frame == 12 || frame == 109)) || (anim == 21 && frame == 12))
		drawGraphic(anim, 12);
	else
		drawGraphic(operation ? 21 : 7, (operation ? 142 : 93) + (_npcSpeaking ? 0 : mouth));
	drawGraphic(3, oscillatingFrame(tick, 24));
	if (flag(kCoveVisits) >= 2)
		drawGraphic(15, flag(kGotProbes) || anim == 17 || (anim == 19 && frame >= 13) ? 2 : 1);
	if (throwing)
		drawGraphic(19, anim == 19 ? frame : MIN<uint>(40, 24 + frame));
	else if (_animation == 9 || _animation == 11)
		drawGraphic(_animation, frame);
	else if (operation)
		drawGraphic(11, _npcFrame);
	else if (_npcSpeaking && _speechIndex >= 0)
		drawGraphic(9, (_npcFrame == 71 ? 71 : 128) + mouth);
	else
		drawGraphic(9, _npcFrame);
	if (operation)
		drawGraphic(13, tick % 28);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
