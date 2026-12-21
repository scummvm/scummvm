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



#ifndef NGI_ANIGAMES_CLIENT_ACTIVEZONE_H
#define NGI_ANIGAMES_CLIENT_ACTIVEZONE_H

#include "common/array.h"

#include "ngi/ngi.h"

namespace NGI {

class AniObject;
class PictureObject;

namespace AniGames {

class GameSystem;

/** ZoneObject (0x30 bytes, ctor 10011640): an animal of the panorama that crosses its zone */
class ZoneObject {
public:
	explicit ZoneObject(GameSystem *system);
	/** ZoneObject_dtor (10011660) */
	~ZoneObject();

	/** ZoneObject_bind (100116B0): the copy of the animal joins the panorama, hidden */
	void bind(int aniId, uint16 move, float scale, int weight, int x1, int y1, int x2, int y2, int speed, uint16 sceneId);
	/** ZoneObject_unbind (10011870) */
	void unbind();
	/** ZoneObject_start (10011940): false while the animal is shown */
	bool start();
	/** ZoneObject_checkFinish (10011B40): the animal left the zone, it is hidden again */
	bool checkFinish();
	/** The animal and its end point move by the offset */
	void shift(int dx);

	AniObject *ani() const { return _ani; }
	int weight() const { return _weight; }

private:
	GameSystem *_system;
	AniObject *_ani = nullptr;
	uint16 _move = 0;
	int _weight = 0;
	bool _bound = false;
	int _x1 = 0;
	int _y1 = 0;
	int _x2 = 0;
	int _y2 = 0;
	int _speed = 0;
	int _endX = 0;
	float _scale = 1.0f;
};

/** ActiveZone (0x664 bytes, ctor 10010600): a stretch of the panorama that animals cross */
class ActiveZone {
public:
	enum {
		kMaxObjects = 100
	};

	ActiveZone(GameSystem *system, int x1, int y1, int x2, int y2, float scale, int chance, int speed);
	/** ActiveZone_dtor (100106C0) */
	~ActiveZone();

	/** ActiveZone_addObject (10010760) */
	void addObject(int aniId, uint16 move, int weight, uint16 sceneId);
	/** ActiveZone_pulse (10010900): an animal starts by the chance, a shown one is watched */
	void pulse();
	/** ActiveZone_checkPress (10010880): the shown animal is within 50 of the point */
	bool checkPress(int x, int y) const;
	/** ActiveZone_freeObjects (10010A60) */
	void freeObjects();
	/** The animals and their end points move by the offset */
	void shift(int dx);

	/** The shown animal, null for none */
	ZoneObject *active() const { return _active ? _objects[_active - 1] : nullptr; }
	uint objectCount() const { return _objects.size(); }
	ZoneObject *object(uint index) const { return _objects[index]; }

	/** dword_1009915C, dword_10099160: one animal in all zones, the original never switches it on */
	static void enableLock(bool enabled);

private:
	GameSystem *_system;
	Common::Array<ZoneObject *> _objects;
	/** The index of the shown animal plus one */
	uint _active = 0;
	int _x1;
	int _y1;
	int _x2;
	int _y2;
	float _scale;
	int _chance;
	int _speed;

	static bool _lockEnabled;
	static bool _lockActive;
};

/** Pointer (0x24 bytes, ctor 10010AD0): the animation of the lens that follows the cursor */
class Pointer {
public:
	explicit Pointer(GameSystem *system);

	/** Pointer_attach (10010B90) */
	void attach(AniObject *ani, uint16 move, int x, int y, PictureObject *picture);
	/** Pointer_detach (10010E30) */
	void detach();
	/** Pointer_keepPoint (10010C80): the lens stands at the point, its phase follows the height */
	void keepPoint(int x, int y);
	/** The middle of the picture */
	Common::Point center() const;

	bool isAttached() const { return _attached; }

private:
	GameSystem *_system;
	AniObject *_ani = nullptr;
	bool _attached = false;
	int _x = -10000;
	int _y = -10000;
	uint16 _move = 0;
	PictureObject *_picture = nullptr;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
