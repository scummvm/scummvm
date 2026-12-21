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



#ifndef NGI_ANIGAMES_CLIENT_ANIMAL_H
#define NGI_ANIGAMES_CLIENT_ANIMAL_H

#include "ngi/ngi.h"

namespace NGI {

class AniObject;

namespace AniGames {

class GameSystem;

/** Animal (0x10 bytes, ctor 1000BAE0): an animal of a zone scene, it plays the moves of a row */
class Animal {
public:
	enum Status {
		kNone = 0,
		kGenerated = 1,
		kMove1 = 2,
		kMove2 = 3,
		kMove3 = 4,
		kGone = 8
	};

	explicit Animal(GameSystem *system);
	/** Animal_dtor (1000BB30) */
	~Animal();

	/** Animal_generate (1000BBB0): the copy of the animal joins the scene, a table row is picked */
	void generate(int aniId, uint16 sceneId);
	/** Animal_start (1000BD40): the first move of the row */
	void start();
	/** Animal_pulse (1000C030) */
	void pulse();

	AniObject *ani() const { return _ani; }
	Status status() const { return _status; }
	/** The row of the animal table */
	int row() const { return _row; }

private:
	/** The move of the row starts at its place */
	void play(uint16 move, int frames);

	GameSystem *_system;
	/** The row of the table */
	int _row = 0;
	uint _counter = 0;
	AniObject *_ani = nullptr;
	Status _status = kNone;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
