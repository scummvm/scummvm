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
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/anigames/client/cutscenes.h"
#include "ngi/adv/anigames/client/gamesystem.h"
#include "ngi/adv/anigames/client/sea.h"
#include "ngi/adv/anigames/client/sealaunch.h"

namespace NGI {

namespace AniGames {

namespace {

const uint16 kSeaScene = 294;

// X, Y (the place the mouse goes back to every frame) and the cells of the sea
const int kCenterX = 512;
const int kCenterY = 384;
const int kCellFirst = -6000;
const int kCellLast = 6000;
const int kCellStep = 3000;
const int kSeagullCount = 10;
const int kSeagullAni = 423;

// the time bar (dword_1009966C .. dword_10099678), the picture, the marker of an avoided obstacle
const int kBarLeft = 130;
const int kBarTop = 40;
const int kBarRight = 330;
const int kBarBottom = 47;
const uint32 kBarFill = 7219290;
const uint32 kBarBorder = 5281380;
const int kTimePicture = 497;
const int kTimeX = 30;
const int kTimeY = 10;
const uint32 kMarkerColor = 7866880;
const int kMarkerLeft = 400;
const int kMarkerTop = 20;
const int kMarkerRight = 430;
const int kMarkerBottom = 50;

// the pictures of the end: the frame and the text of the lost and of the won game
const int kEndFrame = 443;
const int kEndLost = 444;
const int kEndWon = 445;
const int kEndTextY = 250;

// the deadband of the mouse
const int kMouseDeadband = 5;

} // End of anonymous namespace

// Sea_ctor (1001A660)
Sea::Sea(GameSystem *system, uint16 dataScene) : ClientScene(system, dataScene) {
	IGameServer *server = system->server();

	for (int i = 1; i <= 4; i++)
		ambient().add(Common::String::format("Map3_s%d.wav", i));

	ambient().setInterval(30, 120);
	ambient().enable(true);

	_win.reset(server->loadWave("Se_win.wav", false));
	_lose.reset(server->loadWave("Se_lose.wav", false));

	system->core()->setScale(system->aniObject(kSeagullAni, kSeaScene), 1.0f);

	for (int i = 0; i < kSeaObstaclePictureCount; i++)
		system->pictureObject(kSeaObstaclePictures[i], kSeaScene)->_scaleX = 1.0f;
}

Sea::~Sea() {
}

// Sea_processMessage (1001A8B0)
void Sea::handleMessage(const Message *message) {
	switch (message->_cmd) {
	case kMsgLoop:
		onLoop();
		break;

	case kMsgSceneStart:
		onStart();
		break;

	case kMsgSceneStop:
		onStop();
		break;

	case kMsgLeftDown:
	case kMsgSpace:
		onClick();
		break;

	case kMsgMouseMove:
		onMouseMove();
		break;

	case kMsgEscape:
		onEscape();
		break;

	case kMsgRightKeyDown:
		_world->launch()->turn(kSeaTurnRight, false);
		break;

	case kMsgLeftKeyDown:
		_world->launch()->turn(kSeaTurnLeft, false);
		break;

	case kMsgRightKeyUp:
		onKeyUp(true);
		break;

	case kMsgLeftKeyUp:
		onKeyUp(false);
		break;

	default:
		break;
	}
}

// Sea_onStart (1001B010)
void Sea::onStart() {
	_pendingTurn = 0;
	_pendingState = 0;
	_world.reset(new SeaWorld(_system));
	_world->setCamera(0, 0, 1, 0);
	acceptEscape(false);
	_moved = false;

	int ships = 0;

	for (int x = kCellFirst; x <= kCellLast; x += kCellStep) {
		for (int y = kCellFirst; y <= kCellLast; y += kCellStep) {
			const int obstacleY = Barmalei::randomNumber() % 0xA28 + y - 1300;
			const int obstacleX = x + Barmalei::randomNumber() % 0xA28 - 1300;
			PictureObject *source = _system->pictureObject(kSeaObstaclePictures[Barmalei::randomNumber() % kSeaObstaclePictureCount]);
			PictureObject *copy = new PictureObject(source);

			_system->addPicture(copy);
			_world->addObject(new SeaObstacle(_system, copy, kSeaObstacle), obstacleX, obstacleY);

			if (Barmalei::randomNumber() % 5) {
				const int shipY = Barmalei::randomNumber() % 0x3E8 + y + 1000;
				const int shipX = x + Barmalei::randomNumber() % 0x3E8 + 1000;

				source = _system->pictureObject(kSeaShipPictures[Barmalei::randomNumber() & 1]);
				copy = new PictureObject(source);
				_system->addPicture(copy);
				_world->addObject(new SeaShip(_system, copy, kSeaShip), shipX, shipY);
				ships++;
			}
		}
	}

	// one of the ships is the one that has to be caught
	const int target = Barmalei::randomNumber() % ships + 1;
	int count = 0;

	for (uint i = 0; i < SeaWorld::kMaxObjects; i++) {
		SeaObject *object = _world->object(i);

		if (!object)
			continue;

		if (object->_state == kSeaShip)
			count++;

		if (count == target) {
			object->_state = kSeaTarget;
			break;
		}
	}

	for (int i = 0; i < kSeagullCount; i++) {
		AniObject *ani = new AniObject(_system->aniObject(kSeagullAni));

		_system->addAni(ani);

		SeaSeagull *seagull = new SeaSeagull(_system, ani, kSeaSeagull);

		_world->addObject(seagull, kSeaHidden, kSeaHidden);
		seagull->initialPlace(_world->launch()->x(), _world->launch()->y());
	}

	startBackSound("Se_bkg.wav");
	_system->hideCursor();
}

// Sea_onStop (1001B490)
void Sea::onStop() {
	_world.reset();

	if (_lose)
		_lose->stop();
}

void Sea::onLoop() {
	SeaLaunch *launch = _world->launch();

	if (_pendingTurn) {
		launch->turn(_pendingTurn, false);

		if (launch->state() == _pendingState) {
			_pendingTurn = 0;
			_pendingState = 0;
		}
	}

	g_system->warpMouse(kCenterX, kCenterY);
	_moved = true;

	if (_world->phase() == kSeaPlaying) {
		_world->update();
		drawTime();

		if (frame() == kTimeWarning && _lose)
			_lose->play(true);

		if (frame() == kTimeLimit)
			setFinish(kProcessEnd);

		_endShown = false;

		return;
	}

	drawEnd();
}

// the time bar and the marker of the avoiding boat
void Sea::drawTime() {
	Core *core = _system->core();
	const uint width = frame() * (kBarRight - kBarLeft) / kTimeLimit;

	core->setAlphaBlend(1, 80);
	core->fillRect(kBarFill, kBarLeft, kBarTop, kBarRight - width, kBarBottom);
	core->drawLine(kBarBorder, 0xFFFFFFFF, kBarLeft, kBarTop, kBarRight, kBarTop);
	core->drawLine(kBarBorder, 0xFFFFFFFF, kBarLeft, kBarBottom, kBarRight, kBarBottom);
	core->drawLine(kBarBorder, 0xFFFFFFFF, kBarLeft, kBarTop, kBarLeft, kBarBottom);
	core->drawLine(kBarBorder, 0xFFFFFFFF, kBarRight, kBarTop, kBarRight, kBarBottom);
	core->drawPicture(_system->pictureObject(kTimePicture), kTimeX, kTimeY);
	core->setAlphaBlend(0, 0);

	if (_world->launch()->avoiding())
		core->fillRect(kMarkerColor, kMarkerLeft, kMarkerTop, kMarkerRight, kMarkerBottom);
}

// the picture of the end of the game, its sounds start once
void Sea::drawEnd() {
	Core *core = _system->core();

	if (!_endShown) {
		_world->launch()->stopSounds();

		if (_world->phase() == kSeaWon && _win)
			_win->play(false);

		_endShown = true;
	}

	core->drawPicture(_system->pictureObject(kEndFrame), 0, 0);

	if (_world->phase() == kSeaLost)
		core->drawPicture(_system->pictureObject(kEndLost), 0, kEndTextY);

	if (_world->phase() == kSeaWon)
		core->drawPicture(_system->pictureObject(kEndWon), 0, kEndTextY);
}

// the mouse steers the boat: more than 5 pixels from the middle
void Sea::onMouseMove() {
	if (_world->phase() != kSeaPlaying || !_moved)
		return;

	if (mouseX() - kCenterX > kMouseDeadband)
		_world->launch()->turn(kSeaTurnRight, false);

	if (kCenterX - mouseX() > kMouseDeadband)
		_world->launch()->turn(kSeaTurnLeft, false);

	_moved = false;
}

// the click and the space: the won game ends with the result 1, the lost one starts again
void Sea::onClick() {
	if (_world->phase() == kSeaWon) {
		setResult(1);
		setFinish(kProcessEnd);
	} else if (_world->phase() != kSeaPlaying) {
		_world->restart();
	}
}

void Sea::onEscape() {
	if (_world->phase() == kSeaWon) {
		setResult(1);
		setFinish(kProcessEnd);
	} else if (_world->phase() == kSeaPlaying) {
		setFinish(kProcessEnd);
	} else {
		_world->restart();
	}
}

// the arrow that is let go: the turn goes back, or waits until the boat is in the state to go back
void Sea::onKeyUp(bool right) {
	SeaLaunch *launch = _world->launch();

	if (right) {
		if (launch->state() == kLaunchRightHold)
			launch->turn(kSeaTurnLeft, false);

		if (launch->state() == kLaunchRightBegin) {
			_pendingTurn = kSeaTurnLeft;
			_pendingState = kLaunchRightEnd;
		}
	} else {
		if (launch->state() == kLaunchLeftHold)
			launch->turn(kSeaTurnRight, false);

		if (launch->state() == kLaunchLeftBegin) {
			_pendingTurn = kSeaTurnRight;
			_pendingState = kLaunchLeftEnd;
		}
	}
}

} // End of namespace AniGames

} // End of namespace NGI
