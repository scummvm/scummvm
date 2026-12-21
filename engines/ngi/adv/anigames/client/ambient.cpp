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


#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/anigames/client/ambient.h"

namespace NGI {

namespace AniGames {

void AmbientSounds::add(const Common::String &name) {
	if (_sounds.size() >= kMaxSounds)
		return;

	_sounds.push_back(Common::SharedPtr<ISound>(_server->loadWave(name, false)));
}

void AmbientSounds::setInterval(int minimum, int maximum) {
	_minimum = minimum;
	_maximum = maximum;
}

void AmbientSounds::pulse() {
	if (!_enabled || _countdown-- != 1)
		return;

	if (!_sounds.empty()) {
		ISound *sound = _sounds[Barmalei::randomNumber() % _sounds.size()].get();

		if (sound)
			sound->play(false);
	}

	// the original divides by the width of the interval: an empty one is a crash there
	const int width = _maximum - _minimum;

	_countdown = _minimum + (width > 0 ? Barmalei::randomNumber() % width : 0);
}

} // End of namespace AniGames

} // End of namespace NGI
