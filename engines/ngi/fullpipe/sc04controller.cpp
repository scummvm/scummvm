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

#include "common/formats/xmlparser.h"
#include "common/hashmap.h"

#include "ngi/ngi.h"
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/sound.h"
#include "ngi/statics.h"
#include "ngi/anihandler.h"
#include "ngi/fullpipe/arcadeinterface.h"
#include "ngi/fullpipe/chaptermanager.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/exitmanager.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/sc04controller.h"
#include "ngi/fullpipe/taskmanager.h"
#include "ngi/fullpipe/tutorialmanager.h"

namespace NGI {

namespace {

// the table of the phases of the speaker (dword_2D5118): six phases per row, -1 ends a row
const int kSpeakerPhases[] = {
	0, 1,  2,  3, -1, -1,
	0, 2,  3, -1, -1, -1,
	0, 2, -1, -1, -1, -1
};

void warnOnce(const char *what) {
	static Common::HashMap<Common::String, bool> reported;
	if (!reported.contains(what)) {
		reported[what] = true;
		warning("STUB/untested: %s", what);
	}
}

// CBaseSettings::SetSaving (sub_164860 gets the settings of CGame): not ported
void setSaving(bool allowed) {
	warnOnce(allowed ? "CBaseSettings::SetSaving(true)" : "CBaseSettings::SetSaving(false)");
}

bool isState(const char *object, const char *state) {
	return g_ngi->getStateId(object) == g_ngi->getStateValue(object, state);
}

// CSoundManager::IsPlayed
bool isSoundPlayed(int soundId) {
	const Sound *sound = g_ngi->findSound(soundId);
	return sound && sound->isPlaying();
}

// CScene::RunQueueWithAni (1228AE) with a queue that was made here: CVisibleObject::SetQueue, then CScene::RunQueue(queue, state)
void runQueueWithAni(Scene *scene, MessageQueue *queue, AniObject *ani, int state) {
	queue->_scene = scene;
	if (state != 4)
		queue->_interruptState = state;
	if (!queue->run(ani)) {
		if (queue->getFlags() & kInGlobalQueue)
			g_ngi->_globalMessageQueueList->deleteQueueById(queue->_id);
		else
			delete queue;
	}
}

// FindQueue + CMessageQueue::CMessageQueue(CMessageQueue *): the copy of the queue of the scene
MessageQueue *copyQueue(Scene *scene, int queueId) {
	MessageQueue *queue = scene->findMessageQueue(queueId);
	if (!queue)
		return nullptr;
	MessageQueue *copy = new MessageQueue(queue, 0, 0);
	copy->_scene = scene;
	return copy;
}

// CMessageQueue::SetObjectCopy: CCommand::SetObjectCopy (SetParamInt "copy") for every command of the queue
void setObjectCopy(MessageQueue *queue, int copyId) {
	for (uint i = 0; i < queue->getCount(); i++) {
		Command *command = queue->getCommandByIndex(i);
		command->_param = copyId;
		command->_args["copy"] = Common::String::format("%d", copyId);
	}
}

// CCommand(START_MOVEMENT, wait) with the parameters aniId, moveId, copy (and mirror)
Command *movementCommand(int aniId, int movementId, int copyId, bool mirror = false) {
	Command *command = new Command(aniId, kCmdStartMovement, movementId, 0, 0, 0, 1, 0, 0, 0);
	command->_param = copyId;
	command->_mirror = mirror;
	command->_excFlags |= 2;
	return command;
}

// CCommand(MESSAGE, wait): the name goes to the controllers (CScene::Message), its id to the scene handlers
Command *messageCommand(const char *name, int wait = 0) {
	uint32 id = 0;
	g_ngi->_gameProject->_objectIds.findId(name, id);
	Command *command = new Command(0, kCmdMessage, id, 0, 0, 0, wait, 0, 0, 0);
	command->_messageName = name;
	command->_args["msg"] = name;
	command->_excFlags |= 2;
	return command;
}

// CCommand(HIDE) with the parameters objId, copy
Command *hideCommand(int objectId, int copyId) {
	Command *command = new Command(objectId, kCmdHide, 0, 0, 0, 0, 0, 0, 0, 0);
	command->_param = copyId;
	command->_excFlags |= 2;
	return command;
}

// CCommand(USER) type EXIT_ROTATE with the parameters picId and where
Command *exitRotateCommand(const char *where) {
	Command *command = new Command(0, kCmdUser, 0, 0, 0, 0, 0, 0, 0, 0);
	command->_messageName = "EXIT_ROTATE";
	command->_args["type"] = "EXIT_ROTATE";
	command->_args["picId"] = "GD_SC4_LADDER";
	command->_args["where"] = where;
	command->_excFlags |= 2;
	return command;
}

// CFPController::CreateMouseCommand (148FB4): the user command MOUSE (CFPController::ExecuteUserCmd does not handle it yet, see executeUserCmd)
Command *createMouseCommand(Scene *scene, float x, float y, int objectId) {
	Command *command = new Command(0, kCmdUser, 0, 0, 0, 0, 0, 0, 0, 0);
	command->_messageName = "MOUSE";
	command->_args["type"] = "MOUSE";
	command->_args["key"] = "100";
	command->_args["obj"] = Common::String::format("%d", objectId);
	command->_args["x"] = Common::String::format("%f", x - scene->_x);
	command->_args["y"] = Common::String::format("%f", y - scene->_y);
	command->_args["scroll_x"] = Common::String::format("%f", (float)scene->_x);
	command->_args["scroll_y"] = Common::String::format("%f", (float)scene->_y);
	command->_excFlags |= 2;
	return command;
}

// CFPController::HideAction (1490B0): the copies of the object from the given one on stop and hide
void hideAction(Scene *scene, int objectId, int copyId) {
	AniObject *ani;
	do {
		ani = scene->findAniObjectById(objectId, copyId);
		if (ani) {
			ani->stopMovement();
			ani->_flags &= ~4;
		}
		copyId++;
	} while (ani);
}

// CScene::GetObjectsAmount (1224D8)
int objectsAmount(Scene *scene, int objectId) {
	int amount = -1;
	do {
		amount++;
	} while (scene->findVisibleObject(objectId, amount));
	return amount;
}

// CVisibleObject::IsOnScreenEntirely (127682): every corner of the rect of the object is inside the visible part of the scene (the widescreen margin
// is on both sides; CRender +8 and the vertical margins +12, +28 are taken as 0)
bool isOnScreenEntirely(const Scene *scene, const GameObject *object) {
	const float margin = g_ngi->_wideOfs;
	const float left = scene->_x - margin;
	const float right = scene->_x + margin + g_ngi->gameWidth();
	const float top = scene->_y;
	const float bottom = scene->_y + g_ngi->_backgroundSurface.h;
	const Common::Rect rect = object->getBounds();
	return rect.left > left && rect.left < right && rect.top > top && rect.top < bottom &&
			rect.right > left && rect.right < right && rect.bottom > top && rect.bottom < bottom;
}

// CMessageQueue::Stop of the running copies of a queue of the scene (the queues of the scene are templates here)
void stopQueueCopies(int queueId) {
	GlobalMessageQueueList &queues = *g_ngi->_globalMessageQueueList;
	for (uint i = 0; i < queues.size(); i++) {
		if (queues[i]->_queueId == queueId)
			queues.disableQueueById(queues[i]->_id);
	}
}

// the queue of the scene has been started (CMessageQueue +56, the number of the current command, is not -1 any more)
bool isQueueStarted(int queueId) {
	const GlobalMessageQueueList &queues = *g_ngi->_globalMessageQueueList;
	for (uint i = 0; i < queues.size(); i++) {
		if (queues[i]->_queueId == queueId)
			return true;
	}
	return false;
}

// CAniObject::GetMovement(id)->+96 = delay: the frame delay of the movement
void setLoopDelay(AniObject *ani, int movementId, uint32 delay) {
	Movement *movement = ani ? ani->getMovement(movementId) : nullptr;
	if (movement)
		movement->_loopDelay = delay;
}

// CAniObject::RemoveThis (EEB54): CScene::RemoveAni, then the destructor
void removeThis(Scene *scene, AniObject *ani) {
	scene->removeAni(ani);
	delete ani;
}

// erase: the original goes on with the next index
template<typename T>
void eraseAt(Common::Array<T> &array, uint index) {
	array.remove_at(index);
}

// the values of sc_4_settings.xml (CSc04Controller::ReadSettingsXml)
struct Settings {
	float kozawDelayK;
	float kozawStartDelay;
	float clockDelayK;
};

class Sc04SettingsParser : public Common::XMLParser {
public:
	Settings *_settings = nullptr;

private:
	CUSTOM_XML_PARSER(Sc04SettingsParser) {
		XML_KEY(SETTINGS)
			XML_KEY(KOZAWKA)
				XML_PROP(frameDelayK, false)
				XML_PROP(startDelay, false)
			KEY_END()
			XML_KEY(CLOCK)
				XML_PROP(frameDelayK, false)
			KEY_END()
		KEY_END()
	} PARSER_END()

	bool parserCallback_SETTINGS(ParserNode *) {
		return true;
	}

	bool parserCallback_KOZAWKA(ParserNode *node) {
		_settings->kozawDelayK = atof(node->values.getValOrDefault("frameDelayK", "1.0").c_str());
		_settings->kozawStartDelay = atof(node->values.getValOrDefault("startDelay", "0.0").c_str());
		return true;
	}

	bool parserCallback_CLOCK(ParserNode *node) {
		_settings->clockDelayK = atof(node->values.getValOrDefault("frameDelayK", "1.0").c_str());
		return true;
	}
};

} // End of anonymous namespace

// CSc04Controller::CSc04Controller (167828): fields not 0/null are initialized in the class
Sc04Controller::Sc04Controller(int sceneId) : FPController(sceneId), _tutorial("PREV_EXTRA_TUTORIAL_USE_SWIPE") {
	for (int i = 0; i < 20; i++) {
		_jumpPath[i].x = 0;
		_jumpPath[i].y = 0;
		_jumpRotatePath[i].x = 0;
		_jumpRotatePath[i].y = 0;
	}
}

// CSc04Controller::~CSc04Controller (1677A4): the vectors go with it
Sc04Controller::~Sc04Controller() {
}

// CSc04Controller::CleanXml (16484C)
void Sc04Controller::cleanXml() {
	_tutorial = "PREV_EXTRA_TUTORIAL_USE_SWIPE";
}

// CSc04Controller::CanShowHelp (164840): not while the arcade runs
bool Sc04Controller::canShowHelp() {
	return !_arcade;
}

// CSc04Controller::CheckTutorial (1652F0): coin tutorial first, then the arcade one
void Sc04Controller::checkTutorial() {
	if (_tutorial == "UNDEF")
		return;
	// +150 of CFPController: the button is down
	if (g_ngi->_sceneStack.size() != 1 || isTouching())
		return;
	if (g_ngi->_tutorialManager->activateTutorial(_tutorial))
		return;
	const Common::String previous = _tutorial;
	bool changed = true;
	if (_tutorial == "PREV_EXTRA_TUTORIAL_USE_SWIPE") {
		bool visible = false;
		const InventoryItem *coin = g_ngi->_inventory->getItemByName("ANI_INV_COIN");
		if (coin && coin->_counter > 0) {
			// CVisibleObject::IsOnScreenEntirely (vtable slot 132) of the picture of the slot
			PictureObject *slot = _scene->findPictureObjectById(PIC_SC4_MONETOPR, 0);
			visible = slot && isOnScreenEntirely(_scene, slot);
		}
		if (visible)
			_tutorial = "EXTRA_TUTORIAL_USE_DEVICES";
		else
			changed = false;
	} else if (_tutorial == "EXTRA_TUTORIAL_USE_DEVICES") {
		// CFlurryEventManager::Event("show_hint_tools_use") is the analytics of the original: not ported
		if (_arcade)
			_tutorial = "ARCADE_TUTORIAL_04";
		else
			changed = false;
	} else {
		_tutorial = "UNDEF";
	}
	if (changed && previous != _tutorial)
		checkTutorial();
}

// CSc04Controller::ReadSettingsXml (167ECC): the frame delay factors of the kozawkas and the clock
void Sc04Controller::readSettingsXml() {
	Settings settings;
	settings.kozawDelayK = _kozawDelayK;
	settings.kozawStartDelay = _kozawStartDelay;
	settings.clockDelayK = _clockDelayK;

	Sc04SettingsParser parser;
	parser._settings = &settings;
	if (parser.loadFile("data/sc_4_settings.xml") && parser.parse()) {
		_kozawDelayK = settings.kozawDelayK;
		_kozawStartDelay = settings.kozawStartDelay;
		_clockDelayK = settings.clockDelayK;
	}
}

// CSc04Controller::SlowDownBall (16489C): the movements of the big ball get the frame delay 73
void Sc04Controller::slowDownBall() {
	AniObject *ball = _scene->findAniObjectById(ANI_BIGBALL, 0);
	if (ball) {
		for (uint i = 0; i < ball->_movements.size(); i++)
			ball->_movements[i]->_loopDelay = 73;
	}
	_ballSlow = true;
}

// CSc04Controller::SpeedUpBall (1648E0): only a ball that is shown gets its delay back
void Sc04Controller::speedUpBall() {
	AniObject *ball = _scene->findAniObjectById(ANI_BIGBALL, 0);
	if (ball && (ball->_flags & 4)) {
		for (uint i = 0; i < ball->_movements.size(); i++)
			ball->_movements[i]->_loopDelay = 0;
	}
	_ballSlow = false;
}

// CSc04Controller::StartKozawka (164928): last waiting kozawka walks to the plank,
// every start but the first waits startDelay seconds
void Sc04Controller::startKozawka(bool first) {
	if (_waitingKozaws.empty())
		return;

	AniObject *kozaw = _waitingKozaws.back();
	_waitingKozaws.pop_back();
	_walkingKozaw = kozaw;

	MessageQueue *queue = copyQueue(_scene, QU_KOZAW_WALK);
	if (queue) {
		setObjectCopy(queue, kozaw->_copyId);
		if (!first) {
			Command *pause = queue->getCommandByIndex(0);
			pause->_messageNum = (int)(_kozawStartDelay * 1000);
			pause->_args["delay"] = Common::String::format("%d", pause->_messageNum);
		}
		runQueueWithAni(_scene, queue, _walkingKozaw, 3);
	}

	const uint32 delay = (uint32)(_kozawDelayK * 83.0);
	setLoopDelay(_walkingKozaw, MV_KZW_TOPLANK, delay);
	setLoopDelay(_walkingKozaw, MV_KZW_WALKPLANK, delay);
	setLoopDelay(_walkingKozaw, MV_KZW_TOHOLERV, delay);
	setLoopDelay(_plank, MV_PNK_WEIGHTRIGHT, delay);
}

// CSc04Controller::KozawTestPlank (164A20): walks on the plank if it is down on the left,
// else falls (fifth command of QU_KOZAW_WALK; ran commands are not in the queue here)
void Sc04Controller::kozawTestPlank(MessageQueue *queue) {
	if (!queue)
		return;
	Command *command = queue->getCommandByIndex(0);
	if (!command)
		return;
	if (_plank->_movement || !_plank->_statics || _plank->_statics->_staticsId != ST_PNK_WEIGHTLEFT) {
		command->_messageNum = MV_KZW_TOHOLERV;
		command->_args["mov"] = "MV_KZW_TOHOLERV";
	} else {
		command->_messageNum = MV_KZW_WALKPLANK;
		command->_args["mov"] = "MV_KZW_WALKPLANK";
	}
}

// CSc04Controller::KozawLowerPlank (164A9C)
void Sc04Controller::kozawLowerPlank() {
	_plank->startMovement(MV_PNK_WEIGHTRIGHT, 0, -1);
}

// CSc04Controller::KozawRaisePlank (164AC0)
void Sc04Controller::kozawRaisePlank() {
	_plank->startMovement(MV_PNK_WEIGHTLEFT, 0, -1);
}

// CSc04Controller::ManCanJump (164AE8): hero on ladder steps 3..6, no kozawka on the plank
bool Sc04Controller::manCanJump() {
	if (!heroOnLadder())
		return false;
	if ((uint)(_ladder->getCurrentStep(hero()) - 3) > 3)
		return false;
	AniObject *kozaw = _walkingKozaw;
	if (kozaw && kozaw->_movement && kozaw->_movement->_id == MV_KZW_WALKPLANK && kozaw->_movement->_curFrame > 9 && kozaw->_movement->_curFrame <= 41)
		return false;
	return true;
}

// CSc04Controller::SetJumm_pSteps (164B44): phase offsets from the path, x * 1.25, y * scale
void Sc04Controller::setJumpSteps(Movement *movement, int from, int to, const Vector2 *path, double scale) {
	for (int i = from; i <= to; i++) {
		const float y = scale * path[i].y;
		const float x = path[i].x * 1.25;
		Phase *phase = movement->_phases[i];
		phase->_x = (int)x;
		phase->_y = (int)y;
	}
}

// CSc04Controller::MoveSpringAttachments (164B94): the objects on the spring move by delta
void Sc04Controller::moveSpringAttachments(int delta) {
	for (uint i = 0; i < _bottleObjects.size(); i++) {
		GameObject *object = _bottleObjects[i];
		const Common::Point center = object->getCenter();
		object->setCenter(Common::Point(center.x, (int)((float)center.y + (float)delta)));
	}
}

// CSc04Controller::RecalcSpring (164BF0): every 83 ms, damped swing towards the weight
void Sc04Controller::recalcSpring(uint32 elapsed) {
	const uint32 time = elapsed + _springTimer;
	_springTimer = time;
	if (time <= 83)
		return;
	_springTimer = time - 83;

	const int previous = _springPos;
	const int next = previous + _springOffset;
	if (next < 0) {
		_springPos = 0;
		_springOffset = 0;
	} else {
		_springPos = next;
	}
	if (_springPos > _springMax) {
		_springPos = _springMax;
		_springOffset = 0;
	}

	const int weight = _bottleWeight;
	const int pos = _springPos;
	if (weight > pos)
		_springOffset++;
	else if (weight < pos)
		_springOffset--;

	// the weight was crossed: the swing is damped
	if ((previous > weight) != (pos > weight)) {
		_springCounter++;
		if (_springOffset != 0 && _springCounter > 1) {
			const int sign = _springOffset / abs(_springOffset);
			_springOffset = _springOffset - sign * _springStep;
			_springCounter = 0;
		}
	}

	const Common::Point sizeBefore = _spring->getSize();
	if (_springPos != 0) {
		if (!_spring->_movement)
			_spring->startMovement(MV_SPR_LOWER, 0, -1);
		if (previous != _springPos && _spring->_movement) {
			// CAniObject::SetCurFrame (F0C76): CMovement::SetCurFrame of the running movement
			_spring->_movement->setCurFrame(_springPos);
		}
	} else {
		_spring->setStatic(ST_SPR_UP);
	}

	if (_springPos != previous) {
		const Common::Point sizeAfter = _spring->getSize();
		moveSpringAttachments(sizeBefore.y - previous - (sizeAfter.y - _springPos));
	}
}

// CSc04Controller::OnClickBottle (164D30): a click makes the jar jump on the spring
void Sc04Controller::onClickBottle() {
	if (!_bottleTaken)
		_springOffset += 5;
}

// CSc04Controller::DoUpdateBottlePosition (164D4C): spring center is 108 px under the hand frame
void Sc04Controller::doUpdateBottlePosition() {
	const Common::Point spring = _spring->getCenter();
	const float springY = spring.y;
	const Common::Point hand = _hand->getCenter();
	const Common::Point size = _hand->getSize();
	const float y = ((float)hand.y + (float)(size.y * 0.5)) + 108.0f;
	moveSpringAttachments((int)(float)(y - springY));
	_spring->setCenter(Common::Point(spring.x, (int)y));
}

// CSc04Controller::OnClickButton (164DC4): not while the arcade runs or the hand is busy
void Sc04Controller::onClickButton() {
	AniObject *button = _scene->findAniObjectById(ANI_BUTTON, 0);
	if (!button)
		return;
	if ((!_clock->_movement || (_clock->_movement->_id == MV_CLK_GO && _clock->_movement->_curFrame > 3 && _clock->_movement->_curFrame <= 104)) &&
			!_hand->_movement && !_bottleTaken) {
		if (!_arcade) {
			button->startMovement(MV_BTN_CLICK, 0, -1);
			_hand->_flags |= 4;
			_hand->startMovement(MV_HND_POINT, 0, -1);
		}
	}
}

// CSc04Controller::DoShowCoin (164E8C) for MSG_SHOWCOIN
void Sc04Controller::doShowCoin() {
	AniObject *coin = _scene->findAniObjectById(ANI_SC4_COIN, 0);
	if (coin) {
		coin->_flags |= 4;
		coin->setPosition(Common::Point(1379, 460));
		coin->_z = 40;
	}
}

// CSc04Controller::GramoNextFunc (164EC8): every 83 ms next speaker phase, 3 steps pause per row
void Sc04Controller::gramoNextFunc(uint32 elapsed) {
	const uint32 time = elapsed + _speakerTimer;
	_speakerTimer = time;
	if (time <= 83)
		return;
	_speakerTimer = time - 83;

	int frame = _speaker->_movement ? _speaker->_movement->_curFrame : -1;
	if (_arcade) {
		const int phase = _speakerPhase;
		int next = phase + 1;
		bool wrapped = false;
		if (phase >= 0) {
			_speakerPhase = next;
			frame = kSpeakerPhases[6 * _speakerVariant + phase];
			if (kSpeakerPhases[6 * _speakerVariant + next] < 0) {
				const int variant = random31() % 3;
				_speakerVariant = variant;
				next = -3;
				wrapped = true;
			}
		}
		if (phase < 0 || wrapped)
			_speakerPhase = next;
	}
	if (frame != -1) {
		if (!_speaker->_movement)
			_speaker->startMovement(MV_SPK4_PLAY, 0, -1);
		// CAniObject::SetCurFrame (F0C76)
		if (_speaker->_movement)
			_speaker->_movement->setCurFrame(frame);
	}
}

// CSc04Controller::DoUpdatePath (164F7C): closable pipe link locked while the mamasha is shown
void Sc04Controller::doUpdatePath() {
	MovGraphLink *link = _scene->_motionController->getGraphLink(sO_CloseThing);
	if (link) {
		if (_mumsy->_flags & 4)
			link->_flags |= 0x20000000;
		else
			link->_flags &= 0xDFFFFFFF;
	} else {
		warning("DoUpdatePath: cannot find link %s", sO_CloseThing);
	}
}

// CSc04Controller::DoManFall (16505C): hero falls into the jar (QU_SC4_MANTOBOTTLE)
void Sc04Controller::doManFall() {
	_follow = nullptr;
	MessageQueue *queue = copyQueue(_scene, QU_SC4_MANTOBOTTLE);
	if (queue) {
		Command *show = nullptr;
		for (uint i = 0; i < queue->getCount(); i++) {
			Command *command = queue->getCommandByIndex(i);
			if (command->_cmd == kCmdShow) {
				show = command;
				break;
			}
		}
		if (show) {
			const float y = (float)_bottle->getPosition().y - 304.0f;
			show->_y = (int)y;
			show->_args["y"] = Common::String::format("%f", y);
		}
		runQueueWithAni(_scene, queue, hero(), 4);
	}
	_manFalls = false;
	heroOnLadder() = false;
	_scene->_behaviorController->enableAllQueuesForAni(hero(), 0);
	warnOnce("CMap::SetObjState(PIC_MAP_P03, 1) (the map of the game is not ported)");
	setSaving(true);
}

// CSc04Controller::DoTakeBottle (16513C): hand has the jar, lower pipe opens
void Sc04Controller::doTakeBottle() {
	_bottleTaken = true;
	_hand->_z = 5;
	g_ngi->setState(sO_LowerPipe, g_ngi->getStateValue(sO_LowerPipe, sO_IsOpened));
}

// CSc04Controller::DoStopArcade (1651E0): interface scrolls out, plank kozawka stops, arcade ends
void Sc04Controller::doStopArcade() {
	g_ngi->arcadeInterface().scrollOut();

	if (_walkingKozaw && _lastKozaw != _walkingKozaw && _walkingKozaw->getMessageQueue()) {
		// GetCurCommandNum of the kozawka queue: stop after 2 commands, turn the movement at the 3rd,
		// change the fall to MV_KZW_TOHOLERV at the 4th (the engine queues drop the commands that ran)
		warnOnce("CSc04Controller::DoStopArcade: the queue of the walking kozawka is not stopped (CMessageQueue::GetCurCommandNum)");
	}
	_arcade = false;
	_cameraLocked = false;
	_musicStopped = false;
	_hintPending = false;
	warnOnce("CHintManager::HideHint (hint glow)");
	g_ngi->setState(sO_Hint_1_05, 0);
	_lamps->_flags &= ~4;
}

// CSc04Controller::SkipArcade (16550C): clock closes, music stops, hand takes the jar, arcade ends
void Sc04Controller::skipArcadeController() {
	g_ngi->arcadeInterface().scrollOut();
	_clock->setStatic(ST_CLK_CLOSED);
	stopQueueCopies(QU_SC4_GOCLOCK);
	onMessage("MSG_STOP_MUS", "", nullptr);
	g_ngi->_taskManager->deactivateTask("FIND_EXIT_BOTLE_SC4");
	getGameLoaderInteractionController()->setActive("INT_019", SC_4, PIC_SC4_MASK, 0.0f, 0.0f);
	_scene->runQueue(QU_HND_TAKEBOTTLE, 3);
	doStopArcade();
	// CFPController::FlurryArcadeSkip (analytics): not ported
}

// CSc04Controller::TryBall (16562C): on the ladder a big ball rolls in now and then, alternating
void Sc04Controller::tryBall() {
	AniObject *ball = _scene->findAniObjectById(ANI_BIGBALL, 0);
	if (heroOnLadder() && (!ball || !(ball->_flags & 4)) && _ladder->getCurrentStep(hero()) > 3 && random31() % 50 == 0) {
		int queueId;
		if (_ballWalksRight)
			queueId = QU_BALL_WALKR;
		else
			queueId = QU_BALL_WALKL;
		_scene->runQueue(queueId, 3);
		_ballWalksRight = !_ballWalksRight;
		slowDownBall();
		_ballTimer = 0;
		// CCatalogManager::UnlockItem(ANI_BIGBALL): the catalog is not ported
	}
}

// CSc04Controller::DoStartArcade (1656E0): coin in and hand up: clock, lamps and music start
void Sc04Controller::doStartArcade() {
	// CFPController::FlurryArcadeStart (analytics): not ported
	startKozawka(true);

	const uint32 delay = (uint32)(_clockDelayK * 83.0);
	setLoopDelay(_clock, MV_CLK_GO, delay);
	_scene->runQueue(QU_SC4_GOCLOCK, 4);
	setLoopDelay(_lamps, MV_SC4_LAMPS_TORED, delay);
	_scene->runQueue(QU_SC4_GOLAMPS, 4);

	_arcade = true;
	_coinPut = false;
	_scene->_behaviorController->disableAllMusic();
	g_ngi->playSound(SND_MUS_SC04_START, 0);
	g_ngi->setState(sO_Hint_1_05, g_ngi->getStateValue(sO_Hint_1_05, sO_IsTurnedOn));
	_ballTimer = 0;
	_kozawInBottle = false;
	_hintPending = true;
	_ladderActed = false;
	// CCatalogManager::UnlockItem(ANI_KOZAWKA): the catalog is not ported
}

// CSc04Controller::AfterLadder (165840): ladder gone, walking and clicks are back
void Sc04Controller::afterLadder() {
	if (_ladder)
		_ladder->detachAllObjects();
	g_ngi->_aniHandler->attachObject(hero()->_id);
	delete _ladder;
	_ladder = nullptr;
	heroOnLadder() = false;
	_scene->_motionController->activate();
	getGameLoaderInteractionController()->enable();
	if (_ballSlow)
		speedUpBall();
	setSaving(true);
}

// CSc04Controller::DoUpdateBottlePositionDown (1658A8): jar falls (speed +5 per step)
void Sc04Controller::doUpdateBottlePositionDown() {
	const Common::Point spring = _spring->getCenter();
	const float springY = spring.y;
	const int speed = _bottleFallSpeed;
	const float newY = springY + (float)speed;
	_bottleFallSpeed = speed + 5;
	moveSpringAttachments((int)(float)(newY - springY));
	_spring->setCenter(Common::Point(spring.x, (int)newY));

	if (_springState == 0) {
		_springState = 1;
		if (_springOffset >= 0)
			_springOffset = -1;
		_springTimer = 83;
		recalcSpring(1);
	} else if (_springState == 1) {
		_springState = 2;
		_springTimer = 83;
		recalcSpring(1);
	}

	if ((float)_bottle->getCenter().y >= 226.0f) {
		const int bottleY = _bottle->getPosition().y;
		moveSpringAttachments(226 - bottleY);
		_spring->stopMovementToPrev(true);
		const Common::Point center = _spring->getCenter();
		_spring->setPosition(Common::Point(center.x, 437));
		_bottleDropped = false;
		_handIsDown = false;
		_objectIsTaken = true;
		_bottleWeight = 2;
		_springOffset = 10;
		_bottleTaken = false;
		_springState = 0;
		g_ngi->setState(sO_LowerPipe, g_ngi->getStateValue(sO_LowerPipe, sO_IsClosed));
		if (g_ngi->_chapterManager->getActiveChapter() == 1)
			g_ngi->_taskManager->activateTask("FIND_EXIT_BOTLE_SC4");
		if (_coinTaskPending) {
			g_ngi->_taskManager->activateTask("GET_COIN_SC4");
			_coinTaskPending = false;
		}
	}
}

// CSc04Controller::ActivateTasks (165A9C)
void Sc04Controller::activateTasks() {
	if (g_ngi->_chapterManager->getActiveChapter() == 1) {
		g_ngi->_taskManager->activateTask("GET_COIN_SC4");
		g_ngi->_taskManager->activateTask("FIND_EXIT_BOTLE_SC4");
	}
}

// CSc04Controller::DoStartHand (165B04): hand takes the jar with 0..2 kozawkas (queues TAKE0..2),
// or the whole jar (arcade won)
void Sc04Controller::doStartHand() {
	if (_bottleTaken)
		return;

	int queueId;
	const uint count = _bottleKozaws.size();
	if (count < 3) {
		activateTasks();
		warnOnce("CAchievementsManager::BlockActivatingCounter (ACHIEVEMENT_ARCADE_4)");
		if (count == 0)
			queueId = QU_HND_TAKE0;
		else if (count == 1)
			queueId = QU_HND_TAKE1;
		else
			queueId = QU_HND_TAKE2;
		// analytics lose_count_ANI_KOZAWKA, game_ANI_KOZAWKA_lose: not ported
	} else {
		_clock->setStatic(ST_CLK_CLOSED);
		stopQueueCopies(QU_SC4_GOCLOCK);
		onMessage("MSG_STOP_MUS", "", nullptr);
		g_ngi->_taskManager->deactivateTask("FIND_EXIT_BOTLE_SC4");
		warnOnce("CAchievementsManager::AddActivatingCounter (ACHIEVEMENT_ARCADE_4)");
		getGameLoaderInteractionController()->setActive("INT_019", SC_4, PIC_SC4_MASK, 0.0f, 0.0f);
		// CFPController::FlurryArcadeEnd (analytics): not ported
		queueId = QU_HND_TAKEBOTTLE;
	}

	_arrow->_flags &= ~4;
	_ladderTimer = -1;
	_blinkTimer = -1;
	_ladderActed = true;
	_scene->runQueue(queueId, 3);
	_hand->_flags |= 4;
	_objectIsTaken = false;
	// CFPController::FlurryArcadeClean (analytics): not ported
}

// CSc04Controller::StartHandNow (165F24)
void Sc04Controller::startHandNow() {
	doStartHand();
	doStopArcade();
}

// CSc04Controller::DoManJump (165F34): hero jumps from his ladder step to the plank
MessageQueue *Sc04Controller::doManJump() {
	AniObject *man = hero();
	if (man->_movement && man->_movement->_id != MV_MAN_LOOKLADDER)
		return nullptr;
	const int statics = man->_statics ? man->_statics->_staticsId : 0;
	if (statics != ST_MAN_STANDLADDER && statics != ST_MAN_LADDERDOWN)
		return nullptr;

	man->setStatic(ST_MAN_LADDERDOWN);
	g_ngi->_aniHandler->attachObject(ANI_MAN);
	MakeQueueStruct queueInfo;
	queueInfo.ani = man;
	queueInfo.staticsId2 = ST_MAN_ONPLANK;
	queueInfo.movementId = MV_MAN_JUMPONPLANK;
	queueInfo.cycleCount = 1;
	queueInfo.x1 = 938;
	queueInfo.y1 = 442;
	queueInfo.destZ = 10;
	queueInfo.flags = 78;
	MessageQueue *queue = g_ngi->_aniHandler->makeRunQueue(&queueInfo);
	if (queue) {
		queue->_interruptState = 2;
		runQueueWithAni(_scene, queue, man, 2);
		man->_z = 10;
		queue->addCommandToEnd(exitRotateCommand("MSG_FROMLADDER"));
	}
	if (_ladder)
		_jumpStep = _ladder->getCurrentStep(man);
	_arrow->_flags &= ~4;
	_ladderTimer = -1;
	_blinkTimer = -1;
	_ladderActed = true;
	return queue;
}

// CSc04Controller::OnClickPlank (1660DC) for MSG_CLICKPLANK
void Sc04Controller::onClickPlank() {
	if (manCanJump()) {
		doManJump();
	} else if (heroOnLadder()) {
		g_ngi->playSound(SND_4_033, 0);
	} else if (!_arcade) {
		_scene->runQueue(QU_PNK_CLICK, 4);
	}
}

// CSc04Controller::DoGotoLadder (166130): hero goes from the plank to the ladder; with the arcade
// running (and not two kozawkas in the jar, head raised) he walks on to its end
void Sc04Controller::doGotoLadder(MessageQueue *queue) {
	g_ngi->_aniHandler->attachObject(ANI_MAN);
	MakeQueueStruct queueInfo;
	queueInfo.ani = hero();
	queueInfo.staticsId2 = ST_MAN_UP;
	queueInfo.movementId = MV_MAN_PLANKTOLADDER;
	queueInfo.cycleCount = 1;
	queueInfo.x1 = 1095;
	queueInfo.y1 = 434;
	queueInfo.destZ = 12;
	queueInfo.flags = 78;
	MessageQueue *made = g_ngi->_aniHandler->makeRunQueue(&queueInfo);
	if (made) {
		if (!_arcade || (_bottleKozaws.size() == 2 && _kozawHeadRaised)) {
			made->addCommandToEnd(messageCommand("MSG_AFTERLADDER"));
		} else {
			made->removeCommand(made->getCount() - 1, true);
			made->addCommandToEnd(movementCommand(ANI_MAN, MV_MAN_TOLADDER, 0));
			made->addCommandToEnd(movementCommand(ANI_MAN, MV_MAN_STOPLADDER, 0));
			made->addCommandToEnd(messageCommand("MSG_DOWALKLADDER_MAX"));
			hero()->_z = 12;
		}
		runQueueWithAni(_scene, made, hero(), 2);
	}
	_kozawShot = false;
}

// CSc04Controller::MakeJumpNone (166318): the kozawka jumps (short or far) and misses the jar
MessageQueue *Sc04Controller::makeJumpNone(AniObject *kozaw, double factor) {
	g_ngi->_aniHandler->attachObject(kozaw->_id);
	MakeQueueStruct queueInfo;
	queueInfo.ani = kozaw;
	queueInfo.staticsId2 = ST_KZW_SIT;
	queueInfo.movementId = MV_KZW_JUMP;
	queueInfo.cycleCount = 1;
	queueInfo.x1 = (int)(float)(723.0 - factor * 185.0);
	queueInfo.y1 = 486;
	queueInfo.destZ = 10;
	queueInfo.flags = 78;
	MessageQueue *queue = g_ngi->_aniHandler->makeRunQueue(&queueInfo);
	if (queue) {
		queue->addCommandToEnd(messageCommand("SC04_MOVE_KOZAW", 1));
		queue->addCommandToEnd(movementCommand(ANI_KOZAWKA, MV_KZW_STANDUP, kozaw->_copyId));
		queue->addCommandToEnd(movementCommand(ANI_KOZAWKA, MV_KZW_TURN, kozaw->_copyId));
		for (int i = 10; i != 0; i--)
			queue->addCommandToEnd(movementCommand(ANI_KOZAWKA, MV_KZW_GOR, kozaw->_copyId, true));
		queue->addCommandToEnd(hideCommand(ANI_KOZAWKA, kozaw->_copyId));
		queue->addCommandToEnd(messageCommand("MSG_KOZAWRESTART"));
	}
	return queue;
}

// CSc04Controller::MakeJumpHit (166598): jumps against the jar (height by factor) and falls out
MessageQueue *Sc04Controller::makeJumpHit(AniObject *kozaw, double factor) {
	g_ngi->_aniHandler->attachObject(kozaw->_id);
	MakeQueueStruct queueInfo;
	queueInfo.ani = kozaw;
	queueInfo.staticsId2 = ST_KZW_JUMPOUT;
	queueInfo.x1 = 525;
	const float height = 344.0 - (float)(94.0 - (float)((float)_bottle->getPosition().y - 226.0f)) * factor;
	queueInfo.cycleCount = 1;
	queueInfo.flags = 78;
	queueInfo.y1 = (int)height;
	queueInfo.destZ = 10;
	queueInfo.movementId = MV_KZW_JUMPHIT;
	MessageQueue *jump = g_ngi->_aniHandler->makeRunQueue(&queueInfo);

	queueInfo.reset();
	queueInfo.ani = kozaw;
	queueInfo.staticsId1 = ST_KZW_JUMPOUT;
	queueInfo.staticsId2 = ST_KZW_SIT;
	queueInfo.x2 = 525;
	const float landing = 344.0 - (float)(94.0 - (float)((float)_bottle->getPosition().y - 226.0f)) * factor;
	queueInfo.y2 = (int)landing;
	queueInfo.destZ = 10;
	queueInfo.y1 = 486;
	queueInfo.cycleCount = 1;
	queueInfo.flags = 117;
	queueInfo.movementId = MV_KZW_JUMPOUT;
	MessageQueue *out = g_ngi->_aniHandler->makeRunQueue(&queueInfo);

	if (jump) {
		if (!out)
			return out;
		jump->addCommandToEnd(out->getCommandByIndex(0)->createClone());
		delete out;
		jump->addCommandToEnd(movementCommand(ANI_KOZAWKA, MV_KZW_STANDUP, kozaw->_copyId));
		jump->addCommandToEnd(movementCommand(ANI_KOZAWKA, MV_KZW_TURN, kozaw->_copyId));
		for (int i = 10; i != 0; i--)
			jump->addCommandToEnd(movementCommand(ANI_KOZAWKA, MV_KZW_GOR, kozaw->_copyId, true));
		jump->addCommandToEnd(hideCommand(ANI_KOZAWKA, kozaw->_copyId));
		jump->addCommandToEnd(messageCommand("MSG_KOZAWRESTART"));
		kozaw->_z = 10;
	}
	return jump;
}

// CSc04Controller::MakeJumpTo (166898): jumps into the jar (place a little random), raises its head
MessageQueue *Sc04Controller::makeJumpTo(AniObject *kozaw) {
	g_ngi->_aniHandler->attachObject(kozaw->_id);
	MakeQueueStruct queueInfo;
	queueInfo.ani = kozaw;
	queueInfo.staticsId2 = ST_KZW_SIT;
	queueInfo.cycleCount = 1;
	// original: 4 * lrand48() / -2147483647 + 397 (the product wraps, see scaledRandom)
	queueInfo.x1 = -scaledRandom(4) + 397;
	const float bottleY = (float)_bottle->getPosition().y;
	queueInfo.y1 = (int)(((bottleY - 226.0f) + 325.0f) - (float)scaledRandom(4));
	queueInfo.destZ = kozaw->_z;
	queueInfo.flags = 78;
	queueInfo.movementId = MV_KZW_JUMPROTATE;
	MessageQueue *queue = g_ngi->_aniHandler->makeRunQueue(&queueInfo);
	if (queue) {
		queue->removeCommand(queue->getCount() - 1, true);
		queue->addCommandToEnd(movementCommand(ANI_KOZAWKA, MV_KZW_STANDUP, kozaw->_copyId));
		queue->addCommandToEnd(movementCommand(ANI_KOZAWKA, MV_KZW_RAISEHEAD, kozaw->_copyId));
		_kozawHeadRaised = true;
	}
	return queue;
}

// CSc04Controller::MakeJumpOver (166A68): the kozawka jumps over the jar (steps scaled by factor)
MessageQueue *Sc04Controller::makeJumpOver(AniObject *kozaw, double factor) {
	g_ngi->_aniHandler->attachObject(kozaw->_id);
	MakeQueueStruct queueInfo;
	queueInfo.ani = kozaw;
	queueInfo.staticsId2 = ST_KZW_SIT;
	queueInfo.x1 = (int)(float)(250.0 - factor * 100.0);
	queueInfo.y1 = 455;
	queueInfo.destZ = 10;
	queueInfo.cycleCount = 1;
	queueInfo.flags = 78;
	queueInfo.movementId = MV_KZW_JUMPROTATE;
	MessageQueue *queue = g_ngi->_aniHandler->makeRunQueue(&queueInfo);
	if (queue) {
		setJumpSteps(kozaw->getMovement(MV_KZW_JUMPROTATE), 1, 9, _jumpRotatePath, factor * 0.5 + 1.5);
		kozaw->_z = 10;
		queue->addCommandToEnd(hideCommand(ANI_KOZAWKA, kozaw->_copyId));
		queue->addCommandToEnd(messageCommand("MSG_KOZAWRESTART"));
	}
	return queue;
}

// CSc04Controller::DoShootKozawka (166BE0): plank goes down, the kozawka on it flies; by its x it
// misses short, hits the jar (high or low), gets in or flies over
void Sc04Controller::doShootKozawka() {
	warnOnce("CAniObject::MoveToStatic (the chain of movements to ST_PNK_WEIGHTRIGHT of the plank)");
	AniObject *kozaw = _walkingKozaw;
	if (!kozaw)
		return;

	if (kozaw->_movement && kozaw->_movement->_id == MV_KZW_WALKPLANK && kozaw->_movement->_curFrame <= 40) {
		const int x = kozaw->getCenter().x;
		int result = 7;
		if ((uint)(x - 615) > 0x27) {
			result = 6;
			if ((uint)(x - 655) > 0x35) {
				result = 5;
				if ((uint)(x - 709) > 0x35)
					result = 2 * ((uint)(x - 763) <= 0xD);
			}
		}
		if (_handIsDown && result == 6)
			result = 7;
		kozaw->stopQueue();
		kozaw->setStatic(ST_KZW_RIGHT);
		MessageQueue *queue;
		if (result > 2) {
			if (result > 5) {
				if (result == 6)
					queue = makeJumpTo(kozaw);
				else
					queue = makeJumpOver(kozaw, 0.3333333333333333);
			} else {
				queue = makeJumpHit(kozaw, (double)(result - 2) / 3.0);
			}
		} else {
			queue = makeJumpNone(kozaw, (double)result * 0.5);
		}
		// analytics total_moves, first_move, failcount of ANI_KOZAWKA: not ported
		_lastKozaw = kozaw;
		if (queue)
			runQueueWithAni(_scene, queue, kozaw, 3);
		warnOnce("CHintManager::SetHideCondition");
	}
	_kozawShot = true;
}

// CSc04Controller::DoStandLadder (166E00): hero goes to the ladder and stands on it; the ladder
// controller gets him, walking and clicks are off (the callers never pass a current queue)
void Sc04Controller::doStandLadder(MessageQueue *queue) {
	setSaving(false);
	MessageQueue *standQueue = new MessageQueue(_scene, true, 1);
	if (queue)
		warnOnce("CMessageQueue::GetCurCommand (the queue of the engine drops the commands that ran): DoStandLadder continues with MSG_SC4_CLICKLADDER");
	standQueue->addCommandToEnd(movementCommand(ANI_MAN, MV_MAN_TOLADDER, hero()->_copyId));
	standQueue->addCommandToEnd(movementCommand(ANI_MAN, MV_MAN_STOPLADDER, hero()->_copyId));
	standQueue->addCommandToEnd(messageCommand("MSG_SC4_CLICKLADDER"));
	runQueueWithAni(_scene, standQueue, hero(), 4);
	heroOnLadder() = true;

	_ladder = new MctlLadder();
	_ladder->_x = 1089;
	_ladder->_y = 406;
	_ladder->_z = 12;
	_ladder->_stepX = 0;
	_ladder->_stepY = -40;
	_ladder->_entryOffsetX = 0;
	_ladder->_entryOffsetY = -60;
	_ladder->attachObject(hero());
	if (_ladder->_ladmovements.empty()) {
		warnOnce("CSc04Controller::DoStandLadder: the ladder could not attach the hero (no ladder data of the hero)");
	} else if (_arcade) {
		_ladder->_ladmovements.front()->movementIds->upStartId = MV_MAN_STARTLADDER2;
		_ladder->_ladmovements.front()->movementIds->upGoId = MV_MAN_GOLADDER2;
		_ladder->_ladmovements.front()->movementIds->upStopId = MV_MAN_STOPLADDER2;
		_ladder->_ladmovements.front()->staticIds[2] = ST_MAN_GOLADDER2;
	} else {
		_ladder->_ladmovements.front()->movementIds->upStartId = MV_MAN_STARTLADDER;
		_ladder->_ladmovements.front()->movementIds->upGoId = MV_MAN_GOLADDER;
		_ladder->_ladmovements.front()->movementIds->upStopId = MV_MAN_STOPLADDER;
		_ladder->_ladmovements.front()->staticIds[2] = ST_MAN_GOLADDER;
	}
	hero()->_z = 12;
	_scene->_motionController->deactivate();
	getGameLoaderInteractionController()->disable();
	g_ngi->setState(sO_Hint_1_05, 0);
}

// CSc04Controller::TryLeaveLadder (16707C): not called by the original. A tap without a hero
// queue (or key 100) in the first motion controller area leaves the ladder
void Sc04Controller::tryLeaveLadder(uint32 id, float x, float y) {
	AniObject *man = hero();
	if (man->getMessageQueue() && id != 100)
		return;
	MotionController *motion = _scene->_motionController.get();
	if (!motion->_isEnabled)
		return;
	if (_scene->_motionController->getNumChildren() == 0 || !_scene->_motionController->getChild(0)->checkPoint((int)x, (int)y))
		return;

	if (_ladder->getCurrentStep(man) != 0) {
		MessageQueue *queue = _ladder->makeQueue(man, 0);
		if (queue) {
			queue->addCommandToEnd(createMouseCommand(_scene, x, y, g_ngi->_inputController->getObjectId()));
			runQueueWithAni(_scene, queue, man, 2);
			if (_ballSlow)
				speedUpBall();
		}
	} else {
		MessageQueue *queue = new MessageQueue(_scene, true, 1);
		if (man->_statics && man->_statics->_staticsId == ST_MAN_LADDERDOWN)
			queue->addCommandToEnd(movementCommand(ANI_MAN, MV_MAN_LOOKLADDERRV, man->_copyId));
		queue->addCommandToEnd(movementCommand(ANI_MAN, MV_MAN_STARTLADDERD, man->_copyId));
		queue->addCommandToEnd(movementCommand(ANI_MAN, MV_MAN_FROMLADDER, man->_copyId));
		queue->addCommandToEnd(createMouseCommand(_scene, x, y, g_ngi->_inputController->getObjectId()));
		queue->addCommandToEnd(messageCommand("MSG_AFTERLADDER"));
		runQueueWithAni(_scene, queue, man, 2);
	}
}

// CSc04Controller::DoWalkLadder (1672C8): hero walks on the ladder to the point
void Sc04Controller::doWalkLadder(float x, float y) {
	_cameraLocked = true;
	MessageQueue *queue = _ladder->startMove(hero(), (int)(x + _ladder->_entryOffsetX), (int)(y + _ladder->_entryOffsetY), 0, 0, false);
	if (_kozawInBottle) {
		_kozawInBottle = false;
		if (queue)
			queue->addCommandToEnd(messageCommand("MSG_KOZAWRESTART"));
	}
	if (queue) {
		queue->addCommandToEnd(exitRotateCommand("MSG_TOLADDER"));
		if (_hintPending)
			queue->addCommandToEnd(messageCommand("MSG_SC4_SHOW_HINT"));
		queue->addCommandToEnd(messageCommand("MSG_SC4_START_LADDER_TIMER"));
	} else if (manCanJump()) {
		doManJump();
	}
}

// CSc04Controller::OnClickLadder (1674C4): on the ladder walk to the click (not above the steps),
// else go to the foot and stand on it
void Sc04Controller::onClickLadder() {
	if (heroOnLadder()) {
		_clickY = (float)((float)((float)((float)(_ladder->_stepY * 6.0) + _ladder->_y) - _ladder->_entryOffsetY) + (float)(_ladder->_stepY * 0.5)) + 1.0f;
		doWalkLadder(_clickX, _clickY);
	} else {
		const Common::Point center = hero()->getCenter();
		_clickHeroX = center.x;
		_clickHeroY = center.y;
		if (getGameLoaderInteractionController()->_enabled) {
			if (fabsf(1095.0f - _clickHeroX) > 10.0f || fabsf(434.0f - _clickHeroY) > 10.0f) {
				MessageQueue *started = mctlStartMove(1095, 434, true, ST_MAN_UP, false);
				if (started)
					started->addCommandToEnd(messageCommand("MSG_SC4_CLICKLADDER"));
			} else {
				doStandLadder(nullptr);
			}
		}
	}
}

// CSc04Controller::OnUtrubaClick (167614): not called by the original. On the ladder walk up to
// step 6, else go to the foot (current command goes on after) or stand on it
void Sc04Controller::onUtrubaClick(MessageQueue *queue) {
	if (heroOnLadder()) {
		if (_ladder->getCurrentStep(hero()) <= 5) {
			MessageQueue *up = _ladder->makeQueue(hero(), 6);
			if (up)
				runQueueWithAni(_scene, up, hero(), 2);
		}
	} else if (fabsf(1095.0f - _clickHeroX) > 10.0f || fabsf(434.0f - _clickHeroY) > 10.0f) {
		MessageQueue *started = mctlStartMove(1095, 434, true, ST_MAN_UP, false);
		if (started)
			warnOnce("CMessageQueue::GetCurCommand (the queue of the engine drops the commands that ran): OnUtrubaClick does not continue the command");
	} else {
		doStandLadder(queue);
	}
}

// CSc04Controller::DoJumpFromBottle (1676F4): hero jumps out of the jar (QU_SC4_MANFROMBOTTLE)
void Sc04Controller::doJumpFromBottle(MessageQueue *queue) {
	hero()->setStatic(ST_MAN_SIT);
	if (queue)
		warnOnce("CMessageQueue::GetCurCommand (the queue of the engine drops the commands that ran): DoJumpFromBottle does not continue the command");
	MessageQueue *jump = copyQueue(_scene, QU_SC4_MANFROMBOTTLE);
	if (jump) {
		jump->_interruptState = 2;
		runQueueWithAni(_scene, jump, hero(), 4);
	}
	_dudeInBottle = false;
	_scene->_behaviorController->enableAllQueuesForAni(hero(), 1);
}

// CSc04Controller::DoWinArcade (167AD8): pipe closed and arcade running: hand takes the jar, end
void Sc04Controller::doWinArcade() {
	if (!isState(sO_LowerPipe, sO_IsClosed) || !_arcade)
		return;

	_clock->setStatic(ST_CLK_CLOSED);
	_hand->setStatic(ST_HND_EMPTY);
	_scene->runQueue(QU_HND_TAKEBOTTLE, 3);
	if (_walkingKozaw) {
		_waitingKozaws.push_back(_walkingKozaw);
		_walkingKozaw->setStatic(ST_KZW_EMPTY);
		_walkingKozaw->_flags &= ~4;
		_walkingKozaw = nullptr;
	}
	_objectIsTaken = false;
	_arcade = false;
	_cameraLocked = false;
	_scene->_motionController->activate();
	getGameLoaderInteractionController()->enable();
	g_ngi->_taskManager->deactivateTask("FIND_EXIT_BOTLE_SC4");
	getGameLoaderInteractionController()->setActive("INT_019", SC_4, PIC_SC4_MASK, 0.0f, 0.0f);
}

// CSc04Controller::DoDetachMan (167C48): hero no longer moves with the spring (ladder goes)
void Sc04Controller::doDetachMan() {
	for (uint i = 0; i < _bottleObjects.size(); i = (uint16)(i + 1)) {
		if (_bottleObjects[i] == hero()) {
			eraseAt(_bottleObjects, i);
			_bottleWeight -= 9;
			break;
		}
	}
	delete _ladder;
	_ladder = nullptr;
	_scene->_motionController->activate();
	getGameLoaderInteractionController()->enable();
}

// CSc04Controller::DoDropBottle (167CAC): jar falls, its kozawkas go out, hand empty at the top
void Sc04Controller::doDropBottle() {
	_bottleDropped = true;
	_bottleFallSpeed = 10;
	_bottleWeight = 0;
	while (!_bottleKozaws.empty()) {
		AniObject *kozaw = _bottleKozaws.front();
		eraseAt(_bottleKozaws, 0);
		for (uint i = 0; i < _bottleObjects.size(); i = (uint16)(i + 1)) {
			if (_bottleObjects[i] == kozaw)
				eraseAt(_bottleObjects, i);
		}
		kozaw->stopQueue();
		kozaw->_flags &= ~4;
		_waitingKozaws.push_back(kozaw);
	}
	_hand->setStatic(ST_HND_EMPTY);
	_hand->setPosition(Common::Point(429, 21));
	_hand->_z = 15;
}

// CSc04Controller::DoTakeKozaw (167D6C): the hand takes the first kozawka of the jar
void Sc04Controller::doTakeKozaw() {
	if (_bottleKozaws.empty())
		return;
	if (_bottleKozaws.size() <= 1)
		_objectIsTaken = true;
	AniObject *kozaw = _bottleKozaws.front();
	eraseAt(_bottleKozaws, 0);
	if (kozaw) {
		kozaw->stopQueue();
		kozaw->_flags &= ~4;
		_waitingKozaws.push_back(kozaw);
		for (uint i = 0; i < _bottleObjects.size(); i = (uint16)(i + 1)) {
			if (_bottleObjects[i] == kozaw)
				eraseAt(_bottleObjects, i);
		}
		_bottleWeight -= _kozawWeight;
	}
}

// CSc04Controller::DoAttachMan (167DF8): hero moves with the spring, camera follows, jar swings
void Sc04Controller::doAttachMan() {
	_bottleObjects.push_back(hero());
	_bottleWeight += 9;
	_springOffset = 5;
	_follow = hero();
	_dudeInBottle = true;
}

// CSc04Controller::PutKozawToBottle (167E30): kozawka sits in the jar, counter grows, 3rd: hand
void Sc04Controller::putKozawToBottle(AniObject *kozaw, PictureObject *bottle) {
	g_ngi->arcadeInterface().incCounter();
	bottle->getCenter();
	random31();
	_bottleObjects.push_back(kozaw);
	_bottleKozaws.push_back(kozaw);
	_bottleWeight += _kozawWeight;
	_walkingKozaw = nullptr;
	_lastKozaw = nullptr;
	const uint count = _bottleKozaws.size();
	if (count <= 1) {
		_kozawInBottle = true;
	} else {
		_objectIsTaken = false;
		if (count == 2 || _hand->_movement)
			_kozawInBottle = true;
		else
			startHandNow();
	}
}

// CSc04Controller::OnShow (167FE4) behind the margins: objects found, jar, kozawkas and mamasha
// set by the jar state, arcade sounds stop, ladder exit looks south
void Sc04Controller::onShowScene() {
	g_ngi->_taskManager->visitScene(_scene->_sceneId);
	_kozawDelayK = 1.0f;
	_kozawStartDelay = 0.0f;
	_clockDelayK = 1.0f;
	readSettingsXml();
	heroOnLadder() = false;
	_bottle = _scene->findPictureObjectById(PIC_SC4_BOTTLE, 0);
	_hand = _scene->findAniObjectById(ANI_HAND, 0);
	_plank = _scene->findAniObjectById(ANI_PLANK, 0);
	_clock = _scene->findAniObjectById(ANI_CLOCK, 0);
	_spring = _scene->findAniObjectById(ANI_SPRING, 0);
	_mumsy = _scene->findAniObjectById(ANI_MAMASHA_4, 0);
	_lamps = _scene->findAniObjectById(ANI_SC4_LAMPS, 0);
	_arrow = _scene->findPictureObjectById(PIC_SC_4_ARROW_1, 0);
	_domino = _scene->findAniObjectById(ANI_DOMINO_3, 0);
	_ladder = nullptr;
	_springState = 0;
	warnOnce("CAniObject::MoveToStatic (the chain of movements to ST_PNK_WEIGHTLEFT of the plank)");

	AniObject *kozaw = _scene->findAniObjectById(ANI_KOZAWKA, 0);
	if (kozaw) {
		Movement *jump = kozaw->getMovement(MV_KZW_JUMP);
		for (uint i = 0; jump && i < jump->_phases.size() && i < 20; i++) {
			_jumpPath[i].x = jump->_phases[i]->_x;
			_jumpPath[i].y = jump->_phases[i]->_y;
		}
		Movement *rotate = kozaw->getMovement(MV_KZW_JUMPROTATE);
		for (uint i = 0; rotate && i < rotate->_phases.size() && i < 20; i++) {
			_jumpRotatePath[i].x = rotate->_phases[i]->_x;
			_jumpRotatePath[i].y = rotate->_phases[i]->_y;
		}
	}
	// the copies of the kozawka go
	for (int amount = objectsAmount(_scene, ANI_KOZAWKA); amount != 1; amount = objectsAmount(_scene, ANI_KOZAWKA)) {
		AniObject *copy = _scene->findAniObjectById(ANI_KOZAWKA, amount - 1);
		if (!copy)
			break;
		removeThis(_scene, copy);
	}
	_waitingKozaws.clear();
	_bottleKozaws.clear();
	_walkingKozaw = nullptr;
	_lastKozaw = nullptr;

	if (isState(sO_Jar_4, sO_OnTheSpring)) {
		_spring->stopMovementToPrev(true);
		const Common::Point center = _spring->getCenter();
		_spring->setPosition(Common::Point(center.x, 437));
		_bottleObjects.clear();
		PictureObject *bottle = _scene->findPictureObjectById(PIC_SC4_BOTTLE, 0);
		bottle->setPosition(Common::Point(bottle->getPosition().x, 226));
		_bottleObjects.push_back(bottle);
		PictureObject *mask = _scene->findPictureObjectById(PIC_SC4_MASK, 0);
		mask->setPosition(Common::Point(mask->getPosition().x, 235));
		_bottleObjects.push_back(mask);
		if (kozaw) {
			kozaw->setStatic(ST_KZW_EMPTY);
			kozaw->setPosition(Common::Point(0, 0));
			kozaw->_flags &= ~4;
			_waitingKozaws.push_back(kozaw);
			AniObject *last = kozaw;
			for (int i = 6; i != 0; i--) {
				AniObject *copy = new AniObject(last);
				last = copy;
				_scene->addAni(copy, true);
				copy->setStatic(ST_KZW_EMPTY);
				copy->setPosition(Common::Point(0, 0));
				copy->_flags &= ~4;
				_waitingKozaws.push_back(copy);
			}
		}
		_scene->findPictureObjectById(PIC_SC4_BOTTLE2, 0)->_flags &= ~4;
		_clockCanGo = true;
		_objectIsTaken = true;
		g_ngi->setState(sO_LowerPipe, g_ngi->getStateValue(sO_LowerPipe, sO_IsClosed));
	} else if (isState(sO_Jar_4, sO_UpsideDown)) {
		_bottleObjects.clear();
		_waitingKozaws.clear();
		_scene->findPictureObjectById(PIC_SC4_BOTTLE, 0)->_flags &= ~4;
		_scene->findPictureObjectById(PIC_SC4_MASK, 0)->_flags &= ~4;
		_scene->findAniObjectById(ANI_SPRING, 0)->_flags &= ~4;
		_scene->findPictureObjectById(PIC_SC4_BOTTLE2, 0)->_flags |= 4;
		_clockCanGo = false;
		_objectIsTaken = false;
		g_ngi->setState(sO_LowerPipe, g_ngi->getStateValue(sO_LowerPipe, sO_IsClosed));
	} else {
		_bottleObjects.clear();
		_waitingKozaws.clear();
		_spring->startMovement(MV_SPR_LOWER, 0, -1);
		if (_spring->_movement)
			_spring->_movement->setCurFrame(8);
		_spring->setCenter(Common::Point(433, 238));
	}

	_bottleTaken = false;
	_arcade = false;
	_cameraLocked = false;
	_kozawShot = false;
	_walkingKozaw = nullptr;
	_bottleWeight = 2;
	_springPos = 0;
	_bottleKozaws.clear();
	_manFalls = false;
	_coinPut = false;
	_handIsDown = false;
	_dudeInBottle = false;
	_kozawHeadRaised = false;
	_bottleDropped = false;
	_ballSlow = true;
	_ballTimer = 0;
	_ballWalksRight = true;
	_musicStopped = false;
	_coinTaskPending = false;
	if (isState(sO_BigMumsy, sO_IsGone))
		_mumsy->_flags |= 4;
	else
		_mumsy->_flags &= ~4;
	_speaker = _scene->findAniObjectById(ANI_SPEAKER_4, 0);
	_speakerVariant = 0;
	_speakerPhase = 0;
	g_ngi->stopAllSoundInstances(SND_MUS_SC04_START);
	g_ngi->stopAllSoundInstances(SND_MUS_SC04_LOOP);
	g_ngi->stopAllSoundInstances(SND_MUS_SC04_STOP1);
	g_ngi->stopAllSoundInstances(SND_MUS_SC04_STOP2);
	g_ngi->_exitManager->setExitAngle(PIC_SC4_LADDER, 0.0f);
	_closeUpSell = false;
	_demoScroll = false;
}

// CSc04Controller::OnHide (168678): arcade interface goes, ball and hand hidden, kozawkas gone,
// tasks activated if the arcade ran
void Sc04Controller::onHide() {
	if (!controllerRunsSceneLogic()) {
		FPController::onHide();
		return;
	}
	// CFPController::FlurryArcadeClean (analytics): not ported
	if (g_ngi->arcadeInterface().getState() != ArcadeInterface::kHidden)
		g_ngi->arcadeInterface().scrollOut();
	setSaving(true);
	hideAction(_scene, ANI_BIGBALL, 0);
	hideAction(_scene, _hand->_id, 0);
	_hintPending = false;
	_speaker->stopMovement();
	for (int amount = objectsAmount(_scene, ANI_KOZAWKA); amount != 1; amount = objectsAmount(_scene, ANI_KOZAWKA)) {
		AniObject *copy = _scene->findAniObjectById(ANI_KOZAWKA, amount - 1);
		if (!copy)
			break;
		removeThis(_scene, copy);
	}
	_waitingKozaws.clear();
	_bottleKozaws.clear();
	_clock->setStatic(ST_CLK_CLOSED);
	_lamps->_flags &= ~4;
	FPController::onHide();
	warnOnce("CHintManager::HideHint (hint glow)");
	g_ngi->setState(sO_Hint_1_05, 0);
	g_ngi->_exitManager->resetExitIntersect(PIC_SC4_LTRUBA, false);
	// analytics lose_count_ANI_KOZAWKA, game_ANI_KOZAWKA_lose: not ported
	if (_clockCanGo && _arcade)
		activateTasks();
	if (isQueueStarted(QU_HND_TAKEBOTTLE) && !isState(sO_Jar_4, sO_UpsideDown)) {
		activateTasks();
		g_ngi->_exitManager->setExitState(PIC_SC4_DOWNTRUBA, 0);
	}
}

// CSc04Controller::OnKeyUp (168A10): cheats W (arcade starts and is won), Q (arcade skipped)
void Sc04Controller::onKeyUp(uint32 key) {
	FPController::onKeyUp(key);
	if (!controllerRunsSceneLogic())
		return;
	if (key == 87) {
		if (_clockCanGo && !_handIsDown) {
			doStartArcade();
			doWinArcade();
		}
	} else if (key == 81) {
		skipArcade();
	}
}

// CSc04Controller::GetCursorType (168A54): open lower pipe arrow (2), plank (105), domino (1)
int Sc04Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	CursorController *cursor = g_ngi->_inputController;
	if (cursor->isObjectHit(PIC_SC4_DOWNTRUBA) && isState(sO_LowerPipe, sO_IsOpened))
		return 2;
	if (cursor->isObjectHit(ANI_PLANK) || cursor->isObjectHit(PIC_SC4_PLANK)) {
		if (manCanJump())
			return 105;
		return !_arcade;
	}
	if (cursor->isObjectHit(ANI_DOMINO_3) && _domino && (_domino->_flags & 4))
		return 1;
	return FPController::getCursorType(x, y);
}

// CSc04Controller::OnUpdate (168C10): arcade music, spring, speaker, falls, jump out of the jar,
// arcade start, balls, ladder arrow
void Sc04Controller::onUpdate(uint32 elapsed) {
	if (!controllerRunsSceneLogic()) {
		FPController::onUpdate(elapsed);
		return;
	}
	if (_arcade) {
		if (!isSoundPlayed(SND_MUS_SC04_START) && !isSoundPlayed(SND_MUS_SC04_LOOP) && !isSoundPlayed(SND_MUS_SC04_STOP1) && !isSoundPlayed(SND_MUS_SC04_STOP2)) {
			if (!_musicStopped)
				g_ngi->playSound(SND_MUS_SC04_LOOP, 1);
		}
	} else if (!isSoundPlayed(SND_MUS_SC04_STOP2) && !isSoundPlayed(SND_MUS_SC04_LOOP)) {
		_scene->_behaviorController->enableAllMusic();
	}
	FPController::onUpdate(elapsed);
	if (!_bottleDropped && isState(sO_Jar_4, sO_OnTheSpring))
		recalcSpring(elapsed);
	gramoNextFunc(elapsed);
	if (_manFalls && !_handIsDown)
		doManFall();
	if (_bottleDropped)
		doUpdateBottlePositionDown();
	if (_dudeInBottle && _hand->_movement)
		doJumpFromBottle(nullptr);
	if (_coinPut && _clockCanGo && !_handIsDown && !_arcade)
		doStartArcade();
	if (heroOnLadder() && _arcade) {
		_ballTimer += elapsed;
		if (_ballTimer > 24600)
			tryBall();
	}
	if (_ladderTimer != -1) {
		_ladderTimer += elapsed;
		if (_ladderTimer > 4999) {
			_ladderTimer = -1;
			_arrow->_flags |= 4;
			_blinkTimer = 0;
		}
	}
	if (_blinkTimer != -1) {
		_blinkTimer += elapsed;
		if (_blinkTimer > 174) {
			_blinkTimer = 0;
			_blinkToggle = !_blinkToggle;
			const Common::Point position = _arrow->getPosition();
			if (_blinkToggle)
				_arrow->setPosition(Common::Point(position.x - 1, position.y + 2));
			else
				_arrow->setPosition(Common::Point(position.x + 1, position.y - 2));
		}
	}
}

// CSc04Controller::OnMouseLKeyUp (168EB0): base tap first, then jar jump out, ladder, plank, and
// the jump from the ladder to the plank
bool Sc04Controller::onMouseLKeyUpController(uint32 id, float x, float y) {
	if (FPController::onMouseLKeyUp(id, x, y))
		return true;
	if (_dudeInBottle) {
		doJumpFromBottle(nullptr);
		return false;
	}
	CursorController *cursor = g_ngi->_inputController;
	if (cursor->isObjectHit(PIC_SC4_LADDER)) {
		if (canInterruptManQueue()) {
			_clickX = x;
			_clickY = y;
			onClickLadder();
			return true;
		}
		return true;
	}
	if (cursor->isObjectHit(ANI_PLANK) || cursor->isObjectHit(PIC_SC4_PLANK)) {
		onClickPlank();
		return true;
	}
	if (_arcade)
		return false;
	if (!canInterruptManQueue())
		return false;
	if (g_ngi->_exitManager->getExitDestAngle(PIC_SC4_LADDER) != 180.0f)
		return false;
	hero()->stopQueue();
	hero()->stopMovement();
	getGameLoaderInteractionController()->enable();
	heroOnLadder() = false;
	MessageQueue *jump = doManJump();
	if (jump) {
		// CCommand(25): the statics ST_MAN_RIGHT of ANI_MAN
		Command *stand = new Command(ANI_MAN, kCmdSetStatic, ST_MAN_RIGHT, 0, 0, 0, 1, 0, 0, 0);
		stand->_param = 0;
		stand->_excFlags |= 2;
		jump->addCommandToEnd(stand);
		jump->addCommandToEnd(messageCommand("MSG_RAISEPLANK"));
		jump->addCommandToEnd(createMouseCommand(_scene, x, y, cursor->getObjectId()));
		return true;
	}
	return false;
}

// CSc04Controller::OnMessage (169094): the scene messages by name, the rest to CFPController
void Sc04Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}

	if (message == "MSG_STOP_MUS") {
		_musicStopped = true;
		g_ngi->stopAllSoundInstances(SND_MUS_SC04_LOOP);
		g_ngi->playSound(SND_MUS_SC04_STOP2, 0);
		_lamps->_flags &= ~4;
		return;
	}
	if (message == "MSG_CLOSEUPSELL") {
		if (_closeUpSell) {
			warnOnce("CScene::StopAllQueues (MSG_CLOSEUPSELL)");
			hero()->stopMovementToPrev(false);
		}
		_closeUpSell = false;
		return;
	}
	if (message == "MSG_COMPLTEUPSELL") {
		_closeUpSell = false;
		return;
	}
	if (message == "MSG_SC4_NEXT_LAMP") {
		if (!_lamps->_movement || _lamps->_movement->_id != MV_SC4_LAMPS_TORED)
			return;
		const int frame = _lamps->_movement->_curFrame;
		if (frame >= (int)_lamps->_movement->_phases.size() - 1)
			return;
		_lamps->_movement->setCurFrame(frame + 1);
		return;
	}
	if (message == "MSG_TESTPLANK") {
		kozawTestPlank(queue);
		return;
	}
	if (message == "MSG_LOWERPLANK") {
		kozawLowerPlank();
		return;
	}
	if (message == "MSG_RAISEPLANK") {
		kozawRaisePlank();
		return;
	}
	if (message == "MSG_CLICKPLANK") {
		onClickPlank();
		return;
	}
	if (message == "MSG_CLICKBOTTLE") {
		onClickBottle();
		return;
	}
	if (message == "MSG_SHOOTKOZAW") {
		doShootKozawka();
		return;
	}
	if (message == "MSG_KOZAWRESTART") {
		if (_walkingKozaw) {
			_waitingKozaws.push_back(_walkingKozaw);
			_walkingKozaw->_flags &= ~4;
			_walkingKozaw = nullptr;
		}
		if (!_arcade)
			return;
		startKozawka(false);
		return;
	}
	if (message == "MSG_SHAKEBOTTLE") {
		if (_bottleTaken)
			return;
		_springOffset++;
		return;
	}
	if (message == "MSG_STARTHAND") {
		_handIsDown = true;
		_coinPut = false;
		if (_dudeInBottle)
			doJumpFromBottle(nullptr);
		doStartHand();
		doStopArcade();
		return;
	}
	if (message == "MSG_SC4_STARTCLOCK")
		return;
	if (message == "MSG_TAKEKOZAW") {
		doTakeKozaw();
		return;
	}
	if (message == "MSG_CLICKBUTTON") {
		onClickButton();
		return;
	}
	if (message == "MSG_TAKEBOTTLE") {
		doTakeBottle();
		return;
	}
	if (message == "MSG_UPDATEBOTTLE") {
		doUpdateBottlePosition();
		return;
	}
	if (message == "MSG_GOTOLADDER") {
		doGotoLadder(queue);
		return;
	}
	if (message == "MSG_DOWALKLADDER_MAX") {
		doWalkLadder(1079.0f, 215.0f);
		return;
	}
	if (message == "MSG_SC4_COINPUT") {
		if (!isState(sO_Jar_4, sO_IsRaised)) {
			_coinPut = true;
			_coinTaskPending = false;
			doDropBottle();
			Task *task = g_ngi->_taskManager->findTask("FIND_EXIT_HAND_SC17");
			if (task)
				task->enableHint(2, true);
		}
		return;
	}
	if (message == "MSG_SHOWCOIN") {
		doShowCoin();
		return;
	}
	if (message == "MSG_SC4_CLICKLADDER") {
		onClickLadder();
		return;
	}
	if (message == "MSG_SC4_MANTOBOTTLE") {
		doAttachMan();
		return;
	}
	if (message == "MSG_SC4_MANFROMBOTTLE") {
		doDetachMan();
		return;
	}
	if (message == "MSG_SC4_KOZAWFALL") {
		if (_kozawHeadRaised) {
			putKozawToBottle(_lastKozaw, _bottle);
			_kozawHeadRaised = false;
			g_ngi->playSound(SND_4_010, 0);
		} else {
			g_ngi->playSound(SND_4_012, 0);
		}
		return;
	}
	if (message == "MSG_SC4_COINOUT") {
		_clock->setStatic(ST_CLK_CLOSED);
		_coinPut = false;
		doStopArcade();
		if (!_bottleKozaws.empty() && !_bottleTaken) {
			_handIsDown = true;
			if (_dudeInBottle)
				doJumpFromBottle(nullptr);
			doStartHand();
		}
		Task *task = g_ngi->_taskManager->findTask("FIND_EXIT_HAND_SC17");
		if (task)
			task->enableHint(2, false);
		if (isSoundPlayed(SND_MUS_SC04_LOOP) || isSoundPlayed(SND_MUS_SC04_START)) {
			g_ngi->stopAllSoundInstances(SND_MUS_SC04_LOOP);
			g_ngi->stopAllSoundInstances(SND_MUS_SC04_START);
			g_ngi->playSound(SND_MUS_SC04_STOP2, 0);
		}
		return;
	}
	if (message == "MSG_SC4_DROPBOTTLE") {
		_coinTaskPending = true;
		doDropBottle();
		return;
	}
	if (message == "MSG_SC4_HANDOVER") {
		_handIsDown = false;
		_objectIsTaken = true;
		return;
	}
	if (message == "MSG_CMN_WINARCADE") {
		doWinArcade();
		return;
	}
	if (message == "MSG_DO_START_ARCADE") {
		if (_arcade)
			doStopArcade();
		doStartArcade();
		return;
	}
	if (message == "MSG_AFTERLADDER") {
		afterLadder();
		return;
	}
	if (message == "SC04_MOVE_KOZAW") {
		if (_walkingKozaw) {
			const Common::Point position = _walkingKozaw->getPosition();
			_walkingKozaw->setPosition(Common::Point(position.x - 40, position.y - 50));
		}
		return;
	}
	if (message == "MSG_SC4_SHOW_HINT") {
		_hintPending = false;
		warnOnce("CHintManager::ShowHint (MSG_SC4_SHOW_HINT)");
		g_ngi->arcadeInterface().init(400, -100, -64, 0, 3, 0, true);
		g_ngi->arcadeInterface().scrollIn();
		return;
	}
	if (message == "MSG_SC4_START_LADDER_TIMER") {
		if (_ladderTimer == -1 && heroOnLadder() && _arcade && !_ladderActed)
			_ladderTimer = 0;
		return;
	}
	if (message == "MSG_SC3_HIDEDOMINO") {
		_domino->_flags &= ~4;
		hero()->_z = 8;
		return;
	}
	if (message == "MSG_SC4_SET_Z") {
		hero()->_z = 10;
		return;
	}
	if (message == "MSG_SC4_DEMO_SCROLL") {
		// end of QU_SC4_ENTER (5th command): first time the camera pans right and back while the hero
		// waits; the commands behind the 5th are dropped (the engine queue holds only the unrun ones)
		if (isState(sO_DemoScroll, sO_WasHere)) {
			_demoScroll = false;
			_follow = hero();
			while (queue && queue->getCount())
				queue->removeCommand(queue->getCount() - 1, true);
		} else {
			_demoScroll = true;
			_follow = nullptr;
			g_ngi->setState(sO_DemoScroll, g_ngi->getStateValue(sO_DemoScroll, sO_WasHere));
			if (queue) {
				const char *positions[] = { "800", "0" };
				for (int i = 0; i < 2; i++) {
					Command *scroll = new Command(0, kCmdUser, 0, 0, 0, 0, 1, 0, 0, 0);
					scroll->_messageName = "SET_SCROLL";
					scroll->_args["type"] = "SET_SCROLL";
					scroll->_args["x"] = positions[i];
					scroll->_args["scroll"] = "1";
					scroll->_excFlags |= 2;
					queue->addCommandToEnd(scroll);
				}
				queue->addCommandToEnd(messageCommand("MSG_SC4_DEMO_SCROLL_END"));
			}
		}
		return;
	}
	if (message == "MSG_SC4_DEMO_SCROLL_END") {
		_demoScroll = false;
		_follow = hero();
		// the original removes all commands but the first (ran ones are not in the engine queue)
		while (queue && queue->getCount())
			queue->removeCommand(queue->getCount() - 1, true);
		return;
	}
	FPController::onMessage(message, param, queue);
}

} // End of namespace NGI
