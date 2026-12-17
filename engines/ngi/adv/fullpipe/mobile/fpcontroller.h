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

#ifndef NGI_FULLPIPE_FPCONTROLLER_H
#define NGI_FULLPIPE_FPCONTROLLER_H

#include "common/scummsys.h"
#include "common/hashmap.h"

#include "ngi/scenecontroller.h"
#include "ngi/vector2.h"

namespace NGI {

class AniObject;
class BitmapFont;

namespace Fullpipe {


/** the key of the border map of CFPController */
enum SideMove : uint32 {
	kSideLeft = 0xFFFFFFFF,
	kSideRight = 1
};

/** CFPController: base of the scene controllers; offsets in the comments are the original's */
class FPController : public ISceneController {
public:
	explicit FPController(int sceneId);

	// ISceneController overrides of CFPController
	/** CFPController::OnShow (camera part), EnableArcadeButton */
	void onShow() override;
	/** CFPController::OnHide (14A488) */
	void onHide() override;
	/** CFPController::Suspend (14D430), Resume (14A130) */
	void suspend() override;
	void resume() override;
	/** CFPController::OnStartQueue (14A2D8): the snapshot of the managers */
	void onStartQueue(uint32 queueId, uint32 sceneId) override;
	/** CFPController::OnUpdate: UpdateScroll, TestScroll every 10 ms, TestSwipe */
	void onUpdate(uint32 elapsed) override;
	/** CFPController::OnMessage: lift messages, MSG_SET_SAVING, MSG_RESETDEST only */
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	/** CFPController::OnGuiEvent: BTN_SKIP_ARCADE skips the arcade and hides the button */
	void onGuiEvent(const Common::String &id, const Common::String &event) override;
	/** CFPController::OnKeyUp (14A930): keys 0 map, 4 main menu, 68 debug scene */
	void onKeyUp(uint32 key) override;
	/** CFPController::SaveGameData (10836C, 202104): the task manager and the settings are saved */
	void saveGameData();
	/** CFPController::EnableArcadeButton (149088): PIC_SC8_ARCADENOW, the cheater sees it */
	void enableArcadeButton(bool enable);
	/** CFPController::OnRender (14B704): CheckInvItem */
	void onRender(Common::Point scroll) override;
	void onRenderBottom(Common::Point scroll) override;
	void onRenderTop(Common::Point scroll) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	/** CFPController::OnMouseLKeyUp (14F08C): swipe, then the tap; true when handled */
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	/** CFPController::OnMouseMove and OnMouseLKeyUpTop: the exits */
	bool onMouseMove(uint32 id, float x, float y) override;
	bool onMouseLKeyUpTop(uint32 id, float x, float y) override;
	void executeUserCmd(Command *cmd, MessageQueue *queue) override;
	bool updateUserCmd(Command *cmd, uint32 elapsed) override;
	bool isInventoryEnabled() override { return true; }
	bool isInventoryRendered() override { return true; }

	// virtual methods that CFPController adds (vtable slots from 0x2DE258)
	virtual bool canShowHelp() { return true; }
	/** CFPController::SkipArcade clears +213; the controllers of the arcade scenes override it */
	virtual void skipArcade() { _skipArcade = false; }
	virtual bool canSwipeMan(float x, float y) { return true; }
	/** CFPController::OnCloseUpsell (slot 72): empty here */
	virtual void onCloseUpsell() {}
	/** CFPController::IsNeedReact (slot 73): tap on something that reacts, ANI_REACT shines there */
	virtual bool isNeedReact(float x, float y);
	/** CFPController::CheckTutorial (slot 70): empty here, scenes with a tutorial override it */
	virtual void checkTutorial() {}
	/** CGObject::CleanXml (slot 5): resets the state; CScene::CleanXml calls it */
	void cleanXml() override {}
	/** CFPController::GetCursorType (14EAC0) */
	int getCursorType(float x, float y) override;
	/** CFPController::InitMctl (149570): the MCTL_COMPOUND node; the scene keeps the controller */
	void initMctl(const XmlNode &node);
	/** CFPController::OnSceneInit (14F9C8) */
	void onSceneInit() override;
	/** CFPController::CopyCommonQeueus (14F584): the queues of SC_COMMON become queues of the scene */
	void copyCommonQueues();
	/** CFPController::FillCursorData (14F64C): the cursor type of the objects of the scene (+96) */
	void fillCursorData();
	/** +208: ANI_REACT of SC_COMMON (CFPController::OnSceneInit puts it into the scene) */
	AniObject *_react = nullptr;
	/** CFPController::CheckInvItem (14B5B8): the "<item>_H" outline where the cursor item fits */
	void checkInvItem();
	/** CFPController::OnInteractStarted (14CA94): puts GO_MCTL into the queue */
	void onInteractStarted(const Common::String &interactionId, MessageQueue *queue);
	/** CFPController::ExecCmdMctl (14936C), UpdateCmdMctl (148EC8): GO_MCTL walks the hero */
	/** CFPController::ExecCmdLogic (149500): CStateManager::SetState(title, state) */
	void execCmdLogic(Command *cmd, MessageQueue *queue);
	/** CFPController::ExecCmdToStatic (14917C): MoveToStatic, shown unless needShow is 0 */
	void execCmdToStatic(Command *cmd, MessageQueue *queue);
	void execCmdMctl(Command *cmd, MessageQueue *queue);
	bool updateCmdMctl();
	/** CFPController::ExecCmdMouse (14B3C0), RunInteractionWithMouse (14D5E0) */
	void execCmdMouse(Command *cmd, MessageQueue *queue);
	void runInteractionWithMouse(const Common::String &interactionId, float x, float y);
	/** CFPController::OnItemInCursor (149478): the bar item goes to state 1 */
	void onItemInCursor(const Common::String &itemId);
	/** INVENTORY_ITEM_FROM_CURSOR (CFPController::OnItemFromCursor, 149BD8) */
	void onItemFromCursor(const Common::String &itemId);
	/** CFPController::OnInteractPrestart (14B500), OnInteractEnded (14BAFC) */
	void onInteractPrestart();
	void onInteractEnded(const Common::String &interactionId, MessageQueue *queue);
	uint _hintedItemId = 0; // +196: item whose outline was shown last
	uint _itemInCursorId = 0; // +200: picture id of the cursor item
	uint _interactItemId = 0; // +204: item of the running interaction
	virtual void updateScroll();
	virtual void limitScroll();
	virtual void defaultScroll();
	virtual bool touchScroll();

	void testScroll();
	int checkBorders(float cursorX, float cursorY) const;
	bool isScrollXScene() const;
	bool isScrollYScene() const;
	/** CFPController::ExecCmdScroll */
	void execCmdScroll(Command *cmd);
	/** CFPController::UpdateCmdScroll: true while the camera moves to the command's point */
	bool updateCmdScroll(const Command *cmd);

	// swipe walking (touch)
	void resetSwipeParams();
	void testSwipe();
	bool trySwipeMan(float x, float y, bool nearest);
	bool tryStartInteractMan();
	bool checkTry() const;
	/** CFPController::CheckQueues: forgets targets and interaction when the hero has no queue */
	void checkQueues();
	bool canInterruptManQueue() const;
	bool moveBorders(float x, float y);
	void calcFinPoint(float &x, float &y);
	void initBorders();
	/** CFPController::MctlStartMove */
	MessageQueue *mctlStartMove(float x, float y, bool fuzzy, int staticsId, bool mirror);
	/** CFPController::InterruptManQueue (148DFE) */
	void interruptManQueue();
	void forgetQueue(MessageQueue *queue) override;


	/** The camera fields that a scene controller changes (CSc04Controller::UpdateScroll ...) */
	void setFollowHero(bool follow);
	void setScrollTarget(float dx) { _smooth = true; _targetX = dx; }
	void scrollTo(float dx, float dy) { _targetX = dx; _targetY = dy; _smooth = true; }
	bool isTouching() const { return _touching; }
	bool wasDragged() const { return _dragged; }

protected:
	/** CFPController::FlurryArcadeStart (14D34C): restarts the time of CNoActionLogger (+8) */
	void flurryArcadeStart(const char *aniName);
	AniObject *hero() const;
	float cursorX() const;
	float cursorY() const;
	float marginX() const;
	float marginY() const;

	float _heroCenterX = 0; // +28
	float _heroCenterY = 0; // +32
	// +36..+48: margins and offsets set by the scene controllers, 0 in the base
	float _marginX = 0;
	float _marginY = 0;
	float _offsetX = 0;
	float _offsetY = 0;
	float _targetX = 0; // +52: the scroll target, relative to the camera
	float _targetY = 0; // +56
	AniObject *_follow = nullptr; // +60: camera target (the hero), 0 when a scene moves the camera
	bool _scrollX = true; // +64
	bool _scrollY = true; // +65
	uint32 _elapsed = 0; // +68: the time that is not used yet, 10 ms per step
	float _lastTargetX = 0; // +72: where the hero was sent last
	float _lastTargetY = 0; // +76
	float _failedTargetX = 0; // +80: where the hero could not be sent
	float _failedTargetY = 0; // +84
	/** +20: walk queue, +24: interaction queue; the hero holds one (_gameVersion >= 201501) */
	MessageQueue *_walkQueue = nullptr;
	MessageQueue *_interactionQueue = nullptr;
	VisibleObject *_interactObject = nullptr; // +88: the object of the interaction under the cursor
	Common::HashMap<uint, int> _cursorTypes; // +96: object id -> cursor type of the CURSORS of the scene
	const BitmapFont *_font = nullptr; // +144: "dbg.xml", never read
	Common::HashMap<uint32, Vector2> _borders; // +120: swipe target points of the borders, key SideMove
	bool _touching = false; // +150: the button is down
	bool _dragged = false; // +151: the camera was moved while the button was down
	float _touchOffsetX = -1; // +152, +156: the touch relative to the camera
	float _touchOffsetY = -1;
	float _touchCameraX = -1; // +160, +164: the camera when the button went down
	float _touchCameraY = -1;
	float _touchX = -1; // +168, +172: the touch (scene coordinates)
	float _touchY = -1;
	float _touchStartCameraX = -1; // +176, +180
	float _touchStartCameraY = -1;
	float _swipeThreshold = 310; // +184
	// +152, +156: scaled by the screen DPI from 202104, else 5 and 50
	float _touchSlop = 5.0f;
	float _swipeMinDistance = 50.0f;
	bool _smooth = false; // +188: a SET_SCROLL command with scroll=1 is moving the camera
	bool _swipeWalking = false; // +189: the hero walks to the end of the scene
	int _swipeDirection = 0; // +192: -1 left, 1 right, 0 none
	bool _arcadeRunning = false; // +148: set by the arcade scenes
	bool _field149 = true; // +149
	bool _swiped = false; // +212: a swipe was made, the tap is not handled
	bool _skipArcade = false; // +213
	bool _upsellShown = false; // +214: the upsell scene was pushed (MSG_SHOW_UPSELL)
};

/** lrand48() of the Android code: 0 .. 0x7FFFFFFF */
uint32 random31();
/** `n * lrand48() / 0x7FFFFFFF` as the original: the int product wraps for n > 1, as shipped */
int scaledRandom(int n);

/** CSplashScreenController::CreateControllers for one scene */
void createSceneController(int sceneId);

/** CGame::AssignController: the controller of the scene, CFPController for the others */
FPController &sceneController(Scene &scene);
/** The controller of the scene (made at first use before 201509); not always an FPController */
ISceneController &ensureSceneController(Scene &scene);

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_FPCONTROLLER_H
