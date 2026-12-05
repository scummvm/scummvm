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

#ifndef NGI_FULLPIPE_SC29CONTROLLER_H
#define NGI_FULLPIPE_SC29CONTROLLER_H

#include "common/array.h"
#include "common/list.h"

#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

class GuiElement;

/** CSc29Controller: the porter arcade (jump or bend under the shells, bearded men walk in) */
class Sc29Controller : public FPController {
public:
	explicit Sc29Controller(int sceneId);
	~Sc29Controller() override;

	void cleanXml() override;
	bool canSwipeMan(float x, float y) override;
	bool canShowHelp() override;
	void checkTutorial() override;
	void skipArcade() override;
	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	void onKeyUp(uint32 key) override;
	int getCursorType(float x, float y) override;
	void updateScroll() override;
	void onUpdate(uint32 elapsed) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	bool onMouseRKeyUp(uint32 id, float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void onGuiEvent(const Common::String &id, const Common::String &event) override;
	void onRender(Common::Point scroll) override;

	bool doJump();
	bool doBend();
	void updateManRideback(uint32 elapsed);
	void tryShoot();
	void hitAssGreen();
	void hitAssRed();
	bool hitsManRed(AniObject *ani, int maxX);
	bool hitsManGreen(AniObject *ani, int maxX);
	void updateButtons(uint32 elapsed);
	void doJumpfromL();
	void updateManRide();
	void doJumpfromR();
	void updateManRideRight();
	void doJumptoR();
	void countLoopBeardeds(uint32 elapsed);
	void calcScore();
	void doJumptoL();
	void tryEscapeShooters();
	void updateManPosition(uint32 elapsed);
	void onClickPorter();
	void doHitMan();
	void removeCopies();
	void doWinArcadeNow();
	void updateShellFlight(uint32 elapsed);
	void doShootGreen();
	void doShootRed();
	void readSettingsXml();

private:
	/** _SC29_BEARDED: a bearded man (copy of ANI_BEARDED_CMN) walking in while the arcade runs */
	struct Bearded {
		AniObject *_ani = nullptr; // +0
		bool _walking = false; // +4: the queue BRD1 or BRD2 has started him, he walks until he is out
		int _counter = 0; // +8: the milliseconds since he left
	};

	/** +216: the next tutorial of the scene */
	Common::String _tutorial;
	float _manSpeed = 0.024f; // +220: sc_29_settings.xml MAN speed
	float _shootDelayMin = 2075.0f; // +224: SHOOT delayMin * 1000
	float _shootDelayMax = 6225.0f; // +228: SHOOT delayMax * 1000
	float _greenSpeed = 0.36f; // +232: SHOOT greenSpeed
	float _redSpeed = 0.36f; // +236: SHOOT redspeed
	AniObject *_porter = nullptr; // +240: ANI_PORTER
	AniObject *_shooter1 = nullptr; // +244: ANI_SHOOTER1
	AniObject *_shooter2 = nullptr; // +248: ANI_SHOOTER2
	AniObject *_ass = nullptr; // +252: ANI_ASS
	GuiElement *_arrowUp = nullptr; // +256: BTN_ARROW_UP (slides in from the right)
	GuiElement *_arrowDown = nullptr; // +260: BTN_ARROW_DOWN (slides in from the left)
	float _manX = 0; // +264: the center of the hero
	float _manY = 0; // +268
	bool _manIsRiding = false; // +272: the hero rides the porter to the right
	bool _arcadeIsOn = false; // +273
	bool _reachedFarRight = false; // +274
	bool _rideBackEnabled = false; // +275
	bool _manIsHit = false; // +276
	bool _scrollingDisabled = false; // +277
	int _hitBall = 0; // +280: the id of the shell that hit the hero (the laugh depends on it)
	int _scrollSpeed = 0; // +284: not used by the original after it is cleared
	int _shootCountdown = 0; // +288: the milliseconds since the last shot
	int _shootDelay = 0; // +292: the milliseconds until the next shot
	Common::List<AniObject *> _greenBalls; // +296: the shells that are ready (std::list)
	Common::Array<AniObject *> _flyingGreenBalls; // +304 (std::vector)
	Common::List<AniObject *> _redBalls; // +316
	Common::Array<AniObject *> _flyingRedBalls; // +324
	Common::Array<Bearded> _bearders; // +336
	MessageQueue *_hitQueue = nullptr; // +348: the queue of the hit hero, until MSG_SC29_STOP_HITQUEUE
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC29CONTROLLER_H
