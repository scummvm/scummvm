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

#include "common/system.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

bool RunawayEngine::repeatedHint(byte step, Flag topic) {
	byte &last = _state.flags[topic];
	const bool repeat = last == step;
	last = step;
	return repeat;
}

// The topics remember their own progress but share the picture toggle.
bool RunawayEngine::alternateHint(byte step, Flag topic) {
	byte &image = _state.flags[kHintImage];
	image = repeatedHint(step, topic) && !image;
	return image;
}

int RunawayEngine::repeatImage(byte step, int first, int second, Flag topic) {
	const bool repeat = _state.flags[topic] == step;
	const int frame = alternateHint(step, topic) ? first : second;
	return repeat ? frame : -1;
}

void RunawayEngine::giveHint(const Hint &hint) {
	_hintImage = hint.image;
	// The picture appears on the third whole-second tick after the line starts.
	_hintStart = _system->getMillis();
	_hintStart -= _hintStart % 1000;
	speak(hint.line, true);
	if (hint.followUp)
		speak(hint.followUp, true);
	if (_hintShown) {
		// Hold short illustrations unless the player skipped the line.
		if (_system->getMillis() - _speechStart >= _audio.lineDuration()) {
			while (running() && _system->getMillis() - _hintStart < kHintDelay + 3000 && !poll(false))
				tick();
		}
		if (running() && !loadBackground(kScene8010, 0))
			fail("Cannot return to the Runaway 3 hint menu");
		_hintShown = false;
	}
	_hintImage = -1;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
