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

#include "common/system.h"
#include "common/textconsole.h"

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/motion.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/dobrynya/scenes.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Dobrynya {

namespace {

// The ids of the authors (gameobj.h)
enum {
	SC_63 = 363,
	PIC_SC63_AEROSTAT = 6566,
	PIC_SC63_INDI_BLOCK = 1127,
	ANI_BAR_HOR_1 = 6642,
	SND_63_002 = 7599,
	SND_63_003 = 7648,
	SND_63_004 = 7660,
	SND_63_005 = 7672,
	SND_63_006 = 7684,
	SND_63_007 = 7696,
	SND_63_008 = 7708,
	SND_63_024 = 8328,
	SND_63_025 = 8329,
	SND_63_026 = 8330,
	SND_63_027 = 8331,
	SND_63_028 = 8332,
	SND_63_029 = 8333,
	SND_63_030 = 8334,
	SND_63_031 = 8335,
	SND_63_032 = 8336,
	SND_63_033 = 8337,
	SND_63_034 = 8338,
	SND_63_035 = 8339,
	SND_63_036 = 8340,
	SND_63_037 = 8341,
	SND_63_038 = 8405,
	MSG_SC63_STARTFADE = 6638,
	MSG_SC63_STOPFADE = 6639,
	MSG_SC63_ENDFADE = 6640
};

enum {
	MSG_SC63_SKIP = 109
};

// the flags of the fade of the arcade controller (+152)
enum {
	kFadeIn = 1,
	kFadeOut = 2
};

// the flags of the aerostat (+88)
enum {
	kAerostatFrozen = 1,
	kAerostatBlinking = 2
};

// the keys of the aerostat (the windows virtual keys)
enum {
	kKeyLeft = 37,
	kKeyUp = 38,
	kKeyRight = 39,
	kKeyDown = 40
};

// the scroll speed of the layers (the float 490BC4 of scene63_initScene and scene63Layers_scroll)
const float kScrollSpeed = 0.2f;

// the clocks per second that initTiming (402750) measures at 493688
const double kClocksPerSecond = 1000.0;

// the objects of the scene by their place in the list (scene63_initScene)
enum {
	kObjectArcade = 1,
	kObjectLayers = 2,
	kObjectAerostat = 4,
	kFirstSprite = 5
};

// the shape of the aerostat (scene63_initArcadeTable 41A3E0, the table 494E70)
const float kAerostatShape[7][3] = {
	{ 0.0f, 56.0f, 0.0f },
	{ 15.0f, 20.0f, 0.0f },
	{ 50.0f, 0.0f, 0.0f },
	{ 90.0f, 20.0f, 0.0f },
	{ 106.0f, 56.0f, 0.0f },
	{ 70.0f, 180.0f, 0.0f },
	{ 43.0f, 180.0f, 0.0f }
};

int64 g_lastClocks = 0; // the clock of the last frame, 494F00

// the rounding of a position that the sprites use: half away from zero, as an integer
int64 roundAway(float value) {
	return static_cast<int64>(static_cast<double>(value) + (value < 0.0f ? -0.5 : 0.5));
}

// IntersectRect of the windows: an empty rectangle intersects nothing
bool rectsIntersect(int left1, int top1, int right1, int bottom1, int left2, int top2, int right2, int bottom2) {
	if (left1 >= right1 || top1 >= bottom1 || left2 >= right2 || top2 >= bottom2)
		return false;

	return MAX(left1, left2) < MIN(right1, right2) && MAX(top1, top2) < MIN(bottom1, bottom2);
}

// the shape of an obstacle or of the bonus: the visual id and the points
struct CollisionObject {
	int _visId = 0; // +20
	Common::Array<PolygonPoint> _points; // +4, count +8
};

// scene63Props_loadPoints (41C0E0): the visual id, then x and y of every point
bool loadPoints(CollisionObject &object, GameVar *first) {
	if (!first) {
		warning("CSc63StageProps::LoadSingleCollobj: unable to load, pVar is not correct!");
		return false;
	}

	object._visId = first->getAttrAsInt("Data");

	GameVar *node = first->_nextVarObj;

	while (node) {
		const float x = static_cast<float>(node->getAttrAsFloat("Data"));
		GameVar *second = node->_nextVarObj;

		if (!second) {
			warning("CSc63StageProps::LoadSingleCollobj: unable to load, pVar is not correct!");
			return false;
		}

		const float y = static_cast<float>(second->getAttrAsFloat("Data"));
		PolygonPoint point;

		point._x = x;
		point._y = y;
		point._z = 0.0f;
		object._points.push_back(point);

		node = second->_nextVarObj;
	}

	return true;
}

// where the stones start and how fast they move (the 0x30 bytes of 41C5A0)
struct StoneProps {
	int _left = 0; // +0: the rectangle of the start
	int _top = 0; // +4
	int _right = 0; // +8
	int _bottom = 0; // +12
	float _speedMin[2] = { 0.0f, 0.0f }; // +16
	float _speedMax[2] = { 0.0f, 0.0f }; // +24
	float _accMin[2] = { 0.0f, 0.0f }; // +32
	float _accMax[2] = { 0.0f, 0.0f }; // +40

	// scene63StoneProps_load (41C5A0): twelve parameters, one after the other
	bool load(GameVar *node);
};

bool StoneProps::load(GameVar *node) {
	GameVar *param = node ? node->getSubVarByName("PARAM") : nullptr;
	double values[12];

	for (int i = 0; i < 12; i++) {
		if (!param) {
			warning("CSc63StoneProps::LoadData: unable to load data!");
			return false;
		}

		values[i] = i < 4 ? param->getAttrAsInt("Data") : param->getAttrAsFloat("Data");
		param = param->_nextVarObj;
	}

	_left = static_cast<int>(values[0]);
	_top = static_cast<int>(values[1]);
	_right = static_cast<int>(values[2]);
	_bottom = static_cast<int>(values[3]);
	_speedMin[0] = static_cast<float>(values[4]);
	_speedMin[1] = static_cast<float>(values[5]);
	_speedMax[0] = static_cast<float>(values[6]);
	_speedMax[1] = static_cast<float>(values[7]);
	_accMin[0] = static_cast<float>(values[8]);
	_accMin[1] = static_cast<float>(values[9]);
	_accMax[0] = static_cast<float>(values[10]);
	_accMax[1] = static_cast<float>(values[11]);

	return true;
}

// rand() as the game has it
int gameRand() {
	return g_ngi->_rnd.getRandomNumber(32767);
}

// the 0x60 bytes of a stage of the arcade (41BAD0)
class Stage {
public:
	int _scrollFirst = 0; // +4: m_nIdScrollFirst
	int _scrollSecond = 0; // +8
	int _stonesDelay = 0; // +12: StonesDelay
	int _stonesUpDelay = 0; // +16
	int _firesDelay = 0; // +20
	int _maxDelay = 0; // +92: the duration of the stage
	int _bonusDelay = 0; // +24
	Common::Array<StoneProps> _stones; // +28: the stones from down, from up
	Common::Array<CollisionObject> _collisions; // +48: the shapes of the obstacles
	CollisionObject _bonus; // +68
	bool _hasBonus = false;

	// scene63Stage_loadCommon (41BE10)
	bool loadCommon(GameVar *node);
	// scene63Stage_loadCollisionObjects (41C2F0)
	bool loadCollisionObjects(GameVar *node);
	// scene63Stage_loadSingleCollobj (41C4F0)
	bool loadSingleCollobj(GameVar *node);
	// scene63Stage_randomSpawnPoint (41BCA0): y is drawn first
	Common::Point randomSpawnPoint(int index) const;
	// scene63Stage_randomRangeA (41BCF0), scene63Stage_randomRangeB (41BD80)
	void randomSpeed(int index, float *out) const;
	void randomAcceleration(int index, float *out) const;
};

// scene63Stage_loadCommon (41BE10)
bool Stage::loadCommon(GameVar *node) {
	if (!node) {
		warning("CSc63StageProps::LoadCommonData: unable to load, pRoot is NULL!");
		warning("CSc63StageProps::LoadCommonData: unable to load, pRoot is not correct!");
		return false;
	}

	GameVar *param = node->getSubVarByName("PARAM");
	int *targets[7] = { &_scrollFirst, &_scrollSecond, &_stonesDelay, &_stonesUpDelay, &_firesDelay, &_maxDelay, &_bonusDelay };

	for (int i = 0; i < 7; i++) {
		if (!param) {
			warning("CSc63StageProps::LoadCommonData: unable to load, pRoot is not correct!");
			return false;
		}

		*targets[i] = param->getAttrAsInt("Data");
		param = param->_nextVarObj;

		if (i < 6 && !param) {
			warning("CSc63StageProps::LoadCommonData: unable to load, pRoot is not correct!");
			return false;
		}
	}

	for (; param; param = param->_nextVarObj) {
		StoneProps props;

		if (!props.load(param)) {
			warning("CSc63StageProps::LoadCommonData: unable to load stone properties data!");
			warning("CSc63StageProps::LoadCommonData: unable to load, pRoot is not correct!");
			return false;
		}

		_stones.push_back(props);
	}

	return true;
}

// scene63Stage_loadCollisionObjects (41C2F0)
bool Stage::loadCollisionObjects(GameVar *node) {
	GameVar *child = node ? node->getSubVarByName("COLLISIONOBJECT") : nullptr;

	for (; child; child = child->_nextVarObj) {
		GameVar *param = child->getSubVarByName("PARAM");

		if (!param)
			continue;

		CollisionObject object;

		if (!loadPoints(object, param)) {
			warning("CSc63StageProps::LoadCollobjData: unable to read stone data...");
			return false;
		}

		_collisions.push_back(object);
	}

	return true;
}

// scene63Stage_loadSingleCollobj (41C4F0)
bool Stage::loadSingleCollobj(GameVar *node) {
	_bonus = CollisionObject();
	_hasBonus = true;

	return loadPoints(_bonus, node->_subVars);
}

// scene63Stage_randomSpawnPoint (41BCA0)
Common::Point Stage::randomSpawnPoint(int index) const {
	// guard: the original reads the stones and divides by the size of the rectangle without a test
	if (index < 0 || index >= static_cast<int>(_stones.size()))
		return Common::Point();

	const StoneProps &props = _stones[index];
	const int height = props._bottom - props._top;
	const int width = props._right - props._left;

	if (!height || !width)
		return Common::Point(props._left, props._top);

	const int y = props._top + gameRand() % height;
	const int x = gameRand() % width;

	return Common::Point(props._left + x, y);
}

// scene63Stage_randomRangeA (41BCF0)
void Stage::randomSpeed(int index, float *out) const {
	// guard: the original reads the stones without a test
	if (index < 0 || index >= static_cast<int>(_stones.size())) {
		out[0] = out[1] = 0.0f;
		return;
	}

	const StoneProps &props = _stones[index];
	const double x = static_cast<double>(gameRand()) * (props._speedMax[0] - props._speedMin[0]) * 0.00003051850947599719 + props._speedMin[0];
	const int second = gameRand();

	out[0] = static_cast<float>(x);
	out[1] = static_cast<float>(static_cast<double>(second) * (props._speedMax[1] - props._speedMin[1]) * 0.00003051850947599719 + props._speedMin[1]);
}

// scene63Stage_randomRangeB (41BD80)
void Stage::randomAcceleration(int index, float *out) const {
	// guard: the original reads the stones without a test
	if (index < 0 || index >= static_cast<int>(_stones.size())) {
		out[0] = out[1] = 0.0f;
		return;
	}

	const StoneProps &props = _stones[index];
	const double x = static_cast<double>(gameRand()) * (props._accMax[0] - props._accMin[0]) * 0.00003051850947599719 + props._accMin[0];
	const int second = gameRand();

	out[0] = static_cast<float>(x);
	out[1] = static_cast<float>(static_cast<double>(second) * (props._accMax[1] - props._accMin[1]) * 0.00003051850947599719 + props._accMin[1]);
}

// one picture pair that scrolls down the screen (41C740 to 41C9F0, 56 bytes)
struct Layer {
	int _id1 = 0; // +0
	int _id2 = 0; // +4
	int _x = 0; // +8
	PictureObject *_front = nullptr; // +12
	PictureObject *_back = nullptr; // +16
	double _y = 0.0; // +40: the position of the front picture

	// scene63Layer_set (41C840)
	void set(int id1, int id2, int x) {
		_id1 = id1;
		_x = x;
		_id2 = id2;
		_front = nullptr;
		_back = nullptr;
	}
	// scene63Layer_dtor (41C7F0): the pictures are not drawn any more
	void hide();
	// scene63Layer_init (41C8F0)
	bool init(Scene *scene);
	// scene63Layer_isScrolledOut (41C860), scene63Layer_swap (41C880), scene63Layer_wrap (41C9D0)
	bool isScrolledOut() const;
	void swap();
	void wrap();
	// scene63Layer_scroll (41C9F0)
	void scroll(float dy);
};

// scene63Layer_dtor (41C7F0)
void Layer::hide() {
	if (_front)
		_front->_flags &= ~4;

	if (_back)
		_back->_flags &= ~4;
}

// scene63Layer_init (41C8F0)
bool Layer::init(Scene *scene) {
	_front = scene->findPictureObjectById(static_cast<uint16>(_id1), 0);
	_back = scene->findPictureObjectById(static_cast<uint16>(_id2), 0);

	if (!_front || !_back)
		return false;

	_front->setPos(_x, 600 - _front->getFullSize().y);
	_back->setPos(_x, _front->pivotY() - _back->getFullSize().y);

	_front->_flags |= 4;
	_back->_flags |= 4;
	_y = static_cast<double>(_front->pivotY());

	return true;
}

// scene63Layer_isScrolledOut (41C860)
bool Layer::isScrolledOut() const {
	return _front->pivotY() > 600;
}

// scene63Layer_swap (41C880): the front picture goes above the new front one
void Layer::swap() {
	PictureObject *old = _front;

	_front = _back;
	_back = old;

	old->setPos(_x, _front->pivotY() - old->getFullSize().y);
	_y = static_cast<double>(_front->pivotY());
}

// scene63Layer_wrap (41C9D0)
void Layer::wrap() {
	if (isScrolledOut())
		swap();
}

// scene63Layer_scroll (41C9F0)
void Layer::scroll(float dy) {
	const double moved = dy + _y;
	const int delta = static_cast<int>(static_cast<int64>(moved) - static_cast<int64>(_y));

	_y = moved;

	_front->setPos(_x, delta + _front->pivotY());
	_back->setPos(_x, delta + _back->pivotY());
}

// the scrolling background (41CA50 to 41CE30)
class Layers : public SceneObject {
public:
	Common::Array<Layer> _layers; // +12, count +16

	// scene63Layers_init (41CB40, vtable +8)
	bool init(Scene *scene) override;
	// scene63Layers_step (41CE30, vtable +20): the layers wrap, then scroll by the time
	void step(int ms) override;

	// scene63Layers_add (41CC20)
	void add(const Layer &layer);
	// scene63Layers_clear (41CDE0)
	void clear();
};

// scene63Layers_init (41CB40)
bool Layers::init(Scene *scene) {
	bool result = true;

	for (uint i = 0; i < _layers.size(); i++)
		result = _layers[i].init(scene);

	return result;
}

// scene63Layers_step (41CE30): scene63Layers_wrapAll (41CBE0), scene63Layers_scroll (41CB80)
void Layers::step(int ms) {
	for (uint i = 0; i < _layers.size(); i++)
		_layers[i].wrap();

	const float delta = static_cast<float>(static_cast<uint>(ms)) * kScrollSpeed;

	for (uint i = 0; i < _layers.size(); i++)
		_layers[i].scroll(delta);
}

// scene63Layers_add (41CC20): a new layer is made from the first three values of the other
void Layers::add(const Layer &layer) {
	Layer added;

	added.set(layer._id1, layer._id2, layer._x);
	_layers.push_back(added);
}

// scene63Layers_clear (41CDE0)
void Layers::clear() {
	for (uint i = 0; i < _layers.size(); i++)
		_layers[i].hide();

	_layers.clear();
}

// the base of the sprites of the arcade, a moving shape (41CE70 to 41D280)
class ArcadeSprite : public SceneObject {
public:
	float _x = 0.0f; // +8
	float _y = 0.0f; // +12
	Polygon _polygon; // +16
	int _hp = 1; // +40
	int _damage = 1; // +44

	// scene63Sprite_setPolygon (41CFD0)
	void setPolygon(const Polygon &polygon) { _polygon.assign(polygon); }
	// scene63Sprite_collides (41CF70)
	bool collides(const ArcadeSprite *other) const;
	// scene63Sprite_isLeftOfScreen (41D220), isRightOfScreen (41D240)
	// scene63Sprite_isAboveScreen (41D260), scene63Sprite_isBelowScreen (41D280)
	bool isLeftOfScreen() const;
	bool isRightOfScreen() const;
	bool isAboveScreen() const;
	bool isBelowScreen() const;

	// +44 scene63Sprite_setPos (41CFE0)
	virtual void setSpritePos(const Common::Point &pos);
	// +48 scene63Sprite_moveBy (41D070)
	virtual void moveBy(float dx, float dy);
	// +52 scene63Sprite_setHp (41CEE0)
	virtual void setHp(int hp) { _hp = hp; }
	// +56 scene63Sprite_wantsCollision (41D210)
	virtual bool wantsCollision() const { return true; }
	// +60 scene63Sprite_onHit (41D170)
	virtual void onHit(ArcadeSprite *other);
};

// scene63Sprite_collides (41CF70)
bool ArcadeSprite::collides(const ArcadeSprite *other) const {
	if (!rectsIntersect(_polygon._left, _polygon._top, _polygon._right, _polygon._bottom, other->_polygon._left, other->_polygon._top, other->_polygon._right, other->_polygon._bottom))
		return false;

	return _polygon.intersects(other->_polygon);
}

// scene63Sprite_isLeftOfScreen (41D220)
bool ArcadeSprite::isLeftOfScreen() const {
	return _polygon._left < g_ngi->_sceneRect.left;
}

// scene63Sprite_isRightOfScreen (41D240)
bool ArcadeSprite::isRightOfScreen() const {
	return _polygon._right > g_ngi->_sceneRect.right;
}

// scene63Sprite_isAboveScreen (41D260)
bool ArcadeSprite::isAboveScreen() const {
	return _polygon._top < g_ngi->_sceneRect.top;
}

// scene63Sprite_isBelowScreen (41D280)
bool ArcadeSprite::isBelowScreen() const {
	return _polygon._bottom > g_ngi->_sceneRect.bottom;
}

// scene63Sprite_setPos (41CFE0): the polygon moves by the difference of the rounded positions
void ArcadeSprite::setSpritePos(const Common::Point &pos) {
	_polygon.move(static_cast<int>(pos.x - roundAway(_x)), static_cast<int>(pos.y - roundAway(_y)));

	_x = static_cast<float>(pos.x);
	_y = static_cast<float>(pos.y);
}

// scene63Sprite_moveBy (41D070)
void ArcadeSprite::moveBy(float dx, float dy) {
	const float newX = dx + _x;
	const float newY = dy + _y;

	_polygon.move(static_cast<int>(roundAway(newX) - roundAway(_x)), static_cast<int>(roundAway(newY) - roundAway(_y)));

	_x = newX;
	_y = newY;
}

// scene63Sprite_onHit (41D170): the damage of the other takes the hit points, none is left: gone
void ArcadeSprite::onHit(ArcadeSprite *other) {
	setHp(_hp - other->_damage);

	if (_hp <= 0)
		sceneObject_removeAndDelete(this);
}

// a sprite with a speed and an acceleration and a copy of a picture (41D2C0 to 41D7C0)
class MovingSprite : public ArcadeSprite {
public:
	PictureObject *_picture = nullptr; // +48: the copy of the picture
	Common::Point _picturePos; // +52
	float _speed[2] = { 0.0f, 0.0f }; // +60
	float _acceleration[2] = { 0.0f, 0.0f }; // +68
	int _pictureId = 0; // +76
	byte _bounce = 0; // +80: the sides where it bounces, 1 left, 2 right, 4 top, 8 bottom

	// scene63MovingSprite_ctor (41D330), _ctorDefault (41D2C0), _setup (41D400)
	MovingSprite(int pictureId, const Common::Point &pos);
	~MovingSprite() override;
	// scene63MovingSprite_init (41D5F0)
	bool init(Scene *scene) override;
	// scene63MovingSprite_draw (41D7C0)
	void render() override;
	// scene63MovingSprite_step (41D440, vtable +20)
	void step(int ms) override;
	// scene63MovingSprite_setPos (41D750)
	void setSpritePos(const Common::Point &pos) override;
	// scene63MovingSprite_setPosFloat (41D6D0)
	void moveBy(float dx, float dy) override;
	// scene63MovingSprite_setVelocity (41D780), scene63MovingSprite_setAcceleration (41D7A0)
	void setSpeed(float x, float y) {
		_speed[0] = x;
		_speed[1] = y;
	}
	void setAcceleration(float x, float y) {
		_acceleration[0] = x;
		_acceleration[1] = y;
	}

protected:
	// scene63MovingSprite_bounce (41D4A0)
	bool bounce();
};

MovingSprite::MovingSprite(int pictureId, const Common::Point &pos) : _picturePos(pos), _pictureId(pictureId) {
}

MovingSprite::~MovingSprite() {
	delete _picture;
}

// scene63MovingSprite_init (41D5F0)
bool MovingSprite::init(Scene *scene) {
	if (_picture)
		return true;

	PictureObject *original = scene->findPictureObjectById(static_cast<uint16>(_pictureId), 0);

	if (!original)
		return false;

	_picture = new PictureObject(original);

	setSpritePos(_picturePos);

	_picture->_flags |= 4;
	_picture->setPos(_picturePos.x, _picturePos.y);

	return true;
}

// scene63MovingSprite_draw (41D7C0)
void MovingSprite::render() {
	if (_picture)
		_picture->render();
}

// scene63MovingSprite_step (41D440): the speed and the position change by the time
void MovingSprite::step(int ms) {
	const double time = static_cast<double>(static_cast<uint>(ms));
	const double speedX = time * _acceleration[0] + _speed[0];

	_speed[0] = static_cast<float>(speedX);
	_speed[1] = static_cast<float>(time * _acceleration[1] + _speed[1]);

	const float dx = static_cast<float>(speedX * time);
	const float dy = static_cast<float>(time * _speed[1]);

	bounce();
	moveBy(dx, dy);
}

// scene63MovingSprite_setPos (41D750)
void MovingSprite::setSpritePos(const Common::Point &pos) {
	ArcadeSprite::setSpritePos(pos);

	if (_picture)
		_picture->setPos(pos.x, pos.y);
}

// scene63MovingSprite_setPosFloat (41D6D0)
void MovingSprite::moveBy(float dx, float dy) {
	ArcadeSprite::moveBy(dx, dy);

	// guard: the original reads the picture copy without a test
	if (_picture)
		_picture->setPos(static_cast<int>(roundAway(_x)), static_cast<int>(roundAway(_y)));
}

// scene63MovingSprite_bounce (41D4A0): at a side of the screen the speed points inwards
bool MovingSprite::bounce() {
	bool result = false;

	if (isLeftOfScreen() && (_bounce & 1)) {
		if (_speed[0] < 0.0f)
			_speed[0] = _speed[0] * -1.0f;

		if (_acceleration[0] < 0.0f)
			_acceleration[0] = _acceleration[0] * -1.0f;

		result = true;
	}

	if (isRightOfScreen() && (_bounce & 2)) {
		if (_speed[0] > 0.0f)
			_speed[0] = _speed[0] * -1.0f;

		if (_acceleration[0] > 0.0f)
			_acceleration[0] = _acceleration[0] * -1.0f;

		result = true;
	}

	if (isAboveScreen() && (_bounce & 4)) {
		if (_speed[1] < 0.0f)
			_speed[1] = _speed[1] * -1.0f;

		if (_acceleration[1] < 0.0f)
			_acceleration[1] = _acceleration[1] * -1.0f;

		result = true;
	}

	if (isBelowScreen() && (_bounce & 8)) {
		if (_speed[1] > 0.0f)
			_speed[1] = _speed[1] * -1.0f;

		if (_acceleration[1] > 0.0f)
			_acceleration[1] = _acceleration[1] * -1.0f;

		return true;
	}

	return result;
}

// scene63_friction (41DC40): without a push the speed moves towards 0 by the time
float friction(float speed, float acceleration, int ms) {
	if (acceleration != 0.0f || speed == 0.0f)
		return speed;

	const double change = static_cast<double>(static_cast<uint>(ms)) * 0.00015000001;

	if (speed <= 0.0f)
		return static_cast<float>(change + speed);

	return static_cast<float>(speed - change);
}

// the player died (scene63Arcade_restartStage, 41B860, the tail of scene63Arcade_endStage)
void arcadePlayerDied();

// the balloon of the player (41D800 to 41DDD0)
class Aerostat : public MovingSprite {
public:
	HudBar *_bar = nullptr; // +84
	int _flags = 0; // +88
	int _timer = 0; // +92
	int _alphaStep = -20; // +96

	// scene63Aerostat_ctor (41D800)
	Aerostat(int pictureId, const Common::Point &pos);
	// scene63Aerostat_handleMessage (41D880)
	bool handleMessage(Command *cmd) override;
	// scene63Aerostat_step (41DBF0, vtable +20)
	void step(int ms) override;
	// scene63Aerostat_updateBlink (41DB60, vtable +24): the blink of the hit
	void update(int ms) override;
	// scene63Aerostat_setHp (41DDB0), _wantsCollision (41DDD0), _onHit (41DD30)
	void setHp(int hp) override;
	bool wantsCollision() const override { return !(_flags & kAerostatBlinking); }
	void onHit(ArcadeSprite *other) override;

private:
	// scene63Aerostat_onKeyDown (41D990), scene63Aerostat_onKeyUp (41DA90)
	bool onKeyDown(int key);
	bool onKeyUp(int key);
	// scene63Aerostat_clampVelocity (41DCD0)
	void clampSpeed();
};

// scene63Aerostat_ctor (41D800)
Aerostat::Aerostat(int pictureId, const Common::Point &pos) : MovingSprite(pictureId, pos) {
	setHp(5);

	_bounce = 15;
}

// scene63Aerostat_setHp (41DDB0): at most 5, the bar shows it
void Aerostat::setHp(int hp) {
	if (hp > 5)
		return;

	_hp = hp;

	if (_bar)
		_bar->setValue(hp);
}

// scene63Aerostat_handleMessage (41D880)
bool Aerostat::handleMessage(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return SceneObject::handleMessage(cmd);

	if (cmd->_messageNum == kMsgKeyDown && onKeyDown(cmd->_param))
		return true;

	if (cmd->_messageNum == kMsgKeyUp && onKeyUp(cmd->_param))
		return true;

	switch (cmd->_messageNum) {
	case MSG_SC63_STARTFADE:
		// scene63Aerostat_onStartFade (41D920): it stands still
		_acceleration[0] = 0.0f;
		_acceleration[1] = 0.0f;
		_speed[0] = 0.0f;
		_speed[1] = 0.0f;
		_flags |= kAerostatFrozen;
		return true;
	case MSG_SC63_STOPFADE:
		// scene63Aerostat_onStopFade (41D940)
		setSpritePos(Common::Point(347, 300));
		return true;
	case MSG_SC63_ENDFADE:
		// scene63Aerostat_onEndFade (41D970)
		setHp(5);
		_flags &= ~kAerostatFrozen;
		return true;
	default:
		return SceneObject::handleMessage(cmd);
	}
}

// scene63Aerostat_onKeyDown (41D990): a push and, when it stands, a first speed
bool Aerostat::onKeyDown(int key) {
	switch (key) {
	case kKeyLeft:
		_acceleration[0] = -0.0006f;

		if (_speed[0] == 0.0f)
			_speed[0] = -0.01f;

		return true;
	case kKeyUp:
		Popovich::sound_playById(SND_63_024, 0, 0, -1);

		_acceleration[1] = -0.0006f;

		if (_speed[1] == 0.0f)
			_speed[1] = -0.01f;

		return true;
	case kKeyRight:
		_acceleration[0] = 0.0006f;

		if (_speed[0] == 0.0f)
			_speed[0] = 0.01f;

		return true;
	case kKeyDown:
		Popovich::sound_playById(SND_63_025, 0, 0, -1);

		_acceleration[1] = 0.0006f;

		if (_speed[1] == 0.0f)
			_speed[1] = 0.01f;

		return true;
	default:
		return false;
	}
}

// scene63Aerostat_onKeyUp (41DA90): the push of that key ends
bool Aerostat::onKeyUp(int key) {
	switch (key) {
	case kKeyLeft:
		if (_acceleration[0] >= 0.0f)
			return false;

		_acceleration[0] = 0.0f;
		return true;
	case kKeyUp:
		if (_acceleration[1] >= 0.0f)
			return false;

		Popovich::sound_stopById(SND_63_024);

		_acceleration[1] = 0.0f;
		return true;
	case kKeyRight:
		if (_acceleration[0] <= 0.0f)
			return false;

		_acceleration[0] = 0.0f;
		return true;
	case kKeyDown:
		if (_acceleration[1] <= 0.0f)
			return false;

		Popovich::sound_stopById(SND_63_025);

		_acceleration[1] = 0.0f;
		return true;
	default:
		return false;
	}
}

// scene63Aerostat_clampVelocity (41DCD0)
void Aerostat::clampSpeed() {
	const float limit = 0.15000001f;

	if (_speed[0] <= limit) {
		if (_speed[0] < -limit)
			_speed[0] = -limit;
	} else {
		_speed[0] = limit;
	}

	if (_speed[1] <= limit) {
		if (_speed[1] < -limit)
			_speed[1] = -limit;
	} else {
		_speed[1] = limit;
	}
}

// scene63Aerostat_step (41DBF0)
void Aerostat::step(int ms) {
	if (_flags & kAerostatFrozen)
		return;

	clampSpeed();

	_speed[0] = friction(_speed[0], _acceleration[0], ms);
	_speed[1] = friction(_speed[1], _acceleration[1], ms);

	MovingSprite::step(ms);
}

// scene63Aerostat_updateBlink (41DB60): the picture blinks between 100 and 255 while the hit lasts
void Aerostat::update(int ms) {
	if (!(_flags & kAerostatBlinking))
		return;

	_timer -= ms;

	// guard: the original reads the picture copy without a test
	if (!_picture || !_picture->_picture)
		return;

	if (_timer <= 0) {
		_picture->_picture->setAlpha(255);
		_flags &= ~kAerostatBlinking;
		return;
	}

	int alpha = _alphaStep + _picture->_picture->getAlpha();

	if (alpha >= 255 || alpha <= 100) {
		alpha = 255;
		_alphaStep = -_alphaStep;
	}

	_picture->_picture->setAlpha(static_cast<byte>(alpha));
}


// scene63Aerostat_onHit (41DD30): a hit takes a point and starts the blink, the last ends the try
void Aerostat::onHit(ArcadeSprite *other) {
	if (other->_damage <= 0) {
		Popovich::sound_playById(SND_63_038, 0, 0, -1);
		return;
	}

	Popovich::sound_playById(SND_63_002, 0, 0, -1);

	if (_hp > 1) {
		ArcadeSprite::onHit(other);

		_timer = 2000;
		_flags |= kAerostatBlinking;
		_alphaStep = -20;
	} else {
		setHp(0);
		arcadePlayerDied();
	}
}

// the obstacle, a stone with the animation of the scene (41DE00 to 41E130)
class Obstacle : public MovingSprite {
public:
	int _aniId = 0; // +84
	AniObject *_ani = nullptr; // +88: the copy of the animation

	// scene63Obstacle_ctor (41DE00)
	explicit Obstacle(int pictureId);
	~Obstacle() override;
	// scene63Obstacle_init (41DE90)
	bool init(Scene *scene) override;
	// scene63Obstacle_draw (41DFD0)
	void render() override;
	// scene63Obstacle_update (41E0F0, vtable +24)
	void update(int ms) override;
	// scene63Obstacle_setPos (41E0B0), scene63Obstacle_setPosFloat (41E010)
	void setSpritePos(const Common::Point &pos) override;
	void moveBy(float dx, float dy) override;
	// scene63Obstacle_onHit (41E130)
	void onHit(ArcadeSprite *other) override;
	// scene63Obstacle_setAniId (41E0E0)
	void setAniId(int aniId) { _aniId = aniId; }
};

Obstacle::Obstacle(int pictureId) : MovingSprite(pictureId, Common::Point()) {
	_bounce = 3;
}

Obstacle::~Obstacle() {
	delete _ani;
}

// scene63Obstacle_init (41DE90)
bool Obstacle::init(Scene *scene) {
	if (!_aniId)
		return MovingSprite::init(scene);

	if (_ani)
		return true;

	AniObject *original = scene->findAniObjectById(_aniId, -1);

	if (!original)
		return false;

	_ani = new AniObject(original);

	Movement *movement = _ani->getMovementByIndex(1);

	if (movement)
		_ani->startAnimEx(static_cast<uint16>(movement->_id), g_ngi->_globalMessageQueueList->compact(), -1, -1);

	setSpritePos(_picturePos);

	_ani->setFlags(_ani->_flags | 4);
	_ani->setPos(_picturePos.x, _picturePos.y);

	return true;
}

// scene63Obstacle_draw (41DFD0)
void Obstacle::render() {
	if (!_aniId) {
		MovingSprite::render();
		return;
	}

	if (_ani)
		_ani->render();
}

// scene63Obstacle_update (41E0F0): the animation plays, at its end the obstacle is gone
void Obstacle::update(int ms) {
	if (!_ani)
		return;

	_ani->update(ms);

	if (!_ani->currMovement())
		sceneObject_removeAndDelete(this);
}

// scene63Obstacle_setPos (41E0B0)
void Obstacle::setSpritePos(const Common::Point &pos) {
	MovingSprite::setSpritePos(pos);

	if (_ani)
		_ani->setPos(pos.x, pos.y);
}

// scene63Obstacle_setPosFloat (41E010)
void Obstacle::moveBy(float dx, float dy) {
	if (!_aniId) {
		MovingSprite::moveBy(dx, dy);
		return;
	}

	ArcadeSprite::moveBy(dx, dy);

	if (_ani)
		_ani->setPos(static_cast<int>(roundAway(_x)), static_cast<int>(roundAway(_y)));
}

// scene63Obstacle_onHit (41E130): the animation goes on with its last movement
void Obstacle::onHit(ArcadeSprite *other) {
	if (!_ani) {
		ArcadeSprite::onHit(other);
		return;
	}

	if (!_ani->_animExFlag)
		return;

	_ani->stopMovementClearAnimEx();

	if (_ani->_movements.empty())
		return;

	Movement *first = _ani->_movements.front();
	Movement *last = _ani->_movements.back();

	if (first != last && last)
		_ani->startMovement(static_cast<uint16>(last->_id), 0, -1);
}

// the bonus that gives a hit point (41E1B0 to 41E1E0)
class Bonus : public MovingSprite {
public:
	// scene63Bonus_ctor (41E1B0)
	explicit Bonus(int pictureId) : MovingSprite(pictureId, Common::Point()) {
		_damage = 0;
	}
	// scene63Bonus_onCollide (41E1E0)
	void onHit(ArcadeSprite *other) override;
};

// scene63Bonus_onCollide (41E1E0)
void Bonus::onHit(ArcadeSprite *other) {
	other->setHp(other->_hp + 1);

	sceneObject_removeAndDelete(this);
}

// the arcade controller (41A940 to 41BAB0): stage, spawn timers, collisions and fade
class Arcade : public SceneObject {
public:
	int _rect[4] = { 0, -200, 800, 800 }; // +8: the sprites outside of it are gone
	int _timers[3] = { 0, 0, 0 }; // +24: the stones from down, from up, the bonus
	int _stageTime = 0; // +36
	Stage _stage; // +40
	int _stageIndex = 0; // +136
	PictureObject *_fadePicture = nullptr; // +140
	PictureObject *_indicator = nullptr; // +144: the position in the stage
	byte _alpha = 0; // +148
	int _fadeFlags = 0; // +152

	~Arcade() override;
	// scene63Arcade_init (41A9F0)
	bool init(Scene *scene) override;
	// scene63Arcade_draw (41BAB0)
	void render() override;
	// scene63Arcade_handleMessage (41AF40)
	bool handleMessage(Command *cmd) override;
	// scene63Arcade_step (41AEF0, vtable +20)
	void step(int ms) override;
	// scene63Arcade_update (41AF10, vtable +24)
	void update(int ms) override;

	// scene63Arcade_endStage (41B830), scene63Arcade_restartStage (41B860): the player is down
	void endStage();
	void restartStage();

private:
	// scene63Arcade_loadData (41AB40), scene63Arcade_startStage (41AC60)
	bool loadData();
	bool startStage();
	// scene63Arcade_startFade (41BA10), scene63Arcade_fadeStep (41B890)
	void startFade();
	void fadeStep();
	// scene63Arcade_removeObject (41AFA0), _cullObjects (41B0A0), _collisionPass (41AFF0)
	void removeObject(uint index);
	void cullObjects();
	bool collisionPass();
	// scene63Arcade_createSprite (41B100), _spawnBonus (41B260), _spawnObstacleAt (41B480)
	MovingSprite *createSprite(const CollisionObject *object, int kind);
	MovingSprite *spawnBonus(const CollisionObject *object);
	Obstacle *spawnObstacleAt(const CollisionObject *object, int side);
	// scene63Arcade_spawnObstacle (41B580), scene63Arcade_spawnTick (41B740)
	void spawnObstacle(int side, int timerIndex, int interval);
	void spawnTick(int ms);
	// the message of the fade for the objects of the scene
	void sendFadeMessage(int message);
};

Arcade::~Arcade() {
	delete _fadePicture;
}

// scene63Arcade_init (41A9F0): the black picture for the fade, the data and the first stage
bool Arcade::init(Scene *scene) {
	Bitmap *bitmap = new Bitmap();

	bitmap->_x = 0;
	bitmap->_y = 0;
	bitmap->_width = 800;
	bitmap->_height = 600;
	bitmap->_type = MKTAG('C', 'B', 0x88, 0x88);
	bitmap->_dataSize = 4 * 800 * 600;
	bitmap->_surface = new Graphics::ManagedSurface();
	bitmap->_surface->create(800, 600, Graphics::PixelFormat(4, 8, 8, 8, 8, 16, 8, 0, 24));
	bitmap->_surface->fillRect(Common::Rect(0, 0, 800, 600), 0xFF000000);

	_fadePicture = new PictureObject(bitmap);
	_fadePicture->_z = -100.0f;
	_fadePicture->setPos(0, 0);
	_fadePicture->setHome(0, 0);
	_fadePicture->_flags |= 4;
	_fadePicture->_picture->setFlag1(true);
	_fadePicture->_picture->setAlpha(_alpha);
	_fadePicture->_flags &= ~4;

	_indicator = scene->findPictureObjectById(PIC_SC63_INDI_BLOCK, 0);

	loadData();
	startStage();

	return true;
}

// scene63Arcade_draw (41BAB0)
void Arcade::render() {
	if (_fadePicture->_flags & 4)
		_fadePicture->render();
}

// scene63Arcade_loadData (41AB40): sc_63_Arcade.xml
bool Arcade::loadData() {
	GameVar *root = Popovich::var_loadXml("sc_63_Arcade.xml", "gameobj.h");

	if (!root) {
		warning("cannot find arcade xml file %s!", "sc_63_Arcade.xml");
		return false;
	}

	GameVar *common = root->getSubVarByName("COMMON");
	GameVar *node = common ? common->getSubVarByName("STAGE") : nullptr;

	// guard: the original has room for one stage only and writes behind it
	if (node) {
		if (!_stage.loadCommon(node)) {
			warning("CSc63ArcadeController::InitData: loading common data failed, stage number %i", 0);
			delete root;
			return false;
		}
	}

	GameVar *collisions = root->getSubVarByName("COLLISIONOBJECTS");
	GameVar *collisionStage = collisions ? collisions->getSubVarByName("STAGE") : nullptr;

	if (collisionStage) {
		if (!_stage.loadCollisionObjects(collisionStage)) {
			warning("CSc63ArcadeController::InitData: loading collobj data failed, stage number %i", 0);
			delete root;
			return false;
		}
	}

	GameVar *bonus = collisions ? collisions->getSubVarByName("COLLISIONOBJECT") : nullptr;

	if (bonus)
		_stage.loadSingleCollobj(bonus);

	delete root;

	return true;
}

// scene63Arcade_startStage (41AC60): the layers of the stage, the sprites of the last are gone
bool Arcade::startStage() {
	// guard: the original reads the list without a test
	if (sceneObjects().size() <= kObjectLayers)
		return false;

	Layers *layers = static_cast<Layers *>(sceneObjects()[kObjectLayers]);
	Layer layer;

	layers->clear();

	layer.set(_stage._scrollFirst, _stage._scrollSecond, 0);
	layers->add(layer);

	// guard: the current scene is none at the boot, the init of the scene follows
	if (g_ngi->_currentScene)
		layers->init(g_ngi->_currentScene);

	while (sceneObjects().size() > kFirstSprite)
		removeObject(kFirstSprite);

	_timers[0] = 0;
	_timers[1] = 0;
	_timers[2] = 0;
	_stageTime = _stage._maxDelay;

	if (_stageIndex == 1) {
		Popovich::sound_stopById(SND_63_003);
		Popovich::sound_playById(SND_63_026, 1, 0, -1);

		BehaviorController_replaceMoveId(g_ngi->_behaviorManager.get(), SND_63_004, SND_63_028);
		BehaviorController_replaceMoveId(g_ngi->_behaviorManager.get(), SND_63_005, SND_63_030);
		BehaviorController_replaceMoveId(g_ngi->_behaviorManager.get(), SND_63_006, SND_63_032);
		BehaviorController_replaceMoveId(g_ngi->_behaviorManager.get(), SND_63_007, SND_63_034);
		BehaviorController_replaceMoveId(g_ngi->_behaviorManager.get(), SND_63_008, SND_63_036);
	} else if (_stageIndex == 2) {
		Popovich::sound_stopById(SND_63_026);
		Popovich::sound_playById(SND_63_027, 1, 0, -1);

		BehaviorController_replaceMoveId(g_ngi->_behaviorManager.get(), SND_63_028, SND_63_029);
		BehaviorController_replaceMoveId(g_ngi->_behaviorManager.get(), SND_63_030, SND_63_031);
		BehaviorController_replaceMoveId(g_ngi->_behaviorManager.get(), SND_63_032, SND_63_033);
		BehaviorController_replaceMoveId(g_ngi->_behaviorManager.get(), SND_63_034, SND_63_035);
		BehaviorController_replaceMoveId(g_ngi->_behaviorManager.get(), SND_63_036, SND_63_037);
	}

	return true;
}

// scene63Arcade_handleMessage (41AF40)
bool Arcade::handleMessage(Command *cmd) {
	if (!SceneObject::handleMessage(cmd) && cmd->_cmd == kCmdMessage) {
		if (cmd->_messageNum == MSG_SC63_SKIP) {
			_stageIndex = 1;
			endStage();

			return true;
		}

		if (cmd->_messageNum == MSG_SC63_STOPFADE) {
			startStage();

			return true;
		}
	}

	return false;
}

// scene63Arcade_step (41AEF0)
void Arcade::step(int ms) {
	if (!(_fadeFlags & (kFadeIn | kFadeOut)))
		collisionPass();
}

// scene63Arcade_update (41AF10)
void Arcade::update(int ms) {
	if (_fadeFlags & (kFadeIn | kFadeOut)) {
		fadeStep();
		return;
	}

	cullObjects();
	spawnTick(ms);
}

// scene63Arcade_removeObject (41AFA0)
void Arcade::removeObject(uint index) {
	delete sceneObjects()[index];
	sceneObjects().remove_at(index);
}

// scene63Arcade_cullObjects (41B0A0): what left the screen area is gone
void Arcade::cullObjects() {
	for (uint i = kFirstSprite; i < sceneObjects().size(); i++) {
		const ArcadeSprite *sprite = static_cast<ArcadeSprite *>(sceneObjects()[i]);
		const Polygon &polygon = sprite->_polygon;

		if (!rectsIntersect(_rect[0], _rect[1], _rect[2], _rect[3], polygon._left, polygon._top, polygon._right, polygon._bottom)) {
			removeObject(i);
			i--;
		}
	}
}

// scene63Arcade_collisionPass (41AFF0): the aerostat against the other sprites
bool Arcade::collisionPass() {
	bool result = false;

	if (sceneObjects().size() <= kFirstSprite)
		return false;

	ArcadeSprite *aerostat = static_cast<ArcadeSprite *>(sceneObjects()[kObjectAerostat]);

	for (uint i = kFirstSprite; i < sceneObjects().size(); i++) {
		ArcadeSprite *other = static_cast<ArcadeSprite *>(sceneObjects()[i]);

		if (aerostat->collides(other)) {
			// scene63Arcade_collide (41B060)
			if (aerostat->wantsCollision())
				aerostat->onHit(other);

			if (other->wantsCollision())
				other->onHit(aerostat);

			result = true;
		}
	}

	return result;
}

// scene63Arcade_createSprite (41B100): an obstacle only by a chance of 5 percent, the bonus always
MovingSprite *Arcade::createSprite(const CollisionObject *object, int kind) {
	const bool chance = static_cast<double>(gameRand()) * 0.00003051850947599719 >= 0.05000000074505806;

	if (chance && kind != 1)
		return nullptr;

	// guard: the original reads the shape without a test
	if (!object)
		return nullptr;

	MovingSprite *sprite;

	if (kind == 0)
		sprite = new Obstacle(object->_visId);
	else if (kind == 1)
		sprite = new Bonus(object->_visId);
	else
		return nullptr;

	Polygon polygon(object->_points.size());

	for (uint i = 0; i < object->_points.size(); i++)
		polygon._points[i] = object->_points[i];

	polygon.close();
	sprite->setPolygon(polygon);
	sprite->init(g_ngi->_currentScene);

	return sprite;
}

// scene63Arcade_spawnBonus (41B260)
MovingSprite *Arcade::spawnBonus(const CollisionObject *object) {
	MovingSprite *sprite = createSprite(object, 1);

	if (!sprite)
		return nullptr;

	sprite->setSpritePos(_stage.randomSpawnPoint(1));

	// guard: the original reads the stones without a test
	if (_stage._stones.size() > 1) {
		const StoneProps &props = _stage._stones[1];

		sprite->setSpeed(props._speedMin[0], props._speedMin[1]);
		sprite->setAcceleration(props._accMin[0], props._accMin[1]);
	}

	sceneObjects().push_back(sprite);
	_timers[2] = _stage._bonusDelay;

	return sprite;
}

// scene63Arcade_spawnObstacleAt (41B480): a stone at the side, in one of the seven columns
Obstacle *Arcade::spawnObstacleAt(const CollisionObject *object, int side) {
	MovingSprite *sprite = createSprite(object, 0);

	if (!sprite)
		return nullptr;

	Obstacle *obstacle = static_cast<Obstacle *>(sprite);

	if (!obstacle->_picture) {
		obstacle->setAniId(obstacle->_pictureId);
		obstacle->init(g_ngi->_currentScene);
	}

	Common::Point pos = _stage.randomSpawnPoint(side);
	const int column = 25 * (gameRand() % 7 + 1);

	pos.x = 4 * column;
	obstacle->setSpritePos(pos);

	float values[2];

	_stage.randomSpeed(side, values);
	obstacle->setSpeed(values[0], values[1]);

	_stage.randomAcceleration(side, values);
	obstacle->setAcceleration(values[0], values[1]);

	return obstacle;
}

// scene63Arcade_spawnObstacle (41B580): the shape of the stone is a random one of the stage
void Arcade::spawnObstacle(int side, int timerIndex, int interval) {
	const int count = _stage._collisions.size();

	// guard: the original divides by the count without a test
	if (count <= 0)
		return;

	const int pick = gameRand() % count;
	Obstacle *obstacle = spawnObstacleAt(&_stage._collisions[pick], side);

	if (obstacle) {
		sceneObjects().push_back(obstacle);
		_timers[timerIndex] = interval;
	}
}

// scene63Arcade_spawnTick (41B740): the timers of the spawns and of the stage
void Arcade::spawnTick(int ms) {
	if (_timers[0] <= 0)
		spawnObstacle(0, 0, _stage._stonesDelay);
	else
		_timers[0] -= ms;

	if (_timers[1] <= 0)
		spawnObstacle(1, 1, _stage._stonesUpDelay);
	else
		_timers[1] -= ms;

	if (_timers[2] <= 0)
		spawnBonus(_stage._hasBonus ? &_stage._bonus : nullptr);
	else
		_timers[2] -= ms;

	if (_stageTime <= 0) {
		endStage();
		return;
	}

	_stageTime -= ms;

	// guard: the original has the picture of the indicator without a test
	if (_indicator && _stage._maxDelay)
		_indicator->setPos(763, static_cast<int>(static_cast<int64>(static_cast<double>(_stageTime) / static_cast<double>(_stage._maxDelay) * 502.0 + 34.0)));
}

// scene63Arcade_endStage (41B830): the next stage, there is none: the scene starts again
void Arcade::endStage() {
	_stageIndex++;

	if (_stageIndex >= 1) {
		g_ngi->_gameLoader->preloadScene(SC_63, SC_63);
		return;
	}

	restartStage();
}

// scene63Arcade_restartStage (41B860): the indicator goes down, the fade starts
void Arcade::restartStage() {
	// guard: the original has the picture of the indicator without a test
	if (_indicator)
		_indicator->setPos(763, 536);

	startFade();
}

// the message of the fade for the modal or the scene objects (Command_handle 401930)
void Arcade::sendFadeMessage(int message) {
	Command *cmd = new Command(0, kCmdMessage, message, 0, 0, 0, 1, 0, 0, 0);

	cmd->_excFlags |= 2;
	cmd->handle();
}

// scene63Arcade_startFade (41BA10)
void Arcade::startFade() {
	sendFadeMessage(MSG_SC63_STARTFADE);

	_fadeFlags |= kFadeIn;
	_fadePicture->_flags |= 4;
}

// scene63Arcade_fadeStep (41B890): the alpha goes up by 3 to 255, the stage starts, then down
void Arcade::fadeStep() {
	if ((_fadeFlags & kFadeIn) && _alpha == 0xFF) {
		sendFadeMessage(MSG_SC63_STOPFADE);

		_fadeFlags = (_fadeFlags & ~(kFadeIn | kFadeOut)) | kFadeOut;
	} else if ((_fadeFlags & kFadeOut) && _alpha == 0) {
		sendFadeMessage(MSG_SC63_ENDFADE);

		_fadePicture->_flags &= ~4;
		_fadeFlags &= ~(kFadeIn | kFadeOut);
	}

	if (_fadeFlags & kFadeIn)
		_alpha += 3;
	else if (_fadeFlags & kFadeOut)
		_alpha -= 3;

	_fadePicture->_picture->setAlpha(_alpha);
}

// scene63Arcade_restartStage (41B860) for the aerostat: the fade of the lost try
void arcadePlayerDied() {
	// guard: the original reads the list without a test
	if (sceneObjects().size() > kObjectArcade)
		static_cast<Arcade *>(sceneObjects()[kObjectArcade])->restartStage();
}

} // End of anonymous namespace

// scene63_initScene (41A6C0): bar, controller, layers, hint and the aerostat
void scene63_initScene(Scene *scene, const Entrance &entrance) {
	HudBar *bar = new HudBar(ANI_BAR_HOR_1, 250, 550, 0);

	sceneObjects().push_back(bar);
	sceneObjects().push_back(new Arcade());
	sceneObjects().push_back(new Layers());
	sceneObjects().push_back(new Hint(3));

	Aerostat *aerostat = new Aerostat(PIC_SC63_AEROSTAT, Common::Point(347, 300));
	Polygon shape(7);

	for (int i = 0; i < 7; i++) {
		shape._points[i]._x = kAerostatShape[i][0];
		shape._points[i]._y = kAerostatShape[i][1];
		shape._points[i]._z = kAerostatShape[i][2];
	}

	shape.close();
	aerostat->setPolygon(shape);

	sceneObjects().push_back(aerostat);

	aerostat->_bar = bar;
	aerostat->setHp(aerostat->_hp);

	g_lastClocks = g_system->getMillis();
}

// sceneHandler63 (41A680)
int sceneHandler63(Command *cmd) {
	if (cmd->_cmd == kCmdMessage && !g_ngi->_modalObject) {
		for (uint i = 0; i < sceneObjects().size(); i++)
			sceneObjects()[i]->handleMessage(cmd);
	}

	return 0;
}

// scene63_draw (41A560): the objects are drawn, the time since the last frame steps them
void scene63_draw() {
	for (uint i = 2; i < sceneObjects().size(); i++)
		sceneObjects()[i]->render();

	// guard: the original reads the first two without a test
	if (sceneObjects().size() > 1)
		sceneObjects()[1]->render();

	if (!sceneObjects().empty())
		sceneObjects()[0]->render();

	const int64 now = g_system->getMillis();

	if (g_ngi->_modalObject) {
		g_lastClocks = now;
		return;
	}

	const int64 elapsed = static_cast<int64>(static_cast<double>(1000 * (now - g_lastClocks)) / kClocksPerSecond);

	if (elapsed < 1000) {
		for (uint i = 0; i < sceneObjects().size(); i++)
			sceneObjects()[i]->step(static_cast<int>(elapsed));
	}

	g_lastClocks = now;
}

} // End of namespace Dobrynya

} // End of namespace NGI
