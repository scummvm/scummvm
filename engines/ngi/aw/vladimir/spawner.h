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

#ifndef NGI_VLADIMIR_SPAWNER_H
#define NGI_VLADIMIR_SPAWNER_H

#include "ngi/aw/lostpilots/classes.h"

namespace NGI {

namespace Vladimir {

extern const Lostpilots::ClassInfo kSpawnerClass;

// CSpawner (511760, 376 bytes): the hero source of a level
class CSpawner : public Lostpilots::CDxAnimatedObject {
public:
	int _spawnFlags = 0;		// +344: 1 place, 2 cursor id, 4 cursor, 8 respawn timer runs
	int _idSrcObject = 0;		// +348
	int _idSrcScene = 0;		// +352
	int _maxSpawns = 0;		// +356
	int _spawnsLeft = 0;		// +360
	int _heroFlags = 0;		// +364
	int _respawnTimer = 0;	// +368

	CSpawner();							// CSpawner_ctor (484C40)

	void spawn();							// CSpawner_spawn (484F80)
	void findOrAddSource(int atCursor);				// CSpawner_findOrAddSource (485070)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CSpawner_vf5 (484CB0)
	virtual int update(int ms);					// CSpawner_update (484E10)
	virtual int debugDraw(void *screen, Lostpilots::WinPoint *offset);	// CSpawner_vf9 (484E90)
	virtual int postLoad();						// CSpawner_postLoad (485180)
	virtual int draw(void *screen, const Lostpilots::WinPoint *offset);	// CSpawner_draw (484F60)
};

} // End of namespace Vladimir

} // End of namespace NGI

#endif
