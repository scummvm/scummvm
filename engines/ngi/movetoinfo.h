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

#ifndef NGI_MOVETOINFO_H
#define NGI_MOVETOINFO_H

#include "common/hashmap.h"
#include "common/str.h"

namespace NGI {

class VisibleObject;

/** CMoveToInfo (11246C): one MOVETO of an object, an item per animated value */
class MoveToInfo {
public:
	// SMoveToInfoItem
	struct Item {
		float time;
		float start;
		float end;
		float velocity;
		float acceleration;
	};

	/** CMoveToInfo::CMoveToInfo (11246C) */
	MoveToInfo(uint step, float offsetX, float offsetY, float centerX, float centerY);

	void addItem(const Common::String &name, float time, float start, float end, float velocity, float acceleration);
	bool verifyItems(VisibleObject *object);
	bool update(uint elapsed, VisibleObject *object);

	float _offsetX; // +8, nothing reads it
	float _offsetY; // +12

private:
	static float processItem(Item &item, float step);
	bool moveCartesian(float step, Item *x, Item *y, Item *z, VisibleObject *object);
	bool movePolar(float step, Item *radius, Item *angle, VisibleObject *object);
	bool scale(float step, Item *scaleX, Item *scaleY, VisibleObject *object);
	bool rotate(float step, Item *rotation, VisibleObject *object);
	static float calcTime(float acceleration, float velocity, float start, float end);
	static bool calculateParams(Item &item);
	void setStartParam(const char *name, float value);
	void setStartParams(VisibleObject *object);
	Item *findItem(const char *name);

	typedef Common::HashMap<Common::String, Item> ItemMap;

	uint _time; // +0
	uint _step; // +4
	float _centerX; // +16
	float _centerY; // +20
	ItemMap _items; // +24
};

} // End of namespace NGI

#endif
