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

#include "common/scummsys.h"

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/gfx.h"
#include "ngi/movetoinfo.h"

namespace NGI {

namespace {

// Vector2Length (125F00)
float vectorLength(float x1, float y1, float x2, float y2) {
	return sqrtf((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1));
}

// Vector2Dot (126032): the cosine of the angle
float vectorDot(float x1, float y1, float x2, float y2) {
	return (x1 * x2 + y1 * y2) / sqrtf((x1 * x1 + y1 * y1) * (x2 * x2 + y2 * y2));
}

const double kPi = 3.14159265358979;

} // End of anonymous namespace

MoveToInfo::MoveToInfo(uint step, float centerX, float centerY) :
		_time(0), _step(step), _centerX(centerX), _centerY(centerY) {
}

MoveToInfo::Item *MoveToInfo::findItem(const char *name) {
	ItemMap::iterator it = _items.find(name);
	return it == _items.end() ? nullptr : &it->_value;
}

// CMoveToInfo::AddItem (10E760): an item that is there already stays
void MoveToInfo::addItem(const Common::String &name, float time, float start, float end, float velocity, float acceleration) {
	if (_items.contains(name))
		return;
	Item item;
	item.time = time;
	item.start = start;
	item.end = end;
	item.velocity = velocity;
	item.acceleration = acceleration;
	_items.setVal(name, item);
}

// CMoveToInfo::ProcessItem (11249A): the time runs out, the velocity grows, the way of the step
float MoveToInfo::processItem(Item &item, float step) {
	item.time -= step;
	item.velocity = step * item.acceleration + item.velocity;
	return item.velocity * step;
}

// CMoveToInfo::MoveCartesian (1124C2)
bool MoveToInfo::moveCartesian(float step, Item *x, Item *y, Item *z, GameObject *object) {
	const Common::Point position = object->getPosition();
	float newX = position.x;
	float newY = position.y;
	float newZ = object->_z;
	bool finished = false;
	if (x) {
		newX += processItem(*x, step);
		finished = x->time <= 0.0f;
	}
	if (y) {
		newY += processItem(*y, step);
		if (y->time <= 0.0f)
			finished = true;
	}
	if (z) {
		newZ += processItem(*z, step);
		if (z->time <= 0.0f)
			finished = true;
	}
	// CVisibleObject::SetPos (slot 20) with x, y, z; the positions are int here (D23)
	object->setPosition(Common::Point(static_cast<int>(newX), static_cast<int>(newY)));
	if (z)
		object->_z = static_cast<int>(newZ);
	return !finished;
}

// CMoveToInfo::MovePolar (112588)
bool MoveToInfo::movePolar(float step, Item *radius, Item *angle, GameObject *object) {
	const Common::Point position = object->getPosition();
	const float x = position.x;
	const float y = position.y;
	float length = vectorLength(x, y, _centerX, _centerY);
	float phi = static_cast<float>(acosf(vectorDot(1.0f, 0.0f, _centerX - x, _centerY - y)) * 180.0 / kPi);
	if (_centerY < y)
		phi = (180.0f - phi) + 180.0f;
	bool finished = false;
	if (radius) {
		length += processItem(*radius, step);
		finished = radius->time <= 0.0f;
	}
	if (angle) {
		phi += processItem(*angle, step);
		if (angle->time <= 0.0f)
			finished = true;
	}
	const double theta = phi * kPi / 180.0;
	const double cosine = cos(theta);
	const double sine = sin(theta);
	const float newY = _centerY - static_cast<float>(length * sine);
	const float newX = _centerX - static_cast<float>(length * cosine);
	object->setPosition(Common::Point(static_cast<int>(newX), static_cast<int>(newY)));
	return !finished;
}

// CMoveToInfo::Scale (112718)
bool MoveToInfo::scale(float step, Item *scaleX, Item *scaleY, GameObject *object) {
	if (!scaleX && !scaleY)
		return false;
	float newX = object->_scaleX;
	float newY = object->_scaleY;
	bool finished = false;
	if (scaleX) {
		newX += processItem(*scaleX, step);
		finished = scaleX->time <= 0.0f;
	}
	if (scaleY) {
		newY += processItem(*scaleY, step);
		if (scaleY->time <= 0.0f)
			finished = true;
	}
	object->_scaleX = newX;
	object->_scaleY = newY;
	return !finished;
}

// CMoveToInfo::Rotate (112790): degrees, the object keeps radians
bool MoveToInfo::rotate(float step, Item *rotation, GameObject *object) {
	if (!rotation)
		return false;
	object->_rotation += (processItem(*rotation, step) * 3.1415927f) / 180.0f;
	return rotation->time > 0.0f;
}

// CMoveToInfo::CalcTime (1127DC)
float MoveToInfo::calcTime(float acceleration, float velocity, float start, float end) {
	const float discriminant = ((velocity + velocity) * velocity) - ((acceleration * 4.0f) * (start - end));
	if (discriminant < 0.0f)
		return 0.0f;
	float time = ((sqrtf(discriminant) - velocity) * 0.5f) / acceleration;
	if (time < 0.0f) {
		time = ((-velocity - sqrtf(discriminant)) * 0.5f) / acceleration;
		if (time < 0.0f)
			time = 0.0f;
	}
	return time;
}

// CMoveToInfo::CalculateParams (112882): false when the item has nothing to do
bool MoveToInfo::calculateParams(Item &item) {
	if (item.acceleration == 0.0f && item.velocity == 0.0f && item.end == 0.0f)
		return false;
	if (item.time == 0.0f) {
		if (item.acceleration == 0.0f) {
			if (item.velocity != 0.0f)
				item.time = (item.end - item.start) / item.velocity;
		} else {
			item.time = calcTime(item.acceleration, item.velocity, item.start, item.end);
		}
	}
	if (item.time == 0.0f)
		return false;
	if (item.velocity == 0.0f && item.end != 0.0f)
		item.velocity = ((item.end - item.start) / item.time) - (item.time * item.acceleration);
	return true;
}

// CMoveToInfo::SetStartParam (112BD4)
void MoveToInfo::setStartParam(const char *name, float value) {
	Item *item = findItem(name);
	if (item)
		item->start = value;
}

// CMoveToInfo::SetStartParams (112BF0)
void MoveToInfo::setStartParams(GameObject *object) {
	const Common::Point position = object->getPosition();
	setStartParam("crtX", position.x);
	setStartParam("crtY", position.y);
	setStartParam("crtZ", object->_z);

	// the original reads the x twice (GetX, slot 24, both times)
	const float x = position.x;
	const float y = position.x;
	float length;
	float phi;
	if (_centerX == 0.0f && _centerY == 0.0f) {
		_centerX = x;
		_centerY = y;
		length = 0.0f;
		phi = 0.0f;
	} else {
		length = vectorLength(x, y, _centerX, _centerY);
		phi = static_cast<float>(acosf(vectorDot(1.0f, 0.0f, _centerX - x, _centerY - y)) * 180.0 / kPi);
	}
	setStartParam("crtRo", length);
	setStartParam("crtPhi", phi);
	setStartParam("sclX", object->_scaleX);
	setStartParam("sclY", object->_scaleY);
	setStartParam("rot", object->_rotation);
}

// CMoveToInfo::VerifyItems (112DE0): the items without a way are dropped
bool MoveToInfo::verifyItems(GameObject *object) {
	setStartParams(object);
	for (bool dropped = true; dropped;) {
		dropped = false;
		for (ItemMap::iterator it = _items.begin(); it != _items.end(); ++it) {
			if (!calculateParams(it->_value)) {
				_items.erase(it);
				dropped = true;
				break;
			}
		}
	}
	return !_items.empty();
}

// CMoveToInfo::Update (11298C): false when an item has run out
bool MoveToInfo::update(uint elapsed, GameObject *object) {
	_time += elapsed;
	const float step = static_cast<float>(_step) / 1000.0f;
	bool finished = false;
	while (_time >= _step) {
		Item *x = findItem("crtX");
		Item *y = findItem("crtY");
		Item *z = findItem("crtZ");
		if ((x || y || z) && !moveCartesian(step, x, y, z, object))
			finished = true;
		Item *radius = findItem("crtRo");
		Item *angle = findItem("crtPhi");
		if ((radius || angle) && !movePolar(step, radius, angle, object))
			finished = true;
		Item *scaleX = findItem("sclX");
		Item *scaleY = findItem("sclY");
		if ((scaleX || scaleY) && !scale(step, scaleX, scaleY, object))
			finished = true;
		Item *rotation = findItem("rot");
		if (rotation && !rotate(step, rotation, object))
			finished = true;
		_time -= _step;
	}
	return !finished;
}

} // End of namespace NGI
