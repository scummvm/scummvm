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

#ifndef NGI_FULLPIPE_LIFT_H
#define NGI_FULLPIPE_LIFT_H

#include "common/hashmap.h"
#include "common/str.h"

namespace NGI {

class AniObject;
class VisibleObject;
class MessageQueue;
class Scene;

namespace Fullpipe {

class LiftController;

/** CLift (CSingleton, NGIEngine::lift()): buttons, door, walk in/out, SC_LIFT big buttons view */
class Lift {
public:
	Lift();

	/** CLift::InitLift: the lift scene, the hero, the ids of the walk in and out queues */
	void initLift(Scene *scene, AniObject *hero, int enterQueueId, int exitQueueId);
	void openDoor();
	/** CLift::EnableButton(scene, statics): shows the buttons whose normal statics it is */
	void enableButton(Scene *scene, int staticsId);
	/** CLift::EnableButton(name, state): the state of the object "lift buttons" of the floor */
	void enableButton(const Common::String &name, int state);
	bool isButtonEnabled(const Common::String &name);
	void resetButtons();
	void onResetDest(MessageQueue *queue);
	bool getCursorType(float x, float y);
	bool onButtonDown(float x, float y);
	bool onButtonDownBig() { return false; }
	/** CLift::OnButtonUp(ani): a tap on the lift door or area opens the big buttons view */
	bool onButtonUp(VisibleObject *object);
	bool onButtonUp(float x, float y);
	bool onButtonUpBig(AniObject *button);
	void switchToBigView();
	void enterLift();
	void onClickButton();
	void closeDoorAndGo();
	void exitLift(MessageQueue *queue);
	void onGo();
	void startExitQueue();

private:
	AniObject *_selected = nullptr; // +8: the button that was pressed
	float _x = 0; // +12: where the hero stands to enter
	float _y = 0; // +16
	MessageQueue *_enterQueue = nullptr; // +20
	MessageQueue *_exitQueue = nullptr; // +24
	AniObject *_lift = nullptr; // +28
	Scene *_scene = nullptr; // +32
	AniObject *_hero = nullptr; // +36
	Common::HashMap<int, AniObject *> _buttons; // +40: the buttons of the scene by their statics
	LiftController *_controller = nullptr; // +64: the controller of the scene SC_LIFT
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_LIFT_H
