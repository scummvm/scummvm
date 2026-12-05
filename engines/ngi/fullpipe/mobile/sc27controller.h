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

#ifndef NGI_FULLPIPE_SC27CONTROLLER_H
#define NGI_FULLPIPE_SC27CONTROLLER_H

#include "common/array.h"
#include "common/list.h"

#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

class PictureObject;
class Sc27SettingsParser;

/** CSc27Controller: the bats arcade (throw ANI_BET at the pipe, three of five must stay) */
class Sc27Controller : public FPController {
public:
	explicit Sc27Controller(int sceneId);
	~Sc27Controller() override;

	void cleanXml() override;
	bool canSwipeMan(float x, float y) override;
	bool canShowHelp() override;
	void skipArcade() override;
	void checkTutorial() override;
	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	int getCursorType(float x, float y) override;
	int getCursorTypeTop(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	void onRender(Common::Point scroll) override;
	void onKeyUp(uint32 key) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;

	bool testCollision(int first, int second);
	void manNextFunc(uint32 elapsed);
	void startDrag(float x, float y);
	void switchMaid();
	void switchMaidBack();
	void doPushButton();
	void onTakeVent();
	bool testHit(int index);
	void doWipe();
	void updateDrag();
	void makeCollision(int first, int second);
	void stopDrag();
	void showNextBet();
	void doWin();
	void doWinArcade();
	void doTakeBet(MessageQueue *queue);
	void prepareNextBet(int highlighted);
	void doRestart();
	void onStopAll();
	void onBetClick(MessageQueue *queue);
	void removeCopies();
	void doShootBet(AniObject *bet);
	bool testFall(int index);
	void recalcBets();
	void generateTest();
	void readSettingsXml();

private:
	friend class Sc27SettingsParser;

	/** _SC27_BET (56 bytes): a bat flying over the floor, the numbers are doubles */
	struct Bet {
		AniObject *_ani = nullptr; // +0
		double _power = 0; // +8: the speed
		double _angle = 0; // +16: the direction
		double _x = 0; // +24: the center
		double _y = 0; // +32
		double _powerCos = 0; // +40: the speed along x
		double _powerSin = 0; // +48: the speed along y
	};

	/** +216: the next tutorial of the scene */
	Common::String _tutorial;
	AniObject *_nextBet = nullptr; // +220: the waiting bet (ANI_BET), 0 when none
	PictureObject *_hitZone = nullptr; // +224: PIC_SC27_HITZONE2, where a bet counts
	PictureObject *_powerArrow = nullptr; // +228: PIC_POWER_ARROW, shows the strength of the throw
	AniObject *_driver = nullptr; // +232: ANI_VODILLA
	AniObject *_maid = nullptr; // +236: ANI_MAID
	AniObject *_batHandler = nullptr; // +240: ANI_BITAHANDLER, the rack of bets left
	Common::List<AniObject *> _spareBets; // +244: bets not thrown yet (std::list)
	Common::Array<Bet> _fallenBets; // +252: the bets that fell off the floor
	Common::Array<Bet> _bets; // +264: the bets on the floor
	float _dragStartX = 0; // +276: where the hero was touched
	float _dragStartY = 0; // +280
	int _launchPhase = 0; // +284: the frame of the throw when the touch was released, minus 6
	bool _aiming = false; // +288: the hero is touched and drawn back
	bool _maxPhase = false; // +289: hero drawn back fully (touch starts aiming)
	bool _wiping = false; // +290: MSG_SC27_STARTWIPE, the bets are swept to the right
	bool _buttonPushed = false; // +291: the driver pushed the button (no bets left)
	int _lostBets = 0; // +292: the bets that fell down the screen
	int _movingBets = 0; // +296: the bets that still move
	int _manTimer = 0; // +300: the milliseconds until the hero is drawn back one more frame
	bool _manAnimating = false; // +304: ManNextFunc runs (DoTakeBet .. StopDrag)
	bool _takeVent = false; // +305: MSG_SC27_TAKEVENT, the maid takes the vent as soon as she is free
	float _shootParamMult = 2.5f; // +308: sc_27_settings.xml BETS shootParamMult
	float _shootParamAdd = 8.0f; // +312: shootParamAdd
	float _friction = 0.035f; // +316: frict
	float _friction2 = 0.4f; // +320: frict2
	float _minVelocity = 0.5f; // +324: minVel
	int _numBets = 5; // +328: numBets
	int _numBetsToWin = 3; // +332: numBetsToWin
	float _frameDelayK = 1.0f; // +336: MAN frameDelayK
	float _arrowScale = 0.7f; // +340: the horizontal scale of the arrow
	float _arrowCenterX = 0; // +344: where the arrow stands
	float _arrowCenterY = 0; // +348
	bool _startEvent = true; // +352: the Flurry event "arcade start" is due (the next DoTakeBet)
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC27CONTROLLER_H
