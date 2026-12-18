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

#include "common/config-manager.h"
#include "common/debug.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "ngi/ngi.h"
#include "ngi/gfx.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/mdream/dispatcher.h"
#include "ngi/adv/mdream/inert_env.h"
#include "ngi/adv/mdream/rules.h"
#include "ngi/adv/mdream/runtime.h"

namespace NGI {

namespace Mdream {

const uint16 Dispatcher::kStoneTargets[4] = { 115, 163, 54, 188 };	// 44E988 objects the stone can hit
const uint16 Dispatcher::kMushroomIds[4] = { 464, 470, 474, 476 };	// 44E9A0 MUSH1 .. MUSH4
const uint16 Dispatcher::kTakeMushIds[4] = { 481, 508, 511, 514 };	// 44E9A8 TakeMush1 .. 4
const uint16 Dispatcher::kTakeMushIdsRight[4] = { 483, 510, 513, 516 };	// 44E9B0 rTakeMush1 .. 4
const uint16 Dispatcher::kThrowMushIds[4] = { 484, 517, 519, 521 };	// 44E9B8 ThrowMush1 .. 4
const uint16 Dispatcher::kThrowMushIdsRight[4] = { 485, 518, 520, 522 };	// 44E9C0 rThrowMush1 .. 4
const uint16 Dispatcher::kBoyWithMushIds[4] = { 482, 509, 512, 515 };	// 44E9C8 BoyWithMush1 .. 4
const uint16 Dispatcher::kMushShowQueues[4] = { 251, 578, 579, 580 };	// 44E9D0 MUSH_1 .. 4_SHOW queues
const uint16 Dispatcher::kGoatIds[7] = { 340, 356, 353, 357, 358, 359, 360 };	// 44E9D8 GOAT1 .. GOAT7
const int Dispatcher::kMushroomXOffsets[4] = { 53, 52, 50, 53 };	// 447550 take position beside the mushroom

// the defaults of the environment that need no runtime

int DispatcherEnv::crtRand() {
	return g_ngi->_rnd.getRandomNumber(32767);
}

void DispatcherEnv::postClose() {
	g_ngi->quitGame();
}

void DispatcherEnv::showCursor(bool show) {
}

void DispatcherEnv::clearSceneScroll() {
}

void DispatcherEnv::setCursorOver(int kind) {
}

bool DispatcherEnv::cursorVisible() {
	return true;
}

void DispatcherEnv::cdPrepareTrack(int track) {
}

int DispatcherEnv::cdCurrentTrack() {
	return -1;
}

// AniObject_getPivotXY (4141F0): the movement first, then the statics
Common::Point DispatcherEnv::aniPivotXY(AniObject *ani) {
	return ani->getSomeXY();
}

bool DispatcherEnv::aniHasMovement(AniObject *ani) {
	return ani->currMovement() != nullptr;
}

int DispatcherEnv::aniMovementPhaseKind(AniObject *ani) {
	const Movement *movement = ani->currMovement();

	return movement && movement->_curPhase ? movement->_curPhase->_messageNum : 0;
}

int DispatcherEnv::aniStaticsKind(AniObject *ani) {
	const Statics *statics = ani->currStatics();

	return statics ? statics->_messageNum : 0;
}

int DispatcherEnv::aniMovementFrame(AniObject *ani) {
	const Movement *movement = ani->currMovement();

	return movement ? movement->_curFrame : 0;
}

// game.yyy keeps the stage word; the configuration keeps it here, 2 when there is none
int DispatcherEnv::loadStageWord() {
	if (ConfMan.hasKey("mdream_stage"))
		return ConfMan.getInt("mdream_stage");

	return 2;
}

// the marker file g17o34.zz7 of the finished game is a key of the configuration
void DispatcherEnv::createFinishedMarker() {
	ConfMan.setBool("mdream_finished", true);
	ConfMan.flushToDisk();
}

Dispatcher::Dispatcher(DispatcherEnv *env) : _hoverObject(hoverObjectSlot()), _doorObject(doorObject()), _env(env) {
}

Dispatcher::~Dispatcher() {
}

void Dispatcher::setEnv(DispatcherEnv *env) {
	_env = env;
}

// dword_4643F8: the exe of 1999 holds 6 in its data, the other builds use the literal 3
int Dispatcher::albumGamesNeeded() const {
	return czechRules() ? 6 : 3;
}

// MSG_STOP_MOVE (parent 2): the basket starts when the boy stops beside it
bool Dispatcher::startsBasketOnStop() const {
	return czechRules();
}

// MSG_BOY_LOOSE_VORON (3333): the timer 468B10 and the soft fall of the boy before the raven
bool Dispatcher::softDeathOnRaven() const {
	return czechRules();
}

// MSG_START_MOVE: the exe of 1999 leaves the squirrel call to MSG_STOP_MOVE
bool Dispatcher::squirrelCallOnStop() const {
	return czechRules();
}

// the table of MSG_TEST_DIST (CZ 6128-6145): the objects of the cursor of the hand and of the hit
int Dispatcher::handCursorOver(int id) const {
	if (!czechRules())
		return kOverArrow;

	switch (id) {
	case 54:	// STUMP
	case 115:	// VORON
	case 255:	// WOLF
		return kOverHit;

	case 2:		// BOY
	case 163:	// BEAR
	case 188:	// BASKET
	case 305:	// POT
	case 340:
	case 353:
	case 356:
	case 357:
	case 358:
	case 359:
	case 360:
	case 464:
	case 470:
	case 474:
	case 476:
	case 629:
	case 649:
	case 666:
		return kOverHand;

	default:
		return kOverArrow;
	}
}

// cd_queueTrack (4083D0) of the menu quit: the track 37 ends the music
int Dispatcher::quitTrack() const {
	return czechRules() ? 37 : -1;
}

// the counter (+52) of TimedCommand 4689E0
int Dispatcher::voronEndCounter() {
	return _env->timerCounter(_timers.voronEnd);
}

// msg_dispatch (41D4E0): the prologue, the kind chain and the epilogue
bool Dispatcher::handle(Message *msg, bool ownsMsg) {
	// the steps of the boy on the bridge sound as the bridge steps
	if ((msg->_cmd == 690 || msg->_cmd == 698) && _hero) {
		const int x = _hero->pivotX();

		if (x > 4154 && x < 4496)
			msg->_cmd = 1053;
	}

	if (!_probing)
		_env->tickTimersAndSounds(msg);

	debugC(5, kDebugEvents, "dispatch %d parent %d z %d chapter %d hero %d state %d sleep %d", msg->_cmd, msg->_parentId, msg->_z,
		_chapter, _hero ? _hero->_id : -1, _heroStateId, _bearSleepState);

	// the menu takes every message while it is open
	if (_menuDialog) {
		epilogueMenu(msg);

		if (ownsMsg)
			delete msg;

		return true;
	}

	// v879: the message position in scene coordinates, kept apart for every nested message
	const Common::Point savedClick = _click;
	const Common::Rect view = viewport();

	_click = Common::Point(msg->_x + view.left, msg->_y + view.top);

	if (rules2004() && !_probing)
		limitWalks();

	const int kind = msg->_cmd;
	bool handled;

	if (_probing)
		_probedPart = kind <= 998 ? 'a' : (kind <= 1026 ? 'b' : 'c');

	if (kind <= 998)
		handled = partA(msg);
	else if (kind <= 1026)
		handled = partB(msg);
	else
		handled = partC(msg);

	_click = savedClick;

	// LABEL_2372: stub_returnTrue (415D80) does nothing, the message goes when the sender gave it
	if (ownsMsg)
		delete msg;

	return handled;
}

// msg_dispatch (40E910): the boy past 2550 may not walk on until he has hit the sleeping bear
void Dispatcher::limitWalks() {
	_walkLimited = 0;

	if (!_bearApproachWatch || !_bearPassed || _bearPassAllowed)
		return;

	// crash guard: the exe reads the hero without a test
	if (!_hero)
		return;

	if (_hero->pivotX() <= 2550) {
		_cameraFollowOn = 1;
	} else {
		_cameraFollowOn = 0;
		_walkLimited = 1;
	}
}

// the kinds that the exe of 1999 added: the other builds ignore them
bool Dispatcher::partCzech(Message *msg) {
	if (!czechRules())
		return false;

	switch (msg->_cmd) {
	case 1121:	// MSG_SET_Z_300
		return run(&Dispatcher::onSetZ300, "onSetZ300", msg);
	case 3333:	// MSG_BOY_LOOSE_VORON
		return run(&Dispatcher::onBoyLooseVoron, "onBoyLooseVoron", msg);
	case 3334:	// MSG_STOP_BASKET
		return run(&Dispatcher::onStopBasket, "onStopBasket", msg);
	case 3335:	// MSG_TRY_RIGHT
		return run(&Dispatcher::onTryRight, "onTryRight", msg);
	case 3444:	// MSG_ENTER_COTTAGE
		return run(&Dispatcher::onEnterCottage, "onEnterCottage", msg);
	case 3555:	// MSG_CHECK_NOW
		return run(&Dispatcher::onCheckNow, "onCheckNow", msg);
	default:
		return false;
	}
}

bool Dispatcher::run(Handler handler, const char *name, Message *msg) {
	if (_probing) {
		_probedHandler = name;

		return true;
	}

	debugC(3, kDebugEvents, "handler %s kind %d parent %d z %d hero %d at %d chapter %d input %d", name, msg->_cmd, msg->_parentId, msg->_z,
		_hero ? _hero->_id : 0, _hero ? _hero->pivotX() : 0, _chapter, _inputEnabled);

	(this->*handler)(msg);

	return true;
}

bool Dispatcher::probeKind(int kind, char &part, const char *&handler) {
	Message message(0, kind, 0, 0, 0, 1, 0, 0, 0);
	const bool wasProbing = _probing;

	_probing = true;
	_probedPart = 0;
	_probedHandler = nullptr;

	const bool handled = handle(&message, false);

	_probing = wasProbing;
	part = _probedPart;
	handler = _probedHandler;

	return handled;
}

Scene *Dispatcher::scene() const {
	return g_ngi->_currentScene;
}

Common::Rect Dispatcher::viewport() const {
	return g_ngi->_sceneRect;
}

AniObject *Dispatcher::objectById(int id) const {
	return sceneAniObject(scene(), id);
}

MessageQueue *Dispatcher::queueById(int id) const {
	return sceneQueue(scene(), id);
}

// new Message (0x34) with Message_ctor (40A050), then msg_dispatch (41D4E0, 1)
void Dispatcher::post(int parent, int kind, int x, int y, int z) {
	sendOwned(new Message(parent, kind, x, y, z, 1, 0, 0, 0));
}

// msg_dispatch (41D4E0, 0): the original never deletes these messages
void Dispatcher::postKept(int parent, int kind, int x, int y, int z) {
	Message *msg = new Message(parent, kind, x, y, z, 1, 0, 0, 0);

	handle(msg, false);
	delete msg;
}

// LABEL_1038, LABEL_1635 and LABEL_2358 (the tails of the posts)
void Dispatcher::sendOwned(Message *msg) {
	handle(msg, true);
}

MessageQueue *Dispatcher::copyQueue(int id) {
	return Mdream::copyQueue(queueById(id), 0);
}

// Command_ctor (40A240)
Command *Dispatcher::newCommand(int parent, int kind, int messageNum, int x, int y, int z, int wait) {
	Command *command = new Command(parent, kind, messageNum, x, y, z, wait, 0, 0, 0);

	command->_excFlags |= 2;

	return command;
}

// MessageQueue_setParentIdAll (40AAF0)
void Dispatcher::setParentIdAll(MessageQueue *queue, int parentId) {
	if (!queue)
		return;

	for (uint i = 0; i < queue->getCount(); i++)
		queue->getCommandByIndex(i)->_parentId = parentId;
}

// CPtrList_AddTail (43C9AD) of the list of the running queues
void Dispatcher::registerQueue(MessageQueue *queue) {
	g_ngi->_globalMessageQueueList->addMessageQueue(queue);
}

int Dispatcher::movementIdOf(const AniObject *ani) {
	const Movement *movement = ani ? ani->currMovement() : nullptr;

	return movement ? movement->_id : 0;
}

int Dispatcher::staticsIdOf(const AniObject *ani) {
	const Statics *statics = ani ? ani->currStatics() : nullptr;

	return statics ? statics->_id : 0;
}

int Dispatcher::phaseWidth(const Movement *movement) {
	return movement && movement->_curPhase ? movement->_curPhase->getDimensions().x : 0;
}

Common::Point Dispatcher::currSize(const AniObject *ani) {
	const Movement *movement = ani->currMovement();
	const Phase *phase = movement ? movement->_curPhase : ani->currStatics();

	if (!phase)
		return Common::Point();

	const Dims dims = phase->getDimensions();

	return Common::Point(dims.x, dims.y);
}

// Command_ctor (40A240) with the kind 17 and CPtrList_AddTail (43C9AD)
void Dispatcher::cmdMsg(MessageQueue *queue, int parent, int kind) {
	queue->addCommandToEnd(newCommand(parent, kCmdMessage, kind));
}

void Dispatcher::addCmdMsg(MessageQueue *queue, int pos, int parent, int kind) {
	addCommand(queue, pos, newCommand(parent, kCmdMessage, kind));
}

// MessageQueue_addCommand (40AA60)
void Dispatcher::addCommand(MessageQueue *queue, int pos, Command *command) {
	Command *neighbour = queue->getCommandByIndex(pos);

	if (neighbour) {
		if (command->_parentId == 0)
			command->_parentId = neighbour->_parentId;

		queue->addCommand(pos, command);
		return;
	}

	if (command->_parentId == 0) {
		Command *last = queue->getCount() ? queue->getCommandByIndex(queue->getCount() - 1) : nullptr;

		if (last) {
			command->_parentId = last->_parentId;
		} else if (command->_cmd != kCmdQueue) {
			// an empty queue takes only a queue command without a parent
			delete command;
			return;
		}
	}

	queue->addCommandToEnd(command);
}

void Dispatcher::heroPose(int state, int stop, int go) {
	_heroStateId = state;
	_heroStopId = stop;
	_heroGoId = go;
}

// LABEL_2342
void Dispatcher::setQueueTail(AniObject *ani, MessageQueue *queue) {
	_env->aniSetMessageQueue(ani, queue);
}

// mushroom_indexOfId (41B410)
int Dispatcher::mushroomIndexOfId(int id) {
	for (int i = 0; i < 4; i++) {
		if (kMushroomIds[i] == id)
			return i;
	}

	return -1;
}

// motion_reachedX (4020F0)
bool Dispatcher::reachedX(int x, int target, int step) {
	return motionReachedX(x, 0, target, 0, step);
}

// RectList_containsPoint (42D4A0)
bool Dispatcher::containsPoint(const Common::List<Common::Rect> &list, const Common::Point &pos) {
	for (Common::List<Common::Rect>::const_iterator it = list.begin(); it != list.end(); ++it) {
		if (it->contains(pos))
			return true;
	}

	return false;
}

// MenuPanel_scalarDeletingDtor (42D5E0): MenuPanel_close and the delete are the destructor
void Dispatcher::closeMenu() {
	delete _menuDialog;
	_menuDialog = nullptr;
}

// the self test of the routing

namespace {

struct Route {
	int kind;
	char part;
	const char *handler;
};

const Route kRoutes[] = {
	{ 79, 'a', "onTestHitBoy" },
	{ 138, 'a', "onVoronBoyDist" },
	{ 171, 'a', "onVoronShift" },
	{ 183, 'a', "onStopShift" },
	{ 204, 'a', "onBasketFalling" },
	{ 205, 'a', "onBasketHits" },
	{ 214, 'a', "onTestDist" },
	{ 282, 'a', "onBoyScared" },
	{ 311, 'a', "onShowPot" },
	{ 312, 'a', "onHidePot" },
	{ 330, 'a', "onBoyHide" },
	{ 332, 'a', "onShowSquirrel" },
	{ 429, 'a', "onDropStone" },
	{ 456, 'a', "onStumpScares" },
	{ 463, 'a', "onNegativeShift" },
	{ 489, 'a', "onMushroomShow" },
	{ 499, 'a', "onHideMush" },
	{ 523, 'a', "onTestMushHere" },
	{ 561, 'a', "onTestBadMush" },
	{ 608, 'a', "onHideSwingMush" },
	{ 616, 'a', "onStoneFalling" },
	{ 695, 'a', "onMushmanShow" },
	{ 764, 'a', "onWolfScaresBoy" },
	{ 827, 'a', "onBoyChooseCryBear" },
	{ 998, 'a', "onStopNow" },
	{ 1001, 'b', "onNothing" },
	{ 1002, 'b', "onCarefull" },
	{ 1003, 'b', "onMouse" },
	{ 1004, 'b', "onStartGame" },
	{ 1006, 'b', "onEndStart" },
	{ 1007, 'b', "onHit" },
	{ 1008, 'b', "onEndGame" },
	{ 1009, 'b', "onBeat" },
	{ 1010, 'b', "onEndEndGame" },
	{ 1011, 'b', "onStartMove" },
	{ 1012, 'b', "onStopMove" },
	{ 1013, 'b', "onLongTimeCarefull" },
	{ 1014, 'b', "onLongTimeStick" },
	{ 1017, 'b', "onDefault" },
	{ 1018, 'b', "onLeft" },
	{ 1019, 'b', "onRight" },
	{ 1020, 'b', "onLeftEnd" },
	{ 1021, 'b', "onLeftEnd" },
	{ 1026, 'b', "onChangePouse" },
	{ 1034, 'c', "onBoyFallStump" },
	{ 1035, 'c', "onAddShadow" },
	{ 1040, 'c', "onTestHit" },
	{ 1049, 'c', "onVoronAttack" },
	{ 1050, 'c', "onVoronFall" },
	{ 1051, 'c', "onBoyFall" },
	{ 1052, 'c', "onBoyLoose" },
	{ 1060, 'c', "onBasketStartFall" },
	{ 1063, 'c', "onBoyZ" },
	{ 1065, 'c', "onWolfFall" },
	{ 1068, 'c', "onEndPot" },
	{ 1069, 'c', "onEndClimb" },
	{ 1070, 'c', "onIngameStartConstruct" },
	{ 1071, 'c', "onIngameStart15" },
	{ 1072, 'c', "onIngameStartPaint" },
	{ 1073, 'c', "onIngameStartPuzzle" },
	{ 1079, 'c', "onIngameStop" },
	{ 1080, 'c', "onIngameFinish" },
	{ 1090, 'c', "onReact" },
	{ 1107, 'c', "onBearChooseHrr" },
	{ 1112, 'c', "onCdTrack3" },
	{ 2000, 'c', "onMouseMove" },
	{ 2001, 'c', "onMouseUp" },
	{ 2002, 'c', "onClickObject" },
	{ 2003, 'c', "onChangeStick" },
	{ 2010, 'c', "onRestartGameTotal" },
	{ 2020, 'c', "onGotoPot" },
	{ 2021, 'c', "onGotoWolf" },
	{ 2022, 'c', "onGotoBear" },
	{ 2023, 'c', "onGotoBasket" },
	{ 2024, 'c', "onGotoGivePot" },
	{ 2025, 'c', "onGotoBearWolf" },
	{ 2026, 'c', "onGotoBearStump" },
	{ 2027, 'c', "onGotoMushman" },
	{ 2028, 'c', "onGotoEndBasket" },
	{ 2029, 'c', "onGotoEndWolf" },
	{ 2101, 'c', "onMushBadGood" },
	{ 2102, 'c', "onMushBadGood" },
	{ 2104, 'c', "onMushUnused" },
	{ 2105, 'c', "onMushUnusedSide" },
	{ 2110, 'c', "onRelie" },
	{ 2111, 'c', "onRestartRelie" },
	{ 2880, 'c', "onChangeState" },
	{ 2900, 'c', "onGetoutCottage" },
	{ 2910, 'c', "onSqCall" },
	{ 2987, 'c', "onShowFinal" },
	{ 2999, 'c', "onHideGoats" },
	{ 3100, 'c', "onShowIngameEnd" },
};

// the kinds that only the exe of 1999 handles
const Route kCzechRoutes[] = {
	{ 1121, 'c', "onSetZ300" },
	{ 3333, 'c', "onBoyLooseVoron" },
	{ 3334, 'c', "onStopBasket" },
	{ 3335, 'c', "onTryRight" },
	{ 3444, 'c', "onEnterCottage" },
	{ 3555, 'c', "onCheckNow" },
};

const Route *findRoute(int kind) {
	for (uint i = 0; i < ARRAYSIZE(kRoutes); i++) {
		if (kRoutes[i].kind == kind)
			return &kRoutes[i];
	}

	if (czechRules()) {
		for (uint i = 0; i < ARRAYSIZE(kCzechRoutes); i++) {
			if (kCzechRoutes[i].kind == kind)
				return &kCzechRoutes[i];
		}
	}

	return nullptr;
}

class TestMenu : public MenuDialog {
public:
	explicit TestMenu(int result, int *alive) : _result(result), _alive(alive) {
		(*_alive)++;
		_stage = 7;
	}
	~TestMenu() override {
		(*_alive)--;
	}
	void draw() override {
	}
	int handleMessage(Message *msg) override {
		return _result;
	}

private:
	int _result;
	int *_alive;
};

class TestEnv : public InertEnv {
public:
	bool restoreStage(int stage) override {
		_restored = stage;
		return true;
	}
	void tickTimersAndSounds(Message *msg) override {
	}
	void fadeOut(int step) override {
	}
	void saveStage(int stage) override {
	}
	void cdStop() override {
	}
	void postClose() override {
	}
	int timerCounter(TimedCommand *timer) override {
		return 7;
	}

	int _restored = -1;
};

} // End of anonymous namespace

bool selfTestDispatch() {
	InertEnv probeEnv;
	Dispatcher dispatcher(&probeEnv);
	int failures = 0;
	int kinds = 0;

	for (int kind = 0; kind <= 3600; kind++) {
		char part = 0;
		const char *handler = nullptr;
		const bool handled = dispatcher.probeKind(kind, part, handler);
		const Route *route = findRoute(kind);

		if (route) {
			kinds++;

			if (!handled || part != route->part || !handler || strcmp(handler, route->handler) != 0) {
				warning("DT dispatcher: kind %d reached %c %s, expected %c %s", kind, part ? part : '-', handler ? handler : "-", route->part, route->handler);
				failures++;
			}
		} else if (handled || handler) {
			warning("DT dispatcher: kind %d must be unhandled but reached %s", kind, handler ? handler : "-");
			failures++;
		}
	}

	// the rules of the build
	{
		const bool czech = czechRules();
		TestEnv env;
		Dispatcher rules(&env);
		bool ok = rules.albumGamesNeeded() == (czech ? 6 : 3) && rules.startsBasketOnStop() == czech && rules.softDeathOnRaven() == czech
			&& rules.squirrelCallOnStop() == czech && rules.quitTrack() == (czech ? 37 : -1) && rules.voronEndCounter() == 7;
		const int hit[] = { 54, 115, 255 };
		const int hand[] = { 2, 163, 188, 305, 340, 353, 356, 357, 358, 359, 360, 464, 470, 474, 476, 629, 649, 666 };
		const int arrow[] = { 0, 1, 53, 55, 114, 116, 254, 256, 1000 };

		for (uint i = 0; i < ARRAYSIZE(hit); i++)
			ok = ok && rules.handCursorOver(hit[i]) == (czech ? Dispatcher::kOverHit : Dispatcher::kOverArrow);

		for (uint i = 0; i < ARRAYSIZE(hand); i++)
			ok = ok && rules.handCursorOver(hand[i]) == (czech ? Dispatcher::kOverHand : Dispatcher::kOverArrow);

		for (uint i = 0; i < ARRAYSIZE(arrow); i++)
			ok = ok && rules.handCursorOver(arrow[i]) == Dispatcher::kOverArrow;

		if (!ok) {
			warning("DT dispatcher: the rules of the build went wrong");
			failures++;
		}
	}

	// the steps of the boy on the bridge: 690 and 698 become 1053 between x 4154 and 4496 only
	if (g_ngi->usesEngine1997()) {
		AniObject *hero = new AniObject();
		InertEnv heroEnv;
		Dispatcher withHero(&heroEnv);
		const int heroX[] = { 4154, 4155, 4300, 4495, 4496 };
		const bool bridge[] = { false, true, true, true, false };

		withHero._hero = hero;

		for (uint i = 0; i < ARRAYSIZE(heroX); i++) {
			for (int kind = 690; kind <= 698; kind += 8) {
				Message message(0, kind, 0, 0, 0, 1, 0, 0, 0);

				hero->setPos(heroX[i], 0);
				withHero.handle(&message, false);

				if ((message._cmd == 1053) != bridge[i]) {
					warning("DT dispatcher: kind %d at x %d became %d", kind, heroX[i], message._cmd);
					failures++;
				}
			}
		}

		withHero._hero = nullptr;
		delete hero;
	}

	// an open menu takes every message and the answer is always handled
	for (int result = 0; result <= 3; result++) {
		TestEnv env;
		Dispatcher withMenu(&env);
		int alive = 0;
		const bool closes = result != 0;

		withMenu._menuDialog = new TestMenu(result, &alive);

		Message message(0, 214, 0, 0, 0, 1, 0, 0, 0);

		if (!withMenu.handle(&message, false) || (alive == 0) != closes || (withMenu._menuDialog == nullptr) != closes
				|| (result == 3 && env._restored != 7)) {
			warning("DT dispatcher: the menu answer %d went wrong", result);
			failures++;
		}

		delete withMenu._menuDialog;
		withMenu._menuDialog = nullptr;
	}

	debug("DT dispatcher routing: %d kinds, %d failures (%s)", kinds, failures, czechRules() ? "1999" : "1997");

	return failures == 0;
}

} // End of namespace Mdream

} // End of namespace NGI
