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
#include "ngi/adv/anigames/client/automove.h"
#include "ngi/adv/anigames/client/gamesystem.h"
#include "ngi/adv/anigames/client/sealaunch.h"
#include "ngi/adv/anigames/client/seaworld.h"

namespace NGI {

namespace AniGames {

namespace {

namespace Ani = Barmalei::Ani;

// the scene of the boat raid and the movement of the seagulls
const uint16 kSeaScene = 294;
const int kSeagullMovement = 424;

// dbl_100996B8 .. dbl_100996A0: the pi of the original, its quarter, the view range, the horizon
const double kPi = 3.1415926553589;
const double kHalfPi = kPi * 0.5;
// cos(kHalfPi * 0.5)
const double kCosQuarter = 0.7071067808738106;
const double kViewRange = kHalfPi * 5000.0;
const double kHorizon = 50.0 / (1.0 / 5000.0 + 0.005);

// the radar: dword_10099620 .. dword_1009962C, dword_10099630, dword_10099634
const int kRadarLeft = 750;
const int kRadarTop = 25;
const int kRadarRight = 1000;
const int kRadarBottom = 275;
const int kBlipSize = 4;

// the screen: dword_10099688 .. dword_10099694
const int kScreenWidth = 1024;
const int kCenterX = 512;

// the colours of the radar (the values of the original)
const uint32 kGridColor = 0x28643C;
const uint32 kBoatColor = 2636900;
const uint32 kShipColor = 0x5A5A00;
const uint32 kFleeingColor = 6563900;
const uint32 kCaughtColor = 23040;

// the distance of a hit, squared (120 units), and how far a ship is pushed away
const uint kHitDistance = 0x3840;
const double kPush = 1.0833333333333333;

} // End of anonymous namespace

SeaWorld *SeaWorld::_current = nullptr;

// SeaObject_ctorAni (10019AE0)
SeaObject::SeaObject(GameSystem *system, AniObject *ani, int state) : _ani(ani), _picture(nullptr), _state(state), _system(system) {
}

// SeaObject_ctorPicture (10019C00)
SeaObject::SeaObject(GameSystem *system, PictureObject *picture, int state) : _ani(nullptr), _picture(picture), _state(state), _system(system) {
}

// SeaObject_dtor (10019CE0)
SeaObject::~SeaObject() {
	if (_picture)
		_system->removePicture(_picture);

	if (_ani) {
		_system->removeAni(_ani);
		delete _ani;
	}
}

void SeaObject::update(int cameraX, int cameraY) {
}

// SeaObject_show (10019E20)
void SeaObject::show() {
	if (!_picture)
		return;

	const Common::Point size = _picture->getFullSize();

	_picture->setPos(_screenX - static_cast<int>(static_cast<double>(size.x) * _scale * 0.5), _screenY - static_cast<int>(static_cast<double>(size.y) * _scale));
}

// SeaObject_hide (10019F00)
void SeaObject::hide() {
	if (_ani)
		Ani::hide(_ani);

	if (_picture)
		_picture->setPos(kSeaHidden, kSeaHidden);
}

int SeaObject::radius() const {
	return 0;
}

// SeaObject_place (10019D60)
void SeaObject::place(int x, int y, int z) {
	if (_picture) {
		_picture->_z = z;
		_z = z;
	}

	if (_ani) {
		_ani->setPos(x, y);
		_ani->_z = z;
	}

	_screenX = x;
	_screenY = y;
}

// SeaObject_setScale (10019DB0)
void SeaObject::setScale(float scale) {
	if (_picture)
		_picture->_scaleX = scale;

	if (_ani)
		_system->core()->setScale(_ani, scale);

	_scale = scale;
}

// SeaShip_ctor (10018010)
SeaShip::SeaShip(GameSystem *system, PictureObject *picture, int state) : SeaObject(system, picture, state) {
	for (int i = 0; i < kSeaShipDirectionCount; i++) {
		const uint16 id = kSeaShipDirections[i];

		system->pictureObject(id)->_scaleX = 1.0f;

		_directions[i] = new PictureObject(system->pictureObject(id));
		system->addPicture(_directions[i]);
		_directions[i]->setPos(kSeaHidden, kSeaHidden);

		if (picture->_id == id)
			_sprite = i;
	}

	for (int i = 0; i < kThresholds; i++)
		_thresholds[i] = cos(kPi * 0.5 * i * 0.14285714285714285);
}

// SeaShip_dtor (10018200)
SeaShip::~SeaShip() {
	for (int i = 0; i < kSeaShipDirectionCount; i++)
		_system->removePicture(_directions[i]);
}

// SeaShip_update (100182C0)
void SeaShip::update(int cameraX, int cameraY) {
	if (_state == kSeaTarget) {
		const int dx = _x - cameraX;
		const int dy = _y - cameraY;

		if (dy * dy + dx * dx > 20250000 || Barmalei::randomNumber() % 84)
			return;

		_state = kSeaFleeing;
		_picture->setPos(kSeaHidden, kSeaHidden);
	}

	if (_state != kSeaFleeing)
		return;

	// the obstacle that is nearest and on the side away from the camera
	const SeaWorld *world = SeaWorld::current();
	uint best = 0xFFFFFFFF;
	int found = -1;

	for (uint i = 0; i < SeaWorld::kMaxObjects; i++) {
		const SeaObject *object = world->object(i);

		if (!object || object->_state != kSeaObstacle)
			continue;

		const int dx = object->_x - _x;
		const int dy = object->_y - _y;
		const uint distance = dy * dy + dx * dx;

		if (best < distance)
			continue;

		const int cameraDx = cameraX - _x;
		const int cameraDy = cameraY - _y;

		if (static_cast<uint>(cameraDx * cameraDx + cameraDy * cameraDy) + distance > static_cast<uint>((dy - cameraDy) * (dy - cameraDy) + (dx - cameraDx) * (dx - cameraDx)))
			continue;

		best = distance;
		found = i;
	}

	if (found == -1)
		return;

	const SeaObject *target = world->object(found);
	const int dx = target->_x - _x;
	const int dy = target->_y - _y;
	const double length = sqrt(static_cast<double>(dy * dy + dx * dx));
	const double scale = 1.0 / length;

	_stepX = static_cast<int>(static_cast<double>(dx) * scale * 3.0);
	_stepY = static_cast<int>(static_cast<double>(dy) * scale * 3.0);
	_x += _stepX;
	_y += _stepY;

	// within 50 units of the obstacle the ship hides behind it
	if (best < 2500) {
		place(kSeaHidden, kSeaHidden, 0);

		for (int i = 0; i < kSeaShipDirectionCount; i++)
			_directions[i]->setPos(kSeaHidden, kSeaHidden);

		_state = kSeaBehind;
	}

	chooseSprite(cameraX, cameraY, dx, dy, length);
}

// the end of SeaShip_update: the sprite of the direction by the angle of the step to the view
void SeaShip::chooseSprite(int cameraX, int cameraY, int dx, int dy, double length) {
	const int x = _x - cameraX;
	const int y = _y - cameraY;
	const double distance = static_cast<double>(y * y + x * x);
	const double back = static_cast<double>((y - dy) * (y - dy) + (x - dx) * (x - dx));
	double cosine = (length * length + distance - back) / sqrt(length * length * distance) * 0.5;

	if (cosine < 0.0)
		cosine = 0.0;

	int index = 0;

	while (cosine <= _thresholds[index]) {
		index++;

		if (index >= 6) {
			_sprite = 0;

			return;
		}
	}

	if (!index) {
		_sprite = 0;

		return;
	}

	_sprite = dy * x - y * dx >= 0 ? index + 7 : index + 1;
}

// SeaShip_show (10018650)
void SeaShip::show() {
	if (_state != kSeaFleeing) {
		SeaObject::show();

		return;
	}

	for (int i = 0; i < kSeaShipDirectionCount; i++) {
		PictureObject *picture = _directions[i];

		if (_sprite != i) {
			picture->setPos(kSeaHidden, kSeaHidden);

			continue;
		}

		picture->_scaleX = _scale;

		const Common::Point size = picture->getFullSize();

		picture->setPos(_screenX - static_cast<int>(static_cast<double>(size.x) * _scale * 0.5), _screenY - static_cast<int>(static_cast<double>(size.y) * _scale));
		picture->_z = _z;
	}
}

// SeaShip_hide (10018760)
void SeaShip::hide() {
	for (int i = 0; i < kSeaShipDirectionCount; i++)
		_directions[i]->setPos(kSeaHidden, kSeaHidden);

	_picture->setPos(kSeaHidden, kSeaHidden);
}

// SeaSeagull_ctor (100187F0)
SeaSeagull::SeaSeagull(GameSystem *system, AniObject *ani, int state) : SeaObject(system, ani, state) {
}

// SeaSeagull_tick (10018980)
void SeaSeagull::update(int cameraX, int cameraY) {
	if (_frames)
		_frames--;
}

// the place of SeaSeagull_respawn (100188C0) and SeaSeagull_initialPlace (100189A0)
void SeaSeagull::pickPlace(int cameraX, int cameraY) {
	int x;
	int y;

	do {
		y = cameraY + 3000 - Barmalei::randomNumber() % 0x1770;
		x = cameraX + 3000 - Barmalei::randomNumber() % 0x1770;
	} while (static_cast<uint>(y * y + x * x) < 0xC5C10);

	_x = x;
	_y = y;
}

// SeaSeagull_respawn (100188C0)
void SeaSeagull::respawn(int cameraX, int cameraY) {
	pickPlace(cameraX, cameraY);
	_frames = movementFrames(_ani, kSeagullMovement) + 1;
}

// SeaSeagull_initialPlace (100189A0)
void SeaSeagull::initialPlace(int cameraX, int cameraY) {
	Ani::setStaticsAt(_ani, kSeaHidden, kSeaHidden, kSeagullMovement, 0);
	Ani::startAnimEx(_ani, kSeagullMovement, 0);
	pickPlace(cameraX, cameraY);
	_frames = movementFrames(_ani, kSeagullMovement) + 1;

	// the birds do not fly in step
	const int steps = Barmalei::randomNumber() % _frames;

	for (int i = 0; i < steps; i++)
		Ani::update(_ani);

	_frames -= steps;
}

// SeaObstacle_ctor (10018AE0)
SeaObstacle::SeaObstacle(GameSystem *system, PictureObject *picture, int state) : SeaObject(system, picture, state) {
	_sprite = system->pictureObject(kSeaObstacleSprites[Barmalei::randomNumber() & 3], kSeaScene);
}

// SeaWorld_ctor (1001B610)
SeaWorld::SeaWorld(GameSystem *system) : _system(system) {
	for (uint i = 0; i < kMaxObjects; i++)
		_objects[i] = nullptr;

	_launch.reset(new SeaLaunch(system, this));
	_launch->reset();
	_current = this;
}

// SeaWorld_dtor (1001B750)
SeaWorld::~SeaWorld() {
	for (uint i = 0; i < kMaxObjects; i++) {
		delete _objects[i];
		_objects[i] = nullptr;
	}

	if (_current == this)
		_current = nullptr;
}

// SeaWorld_addObject (1001C0A0)
void SeaWorld::addObject(SeaObject *object, int x, int y) {
	uint i = 0;

	while (i < kMaxObjects && _objects[i])
		i++;

	if (i == kMaxObjects)
		error("Out of objects list range");

	_objects[i] = object;
	object->_x = x;
	object->_y = y;
}

// SeaWorld_setCamera (1001BEE0)
void SeaWorld::setCamera(int x, int y, int viewX, int viewY) {
	_cameraX = x;
	_cameraY = y;
	_radarCamera = Common::Point(x, y);

	const double scale = 1.0 / sqrt(static_cast<double>(viewX * viewX + viewY * viewY));

	_viewX = static_cast<int>(static_cast<double>(viewX) * scale * 5000.0);
	_viewY = static_cast<int>(static_cast<double>(viewY) * scale * 5000.0);
}

// SeaWorld_restart (1001C110)
void SeaWorld::restart() {
	_launch->reset();
	_phase = kSeaPlaying;
}

// SeaWorld_isVisible (1001BF80)
bool SeaWorld::isVisible(uint index) const {
	if (index >= kMaxObjects || !_objects[index])
		return false;

	const int dx = _objects[index]->_x - _cameraX;
	const int dy = _objects[index]->_y - _cameraY;
	const double distance = static_cast<double>(dy * dy + dx * dx);

	if (distance > 5000.0 * 5000.0 || distance < 100.0)
		return false;

	const double view = static_cast<double>(_viewY * _viewY + _viewX * _viewX);
	const double root = sqrt(view * distance);

	return static_cast<double>((dy - _viewY) * (dy - _viewY) + (dx - _viewX) * (dx - _viewX)) <= view + distance - (root * kCosQuarter + root * kCosQuarter);
}

// SeaWorld_project (1001BD50)
void SeaWorld::project(int x, int y, uint index) {
	SeaObject *object = _objects[index];
	const int dx = x - _cameraX;
	const int dy = y - _cameraY;
	const double distance = sqrt(static_cast<double>(dy * dy + dx * dx));
	const int cross = dx * _viewY - dy * _viewX;

	const int screenX = static_cast<int>(static_cast<double>(kCenterX) - (static_cast<double>(cross) * (1.0 / distance) * kCosQuarter + static_cast<double>(cross) * (1.0 / distance) * kCosQuarter) / kViewRange * static_cast<double>(kScreenWidth));
	const int screenY = static_cast<int>((1.0 / 5000.0 + 1.0 / distance) * kHorizon + 210.0);

	object->place(screenX, screenY, static_cast<int>(distance));

	double scale = 1.0 - (distance - static_cast<double>(static_cast<uint>(object->radius()))) * (1.0 / distance);

	if (scale <= 1.0) {
		if (scale < 0.0)
			scale = 0.0;
	} else {
		scale = 1.0;
	}

	object->setScale(static_cast<float>(scale));
}

// SeaRadar_mapToScreen (1001A450)
Common::Point SeaWorld::mapToScreen(int x, int y, int width, int height) const {
	const double radarScale = static_cast<double>((kRadarRight - kRadarLeft) / 2) * 0.0002;
	const int px = static_cast<int>(static_cast<double>(x - _radarCamera.x) * radarScale + static_cast<double>((kRadarRight + kRadarLeft) / 2));
	const int py = static_cast<int>(static_cast<double>(y - _radarCamera.y) * radarScale + static_cast<double>((kRadarTop + kRadarBottom) / 2));
	const Common::Rect inside(width / 2 + kRadarLeft + 1, height / 2 + kRadarTop + 1, kRadarRight - width / 2 - 1, kRadarBottom - height / 2 - 1);

	if (!inside.contains(px, py))
		return Common::Point(kSeaHidden, kSeaHidden);

	return Common::Point(px, py);
}

// SeaRadar_drawGrid (1001A080)
void SeaWorld::drawGrid() {
	Core *core = _system->core();

	core->setAlphaBlend(1, 160);
	core->fillRect(kGridColor, kRadarLeft, kRadarTop, kRadarRight, kRadarBottom);

	for (int i = 0; i < kSeaRadarLineCount; i++)
		core->drawLine(0, 0xFFFFFFFF, kSeaRadarLines[i]._x1, kSeaRadarLines[i]._y1, kSeaRadarLines[i]._x2, kSeaRadarLines[i]._y2);

	core->setAlphaBlend(0, 0);
}

// SeaRadar_plotSquare (1001A160)
void SeaWorld::plotSquare(int x, int y, uint32 color) {
	const Common::Point place = mapToScreen(x, y, kBlipSize, kBlipSize);

	if (place.x == kSeaHidden && place.y == kSeaHidden)
		return;

	_system->core()->fillRect(color, place.x - kBlipSize / 2, place.y - kBlipSize / 2, kBlipSize / 2 + place.x, kBlipSize / 2 + place.y);
}

// SeaRadar_plotPicture (1001A220)
void SeaWorld::plotPicture(int x, int y, PictureObject *picture) {
	const Common::Point size = picture->getFullSize();
	const Common::Point place = mapToScreen(x, y, size.x, size.y);

	if (place.x == kSeaHidden && place.y == kSeaHidden)
		return;

	_system->core()->drawPicture(picture, place.x - size.x / 2, place.y - size.y / 2);
}

// SeaRadar_plotDirected (1001A2F0)
void SeaWorld::plotDirected(int x, int y, int directionX, int directionY, uint32 color) {
	const Common::Point place = mapToScreen(x, y, kBlipSize, kBlipSize);

	if (place.x == kSeaHidden && place.y == kSeaHidden)
		return;

	Core *core = _system->core();
	const double scale = 1.0 / sqrt(static_cast<double>(directionX * directionX + directionY * directionY));
	const int lineX = static_cast<int>(static_cast<double>(directionX) * scale * 15.0);

	core->fillRect(color, place.x - kBlipSize / 2, place.y - kBlipSize / 2, kBlipSize / 2 + place.x, kBlipSize / 2 + place.y);
	core->drawLine(color, 0xFFFFFFFF, place.x, place.y, place.x + lineX, place.y + static_cast<int>(static_cast<double>(directionY) * scale * 15.0));
}

// SeaWorld_update (1001B7E0)
void SeaWorld::update() {
	if (_phase != kSeaPlaying)
		return;

	_launch->update();

	const int headingX = static_cast<int>(_launch->headingX() * 10000.0);
	const int headingY = static_cast<int>(_launch->headingY() * 10000.0);

	setCamera(_launch->x(), _launch->y(), headingX, headingY);
	drawGrid();
	plotDirected(_cameraX, _cameraY, _viewX, _viewY, kBoatColor);

	if ((_cameraX == kSeaHidden && _cameraY == kSeaHidden) || (_viewX == kSeaHidden && _viewY == kSeaHidden))
		error("Visualisation base is not inited");

	for (uint i = 0; i < kMaxObjects; i++) {
		if (_objects[i])
			updateObject(i);
	}
}

// the body of the loop of SeaWorld_update
void SeaWorld::updateObject(uint index) {
	SeaObject *object = _objects[index];

	object->update(_cameraX, _cameraY);

	const int state = object->_state;
	uint distance = 0;

	if (state == kSeaTarget || state == kSeaFleeing || state == kSeaCaught || state == kSeaShip)
		distance = (object->_x - _cameraX) * (object->_x - _cameraX) + (object->_y - _cameraY) * (object->_y - _cameraY);

	switch (state) {
	case kSeaSeagull:
		if (static_cast<SeaSeagull *>(object)->isIdle())
			static_cast<SeaSeagull *>(object)->respawn(_cameraX, _cameraY);

		break;

	case kSeaShip:
	case kSeaTarget:
		plotSquare(object->_x, object->_y, kShipColor);

		if (distance < kHitDistance && !_launch->avoiding()) {
			SeaObject *hit = _objects[index];

			if (hit->_state == kSeaShip) {
				_phase = kSeaLost;
			} else {
				_phase = kSeaWon;
				hit->_state = kSeaCaught;
			}

			const int pushX = static_cast<int>(static_cast<double>(2 * (_launch->x() - hit->_x)) * kPush);
			const int pushY = static_cast<int>(static_cast<double>(2 * (_launch->y() - hit->_y)) * kPush);

			hit->_x = pushX + _launch->x();
			hit->_y = _launch->y() + pushY;
			hit->_state = kSeaCaught;
		}

		break;

	case kSeaObstacle:
		plotPicture(object->_x, object->_y, static_cast<SeaObstacle *>(object)->sprite());

		if (isVisible(index))
			_launch->checkObstacle(index);

		break;

	case kSeaFleeing:
		plotDirected(object->_x, object->_y, static_cast<SeaShip *>(object)->stepX(), static_cast<SeaShip *>(object)->stepY(), kFleeingColor);

		if (distance < kHitDistance && !_launch->avoiding()) {
			_phase = kSeaWon;
			knockBack(object);
		}

		break;

	case kSeaCaught:
		plotSquare(object->_x, object->_y, kCaughtColor);

		if (distance < kHitDistance && !_launch->avoiding()) {
			_phase = kSeaLost;
			knockBack(_objects[index]);
		}

		break;

	case kSeaBehind:
		return;

	default:
		break;
	}

	if (isVisible(index)) {
		project(_objects[index]->_x, _objects[index]->_y, index);
		_objects[index]->show();
	} else {
		_objects[index]->hide();
	}
}

// the end of the cases 4 and 5 of SeaWorld_update: the ship is pushed away from the boat
void SeaWorld::knockBack(SeaObject *object) {
	const int pushX = static_cast<int>(static_cast<double>(_launch->x() - object->_x) * kPush);
	const int pushY = static_cast<int>(static_cast<double>(_launch->y() - object->_y) * kPush);

	object->_x = pushX + _launch->x();
	object->_y = _launch->y() + pushY;
}

} // End of namespace AniGames

} // End of namespace NGI
