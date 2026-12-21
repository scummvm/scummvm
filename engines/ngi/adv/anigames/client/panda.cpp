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
#include "ngi/gfx.h"
#include "ngi/statics.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/anigames/client/gamesystem.h"
#include "ngi/adv/anigames/client/panda.h"

namespace NGI {

namespace AniGames {

namespace {

// the moves of the panda (word_1007F030): the movement it follows, its own
const uint16 kMoves[][2] = {
	{ 351, 554 }, { 351, 555 }, { 351, 556 }, { 554, 351 }, { 554, 554 }, { 554, 555 }, { 554, 556 },
	{ 555, 351 }, { 555, 554 }, { 555, 555 }, { 555, 556 }, { 556, 578 }, { 556, 581 }, { 578, 578 },
	{ 578, 581 }, { 581, 351 }, { 581, 554 }, { 581, 555 }, { 581, 556 }
};

// dword_10097E30, dword_10097E34: the place that is out of the screen
const int kHidden = -10000;
// dword_10097E40: the place of the panda, dword_10097E38: the corner of its picture
const int kPositionX = 900;
const int kPositionY = 591;
const int kCornerX = 97;
const int kCornerY = 112;

// the movement that shows the panda and the one that lets it wave (the arguments of Panda_update)
const int kShowMovement = 351;
const int kByeStatics = 352;

// the view at the last update (xmmword_10097E1C): it is a static of the function
Common::Rect lastView;

} // End of anonymous namespace

// Panda_ctor (100090E0)
Panda::Panda(GameSystem *system) : _system(system) {
}

// Panda_create (10009130)
void Panda::create(uint show, uint start, uint bye) {
	_show = show;
	_start = start;
	_bye = bye;

	_picture = new PictureObject(_system->pictureObject(588, 77));
	_picture->setPos(kHidden, kHidden);
	_system->addPicture(_picture);

	AniObject *ani = new AniObject(_system->aniObject(157, 77));

	_system->addAni(ani);

	_auto.reset(new AutoObject(ani));

	for (uint i = 0; i < ARRAYSIZE(kMoves); i++)
		_auto->add(new AutoMove(ani, kMoves[i][0], kMoves[i][1], 1, 6, 1));

	ani->_z = 10;
	ani->setPos(kPositionX, kPositionY);
	Barmalei::Ani::hide(ani);
	_picture->_z = 20;
}

// Panda_update (10009390)
void Panda::update(uint frame) {
	const Common::Rect view = _system->sceneRect();
	AniObject *ani = _auto->ani();

	if (frame == _show) {
		Barmalei::Ani::setStaticsAt(ani, kPositionX + view.left, kPositionY + view.top, kShowMovement, 0);
		_system->core()->drawPicture(_picture, view.left + kPositionX - kCornerX, view.top + kPositionY - kCornerY);
		_picture->setPos(view.left + kPositionX - kCornerX, view.top + kPositionY - kCornerY);
	}

	if (frame == _start)
		_auto->start(_auto->first());

	if (frame == _bye)
		Barmalei::Ani::moveToStaticOrIdle(ani, kByeStatics);

	if (_show < frame) {
		_picture->setPos(view.left + kPositionX - kCornerX, view.top + kPositionY - kCornerY);

		if (view.left > lastView.left)
			ani->setPos(ani->pivotX() + view.left - lastView.left, ani->pivotY());
	}

	if (_start < frame && _bye > frame)
		_auto->pulse();

	lastView = view;
}

// Panda_release (10009630)
void Panda::release() {
	// the original reads through a null pointer for a panda that was not created
	if (!_auto)
		return;

	_system->removeAni(_auto->ani());
	_system->removePicture(_picture);
	_picture = nullptr;
	_auto.reset();
}

} // End of namespace AniGames

} // End of namespace NGI
