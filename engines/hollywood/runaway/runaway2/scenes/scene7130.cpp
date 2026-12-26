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

const Room kScene7130 = {
	kEscape, 1024, 600, 8, {0, 0, 0, 0},
	nullptr, 0, nullptr, 0, nullptr, 0,
	nullptr, 0, nullptr
};

void RunawayEngine::enterEscape() {
	animate(6, 0, 106);
	animate(4, 1, 10);
	for (uint i = 0; i <= 8; i += 2) {
		effect(144);
		say(50, i);
		effect(143);
		if (i == 8)
			break;
		animate(4, 11, 22);
		animate(6, 118, i == 0 ? 122 : 121);
		effect(89);
		reply(50, i + 1, 18);
		effect(88);
		animate(4, 48, 57);
		animate(6, 120, 117);
	}
	animate(6, 121, 172);
	movie(55);
	goTo(2000);
}

void RunawayEngine::drawEscape() {
	uint brian = _animation == 6 ? _animationFrame : _overlayFrame;
	uint oConnor = _animation == 4 ? _animationFrame : _npcFrame;
	if (_animation == 6 && _animationLast == 172) {
		// The radio close-up recedes as Brian starts moving again.
		const uint elapsed = (brian - 121) * 60 + MAX<int32>(0, _lastTick - _animationTick);
		oConnor = elapsed < 15 * 40 ? 33 + elapsed / 40 : 0;
	} else if (_speechIndex >= 0) {
		const uint mouth = _audio.mouth(_system->getMillis() - _speechStart);
		if (_npcSpeaking)
			oConnor = 22 + mouth;
		else
			brian = 106 + mouth;
	}
	drawGraphic(6, brian);
	drawGraphic(4, oConnor);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
