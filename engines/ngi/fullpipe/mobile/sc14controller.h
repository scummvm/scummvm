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

#ifndef NGI_FULLPIPE_SC14CONTROLLER_H
#define NGI_FULLPIPE_SC14CONTROLLER_H

#include "common/list.h"
#include "common/str.h"

#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

/** CSc14Controller (arcade: the hero drags back, lets go and kicks the grandma's ball) */
class Sc14Controller : public FPController {
public:
	explicit Sc14Controller(int sceneId);

	void cleanXml() override;
	bool canSwipeMan(float x, float y) override;
	bool canShowHelp() override;
	void skipArcade() override;
	void checkTutorial() override;
	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	void onRender(Common::Point scroll) override;
	void onKeyUp(uint32 key) override;
	int getCursorType(float x, float y) override;
	void updateScroll() override;
	void onUpdate(uint32 elapsed) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;

	void onGrandmaJump();
	void manNextFunc(uint32 elapsed);
	void stopDragging();
	void startDragging();
	void doShowBallKickman();
	void doShowBallFly();
	void doShowBallFallgrandma2();
	void doShowBallLast();
	void doShowBallDivegrandma();
	void doHideBallLast();
	void doShowBallFallman();
	void doShowBallFallgrandma();
	void startArcade();
	void stopArcade();
	void doWinArcade();
	bool onLButtonUp();
	void doManSurrender();
	void doGrandmaShoot();
	void doFallBall();
	void doGrandmaForward();
	void doManHit();
	void doManForward();
	void doGrandmaHit();
	void countBallFlight(uint32 elapsed);

private:
	friend struct XmlCheck;

	/** CSc14Controller::ReadSettingsXml: data/sc_14_settings.xml (delays, kick range, ball speed) */
	void readSettingsXml();

	/** +216: the next tutorial of the scene */
	Common::String _tutorial;
	float _grandmaFrameDelayK = 1.0f; // +220: GRANDMA frameDelayK
	float _manFrameDelayK = 1.0f; // +224: MAN frameDelayK
	float _ballSpeedK = 1.0f; // +228: BALL speedK
	float _kickMaxDx = 180.0f; // +232: MAN kickMaxDx, how near the ball must be for the kick to hit
	AniObject *_grandma = nullptr; // +236: ANI_GRANDMA
	float _manX = 0; // +240: center of the hero (plus 2 pixels per frame while he kicks)
	float _manY = 0; // +244
	float _grandmaX = 0; // +248: the center of the grandma
	float _grandmaY = 0; // +252
	bool _grandmaHere = true; // +256: the grandma is in the scene (the state "Бабуля" is "В_14")
	bool _manCanKick = false; // +257: the arcade runs and the hero may be dragged
	bool _manKicking = false; // +258: the hero is dragged back (the button is down)
	bool _ballFlying = false; // +259: the ball flies (CountBallFlight)
	bool _manFrameTimer = false; // +260: ManNextFunc runs
	uint32 _manFrameElapsed = 0; // +264: the milliseconds that ManNextFunc has counted
	AniObject *_flyingBall = nullptr; // +268: the ball that flies
	AniObject *_pink = nullptr; // +272: the ball that the grandma holds up at the end (her last one)
	float _ballX = 0; // +276: where the flying ball is
	float _ballY = 0; // +280
	Common::List<AniObject *> _balls; // +284: unused balls (ANI_BALL14 and its three copies)
	// +292: std::vector, cleared by constructor, destructor and OnShow, never filled
	int _kickFrame = 0; // +304: the frame of the kick when the button was let go
	// +308: an int that only the constructor sets (0)
	int _hitsLeft = 4; // +312: how many times the grandma has to be hit
	// +316..+328: camera margins and offsets as in Windows (scene14_sceneDeltaX ...); set but never
	// read, the CFPController margins (+36 ..) stay 0 here
	float _sceneMarginX = 0; // +316
	float _sceneMarginY = 0; // +320
	float _sceneOffsetX = 0; // +324
	float _sceneOffsetY = 0; // +328
	float _ballDeltaX = 0; // +332: the speed of the ball (pixels per millisecond)
	float _ballDeltaY = 0; // +336
	float _dragCursorX = 0; // +340: where the cursor was when the hero was taken
	float _dragCursorY = 0; // +344
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC14CONTROLLER_H
