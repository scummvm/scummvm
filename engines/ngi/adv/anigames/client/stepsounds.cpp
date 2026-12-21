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

#include "ngi/adv/anigames/client/stepsounds.h"

namespace NGI {

namespace AniGames {

namespace {

enum {
	kStep1,
	kStep2,
	kJump1,
	kJump2,
	kLeos1,
	kLeos2,
	kLeos3,
	kLeos4,
	kLeos5
};

const char *const kNames[StepSounds::kCount] = {
	"In_step1.wav", "In_step2.wav", "In_jump1.wav", "In_jump2.wav", "In_leos1.wav", "In_leos2.wav", "In_leos3.wav", "In_leos4.wav", "In_leos5.wav"
};

} // End of anonymous namespace

StepSounds::StepSounds(IGameServer *server) : _loaded(true) {
	for (int i = 0; i < kCount; i++)
		_sounds[i].reset(server->loadWave(kNames[i], false));
}

ISound *StepSounds::byMessage(int id) const {
	if (!_loaded)
		return nullptr;

	switch (id) {
	case 557:
		return _sounds[kStep2].get();

	case 558:
		return _sounds[kStep1].get();

	case 559:
		return _sounds[kJump1].get();

	case 560:
		return _sounds[kJump2].get();

	case 590:
		return _sounds[kLeos3].get();

	case 591:
		return _sounds[kLeos1].get();

	case 592:
		return _sounds[kLeos5].get();

	case 593:
		return _sounds[kLeos4].get();

	case 594:
		return _sounds[kLeos2].get();

	default:
		return nullptr;
	}
}

} // End of namespace AniGames

} // End of namespace NGI
