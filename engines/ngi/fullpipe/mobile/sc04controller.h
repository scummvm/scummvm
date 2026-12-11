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

#ifndef NGI_FULLPIPE_SC04CONTROLLER_H
#define NGI_FULLPIPE_SC04CONTROLLER_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/vector2.h"
#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

class VisibleObject;
class MctlLadder;
class Movement;
class PictureObject;

/** CSc04Controller (scene 4: jar, plank, ladder, hand, arcade); offsets are the original's */
class Sc04Controller : public FPController {
public:
	explicit Sc04Controller(int sceneId);
	~Sc04Controller() override;

	bool controllerRunsSceneLogic() const override { return true; }
	// the methods that scene04.cpp implements (they work on g_vars->scene04_*)
	void onShow() override;
	void onRender(Common::Point scroll) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	bool canSwipeMan(float x, float y) override;
	void skipArcade() override;
	void updateScroll() override;

	// the overrides that sc04controller.cpp implements
	void cleanXml() override;
	bool canShowHelp() override;
	void checkTutorial() override;
	void onHide() override;
	void onKeyUp(uint32 key) override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;

	/** CSc04Controller::OnShow before / behind the margins (when controllerRunsSceneLogic()) */
	void onShowScene();
	void onShowSceneState();
	/** CSc04Controller::SkipArcade on the members (scene04.cpp skipArcade works on g_vars) */
	void skipArcadeController();
	/** CSc04Controller::OnMouseLKeyUp on the members (scene04.cpp onMouseLKeyUp works on g_vars) */
	bool onMouseLKeyUpController(uint32 id, float x, float y);

	void readSettingsXml();
	void slowDownBall();
	void speedUpBall();
	void startKozawka(bool first);
	void kozawTestPlank(MessageQueue *queue);
	void kozawLowerPlank();
	void kozawRaisePlank();
	bool manCanJump();
	void setJumpSteps(Movement *movement, int from, int to, const Vector2 *path, double scale);
	void moveSpringAttachments(int delta);
	void recalcSpring(uint32 elapsed);
	void onClickBottle();
	void doUpdateBottlePosition();
	void onClickButton();
	void doShowCoin();
	void gramoNextFunc(uint32 elapsed);
	void doUpdatePath();
	void doManFall();
	void doTakeBottle();
	void doStopArcade();
	void tryBall();
	void doStartArcade();
	void afterLadder();
	void doUpdateBottlePositionDown();
	void activateTasks();
	void doStartHand();
	void startHandNow();
	MessageQueue *doManJump();
	void onClickPlank();
	void doGotoLadder(MessageQueue *queue);
	MessageQueue *makeJumpNone(AniObject *kozaw, double factor);
	MessageQueue *makeJumpHit(AniObject *kozaw, double factor);
	MessageQueue *makeJumpTo(AniObject *kozaw);
	MessageQueue *makeJumpOver(AniObject *kozaw, double factor);
	void doShootKozawka();
	void doStandLadder(MessageQueue *queue);
	void tryLeaveLadder(uint32 id, float x, float y);
	void doWalkLadder(float x, float y);
	void onClickLadder();
	void onUtrubaClick(MessageQueue *queue);
	void doJumpFromBottle(MessageQueue *queue);
	void doWinArcade();
	void doDetachMan();
	void doDropBottle();
	void doTakeKozaw();
	void doAttachMan();
	void putKozawToBottle(AniObject *kozaw, PictureObject *bottle);
	/** Test mode (--start-movie="ladder=STEP@MS"): ladder queue to the step, like TryLeaveLadder */
	bool testLadderStep(int step);
	/** Test mode (plankjump=N): click the plank when the kozawka is at its frame N */
	bool testPlankJump(int frame);
	/** Test mode: the ladder exists and the hero stands on it without a queue */
	bool testLadderReady();
	/** Test mode (shootx=X): the x that DoShootKozawka judges the shot by, -1 = the kozawka's own */
	int _testShootX = -1;

private:
	friend struct XmlCheck;

	/** +148 of CFPController (arcade flag): set while the hero is on the ladder in this scene */
	bool &heroOnLadder() { return _arcadeRunning; }

	/** +214 (CFPController): upsell closeup is shown (MSG_CLOSEUPSELL stops the scene queues) */
	bool _closeUpSell = false;
	/** +216: the next tutorial of the scene */
	Common::String _tutorial;
	int _jumpStep = 0; // +220: ladder step of the hero's jump (DoManJump), never read
	bool _kozawShot = false; // +224: set by DoShootKozawka, cleared by DoGotoLadder/OnShow, never read
	Vector2 _jumpPath[20]; // +228: phase offsets of MV_KZW_JUMP (OnShow)
	Vector2 _jumpRotatePath[20]; // +388: same for MV_KZW_JUMPROTATE, scaled by SetJumm_pSteps
	Common::Array<AniObject *> _waitingKozaws; // +548: waiting for their walk to the plank
	Common::Array<AniObject *> _bottleKozaws; // +560: sitting in the jar
	AniObject *_walkingKozaw = nullptr; // +572: on its way (StartKozawka)
	AniObject *_lastKozaw = nullptr; // +576: the kozawka that was shot
	bool _arcade = false; // +580: the arcade runs (CanShowHelp, the camera, the music)
	bool _cameraLocked = false; // +581: the camera is held (CanSwipeMan reads it)
	bool _ballSlow = true; // +582: big ball has the slow frame delay (SlowDownBall, SpeedUpBall)
	bool _bottleTaken = false; // +583: the hand has the jar (DoTakeBottle)
	PictureObject *_bottle = nullptr; // +584: PIC_SC4_BOTTLE
	AniObject *_hand = nullptr; // +588: ANI_HAND
	AniObject *_plank = nullptr; // +592: ANI_PLANK
	AniObject *_clock = nullptr; // +596: ANI_CLOCK
	AniObject *_spring = nullptr; // +600: ANI_SPRING
	AniObject *_mumsy = nullptr; // +604: ANI_MAMASHA_4
	AniObject *_speaker = nullptr; // +608: ANI_SPEAKER_4
	AniObject *_lamps = nullptr; // +612: ANI_SC4_LAMPS
	int _speakerVariant = 0; // +616: the row of the table of the speaker phases
	int _speakerPhase = 0; // +620: the column
	int _speakerTimer = 0; // +624: the milliseconds that GramoNextFunc has not used yet (83 per step)
	float _clickHeroX = 0; // +628: the center of the hero when the ladder was clicked
	float _clickHeroY = 0; // +632
	bool _clockCanGo = true; // +636: the clock can start (the jar is on the spring)
	bool _coinPut = false; // +637: the coin is in, the arcade starts
	float _clickX = 0; // +640: the point of the click on the ladder
	float _clickY = 0; // +644
	MctlLadder *_ladder = nullptr; // +648: the ladder controller while the hero is on the ladder
	bool _manFalls = false; // +652: the hero falls into the jar (OnUpdate calls DoManFall)
	bool _handIsDown = false; // +653: the hand came down
	bool _dudeInBottle = false; // +654: the hero sits in the jar
	bool _kozawHeadRaised = false; // +655: the kozawka raised its head (MakeJumpTo)
	bool _objectIsTaken = true; // +656
	bool _ballWalksRight = true; // +657: the next ball rolls on QU_BALL_WALKR
	int _ballTimer = 0; // +660: the milliseconds since the last ball
	bool _bottleDropped = false; // +664: the jar falls (DoDropBottle)
	int _bottleFallSpeed = 0; // +668: the speed of the fall
	int _bottleWeight = 2; // +672: the weight on the spring
	int _kozawWeight = 2; // +676: the weight of a kozawka
	// +680: an int the constructor sets to 10, nothing reads it
	int _springOffset = 0; // +684: the speed of the spring (clicks add to it)
	int _springStep = 1; // +688: the damping step
	int _springCounter = 0; // +692: the crossings of the weight
	int _springTimer = 0; // +696: the milliseconds that RecalcSpring has not used yet (83 per step)
	int _springPos = 0; // +700: the phase of the spring
	int _springMax = 13; // +704: the last phase
	bool _musicStopped = false; // +708: MSG_STOP_MUS was handled, the loop must not start again
	Common::Array<VisibleObject *> _bottleObjects; // +712: objects that move with the spring
	float _kozawDelayK = 1.0f; // +724: sc_4_settings.xml KOZAWKA frameDelayK
	float _kozawStartDelay = 0.0f; // +728: KOZAWKA startDelay (seconds)
	float _clockDelayK = 1.0f; // +732: CLOCK frameDelayK
	int _springState = 0; // +736: the stage of the fall of the jar (DoUpdateBottlePositionDown)
	bool _kozawInBottle = false; // +740: a kozawka sits in the jar (MSG_KOZAWRESTART on leaving)
	bool _hintPending = false; // +741: MSG_SC4_SHOW_HINT is sent when the hero climbs the ladder
	bool _coinTaskPending = false; // +742: GET_COIN_SC4 is activated when the jar has landed
	PictureObject *_arrow = nullptr; // +744: PIC_SC_4_ARROW_1, the arrow of the ladder
	int _ladderTimer = -1; // +748: the milliseconds since the hero stopped on the ladder, -1 stopped
	int _blinkTimer = -1; // +752: the arrow wiggles every 174 ms, -1 stopped
	bool _blinkToggle = false; // +756
	bool _ladderActed = false; // +757: the hero jumped or the hand started
	AniObject *_domino = nullptr; // +760: ANI_DOMINO_3
	bool _demoScroll = false; // +764: demo scroll on the first visit
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC04CONTROLLER_H
