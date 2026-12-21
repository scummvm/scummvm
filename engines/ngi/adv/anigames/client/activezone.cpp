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
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/anigames/core.h"
#include "ngi/adv/anigames/client/activezone.h"
#include "ngi/adv/anigames/client/automove.h"
#include "ngi/adv/anigames/client/gamesystem.h"

namespace NGI {

namespace AniGames {

namespace {

const uint16 kPanoramaScene = 205;

// dword_1009918C, dword_10099190, dword_10099168, dword_1009916C
const int kHidden = -10000;

// dword_10099170: the frame of the lens
int s_phase = 0;

// Pointer_phaseHook (10010C60)
void phaseHook(int *frame) {
	*frame = s_phase;
}

} // End of anonymous namespace

ZoneObject::ZoneObject(GameSystem *system) : _system(system) {
}

// ZoneObject_dtor (10011660)
ZoneObject::~ZoneObject() {
	if (_bound)
		unbind();
}

// ZoneObject_bind (100116B0)
void ZoneObject::bind(int aniId, uint16 move, float scale, int weight, int x1, int y1, int x2, int y2, int speed, uint16 sceneId) {
	if (_bound)
		error("Can't bound to bounded ZoneObject");

	Core *core = _system->core();
	AniObject *source = _system->aniObject(aniId, sceneId);

	core->setScale(source, 1.0f);

	_ani = new AniObject(source);
	_system->scene(kPanoramaScene)->enterAni(_ani, true);
	core->setScale(_ani, scale);
	_ani->setPos(kHidden, kHidden);

	_scale = scale;
	_move = move;
	_weight = weight;
	_x1 = x1;
	_y1 = y1;
	_x2 = x2;
	_y2 = y2;
	_speed = speed;
	_bound = true;
}

// ZoneObject_unbind (10011870)
void ZoneObject::unbind() {
	if (!_bound)
		error("Can't unbound not bounded ZoneObject");

	_system->scene(kPanoramaScene)->removeAni(_ani);
	delete _ani;

	_ani = nullptr;
	_move = 0;
	_weight = 0;
	_bound = false;
	_endX = 0;
}

// ZoneObject_start (10011940)
bool ZoneObject::start() {
	if (!_bound)
		error("Ani not bounded");

	if (_ani->currMovement())
		return false;

	const int width = _system->scene()->_pictureObjects[0]->getFullSize().x;
	const Common::Rect view = _system->sceneRect();
	const int left = view.left % width;
	const int right = view.right % width;
	int wrap = -1;

	if (left < right && _x1 > left && _x1 < right)
		wrap = 0;

	if (left > right && (_x1 > left || _x1 < right))
		wrap = width;

	const float top = _y1;
	const int base = wrap + view.left + _x1 - left;

	_ani->_z = _speed;

	const int height = _ani->getMovement(_move)->getPhaseSize(0).y;

	Barmalei::Ani::setStaticsAt(_ani, base, static_cast<int>(top - static_cast<double>(height) * _scale * 0.5), -1, 0);
	Barmalei::Ani::startAnimEx(_ani, _move, 0);

	const Common::Point size = Barmalei::Ani::currentSize(_ani);

	_ani->setPos(base, static_cast<int>(top - static_cast<double>(size.y) * _scale * 0.5));
	_endX = wrap + view.left + _x2 - left;

	return true;
}

// ZoneObject_checkFinish (10011B40)
bool ZoneObject::checkFinish() {
	if (!_bound)
		error("Ani not bounded");

	const int x = _ani->pivotX();

	if (!(_x1 > _x2 ? x < _endX : _x1 < _x2 && x > _endX))
		return false;

	Barmalei::Ani::stopAnimPlain(_ani);
	Barmalei::Ani::stopAnim(_ani);
	Barmalei::Ani::hide(_ani);
	_ani->setPos(kHidden, kHidden);
	_endX = 0;

	return true;
}

void ZoneObject::shift(int dx) {
	if (!_bound)
		return;

	_ani->setPos(_ani->pivotX() + dx, _ani->pivotY());

	if (_endX)
		_endX += dx;
}

bool ActiveZone::_lockEnabled = false;
bool ActiveZone::_lockActive = false;

ActiveZone::ActiveZone(GameSystem *system, int x1, int y1, int x2, int y2, float scale, int chance, int speed)
	: _system(system), _x1(x1), _y1(y1), _x2(x2), _y2(y2), _scale(scale), _chance(chance), _speed(speed) {
}

// ActiveZone_dtor (100106C0)
ActiveZone::~ActiveZone() {
	freeObjects();
}

void ActiveZone::enableLock(bool enabled) {
	_lockEnabled = enabled;
	_lockActive = false;
}

// ActiveZone_addObject (10010760)
void ActiveZone::addObject(int aniId, uint16 move, int weight, uint16 sceneId) {
	if (_objects.size() >= kMaxObjects)
		error("Too many objects in the zone");

	ZoneObject *object = new ZoneObject(_system);

	_objects.push_back(object);
	object->bind(aniId, move, _scale, weight, _x1, _y1, _x2, _y2, _speed, sceneId);

	_lockEnabled = false;
	_lockActive = false;
}

// ActiveZone_pulse (10010900)
void ActiveZone::pulse() {
	if (_objects.empty())
		error("There are no objects in the zone");

	if (_active) {
		if (_objects[_active - 1]->checkFinish()) {
			_active = 0;

			if (_lockEnabled)
				_lockActive = false;
		}

		return;
	}

	if (_lockEnabled && _lockActive)
		return;

	if (Barmalei::randomNumber() % _chance)
		return;

	uint sum = 0;

	for (uint i = 0; i < _objects.size(); i++)
		sum += _objects[i]->weight();

	uint rest = Barmalei::randomNumber() % sum + 1;
	uint pick = 0;

	for (uint i = 0; i < _objects.size(); i++) {
		const uint weight = _objects[i]->weight();

		if (rest < weight) {
			pick = i;
			break;
		}

		rest -= weight;
	}

	if (_objects[pick]->start()) {
		_active = pick + 1;

		if (_lockEnabled)
			_lockActive = true;
	}
}

// ActiveZone_checkPress (10010880)
bool ActiveZone::checkPress(int x, int y) const {
	if (!_active)
		return false;

	const AniObject *ani = _objects[_active - 1]->ani();
	const int dy = y - ani->pivotY();
	const int dx = x - ani->pivotX();

	return static_cast<uint>(dy * dy + dx * dx) < 2500;
}

// ActiveZone_freeObjects (10010A60)
void ActiveZone::freeObjects() {
	for (uint i = 0; i < _objects.size(); i++)
		delete _objects[i];

	_objects.clear();
	_active = 0;
}

void ActiveZone::shift(int dx) {
	for (uint i = 0; i < _objects.size(); i++)
		_objects[i]->shift(dx);
}

Pointer::Pointer(GameSystem *system) : _system(system) {
}

// Pointer_attach (10010B90)
void Pointer::attach(AniObject *ani, uint16 move, int x, int y, PictureObject *picture) {
	if (_attached)
		error("Can't attach to attached CPointer");

	_x = x;
	_y = y;
	_move = move;
	_ani = ani;
	_attached = true;
	_ani->_callback2 = phaseHook;
	Barmalei::Ani::startAnim(_ani, _move, 0);
	_picture = picture;
	_picture->setPos(kHidden, kHidden);
}

// Pointer_detach (10010E30)
void Pointer::detach() {
	_ani = nullptr;
	_attached = false;
	_move = 0;
	_x = kHidden;
	_y = kHidden;
}

// Pointer_keepPoint (10010C80)
void Pointer::keepPoint(int x, int y) {
	if (!_attached)
		error("Can't work without attached object");

	const int frames = movementFrames(_ani, _move);
	const uint row = y;
	const int clamped = row >= 200 ? (row > 700 ? 700 : row) : 200;
	const Common::Rect view = _system->sceneRect();

	Barmalei::Ani::setStaticsAt(_ani, _x + view.left, _y + view.top, _move, 0);
	Barmalei::Ani::startAnim(_ani, _move, 0);
	s_phase = static_cast<uint>(frames * (clamped - 200)) / 500;

	const Dims size = _picture->getFullSize();

	_picture->setPos(x + view.left - size.x / 2, y + view.top - size.y / 2);
	_picture->_z = 10;
}

Common::Point Pointer::center() const {
	const Dims size = _picture->getFullSize();

	return Common::Point(static_cast<int>(_picture->_x) + size.x / 2, static_cast<int>(_picture->_y) + size.y / 2);
}

} // End of namespace AniGames

} // End of namespace NGI
