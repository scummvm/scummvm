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

#ifndef NGI_FULLPIPE_SC23CONTROLLER_H
#define NGI_FULLPIPE_SC23CONTROLLER_H

#include "common/array.h"
#include "common/ptr.h"

#include "ngi/fullpipe/mobile/fpcontroller.h"
#include "ngi/fullpipe/floaters.h"

namespace NGI {

class Sc23MiniController;

/** CSc23Controller (calendar, giraffe, kiss); sceneHandler23 runs the scene until wired */
class Sc23Controller : public FPController {
public:
	explicit Sc23Controller(int sceneId);
	~Sc23Controller() override;

	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	bool isNeedReact(float x, float y) override;

	void checkOnCalendar();
	void doCalendarExit();
	bool canStartKiss();
	int getWheelToWheelStat(int staticsId) const;
	void onHideStool();
	void onShowStool();
	bool trySwitchUp() { return false; }
	bool trySwitchDown() { return false; }
	void doStartKiss();
	void doSpinWheel1();
	void doSpinWheel2();
	void doSpinWheel3();
	void doSpinWheel4();
	/** CSc23Controller::SyncWheels: the wheels take the statics of the wheels of the mini scene */
	void syncWheels(const Common::Array<AniObject *> &miniWheels);
	void onBtnClick();
	void doCalendarFrom(float x, float y);
	bool onStoolMouseDown(float x, float y);
	void onWheelClick(AniObject *wheel) {}

private:
	int wheelStage(const AniObject *wheel) const;

	Common::Array<AniObject *> _wheels; // +216: ANI_CALENDWHEEL, the copies 0 to 3
	float _wheelPos[8]; // +228: x and y of the four wheels
	bool _onCalendar = false; // +260: the hero is at the calendar
	bool _field261 = false; // +261
	AniObject *_kiss = nullptr; // +264: ANI_GIRAFFE_TOP
	AniObject *_giraffee = nullptr; // +268: ANI_GIRAFFEE
	int _calendarState = 0; // +272: 2 after the exit from the calendar
	Common::ScopedPtr<FlyPack> _flyPack; // +276
	Sc23MiniController *_mini = nullptr; // +280: the controller of SC_23_MINI
};

/** CSc23MiniController (the calendar close-up, scene SC_23_MINI) */
class Sc23MiniController : public FPController {
public:
	explicit Sc23MiniController(int sceneId);
	~Sc23MiniController() override;

	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	void onGuiEvent(const Common::String &id, const Common::String &event) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseRKeyUp(uint32 id, float x, float y) override;
	bool onMouseRKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	bool onMouseLKeyUpTop(uint32 id, float x, float y) override;
	bool isInventoryEnabled() override;

	void tryStartNextMove(AniObject *wheel);
	int getWheelToWheelStat(int staticsId) const;
	/** CSc23MiniController::SyncWheels: the wheels take the statics of the wheels of the main scene */
	void syncWheels(const Common::Array<AniObject *> &mainWheels);

	const Common::Array<AniObject *> &wheels() const { return _wheels; }

private:
	float _buttonOffsets[8]; // +216: x and y step of the four buttons
	float _wheelOffsets[8]; // +248: x and y step of the four wheels
	int _stage[5]; // +276: statics of a wheel (by copy) that is followed by the first one again
	Common::Array<AniObject *> _buttons; // +296: ANI_23M_BUTTON copies
	Common::Array<AniObject *> _wheels; // +308: ANI_23M_CALENDWHEEL copies
	Sc23Controller *_sc23 = nullptr; // +320: the controller of SC_23
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC23CONTROLLER_H
