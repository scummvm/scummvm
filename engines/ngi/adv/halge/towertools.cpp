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
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/halge/towertools.h"
#include "ngi/adv/halge/tools.h"

namespace NGI {

namespace Halge {

namespace {

enum {
	kStatusScene = 117,
	kCornerTop = 807,
	kCornerRight = 808,
	kCornerBottom = 806,
	kHelpButton = 909,
	kAnimalLeftSource = 1329,
	kAnimalLeftMovement = 1330,
	kAnimalRightSource = 1332,
	kAnimalRightMovement = 1333
};

// unk_4E66CE: the picture of every progress step
const int16 kProgressIds[ScreenFrame::kProgressPictures - 1] = {566, 1237, 1238, 1239, 1240, 949, 950, 952, 953, 954, 955, 956, 957};

PictureObject *copyPicture(Game &game, int id) {
	Scene *status = game.sceneById(kStatusScene);
	PictureObject *source = status ? status->pictureById(id, 0) : nullptr;

	// crash guard: the original copies the picture without a test
	if (!source)
		return nullptr;

	PictureObject *picture = new PictureObject(source);

	game._scene->addPicture(picture);

	return picture;
}

AniObject *copyAni(Game &game, int id, int x, int y, int movementId) {
	Scene *status = game.sceneById(kStatusScene);
	AniObject *source = status ? status->aniById(id, 0) : nullptr;

	// crash guard: the original copies the animation without a test
	if (!source)
		return nullptr;

	AniObject *ani = new AniObject(source);

	game._scene->addStaticAni(ani, true);
	Ani::setStaticsAt(ani, x, y, movementId, 0);

	return ani;
}

int phaseCount(AniObject *ani, int movementId) {
	Movement *movement = ani ? ani->getMovement(movementId) : nullptr;

	if (!movement)
		return 1;

	return (movement->_currMovement ? movement->_currMovement->_phases.size() : movement->_phases.size()) + 1;
}

}

MusicShuffler::MusicShuffler(Game &game) : _game(game) {
}

// MusicShuffler_setTable (431CA0)
void MusicShuffler::setTable(const uint16 *ids, uint count) {
	_table.clear();

	for (uint i = 0; i < count; i++)
		_table.push_back(ids[i]);

	_ticks = 0;
}

// MusicShuffler_enable (431D00)
void MusicShuffler::enable(bool on, int delay) {
	_enabled = on;

	if (on)
		return;

	if (_game._scene && !_game._sound._lists.empty() && _last < _table.size()) {
		Sound *sound = _game._sound._lists.back()->byId(_table[_last]);

		if (sound)
			sound->release();
	}

	_delay = delay;
}

// MusicShuffler_tick (431D60)
void MusicShuffler::tick() {
	if (_delay) {
		_delay--;

		if (!_delay)
			_enabled = true;
	}

	if (!_enabled)
		return;

	_ticks++;

	if (_ticks >= _least) {
		if (_ticks > _most || !(randomNumber() % _odds)) {
			playRandom();
			_ticks = 0;
		}
	}
}

// MusicShuffler_playRandom (431DD0)
void MusicShuffler::playRandom() {
	// crash guard: the original divides by the size of the table
	if (!_table.size())
		return;

	uint index;

	do {
		index = randomNumber() % _table.size();
	} while (index == _last);

	Message message(0, _table[index], 0, 0, 0, 1, 0, 0, 0);

	Game::globalHandler(_game, &message);
	_last = index;
}

ScreenFrame::ScreenFrame(Game &game) : _game(game) {
}

// ScreenFrame_init (432300)
void ScreenFrame::init(bool create) {
	_locked = false;
	_created = false;
	_top = _bottom = _left = _right = 0;
	_cornerTop = _cornerRight = _cornerBottom = nullptr;
	_animalLeft = _animalRight = nullptr;
	_blinkLeft = _blinkRight = 0;
	_helpButton = nullptr;

	for (int i = 0; i < kProgressPictures; i++)
		_progress[i] = nullptr;

	if (create) {
		_animalLeft = copyAni(_game, kAnimalLeftSource, 38, 130, kAnimalLeftMovement);
		_animalRight = copyAni(_game, kAnimalRightSource, 748, 99, kAnimalRightMovement);
		_cornerTop = copyPicture(_game, kCornerTop);
		_cornerRight = copyPicture(_game, kCornerRight);
		_cornerBottom = copyPicture(_game, kCornerBottom);

		for (int i = 0; i < kProgressPictures - 1; i++) {
			PictureObject *picture = copyPicture(_game, kProgressIds[i]);

			_progress[i + 1] = picture;

			if (picture)
				picture->setPos(-1000, -1000);
		}

		_helpButton = copyPicture(_game, kHelpButton);
		_created = true;
	}

	place(g_ngi->_sceneRect.left, g_ngi->_sceneRect.top);
}

// ScreenFrame_setMargins (432650)
void ScreenFrame::setMargins(int top, int bottom, int left, int right) {
	_top = top;
	_bottom = bottom;
	_left = left;
	_right = right;
}

// ScreenFrame_place (432670)
void ScreenFrame::place(int x, int y) {
	if (!_created)
		return;

	if (_blinkLeft)
		_blinkLeft--;

	if (!_blinkLeft && !(randomNumber() % 30)) {
		if (_animalLeft)
			Ani::startAnim(_animalLeft, kAnimalLeftMovement, 0);

		_blinkLeft = phaseCount(_animalLeft, kAnimalLeftMovement);
	}

	if (_blinkRight)
		_blinkRight--;

	if (!_blinkRight && !(randomNumber() % 36)) {
		if (_animalRight)
			Ani::startAnim(_animalRight, kAnimalRightMovement, 0);

		_blinkRight = phaseCount(_animalRight, kAnimalRightMovement);
	}

	// crash guard: the original sets the pictures without a test
	if (_cornerTop) {
		_cornerTop->setPos(x, y);
		_cornerTop->_z = 3;
	}

	if (_cornerRight) {
		_cornerRight->setPos(x + 660, y);
		_cornerRight->_z = 3;
	}

	if (_cornerBottom) {
		_cornerBottom->setPos(x, y + 484);
		_cornerBottom->_z = 3;
	}

	if (_animalLeft) {
		_animalLeft->setPos(x + 38, y + 130);
		_animalLeft->_z = 3;
	}

	if (_animalRight) {
		_animalRight->setPos(x + 748, y + 99);
		_animalRight->_z = 3;
	}

	if (_game._progress >= 0 && _game._progress < kProgressPictures && _progress[_game._progress]) {
		_progress[_game._progress]->setPos(x + 684, y + 484);
		_progress[_game._progress]->_z = 0;
	}

	if (_helpButton) {
		_helpButton->setPos(x + 14, y + 500);
		_helpButton->_z = 0;
	}
}

// ScreenFrame_scrollUpdate (431F40)
void ScreenFrame::scrollUpdate(int dx, int dy) {
	if (_locked) {
		place(0, 0);

		return;
	}

	Scene *scene = _game._scene;
	Common::Rect &view = g_ngi->_sceneRect;
	const int step = _game._scrollStep;
	const int fullWidth = backgroundSize(scene).x;
	const int fullHeight = backgroundSize(scene).y;
	// crash guard: the original reads the hero without a test
	const int heroX = _game._hero ? MAX(_game._hero->pivotX(), 0) : 0;
	const int heroY = _game._hero ? MAX(_game._hero->pivotY(), 0) : 0;
	int stateY;

	scene->_x = 0;
	scene->_y = 0;

	if (!dx && !dy) {
		const int right = view.right;
		bool toRight = false;

		if (heroX > right - _right && right < fullWidth - step) {
			scene->_x = step;
			_stateX = 2;
			toRight = true;
		}

		int state = _stateX;

		if (!toRight && state == 2) {
			scene->_x = step;

			if (heroX < view.left + _left + 2 * step && view.left > 0) {
				_stateX = 0;
				state = 0;
			}
		}

		if (heroX >= view.left + _left || view.left <= step) {
			if (state == 1) {
				scene->_x = -step;

				if (heroX > right - 2 * step - _right && view.right < fullWidth)
					_stateX = 0;
			}
		} else {
			_stateX = 1;
			scene->_x = -step;
		}

		const int bottom = view.bottom;

		if (heroY > bottom - _bottom && view.bottom < fullHeight - step) {
			stateY = 3;
			scene->_y = step;
			_stateY = 3;
		} else {
			stateY = _stateY;

			if (_stateY == 3) {
				scene->_y = step;

				if (heroY < view.top + _top + 2 * step && view.top > 0) {
					stateY = 0;
					_stateY = 0;
				}
			}
		}

		if (heroY >= view.top + _top || view.top <= step) {
			if (stateY == 4) {
				scene->_y = -step;

				if (heroY > bottom - 2 * step - _bottom && view.bottom < fullHeight) {
					stateY = 0;
					_stateY = 0;
				}
			}
		} else {
			stateY = 4;
			scene->_y = -step;
			_stateY = 4;
		}

		if (!_stateX)
			scene->_x = 0;

		if (!stateY)
			scene->_y = 0;
	} else {
		stateY = _stateY;
		scene->_x = dx;
		scene->_y = dy;
	}

	int moveY = 0;
	int moveX = 0;

	if (_stateX) {
		const int sx = static_cast<int>(scene->_x);

		if (sx > 0)
			moveX = step;

		if (sx < 0)
			moveX = -step;
	}

	if (stateY) {
		const int sy = static_cast<int>(scene->_y);

		if (sy > 0)
			moveY = step;

		if (sy < 0)
			moveY = -step;
	}

	if (moveX + view.right > fullWidth)
		moveX = fullWidth - view.right - 1;

	if (view.left + moveX < 0)
		moveX = -view.left;

	if (moveY + view.bottom > fullHeight)
		moveY = fullHeight - view.bottom - 1;

	if (view.top + moveY < 0)
		moveY = -view.top;

	if (_game._stage < 50 || _game._stage > 53) {
		moveY = 0;
		scene->_y = 0;
	}

	place(moveX + view.left, moveY + view.top);
}

// ScreenFrame_removePictures (432820)
void ScreenFrame::removePictures() {
	// crash guard: the original removes the pictures without a test
	if (_game._scene) {
		PictureObject *pictures[] = {_cornerTop, _cornerRight, _cornerBottom, _helpButton};

		for (uint i = 0; i < ARRAYSIZE(pictures); i++) {
			if (pictures[i])
				_game._scene->removePicture(pictures[i]);
		}

		for (int i = 0; i < kProgressPictures; i++) {
			if (_progress[i])
				_game._scene->removePicture(_progress[i]);
		}
	}

	_created = false;
}

// ScreenFrame_removeAnis (432890)
void ScreenFrame::removeAnis() {
	AniObject *anis[] = {_animalLeft, _animalRight};

	for (uint i = 0; i < ARRAYSIZE(anis); i++) {
		AniObject *ani = anis[i];

		if (!ani)
			continue;

		Ani::hide(ani);
		Ani::stopAnim(ani);
		Ani::gotoMovementEnd(ani);

		if (_game._scene)
			_game._scene->removeAni(ani);

		// the original does not free the animation
		Ani::reset(ani);
	}

	_animalLeft = nullptr;
	_animalRight = nullptr;
}

} // End of namespace Halge

} // End of namespace NGI
