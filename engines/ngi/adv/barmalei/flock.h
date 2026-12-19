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
#ifndef NGI_BARMALEI_FLOCK_H
#define NGI_BARMALEI_FLOCK_H

#include "common/array.h"
#include "common/rect.h"

#include "ngi/ngi.h"

namespace NGI {

namespace Barmalei {

class Core;

/** The birds of the library scene 429 that fly through a scene (402860..4030F0) */
class Flock {
public:
	explicit Flock(Core &game);
	virtual ~Flock();

	/** Flock_offsetAll (402860): the birds of the spawned list move by the difference */
	void offsetAll(int dx, int dy);
	/** Flock_spawn (4028B0): a bird for each point (at most five stand in the scene) */
	void spawn(int count, const Common::Point *points);
	/** Flock_spawnArea (402A70): up to 10 birds in the area; spread: inside it, else left of it */
	void spawnArea(int count, int left, int top, int right, int bottom, bool spread, int zLow, int zHigh);
	/** Flock_cursorHit (402D50): a CursorKind for the animation under the mouse */
	int cursorAt(int aniId) const;
	/** Flock_clear (402E60): the birds leave the scene */
	void clear();
	/** Flock_rebounce (402F20): a bird of the area turns at the edge; false when nothing was done */
	bool rebounce(const Message *message);
	/** Flock_goStatics (403030): a spawned bird joins the area flock */
	void goStatics(const Message *message);
	/** Flock_startQueue (4030F0): a spawned bird gets a queue of the library scene */
	void startQueue(const Message *message);

protected:
	/** Flock_spawn (4028B0): the field at +24 of a bird that takes off */
	virtual int birdDepth() const { return 0; }

private:
	/** Flock_moveCallback (402CD0) */
	static void moveCallback(int frame, Common::Point *point, int x, int y);
	AniObject *findBird(const Common::Array<AniObject *> &list, int id) const;

	Core &_game;

	/** flockSlots (4E7188): the birds that are taken; unk_4E7148 and unk_4E7168: the lists */
	bool _taken[10];
	Common::Array<AniObject *> _spawned;
	Common::Array<AniObject *> _area;
	/** dword_4E713C, 4E7144, 4E7138, 4E7140 */
	int _left = 0;
	int _top = 0;
	int _right = 0;
	int _bottom = 0;
	/** dword_4E71B0: rebounce is running */
	bool _busy = false;
};

} // End of namespace Barmalei

} // End of namespace NGI

#endif
