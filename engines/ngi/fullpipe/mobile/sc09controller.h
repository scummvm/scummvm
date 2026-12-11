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

#ifndef NGI_FULLPIPE_SC09CONTROLLER_H
#define NGI_FULLPIPE_SC09CONTROLLER_H

#include "common/array.h"
#include "common/list.h"

#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

struct LogicState;

// CSc09Controller: the arcade of scene 9
class Sc09Controller : public FPController {
public:
	explicit Sc09Controller(int sceneId);
	~Sc09Controller() override;

	void cleanXml() override;
	void checkTutorial() override;
	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	void onSceneInit() override;
	void onKeyUp(uint32 key) override;
	int getCursorType(float x, float y) override;
	void updateScroll() override;
	void onUpdate(uint32 elapsed) override;
	void onRender(Common::Point scroll) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	bool onMouseMove(uint32 id, float x, float y) override;
	bool isInventoryEnabled() override;
	void onRemoveCopies() override;
	bool canShowHelp() override;
	void skipArcade() override;
	bool canSwipeMan(float x, float y) override;

	void updateVisuns(uint32 elapsed);
	void countloopVisuns(uint32 elapsed);
	void moveVisun(uint index, int phase, int timer);
	void doShoot();
	void doStartTiotia();
	void doUpdatePath();
	void renderPassage();
	void testGrit();
	void doShowBall();
	void updateDragVisun();
	void doExplodeBall(AniObject *ball);
	void doEatBall();
	void startEating(AniObject *ball);
	void doStopShoot();
	void doFlyAway();
	void doWinArcade();
	void countBallFlight(uint32 elapsed);
	void doStartShoot();

private:
	friend struct XmlCheck;

	/** VISUNCHIK (24 bytes in the original): the animation and swing of a hanger */
	struct Visunchik {
		AniObject *ani = nullptr; // +0
		int field4 = 0; // +4: 0, never read
		int phase = 0; // +8: -85 .. 85, the frame of the swing follows it
		float velocity = 0; // +12
		float damping = 0; // +16: 1.0, 0.99 while the arcade is not over
		int timer = 0; // +20: the milliseconds until the hanger swings again, 0 when it is not waiting
	};

	void readSettingsXml();

	/** +216: the next tutorial of the scene */
	Common::String _tutorial;
	AniObject *_gulper = nullptr; // +220: ANI_GLOTATEL
	AniObject *_spitter = nullptr; // +224: ANI_PLEVATEL
	AniObject *_grit = nullptr; // +228: ANI_GRIT_9
	Common::Array<Visunchik> _hangers; // +232: std::vector<VISUNCHIK *>
	int _dragIndex = -1; // +244: the hanger that is dragged, -1 none
	int _dragPhase = -1; // +248: its phase when it was grabbed
	int _dragMaxPhase = -1000; // +252: the phase whose sound was not played yet, -1000 when played
	int _numToWin = 3; // +256: the balls that the gulper eats (sc_9_settings.xml BALLS numToWin)
	int _hangerCount = 4; // +260: VISUNCHIK count
	int _hangerStep = 75; // +264: VISUNCHIK dX, the distance between two hangers
	float _ballSpeed = 0.12f; // +268: BALLS speed, the pixels per millisecond
	float _hangerSpeedK = 0.05f; // +272: VISUNCHIK speedK
	float _dragStartX = 0; // +276: where the hanger was grabbed
	float _dragStartY = 0; // +280
	AniObject *_eatingBall = nullptr; // +284: the ball that the gulper eats
	Common::List<AniObject *> _flyingBalls; // +288
	Common::List<AniObject *> _sceneBalls; // +296: the balls that wait to be shot
	float _hitOffsets[16]; // +304: eight (x, y) offsets around a ball, not read by any method
	int _numSwallowed = 0; // +368: the balls that the gulper has eaten
	bool _gulperPresent = true; // +372: the arcade runs, the hero's path is closed to the right
	bool _onLadder = false; // +373: MSG_TOLADDER .. MSG_FROMLADDER
	bool _flyAway = false; // +374: the gulper flies away when its movement is over
	LogicState *_eggs[3] = { nullptr, nullptr, nullptr }; // +376..+384: Egg1 .. Egg3
	int _updateTime = 0; // +388: ms since the hangers and balls moved, steps of 41
	int _shootIdle = 0; // +392: ms the hero stands in the shooting pose, 10000 stops the shooting
	bool _arcadeStarted = false; // +396: the arcade was started (the analytics events of the original)
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC09CONTROLLER_H
