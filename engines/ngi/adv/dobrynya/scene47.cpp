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

#include "common/algorithm.h"

#include "ngi/adv/dobrynya/scenesc.h"

namespace NGI {

namespace Dobrynya {

namespace {

// The ids of the authors (gameobj.h)
enum {
	// consts begin
	SC_46 = 346,
	SC_47 = 347,
	ANI_INV_APPLES = 6062,
	MV_ELI_SC47_GO_LF = 6085,
	MV_ELI_SC47_GO_RT = 6087,
	MV_ELI_SC47_FR_RT = 6089,
	MV_ELI_SC47_FR_LF = 6091,
	PIC_SC47_APPLE_1 = 6144,
	PIC_SC47_APPLE_2 = 6145,
	MV_ELI_SC47_LOOSE_LF = 6146,
	MV_ELI_SC47_LOOSE_RT = 6148,
	SND_47_009 = 7477,
	SND_47_010 = 7478,
	PIC_SC47_SAPOG_1 = 8348,
	PIC_SC47_SAPOG_2 = 8349,
	PIC_SC47_BOTTLE = 8350,
	PIC_SC47_MOLOT = 8351,
	ANI_SC47_APPLES = 8363,
	MV_SC47_APPLES = 8364,
	SND_47_017 = 8379,
	SND_47_018 = 8380,
	SND_47_019 = 8381,
	SND_47_020 = 8382,
	SND_47_021 = 8383,
	SND_47_022 = 8384,
	// consts end
	// local begin
	// local end
};

const char kVar_Storozh[] = "\xD1\xF2\xEE\xF0\xEE\xE6"; // Сторож
const char kVar_Torgovec[] = "\xD2\xEE\xF0\xE3\xEE\xE2\xE5\xF6"; // Торговец
const char kVar_Dobrynya[] = "\xC4\xEE\xE1\xF0\xFB\xED\xFF"; // Добрыня

// scene47_initFallRect (416560): the play area of the falling objects
Common::Rect fallRect() {
	return Common::Rect(50, 0, 750, 520);
}

// scene47_initCatchRectLeft (416A10), scene47_initCatchRectRight (416A50): relative to Eli
Common::Rect catchRectLeft() {
	return Common::Rect(-48, -75, -10, 0);
}

Common::Rect catchRectRight() {
	return Common::Rect(12, -75, 46, 0);
}

// scene47_win (416D80): the apples are in the inventory
void scene47_win() {
	Inventory2 *inventory = getGameLoaderInventory();

	inventory->addItem(ANI_INV_APPLES, 1);
	inventory->recalcItemPos();

	Popovich::logicVar_set(kVar_Storozh, 2);
	Popovich::logicVar_set(kVar_Torgovec, 0);
	Popovich::logicVar_set(kVar_Dobrynya, 34);

	g_ngi->_gameLoader->preloadScene(SC_47, SC_46);
}

// The falling object (0x20, vtable 482DB4): an apple, or junk that makes Eli stumble
class FallingObject : public SceneObject {
public:
	// scene47_fallingCtor (4165B0)
	explicit FallingObject(int kind) : _kind(kind) {}
	// scene47_fallingDtor (4165E0): the picture leaves the scene
	~FallingObject() override;

	// scene47_fallingInit (416640): it is also called by the controller, not only by doSetScene
	bool init(Scene *scene) override;
	// scene47_fallingUpdate (4168E0)
	void update(int elapsed) override;

	// scene47_fallingIsInRect (416990)
	bool isInRect(const Common::Rect &rect) const;

	int _soundLeave = 0; // +8: plays when the object leaves the play area
	int _soundCatch = 0; // +12: plays when it is caught
	PictureObject *_picture = nullptr; // +16
	float _velocity = 0.0f; // +20
	float _acceleration = 0.0f; // +24
	int _kind; // +28: flag 1 is junk

private:
	// scene47_randomSpawnPos (4169B0)
	static Common::Point randomSpawnPos();
};

FallingObject::~FallingObject() {
	Scene *scene = g_ngi->_currentScene;

	// Scene_removeAndDeletePicture (42D630): deletes the picture only if the scene holds it
	if (scene && Common::find(scene->_pictureObjects.begin(), scene->_pictureObjects.end(), _picture) != scene->_pictureObjects.end()) {
		scene->removePicture(_picture);
		delete _picture;
	}
}

bool FallingObject::init(Scene *scene) {
	PictureObject *source;

	if (!(_kind & 1)) {
		if (!(sceneRand() & 1))
			source = scene->findPictureObjectById(PIC_SC47_APPLE_1, 0);
		else
			source = scene->findPictureObjectById(PIC_SC47_APPLE_2, 0);

		_soundLeave = SND_47_009;
		_soundCatch = SND_47_010;
	} else {
		switch (sceneRand() % 4) {
		case 0:
			source = scene->findPictureObjectById(PIC_SC47_SAPOG_1, 0);
			_soundLeave = SND_47_017;
			_soundCatch = SND_47_018;
			break;
		case 1:
			source = scene->findPictureObjectById(PIC_SC47_SAPOG_2, 0);
			_soundLeave = SND_47_017;
			_soundCatch = SND_47_018;
			break;
		case 2:
			source = scene->findPictureObjectById(PIC_SC47_BOTTLE, 0);
			_soundLeave = SND_47_019;
			_soundCatch = SND_47_020;
			break;
		default:
			source = scene->findPictureObjectById(PIC_SC47_MOLOT, 0);
			_soundLeave = SND_47_021;
			_soundCatch = SND_47_022;
			break;
		}
	}

	_picture = new PictureObject(source);
	_picture->_picture->setFlag1(true);
	_picture->setFlags(4);

	const Common::Point pos = randomSpawnPos();

	_picture->setPos(pos.x, pos.y);

	_velocity = static_cast<float>(static_cast<double>(sceneRand()) * 0.0000061037022);
	_acceleration = 0.0005f;

	scene->Background::addPicture(_picture);

	return true;
}

void FallingObject::update(int elapsed) {
	if (!fallRect().contains(Common::Point(_picture->pivotX(), _picture->pivotY())))
		return;

	const double dt = elapsed;

	_velocity = static_cast<float>(dt * _acceleration + _velocity);

	const int x = _picture->pivotX();
	const int y = static_cast<int>(static_cast<double>(_picture->pivotY()) + static_cast<float>(dt) * _velocity);

	_picture->setPos(x, y);

	if (!fallRect().contains(Common::Point(_picture->pivotX(), _picture->pivotY())))
		Popovich::sound_playById(_soundLeave, 0, 0, -1);
}

bool FallingObject::isInRect(const Common::Rect &rect) const {
	return rect.contains(Common::Point(_picture->pivotX(), _picture->pivotY()));
}

Common::Point FallingObject::randomSpawnPos() {
	const int x = fallRect().left + sceneRand() % (fallRect().right - fallRect().left);
	const int y = fallRect().top + sceneRand() % 200;

	return Common::Point(x, y);
}

// Eli with the basket (0x28, vtable 482E24): the keys walk him along the floor
class EliWalker : public SceneObject {
public:
	enum {
		kWalkLeft = 1,
		kWalkRight = 2,
		kHit = 4
	};

	AniObject *_ani = nullptr; // +8
	int _flags = 0; // +12

	// scene47_eliWalkCtor (417240)
	EliWalker() {}

	// scene47_eliWalkInit (4172A0)
	bool init(Scene *scene) override;
	// scene47_eliWalkHandleMessage (4172F0)
	bool handleMessage(Command *cmd) override;
	// scene47_eliWalkUpdate (417370)
	void update(int elapsed) override;
	// The slots of the original that the walker takes for its own: vtable +32, +28, +36, +40
	void onLeftDown() override { startLeft(); }
	void onLeftUp() override { stopLeft(); }
	void onRightDown() override { startRight(); }
	void onRightUp() override { stopRight(); }

	// scene47_eliHitLeft (417550), scene47_eliHitRight (417590)
	void hitLeft();
	void hitRight();

private:
	// scene47_eliWalkStartLeft (4173E0), StopLeft (417450), StartRight (417490), StopRight (417510)
	void startLeft();
	void stopLeft();
	void startRight();
	void stopRight();
	// scene47_eliSnap (4175D0): the floor line, no movement
	void snap();

	int _goLeftId = 0; // +16
	int _goRightId = 0; // +20
	int _freezeLeftId = 0; // +24
	int _freezeRightId = 0; // +28
	int _looseLeftId = 0; // +32
	int _looseRightId = 0; // +36
};

bool EliWalker::init(Scene *scene) {
	_ani = g_eliAni;
	_goLeftId = MV_ELI_SC47_GO_LF;
	_goRightId = MV_ELI_SC47_GO_RT;
	_freezeLeftId = MV_ELI_SC47_FR_LF;
	_freezeRightId = MV_ELI_SC47_FR_RT;
	_looseLeftId = MV_ELI_SC47_LOOSE_LF;
	_looseRightId = MV_ELI_SC47_LOOSE_RT;
	_flags = 0;

	return true;
}

bool EliWalker::handleMessage(Command *cmd) {
	const bool result = SceneObject::handleMessage(cmd);

	if (cmd->_messageNum == kMsgKeyDown) {
		if (cmd->_param == 37) {
			startLeft();
			return true;
		}

		if (cmd->_param == 39) {
			startRight();
			return true;
		}
	} else if (cmd->_messageNum == kMsgKeyUp) {
		if (cmd->_param == 37) {
			stopLeft();
			return true;
		}

		if (cmd->_param == 39) {
			stopRight();
			return true;
		}
	}

	return result;
}

void EliWalker::update(int elapsed) {
	if (!(_flags & (kWalkLeft | kWalkRight)))
		return;

	if (_ani->getPosX() >= 50) {
		if (_ani->getPosX() > 750) {
			stopRight();
			_ani->setPos(700, _ani->getPosY());
		}
	} else {
		stopLeft();
		_ani->setPos(100, _ani->getPosY());
	}
}

void EliWalker::startLeft() {
	if (_flags & kHit)
		_flags &= ~kHit;

	snap();

	if (_ani->getPosX() <= 50) {
		_ani->setPos(100, _ani->getPosY());
	} else {
		_ani->startAnimEx(_goLeftId, g_ngi->_globalMessageQueueList->compact(), -1, -1);
		_flags = (_flags & ~3) | kWalkLeft;
	}
}

void EliWalker::stopLeft() {
	if (_flags & kWalkLeft) {
		snap();
		_ani->startMovement(_freezeLeftId, g_ngi->_globalMessageQueueList->compact(), -1);
		_flags &= ~kWalkLeft;
	}
}

void EliWalker::startRight() {
	if (_flags & kHit)
		_flags &= ~kHit;

	snap();

	if (_ani->getPosX() >= 750) {
		snap();
		_ani->setPos(700, _ani->getPosY());
	} else {
		_ani->startAnimEx(_goRightId, g_ngi->_globalMessageQueueList->compact(), -1, -1);
		_flags = (_flags & ~3) | kWalkRight;
	}
}

void EliWalker::stopRight() {
	if (_flags & kWalkRight) {
		snap();
		_ani->startMovement(_freezeRightId, g_ngi->_globalMessageQueueList->compact(), -1);
		_flags &= ~kWalkRight;
	}
}

void EliWalker::hitLeft() {
	if (!(_flags & kHit)) {
		snap();
		_ani->startMovement(_looseLeftId, g_ngi->_globalMessageQueueList->compact(), -1);
		_flags = (_flags & ~7) | kHit;
	}
}

void EliWalker::hitRight() {
	if (!(_flags & kHit)) {
		snap();
		_ani->startMovement(_looseRightId, g_ngi->_globalMessageQueueList->compact(), -1);
		_flags = (_flags & ~7) | kHit;
	}
}

void EliWalker::snap() {
	_ani->setPos(_ani->getPos().x, 480);
	_ani->stopMovementClearAnimEx();
}

// The apple game (0x58, vtable 482DE4): the objects fall, Eli catches 20 apples
class AppleGame : public SceneObject {
public:
	// scene47_applesCtor (416A80)
	AppleGame() {}
	// scene47_applesDtor (416B10)
	~AppleGame() override;

	// the draw slot (416CA0): the pile of apples
	void render() override;
	// scene47_applesInit (416B90)
	bool init(Scene *scene) override;
	// scene47_applesHandleMessage (416CB0)
	bool handleMessage(Command *cmd) override;
	// scene47_applesUpdate (416CE0)
	void update(int elapsed) override;

private:
	// scene47_spawnFalling (416DE0), scene47_checkCatch (417070)
	void spawnFalling();
	void checkCatch();
	// the object at the index leaves the list and is deleted
	void removeFalling(uint index);

	AniObject *_pile = nullptr; // +8
	int _caughtRight = 0; // +12
	int _caughtLeft = 0; // +16
	int _timer = 0; // +52
	int _spawnPeriod = 600; // +56
	int _junkPercent = 20; // +60
	Common::Array<FallingObject *> _falling; // +64
	EliWalker *_walker = nullptr; // +84
};

AppleGame::~AppleGame() {
	delete _pile;
}

void AppleGame::render() {
	if (_pile)
		_pile->render();
}

bool AppleGame::init(Scene *scene) {
	_walker = new EliWalker();
	sceneObjects().push_back(_walker);

	_pile = new AniObject(scene->findAniObjectById(ANI_SC47_APPLES, -1));
	_pile->setFlags(_pile->_flags | 4);
	_pile->startMovement(MV_SC47_APPLES, 0, -1);
	_pile->setPos(250, 25);

	return true;
}

bool AppleGame::handleMessage(Command *cmd) {
	const bool result = SceneObject::handleMessage(cmd);

	if (cmd->_messageNum == 109) {
		scene47_win();
		return true;
	}

	return result;
}

void AppleGame::update(int elapsed) {
	_timer += elapsed;

	if (_timer > _spawnPeriod) {
		spawnFalling();
		_timer = 0;
	}

	if (_falling.size() > 50) {
		FallingObject *oldest = _falling[0];

		_falling.remove_at(0);
		sceneObject_removeAndDelete(oldest);
	}

	if (!(_walker->_flags & 3))
		checkCatch();

	const int caught = _caughtRight + _caughtLeft;

	if (caught >= 20)
		scene47_win();
	else if (_pile->currMovement())
		_pile->currMovement()->setCurFrame(caught / 2);
}

void AppleGame::spawnFalling() {
	FallingObject *object;

	if (_junkPercent >= sceneRand() % 100)
		object = new FallingObject(1);
	else
		object = new FallingObject(0);

	object->init(g_ngi->_currentScene);

	_falling.push_back(object);
	sceneObjects().push_back(object);
}

void AppleGame::removeFalling(uint index) {
	FallingObject *object = _falling[index];

	_falling.remove_at(index);
	sceneObject_removeAndDelete(object);
}

void AppleGame::checkCatch() {
	const Common::Point eli = _walker->_ani->getPos();
	Common::Rect left = catchRectLeft();
	Common::Rect right = catchRectRight();

	left.translate(eli.x, eli.y);
	right.translate(eli.x, eli.y);

	uint i = 0;

	if (_falling.empty())
		return;

	while (true) {
		FallingObject *object = _falling[i];

		if (object->isInRect(left)) {
			if (object->_kind & 1) {
				_caughtRight = 0;
				_caughtLeft = 0;
				_walker->hitLeft();
			} else {
				_caughtLeft++;
			}

			Popovich::sound_playById(object->_soundCatch, 0, 0, -1);
			removeFalling(i);
		} else if (object->isInRect(right)) {
			if (object->_kind & 1) {
				_caughtRight = 0;
				_caughtLeft = 0;
				_walker->hitRight();
			} else {
				_caughtRight++;
			}

			Popovich::sound_playById(object->_soundCatch, 0, 0, -1);
			removeFalling(i);
		}

		// the element after a removed one is skipped, as in the original
		if (++i >= _falling.size())
			return;
	}
}

} // End of anonymous namespace

// scene47_initScene (416320)
void scene47_initScene(Scene *scene, const Entrance &entrance) {
	sceneObjects().push_back(new AppleGame());

	g_eliAni->show1(560, 480, MV_ELI_SC47_LOOSE_LF, 0);

	sceneObjects().push_back(new Hint(4));
}

} // End of namespace Dobrynya

} // End of namespace NGI
