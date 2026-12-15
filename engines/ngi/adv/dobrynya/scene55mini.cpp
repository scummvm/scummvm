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

#include "ngi/adv/dobrynya/scenesc.h"

namespace NGI {

namespace Dobrynya {

namespace {

// The ids of the authors (gameobj.h)
enum {
	// consts begin
	SC_55 = 355,
	PIC_CSR_ITN = 380,
	ANI_SC55M_BIG_HAND = 6310,
	ANI_SC55M_SMALL_HAND = 6313,
	SC_55_MINI = 7000,
	SND_00_008 = 8239,
	SND_00_009 = 8326,
	// consts end
	// local begin
	// local end
};

const char kVar_Holl_doma[] = "\xD5\xEE\xEB\xEB_\xE4\xEE\xEC\xE0"; // Холл_дома
const char kVar_Dobrynya[] = "\xC4\xEE\xE1\xF0\xFB\xED\xFF"; // Добрыня

// The floor clock (0x90, vtable 482E7C): the two hands are set to the right time
class ClockGame : public SceneObject {
public:
	// scene55Mini_clockCtor (418A50)
	ClockGame(AniObject *bigHand, AniObject *smallHand) : _bigHand(bigHand), _smallHand(smallHand) {}

	// scene55Mini_clockInit (418AB0)
	bool init(Scene *scene) override;
	// scene55Mini_clockHandleMessage (418BD0)
	bool handleMessage(Command *cmd) override;
	// scene55Mini_clockUpdate (418C00)
	void update(int elapsed) override;
	// scene55Mini_clockOnLUp (418D80), OnLDown (418D10), OnRDown (418DC0)
	void onLeftUp() override;
	void onLeftDown() override;
	void onRightDown() override;

	// scene55Mini_clockIsHot (418FB0): the cursor is a hand
	bool isHot() const;

private:
	// scene55Mini_setHandFrame (418EF0)
	static void setHandFrame(AniObject *hand, int frame);
	// scene55Mini_clockIsSolved (418F50), scene55Mini_win (418F70)
	bool isSolved() const;
	static void win();

	AniObject *_bigHand; // +8
	AniObject *_smallHand; // +12
	AniObject *_grabbed = nullptr; // +16
	int _bigFrame = 0; // +20
	int _smallFrame = 0; // +24
	int _frame = 0; // +28
	int _points[13][2] = {}; // +32: the twelve places of the hands and the centre
	int _solved = 0; // +136
	int _solvedTimer = 0; // +140
};

bool ClockGame::init(Scene *scene) {
	static const int kPoints[13][2] = {
		{ 271, 248 }, { 345, 237 }, { 409, 245 }, { 487, 281 }, { 540, 328 }, { 559, 384 }, { 528, 436 },
		{ 438, 456 }, { 335, 440 }, { 260, 400 }, { 226, 331 }, { 230, 290 }, { 383, 328 }
	};

	memcpy(_points, kPoints, sizeof(_points));

	_bigFrame = 4;
	_smallFrame = 1;
	_frame = 0;

	setHandFrame(_bigHand, 4);
	setHandFrame(_smallHand, _smallFrame);

	return true;
}

bool ClockGame::handleMessage(Command *cmd) {
	const bool result = SceneObject::handleMessage(cmd);

	if (cmd->_messageNum == 109) {
		win();
		return true;
	}

	return result;
}

void ClockGame::update(int elapsed) {
	if (_solved) {
		if (_solvedTimer >= 1000) {
			win();
		} else {
			if (!_solvedTimer)
				Popovich::sound_playById(SND_00_009, 0, 0, -1);

			_solvedTimer += elapsed;
		}
	} else if (_grabbed) {
		int nearest = 0;
		double nearestAngle = 6.28;

		for (int i = 0; i <= 11; i++) {
			const double angle = geom_angleAt(_points[i][0], _points[i][1], _points[12][0], _points[12][1], g_ngi->_mouseScreenPos.x, g_ngi->_mouseScreenPos.y);

			if (nearestAngle > angle) {
				nearestAngle = angle;
				nearest = i;
			}
		}

		if (nearest != _frame) {
			Popovich::sound_playById(SND_00_008, 0, 0, -1);

			_frame = nearest;
			// scene55Mini_clockApplyGrabbed (418F40)
			setHandFrame(_grabbed, _frame);
		}
	}
}

void ClockGame::onLeftUp() {
	if (!_solved) {
		if (_grabbed == _smallHand)
			_smallFrame = _frame;
		else if (_grabbed == _bigHand)
			_bigFrame = _frame;

		_grabbed = nullptr;
		_frame = 0;
	}

	_solved = isSolved();
}

void ClockGame::onLeftDown() {
	if (_solved)
		return;

	const Common::Point mouse = g_ngi->_mouseScreenPos;

	if (Popovich::AniObject_hitTestAlpha(_smallHand, mouse.x, mouse.y)) {
		_grabbed = _smallHand;
		_frame = _smallFrame;
	} else if (Popovich::AniObject_hitTestAlpha(_bigHand, mouse.x, mouse.y)) {
		_grabbed = _bigHand;
		_frame = _bigFrame;
	}
}

void ClockGame::onRightDown() {
	if (!_solved)
		g_ngi->_gameLoader->preloadScene(SC_55_MINI, SC_55);
}

bool ClockGame::isHot() const {
	if (_grabbed)
		return true;

	const Common::Point mouse = g_ngi->_mouseScreenPos;

	if (Popovich::AniObject_hitTestAlpha(_smallHand, mouse.x, mouse.y))
		return true;

	return Popovich::AniObject_hitTestAlpha(_bigHand, mouse.x, mouse.y);
}

void ClockGame::setHandFrame(AniObject *hand, int frame) {
	Movement *movement = hand->getMovementByIndex(1);

	// guard: the original reads the movement without a test
	if (!movement)
		return;

	hand->startMovement(static_cast<uint16>(movement->_id), 0, -1);
	movement->setCurFrame(frame);
	hand->setFlags(hand->_flags | 2);
}

bool ClockGame::isSolved() const {
	return _bigFrame == 1 && _smallFrame == 7;
}

void ClockGame::win() {
	Popovich::logicVar_set(kVar_Holl_doma, 1);
	Popovich::logicVar_set(kVar_Dobrynya, 42);

	g_ngi->_gameLoader->preloadScene(SC_55_MINI, SC_55);
}

} // End of anonymous namespace

// scene55Mini_updateCursor (418760)
int scene55Mini_updateCursor(int *cursor, int objectId, CObject *arg3) {
	if (!sceneObjects().empty()) {
		if (static_cast<ClockGame *>(sceneObjects()[0])->isHot())
			*cursor = PIC_CSR_ITN;
	}

	return 0;
}

// sceneHandler55Mini (418790)
int sceneHandler55Mini(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	for (uint i = 0; i < sceneObjects().size(); i++)
		sceneObjects()[i]->handleMessage(cmd);

	if (cmd->_messageNum == kMsgKeyDown && cmd->_param == 27)
		g_ngi->_gameLoader->preloadScene(SC_55_MINI, SC_55);

	return 0;
}

// scene55Mini_initScene (4187F0)
void scene55Mini_initScene(Scene *scene) {
	AniObject *smallHand = scene->findAniObjectById(ANI_SC55M_SMALL_HAND, -1);
	AniObject *bigHand = scene->findAniObjectById(ANI_SC55M_BIG_HAND, -1);

	sceneObjects().push_back(new ClockGame(bigHand, smallHand));
	sceneObjects().push_back(new Hint(2));
}

} // End of namespace Dobrynya

} // End of namespace NGI
