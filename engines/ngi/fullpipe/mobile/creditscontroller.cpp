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

#include "common/util.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/creditscontroller.h"
#include "ngi/fullpipe/mobile/platformservices.h"

namespace NGI {

namespace {

int wholePixel(float value) {
	return (int)floorf(value + 0.5f);
}

// the ids of the objects are int16 here, those over 32767 wrap around
PictureObject *findPicture(Scene *scene, int id) {
	return scene->findPictureObjectById(static_cast<int16>(id), 0);
}

} // End of anonymous namespace

// The pictures one under the other, the first at (_x, _y), z -1001 (a part of OnShow and OnUpdate)
void CreditsController::layoutPictures() {
	for (uint i = 0; i < _pictures.size(); i++) {
		float x;
		float y;
		if (i != 0) {
			const PictureObject *previous = _pictures[i - 1];
			x = (float)previous->getPosition().x;
			y = (float)previous->getPosition().y + (float)previous->getSize().y;
		} else {
			x = _x;
			y = _y;
		}
		_pictures[i]->setPosition(Common::Point(wholePixel(x), wholePixel(y)));
		_pictures[i]->_z = -1001;
	}
}

// CCreditsController::CCreditsController (198BFC)
CreditsController::CreditsController(int sceneId) : FPGuiController(sceneId) {
}

// CCreditsController::OnShow (199898)
void CreditsController::onShow() {
	FPGuiController::onShow();
	for (PictureObject *picture : _hidden)
		picture->_flags &= ~4;
	if (_pictures.empty()) {
		_pictures.push_back(findPicture(_scene, PIC_TTL_CREDITS));
		_pictures.push_back(findPicture(_scene, PIC_TTL_CREDITS_1));
		_pictures.push_back(findPicture(_scene, PIC_TTL_CREDITS_2));
		_pictures.push_back(findPicture(_scene, PIC_TTL_CREDITS_3));
	}
	for (PictureObject *picture : _pictures)
		picture->_flags |= 4;
	_onScreen = true;
	_flag45 = false;

	float height = 0.0f;
	for (PictureObject *picture : _pictures)
		height += (float)picture->getSize().y;
	_y = 459.0f;
	_target = 600.0f - height;
	_speed = -0.1f;
	_x = 416.0f - (float)_pictures[0]->getSize().x * 0.5f;
	layoutPictures();

	findPicture(_scene, PIC_SC_TITLES_BGR_DN)->_flags |= 4;
	findPicture(_scene, PIC_SC_TITLES_BGR_DN_IOS)->_flags &= ~4;
	const bool connected = platformQuery("PP_FB_isConnected");
	PictureObject *up = findPicture(_scene, PIC_SC_TITLES_BGR_UP);
	PictureObject *upFacebook = findPicture(_scene, PIC_SC_TITLES_BGR_UPFB);
	if (connected) {
		up->_flags &= ~4;
		upFacebook->_flags |= 4;
	} else {
		up->_flags |= 4;
		upFacebook->_flags &= ~4;
	}
}

// CCreditsController::OnHide (198A4E)
void CreditsController::onHide() {
	for (PictureObject *picture : _hidden)
		picture->_flags |= 4;
}

// CCreditsController::OnUpdate (199A90)
void CreditsController::onUpdate(uint32 elapsed) {
	FPGuiController::onUpdate(elapsed);
	if (_queue)
		_queue->update(elapsed);
	if (!_onScreen && !_flag45) {
		exitToMainMenu(_flag45);
		return;
	}
	_onScreen = false;
	layoutPictures();
	for (PictureObject *picture : _pictures) {
		if (picture->isOnScreen(_scene))
			_onScreen = true;
	}
	_y += (float)elapsed * _speed;
	const PictureObject *last = _pictures.back();
	if ((float)last->getPosition().y + (float)last->getSize().y < 459.0f)
		queueMainMenu();
}

// CCreditsController::OnRender (198A70)
void CreditsController::onRender(Common::Point scroll) {
	for (PictureObject *picture : _hidden)
		picture->render(scroll);
}

// CCreditsController::OnKeyUp (199150)
void CreditsController::onKeyUp(uint32 key) {
	if (key == 4)
		exitToMainMenu(true);
}

// CCreditsController::OnMouseLKeyUp (199144)
bool CreditsController::onMouseLKeyUp(uint32 id, float x, float y) {
	exitToMainMenu(true);
	return true;
}

// CCreditsController::ExecuteUserCmd (199160)
void CreditsController::executeUserCmd(Command *cmd, MessageQueue *queue) {
	if (cmd->_messageName != "MOVE" && cmd->_messageName == "GOOUT")
		exitToMainMenu(true);
}

// CCreditsController::UpdateUserCmd (198AD4): MOVE waits while a picture is on the screen
bool CreditsController::updateUserCmd(Command *cmd, uint32 elapsed) {
	bool waiting = false;
	if (cmd->_messageName == "MOVE") {
		for (PictureObject *picture : _pictures) {
			if (picture->isOnScreen(_scene))
				waiting = true;
		}
	}
	return waiting;
}

// CCreditsController::QueueMainMenu (198F14)
void CreditsController::queueMainMenu() {
	if (!_queue)
		return;
	if (_queue->_deleteAfter) {
		_queue->getCommandByIndex(0)->_args["fast"] = fabsf(_speed) == 1.0f ? "1" : "0";
		return;
	}
	_queue->stop(_queue->_deleteAfter);
	Scene *scene = _queue->_scene;
	_queue = new MessageQueue(scene, true, 1);
	Command *command = new Command(0, kCmdUser, 0, 0, 0, 0, 1, 0, 0, 0);
	command->_excFlags |= 2;
	if (_speed <= 0.0f) {
		command->_messageName = "MOVE_FR_DN";
		command->_args["type"] = "MOVE_FR_DN";
		const PictureObject *last = _pictures.back();
		command->_args["anchor"] = Common::String::format("%f", (float)last->getPosition().y + (float)last->getSize().y);
		command->_args["fast"] = fabsf(_speed) == 1.0f ? "1" : "0";
	} else {
		command->_messageName = "MOVE_FR_UP";
		command->_args["type"] = "MOVE_FR_UP";
		command->_args["anchor"] = Common::String::format("%f", (float)_pictures[0]->getPosition().y - 459.0f);
	}
	_queue->addCommandToEnd(command);
	_queue->_scene->runQueueObject(_queue, nullptr, 4);
}

// CCreditsController::ExitToMainMenu (1990B0)
void CreditsController::exitToMainMenu(bool leave) {
	debugC(1, kDebugInfo, "INFO t %u CREDITS exit %d: y %g speed %g, scenes %u", g_system->getMillis(), leave, _y, _speed, g_ngi->_sceneStack.size());
	if (leave) {
		if (g_ngi->_sceneStack.size() < 2) {
			g_ngi->_gameLoader->preloadScene(SC_MAINMENU, 0); // CGame::SetScene
			doSetScene();
		} else {
			g_ngi->popScene();
		}
	} else if (fabsf(_speed) == 0.1f) {
		_speed = _y >= (_target - 459.0f) * 0.5f ? 1.0f : -1.0f;
		queueMainMenu();
		_scene->runQueue(QU_TTL_EXIT, 4);
	}
}

} // End of namespace NGI
