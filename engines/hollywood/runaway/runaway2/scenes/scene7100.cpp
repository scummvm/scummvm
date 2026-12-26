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

const Room kScene7100 = {
	kArrival, 1024, 600, 16, {0, 0, 0, 0},
	nullptr, 0, nullptr, 0, nullptr, 0,
	nullptr, 0, nullptr
};

const Room kScene7110 = {
	kMonitor, 1224, 600, 14, {100, 0, 100, 0},
	nullptr, 0, nullptr, 0, nullptr, 0,
	nullptr, 0, nullptr
};

void RunawayEngine::enterArrival() {
	// Match the colonel's turn to the last frame of the opening close-up.
	_npcHold = 15 + randomVariant(10);
	movie(370);
	animate(5, _npcHold / 2, 20);
	reply(0, 2, 36);
	say(0, 3);
	reply(0, 4, 36);
	animate(5, 19, 0);
	reply(0, 5, 36);
	animate(5, 1, 20, true);
	say(0, 10);
	reply(0, 11, 36);
	movie(371);
	say(0, 13);
	animate(5, 19, 0);
	delay(2000);
	reply(0, 14, 36);
	animate(5, 1, 20);
	reply(0, 15, 36);
	reply(0, 20, 37);
	reply(0, 21, 36);
	delay(1000);
	reply(0, 22, 36);
	animate(5, 19, 0, true);
	say(0, 23);
	animate(10, 11, 24);
	reply(0, 24, 36);
	say(0, 25);
	animate(5, 1, 20);
	delay(3000);
	reply(0, 30, 36);
	say(0, 31);
	movie(372);
	animate(5, 0, 0);
	say(0, 35);
	delay(4000);
	animate(5, 1, 20);
	reply(0, 40, 36);
	say(0, 41);
	movie(373);
	animate(12, 0, 65);
	animate(12, 66, 152, true);
	reply(0, 44, 41);
	reply(0, 45, 36);
	movie(374);
	if (_restoredContent) {
		animate(5, 30, 67, true);
		say(0, 51);
		reply(0, 52, 41);
	}
	movie(375);
	goTo(7020);
}

void RunawayEngine::drawArrival() {
	const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	drawGraphic(8, _roomTime / 80);
	drawGraphic(7);
	// Brian and Chapman are behind the desk. Kordsmeier is in front of it.
	if (_animation == 12 || _overlayFrame == 152)
		drawGraphic(12, _animation == 12 ? _animationFrame : 152);
	else if (_animation == 10)
		drawGraphic(10, _animationFrame);
	else {
		drawGraphic(10, _overlayFrame + (_npcSpeaking ? 0 : mouth));
		if (_npcBlink)
			drawGraphic(10, _overlayFrame + 9);
	}
	drawGraphic(4);
	if (_animation == 5)
		drawGraphic(5, _animationFrame);
	else
		drawGraphic(5, _npcFrame + (_npcFrame == 20 && _npcSpeaking && _speechColor == 36 ? mouth : 0));
}

void RunawayEngine::enterMonitor() {
	setPosition(612, 400, 1);
	animate(10, 46, 73);
	reply(0, 0, 42);
	reply(0, 1, 24);
	reply(0, 2, 42);
	animate(10, 84, 184, true);
	reply(0, 8, 22);
	reply(0, 4, 24);
	animate(10, 185, 196);
	reply(0, 5, 42);
	animate(10, 172, 184);
	reply(0, 6, 24);
	animate(10, 185, 196);
	reply(0, 7, 42);
	animate(10, 207, 228);
	goTo(7024);
}

void RunawayEngine::advanceMonitor() {
	// The monitor shows one of four sequences, each returning to frame 1.
	if (!_npcFrame) {
		static const byte starts[] = {1, 64, 89, 141, 141, 141};
		_npcFrame = starts[randomVariant(ARRAYSIZE(starts))];
	} else if (_npcFrame == 62 || _npcFrame == 88 || _npcFrame == 140 || _npcFrame == 165) {
		_npcFrame = 0;
	} else {
		++_npcFrame;
	}
	if ((_npcFrame == 6 || _npcFrame == 19 || _npcFrame == 58 || _npcFrame == 110) &&
			_backgroundLine < 0 && _speechIndex < 0 && !randomVariant(2)) {
		// The monitor shows Aolani. The script requests her remarks in this
		// room, but the French release only has them in the beach bar.
		const uint line = 9120 + 10 * randomVariant(7);
		const bool useBar = _restoredContent && _audio.findLine(71100000 + line) < 0;
		startBackgroundDialogue((useBar ? 30300000 : 71100000) + line, 1);
	}
	_npcBlink = !_animation && _heldFrame == 73 && !_npcBlink && !randomVariant(15);
}

void RunawayEngine::drawMonitor() {
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const uint mouth = _speechIndex >= 0 && !_animation ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	drawGraphic(6, _roomTime / 60);
	drawGraphic(8, _npcFrame ? _npcFrame : 1);
	drawGraphic(4, _roomTime / 40);
	drawGraphic(10, frame + (_speechColor == 24 && frame != 184 ? mouth : 0));
	if (_npcBlink && frame == 73)
		drawGraphic(10, 82);
	drawGraphic(12, frame + (_speechColor == 42 ? mouth : 0));
}

} // End of namespace Runaway2
} // End of namespace Hollywood
