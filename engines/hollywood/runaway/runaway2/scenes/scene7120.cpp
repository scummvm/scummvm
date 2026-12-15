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
		movie(44);
		reply(90, 2);
		animate(9, 71, 82);
		say(80, 3);
		reply(90, 3);
		reply(90, 4);
		say(80, 4);
		animate(9, 83, 128);
		for (uint i = 5; i <= 8; ++i) {
			reply(90, i);
			say(80, i);
		}
		break;
	case 1:
		effect(101);
		for (uint i = 10; i <= 12; ++i) {
			say(80, i);
			reply(90, i);
		}
		animate(11, 4, 45);
		changeFlag(kCoveVisits, 2);
		goTo(7062);
		return;
	default:
		if (flag(kCoveQuestion)) {
			reply(90, 13 + 2 * flag(kCoveQuestion));
			reply(90, 14 + 2 * flag(kCoveQuestion));
			for (uint i = 25; i <= 26; ++i) {
				say(80, i);
				reply(90, i);
			}
			setFlag(kCoveQuestion, 0);
		} else {
			say(80, 4);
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
	case 41: case 50: case 53:
		reply(90, topic.question + 1);
		reply(90, topic.question + 2);
		setFlag(kCoveQuestion, topic.question == 41 ? 1 : topic.question == 50 ? 2 : 3);
		break;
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
		animate(19, 0, 40);
		changeFlag(kGotProbes);
		break;
	default:
		break;
	}
	if (topic.next == 255) {
		changeFlag(kCoveVisits, flag(kCoveVisits) ? 3 : 1);
		goTo(7062);
	} else {
		_page = topic.next;
		converse(255);
	}
}

void RunawayEngine::drawCove() {
	const bool speaking = _speechIndex >= 0;
	const uint mouth = speaking ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	const bool operation = flag(kCoveVisits) == 1;
	drawGraphic(5, flag(kCoveVisits) ? 39 : _roomTime / 60);
	drawGraphic(operation ? 21 : 7, (operation ? 142 : 93) + (_npcSpeaking ? 0 : mouth));
	drawGraphic(3);
	if (flag(kCoveVisits) >= 2)
		drawGraphic(15, flag(kGotProbes) ? 2 : 1);
	if (_animation)
		drawGraphic(_animation, _animationFrame);
	else if (operation)
		drawGraphic(11, 4);
	else
		drawGraphic(9, (flag(kCoveVisits) || _dialogue || _heldAnimation ? 128 : 71) + (_npcSpeaking ? mouth : 0));
	drawGraphic(13, operation ? 0 : 28);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
