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

#ifndef NGI_FULLPIPE_SC06CONTROLLER_H
#define NGI_FULLPIPE_SC06CONTROLLER_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/region.h"
#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

class PictureObject;
struct BehaviorMove;

/** CSc06Controller: the arcade of scene 6 */
class Sc06Controller : public FPController {
public:
	explicit Sc06Controller(int sceneId);

	void cleanXml() override;
	bool canSwipeMan(float x, float y) override;
	bool canShowHelp() override;
	void skipArcade() override;
	void checkTutorial() override;
	void onRemoveCopies() override;
	void onSceneInit() override;
	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	void onKeyUp(uint32 key) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	int getCursorType(float x, float y) override;
	int getCursorTypeTop(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	void onRender(Common::Point scroll) override;
	void updateScroll() override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;

	bool moveLiquid();
	void tryWalker();
	void tryCreateNextBall();
	void doShootBall();
	void startDragMan();
	void doInstHandle();
	void onPushButton();
	void doUpdatePath();
	void doStartDrops();
	void onSpinHandle();
	void doManShoot();
	void manNextFunc(uint32 elapsed);
	void onUTrubaClick();
	void doTakeBall();
	void onBallClick();
	void doStopArcade();
	void doShowNextBall();
	void doTakeLastDrop();
	void doFallBall();
	void putBallToBag();
	void testBallFlight();
	void doWinArcade();
	void readSettingsXml();

private:
	friend struct XmlCheck;

	/** +216: the next tutorial of the scene */
	Common::String _tutorial;
	int _numDrops = 15; // +220: balls that fall out of the pipe in a game (sc_6_settings.xml)
	int _numDropsToWin = 5; // +224: the balls that Mumsy has to catch (numDropsToWin)
	int _momJumpN1 = -3; // +228: QU_MOM_JUMPBK is on while _momPos is above this (momJumpN1)
	int _momJumpN2 = 4; // +232: QU_MOM_JUMPFW is on while her position is below this (momJumpN2)
	float _momJumpDelay = 2.0f; // +236: the seconds between her jumps (momJumpDelay)
	AniObject *_arrow = nullptr; // +240: ANI_SC6_ARROW
	bool _manActive = false; // +244: the hero's throwing animation is stepped by ManNextFunc
	uint32 _manTimer = 0; // +248: the milliseconds since the last step of ManNextFunc (83 ms each)
	AniObject *_mumsy = nullptr; // +252: ANI_MAMASHA
	AniObject *_spareBall = nullptr; // +256: never assigned in the original
	AniObject *_currentBall = nullptr; // +260: the ball that the pipe gave (it waits to be taken)
	AniObject *_ballInHands = nullptr; // +264: the ball that the hero holds
	AniObject *_flyingBall = nullptr; // +268: the ball that flies
	AniObject *_handle = nullptr; // +272: ANI_INV_HANDLE
	AniObject *_button = nullptr; // +276: ANI_BUTTON_6
	AniObject *_ballDrop = nullptr; // +280: ANI_BALLDROP (the pipe where the balls come out)
	PictureObject *_liquid = nullptr; // +284: PIC_SC6_LIQUID
	PictureObject *_liquidCopy = nullptr; // +288: copy 1 (the surface), made by OnShow
	PictureObject *_powerArrow = nullptr; // +292: PIC_POWER_ARROW
	BehaviorMove *_jumpFwQueue = nullptr; // +296: the queue QU_MOM_JUMPFW of Mumsy
	BehaviorMove *_jumpBkQueue = nullptr; // +300: QU_MOM_JUMPBK
	uint32 _jumpFwPercent = 0; // +304: the percent of the queue as the scene has it
	uint32 _jumpBkPercent = 0; // +308
	bool _aiming = false; // +312: the hero is aiming (the button is down on him)
	// +313: a flag that the constructor sets to true and that nothing reads (not kept)
	int _dragX = 0; // +316: where the button went down (scene coordinates)
	int _dragY = 0; // +320
	float _ballSpeedX = 0; // +324: the speed of the flying ball (pixels per millisecond)
	float _ballSpeedY = 0; // +328
	bool _holdingBall = false; // +332: the hero has taken a ball (swipe is off)
	float _ballX = 0; // +336: the center of the flying ball
	float _ballY = 0; // +340
	int _dropsShown = 0; // +344: the balls that the pipe has given
	int _momPos = 0; // +348: her position: MSG_SC6_JUMPFW counts it up, MSG_SC6_JUMPBK down
	int _ballsCaught = 0; // +352: the balls in her bag
	bool _ballInBag = false; // +356: a ball was just put in, MSG_SC6_TESTNUMBALLS clears it
	int _walkTimer = 0; // +360: the updates since the egg walked, 600 start the next walk
	bool _eggieRight = true; // +364: the next walk of ANI_EGGIE goes to the right
	Common::Array<AniObject *> _balls; // +368: the balls that are not in use
	Region _region; // +380: where Mumsy catches the ball (CRegion, CreateRectRgn(0, 0, 100, 70))
	float _aimAngle = 205.0f; // +384: the rotation of the power arrow in degrees
	float _aimScale = 0.7f; // +388: its scale
	float _arrowX = 0; // +392: the center of the arrow when OnShow put it in place
	float _arrowY = 0; // +396
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC06CONTROLLER_H
