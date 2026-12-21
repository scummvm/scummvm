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



#include "ngi/ngi.h"
#include "ngi/statics.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/anigames/client/animal.h"
#include "ngi/adv/anigames/client/automove.h"
#include "ngi/adv/anigames/client/gamesystem.h"
#include "ngi/adv/anigames/client/tables.h"

namespace NGI {

namespace AniGames {

namespace {

// the point the row is compared with (dword_10097EE0, dword_10097EE4)
const int kNoPoint = -10000;

// the animals are copied from the scene 77
const uint16 kAnimalsScene = 77;

} // End of anonymous namespace

Animal::Animal(GameSystem *system) : _system(system) {
}

// Animal_dtor (1000BB30)
Animal::~Animal() {
	if (_ani) {
		_system->removeAni(_ani);
		delete _ani;
	}
}

// Animal_generate (1000BBB0)
void Animal::generate(int aniId, uint16 sceneId) {
	if (_status != kNone)
		error("Animal is active");

	_ani = new AniObject(_system->aniObject(aniId, kAnimalsScene));
	_system->addAni(_ani);

	int count = 0;

	for (int i = 0; i < kAnimalRowCount; i++) {
		if (kAnimalRows[i]._scene == sceneId && kAnimalRows[i]._ani == aniId)
			count++;
	}

	if (!count)
		error("No scripts availible fo this animal");

	int pick = Barmalei::randomNumber() % count;

	for (int i = 0; i < kAnimalRowCount; i++) {
		if (kAnimalRows[i]._scene != sceneId || kAnimalRows[i]._ani != aniId)
			continue;

		if (pick-- == 0) {
			_row = i;
			break;
		}
	}

	_status = kGenerated;
}

void Animal::play(uint16 move, int frames) {
	Barmalei::Ani::stopAnim(_ani);
	Barmalei::Ani::gotoMovementEnd(_ani);
	Barmalei::Ani::startAnim(_ani, move, 0);
	_counter = movementFrames(_ani, move) - frames;
}

// Animal_start (1000BD40)
void Animal::start() {
	if (_status != kGenerated)
		error("Animal is not in GENERATED status");

	const AnimalRow &row = kAnimalRows[_row];
	static const Status statuses[3] = { kMove1, kMove2, kMove3 };
	static const int frames[3] = { 1, 2, 1 };

	for (int i = 0; i < 3 && _status == kGenerated; i++) {
		const uint16 move = row._move[i];

		if (!move)
			continue;

		_status = statuses[i];

		if (row._startX != kNoPoint || row._startY != kNoPoint) {
			Barmalei::Ani::setStaticsAt(_ani, row._startX, row._startY, move, 0);
			_ani->_z = row._z;
		}

		play(move, frames[i]);
	}

	if (_status == kGenerated)
		error("Change status not detected");
}

// Animal_pulse (1000C030)
void Animal::pulse() {
	const AnimalRow &row = kAnimalRows[_row];
	const int x = _ani->pivotX();

	if (row._endX >= row._startX ? x > row._endX : x < row._endX)
		_status = kGone;

	if (_counter)
		_counter--;

	if (!_counter) {
		uint16 move = 0;

		if (_status == kMove1) {
			if (Barmalei::randomNumber() % 5 == 0) {
				_status = kMove2;
				move = row._move[1];
			}
		} else if (_status == kMove2 || _status == kMove3) {
			_status = kMove3;
			move = row._move[2];
		}

		// the table has the second and third move of every row that is started by the first
		if (move)
			play(move, 1);
	}

	if (_status == kGone) {
		Barmalei::Ani::stopAnim(_ani);
		Barmalei::Ani::hide(_ani);
	}
}

} // End of namespace AniGames

} // End of namespace NGI
