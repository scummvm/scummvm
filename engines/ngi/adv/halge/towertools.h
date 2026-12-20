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

#ifndef NGI_HALGE_TOWERTOOLS_H
#define NGI_HALGE_TOWERTOOLS_H

#include "common/array.h"

#include "ngi/adv/halge/game.h"

namespace NGI {

namespace Halge {

/** The random music of a scene (MusicShuffler, ctor 431C60): a sound of the table now and then */
class MusicShuffler {
public:
	explicit MusicShuffler(Game &game);

	/** MusicShuffler_setTable (431CA0) */
	void setTable(const uint16 *ids, uint count);
	/** MusicShuffler_enable (431D00): off stops the sound that plays and waits delay ticks to go on */
	void enable(bool on, int delay);
	/** MusicShuffler_tick (431D60) */
	void tick();
	/** MusicShuffler_playRandom (431DD0): a sound other than the last one */
	void playRandom();

private:
	Game &_game;
	bool _enabled = false;
	Common::Array<uint16> _table;
	/** this[3], this[4], this[5]: the odds, the least and the most ticks between two sounds */
	uint _odds = 96;
	uint _least = 60;
	uint _most = 144;
	uint _ticks = 0;
	uint _last = 0;
	uint _delay = 0;
};

/** The frame of a tower scene (ScreenFrame, ctor 432300): corners, two animals, the progress */
class ScreenFrame {
public:
	enum {
		kProgressPictures = 14
	};

	explicit ScreenFrame(Game &game);

	/** ScreenFrame_init (432300): the pictures and the animations are copies from the status scene */
	void init(bool create);
	/** ScreenFrame_setMargins (432650): where the hero makes the view scroll */
	void setMargins(int top, int bottom, int left, int right);
	/** ScreenFrame_setLocked (432810): the view is not scrolled by the hero */
	void setLocked(bool locked) { _locked = locked; }
	/** ScreenFrame_scrollUpdate (431F40): the view follows the hero, or goes by dx, dy */
	void scrollUpdate(int dx, int dy);
	/** ScreenFrame_place (432670): the frame is at the view; the animals blink now and then */
	void place(int x, int y);
	/** ScreenFrame_removePictures (432820), ScreenFrame_removeAnis (432890) */
	void removePictures();
	void removeAnis();

private:
	Game &_game;
	bool _locked = false;
	bool _created = false;
	int _top = 0;
	int _bottom = 0;
	int _left = 0;
	int _right = 0;
	PictureObject *_cornerTop = nullptr;
	PictureObject *_cornerRight = nullptr;
	PictureObject *_cornerBottom = nullptr;
	AniObject *_animalLeft = nullptr;
	AniObject *_animalRight = nullptr;
	int _blinkLeft = 0;
	int _blinkRight = 0;
	PictureObject *_progress[kProgressPictures] = {nullptr};
	PictureObject *_helpButton = nullptr;
	/** gameGlobals[6868], gameGlobals[6872]: 0 stands, 1 left, 2 right; 3 down, 4 up */
	int _stateX = 0;
	int _stateY = 0;
};

} // End of namespace Halge

} // End of namespace NGI

#endif
