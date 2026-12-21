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

#ifndef NGI_FLOATERS_H
#define NGI_FLOATERS_H

#include "common/array.h"
#include "common/ptr.h"

#include "ngi/region.h"

namespace NGI {

class AniObject;
class Scene;
class ReactPolygonal;
class XmlNode;

namespace Fullpipe {


struct FloaterArray1 {
	float x;
	float y;

	FloaterArray1() { x = 0; y = 0; }
};

struct GutlFly {
	AniObject *ani;
	float targetX;
	float targetY;
	float x;
	float y;
	float exitX;
	float exitY;
	int val8;
	double speed;
	double maxSpeed;
	int idleTicks; // Windows: ticks, Android: milliseconds
	int countdown;
	int soundPlayed;
	int flags;

	GutlFly() : ani(nullptr), targetX(0), targetY(0), x(0), y(0), exitX(0), exitY(0), val8(0),
		speed(0.0), maxSpeed(0.0), idleTicks(0), countdown(0), soundPlayed(0), flags(0) {}
};

class FlyPack {
public:
	Common::ScopedPtr<ReactPolygonal> _idleRegion; // Windows
	Common::ScopedPtr<Region> _region; // CFlyPack +4
	Common::Array<FloaterArray1> _idlePoints;
	Common::Array<GutlFly> _flies;
	uint16 _flyCounter = 0; // Android: copy id of the next fly
	Scene *_scene = nullptr; // CFlyPack +32

	void init(GameVar *var);
	/** CFlyPack::Init (1508A8): the data.xml node of the scene */
	void init(const XmlNode &node, Scene *scene);
	void addFly(Scene *sc, int x, int y, int priority, int flags);
	// Windows: one logic tick (elapsed 1). Android (CFlyPack::OnUpdate): elapsed milliseconds.
	void onUpdate(uint32 elapsed = 1);
	void deleteAllFlies();

private:
	void addFlyAndroid(int x, int y, int priority, int flags);
	void onUpdateAndroid(uint32 elapsed);
	void deleteAllFliesAndroid();
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif /* NGI_FLOATERS_H */
