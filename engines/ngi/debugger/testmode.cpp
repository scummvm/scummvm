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


#include "common/debug-channels.h"
#include "common/hash-str.h"

#include "common/compression/deflate.h"
#include "common/config-manager.h"
#include "common/fs.h"
#include "common/str-enc.h"
#include "common/tokenizer.h"

#include "ngi/ngi.h"
#include "ngi/determinism.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/savefiles.h"
#include "ngi/motion.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/achievementcontroller.h"
#include "ngi/adv/fullpipe/mobile/achievements.h"
#include "ngi/adv/fullpipe/mobile/achievementscontroller.h"
#include "ngi/adv/fullpipe/mobile/chaptermanager.h"
#include "ngi/adv/fullpipe/mobile/map.h"
#include "ngi/adv/fullpipe/mobile/exitmanager.h"
#include "ngi/adv/fullpipe/mobile/tutorialmanager.h"
#include "ngi/adv/fullpipe/mobile/statemanager.h"
#include "ngi/adv/fullpipe/mobile/hintmanager.h"
#include "ngi/adv/fullpipe/mobile/catalog.h"
#include "ngi/adv/fullpipe/mobile/fbfriendsdlg.h"
#include "ngi/adv/fullpipe/mobile/help.h"
#include "ngi/adv/fullpipe/mobile/fpcontroller.h"
#include "ngi/adv/fullpipe/mobile/fpobjectbuilder.h"
#include "ngi/adv/fullpipe/mobile/friend.h"
#include "ngi/adv/fullpipe/mobile/mainmenucontroller.h"
#include "ngi/adv/fullpipe/mobile/sc04controller.h"
#include "ngi/adv/fullpipe/mobile/notebook.h"
#include "ngi/adv/fullpipe/mobile/settings.h"
#include "ngi/adv/fullpipe/mobile/taskmanager.h"
#include "ngi/debugger/testmode.h"

namespace NGI {

namespace {

// Places for Dude (scene id, spot, x, y); spot 1 and up are near the exits
struct Spot {
	int sceneId;
	int spot;
	int x;
	int y;
	int cameraX; // the camera: the exit that is tested has to be on the screen
	const char *name;
	int item; // an inventory item that Dude gets (0: none)
};

const Spot kSpots[] = {
	{ SC_4, 1, 1150, 476, 800, "scene 4: before the right tube", 0 },
	{ SC_4, 2, 260, 476, 0, "scene 4: before the left tube", 0 },
	{ SC_3, 1, 450, 440, 0, "scene 3: in front of the lift", 0 },
	{ SC_4, 3, 1150, 476, 800, "scene 4: with the coin for the horn", ANI_INV_COIN },
};

Common::String name(int id);

// movetest: movements, frames, stops, setStatic, setPosition of every animation, one MT line each
// (docs/float-model-plan.md, stage 3; compare two builds with scripts/ngi_movetest_compare.py)
// movetest=scale:SX,SY,ROT: a scale and a rotation on every object, logs the float top left
bool g_moveTestScaled = false;
float g_moveTestScaleX = 1.0f;
float g_moveTestScaleY = 1.0f;
float g_moveTestRotation = 0.0f;

Common::String moveTestState(const AniObject *ani) {
	if (g_moveTestScaled)
		return Common::String::format("tlf %g,%g st %d m %d fl %02x", ani->topLeftXF(), ani->topLeftYF(), ani->currStatics() ? ani->currStatics()->_id : 0, ani->currMovement() ? ani->currMovement()->_id : 0, ani->_flags);
	const Common::Point topLeft(static_cast<int>(ani->getPositionF().x), static_cast<int>(ani->getPositionF().y));
	const Common::Point center = ani->getCenter();
	const Common::Rect bounds = ani->getBounds();
	const int staticsId = ani->currStatics() ? ani->currStatics()->_id : 0;
	return Common::String::format("tl %d,%d pv %d,%d c %d,%d b %d,%d,%d,%d st %d m %d fl %02x", topLeft.x, topLeft.y, ani->pivotX(), ani->pivotY(), center.x, center.y,
		bounds.left, bounds.top, bounds.right, bounds.bottom, staticsId, ani->currMovement() ? ani->currMovement()->_id : 0, ani->_flags);
}

Common::String moveTestFrame(const AniObject *ani) {
	if (g_moveTestScaled) {
		const Dims size = ani->currMovement() && ani->currMovement()->_curPhase ? ani->currMovement()->_curPhase->getDimensions() : Dims();
		return Common::String::format("%d:%g,%g,%d,%d", ani->currMovement() ? ani->currMovement()->_curFrame : -1, ani->topLeftXF(), ani->topLeftYF(), size.x, size.y);
	}
	const Common::Point topLeft(static_cast<int>(ani->getPositionF().x), static_cast<int>(ani->getPositionF().y));
	return Common::String::format("%d:%d,%d/%d,%d", ani->currMovement() ? ani->currMovement()->_curFrame : -1, topLeft.x, topLeft.y, ani->pivotX(), ani->pivotY());
}

// CMovement::SetNext (EFB8E) of the running movement, silent
bool moveTestNext(AniObject *ani) {
	Movement *mov = ani->currMovement();
	float x = ani->topLeftXF();
	float y = ani->topLeftYF();
	const bool running = mov->setNext(x, y, true, mov->_mirror, ani->_scaleX, ani->_scaleY, ani->_rotation, true);
	ani->setTopLeftF(x, y);
	return running;
}

// raw state changes (as the Windows code makes them), then the pivot is written
void moveTestReset(AniObject *ani, Statics *statics, bool mirror) {
	ani->setCurMovement(nullptr);
	ani->setCurStatics(statics);
	ani->_flags = (ani->_flags & ~(1 | 8 | 0x20)) | (mirror ? 8 : 0);
	ani->_stepArray.clear();
	ani->setTargetFrame(-1);
	if (g_moveTestScaled) {
		ani->_scaleX = g_moveTestScaleX;
		ani->_scaleY = g_moveTestScaleY;
		ani->_rotation = g_moveTestRotation;
	}
	ani->setPos(101, 203);
}

void moveTestRun(AniObject *ani, const Common::String &prefix, int variant, int movementId, bool mirror, bool reverse, int startFrame) {
	Common::String line = prefix + " " + moveTestState(ani) + " ->";
	const bool started = ani->startMovement(movementId, 0, -1, mirror, false, reverse, startFrame, true);
	line += Common::String::format(" %s | %s |", started ? "started" : "no", moveTestState(ani).c_str());
	int frames = 0;
	if (variant == 1) {
		while (ani->currMovement() && frames < 400) {
			if (!moveTestNext(ani)) {
				ani->stopMovement(true);
				break;
			}
			line += " " + moveTestFrame(ani);
			frames++;
		}
	} else if (variant == 2) {
		for (; ani->currMovement() && frames < 2 && moveTestNext(ani); frames++)
			line += " " + moveTestFrame(ani);
		ani->stopMovementToPrev(true);
	} else if (variant == 3) {
		for (; ani->currMovement() && frames < 3 && moveTestNext(ani); frames++)
			line += " " + moveTestFrame(ani);
		if (ani->currMovement()) {
			ani->setCurFrame(MIN(1, (int)ani->currMovement()->_phases.size() - 1), true, true);
			line += " back " + moveTestFrame(ani);
			ani->stopMovement(true);
		}
	}
	line += " | " + moveTestState(ani);
	debugC(1, kDebugInfo, "MT %s", line.c_str());
}

// the object as it was before the test; the cases rewrite statics, movement, flags, position, scale
struct AniSnapshot {
	Statics *statics;
	Movement *movement;
	int16 flags;
	int objectFlags;
	float x;
	float y;
	float z;
	float scaleX;
	float scaleY;
	float rotation;
	StepArray stepArray;
	int targetFrame;
	bool oldAni;
	int lastMovementId;
	int counter;
	int movementTime;
	// the movement that runs when the test starts
	int curFrame;
	Phase *curPhase;
	float movementX;
	float movementY;
	float slideX;
	float slideY;
	int movementCounter;
	Movement *currMovement;

	explicit AniSnapshot(const AniObject *ani)
		: statics(ani->currStatics()), movement(ani->currMovement()), flags(ani->_flags), objectFlags(ani->_objectFlags), x(ani->topLeftXF()), y(ani->topLeftYF()), z(ani->_z),
		  scaleX(ani->_scaleX), scaleY(ani->_scaleY), rotation(ani->_rotation), stepArray(ani->_stepArray), targetFrame(ani->_targetFrame),
		  oldAni(ani->_oldAni), lastMovementId(ani->_lastMovementId), counter(ani->_counter), movementTime(ani->_movementTime), curFrame(0), curPhase(nullptr), movementX(0.0f),
		  movementY(0.0f), slideX(0.0f), slideY(0.0f), movementCounter(0), currMovement(nullptr) {
		if (movement) {
			curFrame = movement->_curFrame;
			curPhase = movement->_curPhase;
			movementX = movement->_x;
			movementY = movement->_y;
			slideX = movement->_slideX;
			slideY = movement->_slideY;
			movementCounter = movement->_counter;
			currMovement = movement->_currMovement;
		}
	}

	void restore(AniObject *ani) const {
		ani->setCurStatics(statics);
		ani->setCurMovement(movement);
		ani->_flags = flags;
		ani->_objectFlags = objectFlags;
		ani->setTopLeftF(x, y);
		ani->_z = z;
		ani->_scaleX = scaleX;
		ani->_scaleY = scaleY;
		ani->_rotation = rotation;
		ani->_stepArray = stepArray;
		ani->_targetFrame = targetFrame;
		ani->_oldAni = oldAni;
		ani->_lastMovementId = lastMovementId;
		ani->_counter = counter;
		ani->_movementTime = movementTime;
		if (movement) {
			movement->_curFrame = curFrame;
			movement->_curPhase = curPhase;
			movement->_x = movementX;
			movement->_y = movementY;
			movement->_slideX = slideX;
			movement->_slideY = slideY;
			movement->_counter = movementCounter;
			movement->_currMovement = currMovement;
		}
	}
};

void moveTestObject(AniObject *ani) {
	const Common::String title = name(ani->_id);
	const bool oldAni = ani->_oldAni;
	const AniSnapshot snapshot(ani);
	for (Movement *mov : ani->_movements) {
		Statics *first = mov->_prevStatic ? mov->_prevStatic : mov->_nextStatic;
		Statics *last = mov->_nextStatic ? mov->_nextStatic : mov->_prevStatic;
		if (!first || !last)
			continue;
		const int movementId = mov->_id;
		for (int reverse = 0; reverse < 2; reverse++) {
			for (int initMirror = 0; initMirror < 2; initMirror++) {
				for (int mirror = 0; mirror < 2; mirror++) {
					for (int variant = 1; variant <= 3; variant++) {
						moveTestReset(ani, reverse ? last : first, initMirror != 0);
						moveTestRun(ani, Common::String::format("%s mov %d rev %d init %d mir %d v%d", title.c_str(), movementId, reverse, initMirror, mirror, variant), variant,
							movementId, mirror != 0, reverse != 0, -1);
					}
				}
			}
		}
		// a start frame, and the slide of three steps
		if (mov->_phases.size() > 4) {
			moveTestReset(ani, first, false);
			moveTestRun(ani, Common::String::format("%s mov %d startframe", title.c_str(), movementId), 1, movementId, false, false, 2);
			moveTestReset(ani, first, true);
			moveTestRun(ani, Common::String::format("%s mov %d startframe mir", title.c_str(), movementId), 1, movementId, true, false, 2);
		}
		for (int mirror = 0; mirror < 2; mirror++) {
			moveTestReset(ani, first, false);
			Common::String line = Common::String::format("%s mov %d slide mir %d %s ->", title.c_str(), movementId, mirror, moveTestState(ani).c_str());
			ani->startSliding(movementId, false, -1, mirror != 0, 3.5f, -1.25f);
			line += " | " + moveTestState(ani) + " |";
			for (int frames = 0; ani->currMovement() && frames < 400; frames++) {
				if (!moveTestNext(ani)) {
					ani->stopMovement(true);
					break;
				}
				line += " " + moveTestFrame(ani);
			}
			line += " | " + moveTestState(ani);
			debugC(1, kDebugInfo, "MT %s", line.c_str());
		}
		// a position written while the movement runs
		for (int oldAniFlag = 0; oldAniFlag < 2; oldAniFlag++) {
			moveTestReset(ani, first, false);
			ani->_oldAni = oldAniFlag != 0;
			ani->startMovement(movementId, 0, -1, false, false, false, -1, true);
			if (ani->currMovement())
				moveTestNext(ani);
			ani->setPositionF(57.0f, 61.0f);
			debugC(1, kDebugInfo, "MT %s mov %d setposition running oldani %d %s", title.c_str(), movementId, oldAniFlag, moveTestState(ani).c_str());
			ani->stopMovement(true);
			ani->_oldAni = oldAni;
		}
	}

	// SetStatic between statics (the first ten and the last), standing, SetPos of a standing object
	Common::Array<Statics *> statics;
	for (Statics *st : ani->_staticsList) {
		if (statics.size() < 10 || st == ani->_staticsList.back())
			statics.push_back(st);
	}
	for (Statics *from : statics) {
		for (int initMirror = 0; initMirror < 2; initMirror++) {
			moveTestReset(ani, from, initMirror != 0);
			debugC(1, kDebugInfo, "MT %s standing %d init %d %s", title.c_str(), from->_id, initMirror, moveTestState(ani).c_str());
			for (int oldAniFlag = 0; oldAniFlag < 2; oldAniFlag++) {
				moveTestReset(ani, from, initMirror != 0);
				ani->_oldAni = oldAniFlag != 0;
				ani->setPositionF(57.0f, 61.0f);
				debugC(1, kDebugInfo, "MT %s setposition standing %d init %d oldani %d %s", title.c_str(), from->_id, initMirror, oldAniFlag, moveTestState(ani).c_str());
				ani->_oldAni = oldAni;
			}
			for (Statics *to : statics) {
				for (int mirror = 0; mirror < 3; mirror++) {
					moveTestReset(ani, from, initMirror != 0);
					if (mirror == 2)
						ani->setStatic(to->_id);
					else
						ani->setStatic(to->_id, mirror != 0);
					debugC(1, kDebugInfo, "MT %s setstatic %d -> %d init %d mir %d %s", title.c_str(), from->_id, to->_id, initMirror, mirror, moveTestState(ani).c_str());
				}
			}
		}
	}

	// the cases leave the object as the last one made it: put it back
	snapshot.restore(ani);
	debugC(1, kDebugInfo, "MTRESTORE %s statics %d movement %d at %g,%g flags %02x", title.c_str(), ani->currStatics() ? ani->currStatics()->_id : 0, ani->currMovement() ? ani->currMovement()->_id : 0, ani->topLeftXF(), ani->topLeftYF(), ani->_flags);
}

void runMoveTest(const Common::String &what) {
	Scene *scene = g_ngi->_currentScene;
	if (!scene)
		return;
	if (what.hasPrefix("scale:")) {
		float scaleX = 1.0f;
		float scaleY = 1.0f;
		float rotation = 0.0f;
		if (sscanf(what.c_str() + 6, "%f,%f,%f", &scaleX, &scaleY, &rotation) == 3) {
			g_moveTestScaled = true;
			g_moveTestScaleX = scaleX;
			g_moveTestScaleY = scaleY;
			g_moveTestRotation = rotation;
		}
	}
	// movetest=1: the animations of the scene, once per id; movetest=hero: Dude only
	Common::Array<AniObject *> objects;
	if (what == "hero") {
		if (g_ngi->_aniMan)
			objects.push_back(g_ngi->_aniMan);
	} else {
		for (AniObject *ani : scene->_aniObjects) {
			bool seen = false;
			for (const AniObject *other : objects)
				seen = seen || other->_id == ani->_id;
			if (!seen && ani != g_ngi->_aniMan && ani->_id != ANI_MAN)
				objects.push_back(ani);
		}
	}
	debugC(1, kDebugInfo, "MT begin scene %d, %u animations", scene->_sceneId, objects.size());
	for (AniObject *ani : objects) {
		if (!ani->currStatics() && ani->_staticsList.empty())
			continue;
		if (what == "anchors") {
			// the anchor (someXY) and size of every statics
			for (const Statics *st : ani->_staticsList) {
				const Dims size = st->getDimensions();
				debugC(1, kDebugInfo, "MT anchors %s statics %s anchor %d,%d size %d,%d", name(ani->_id).c_str(), name(st->_id).c_str(), st->_someX, st->_someY, size.x, size.y);
			}
			continue;
		}
		moveTestObject(ani);
	}
	debugC(1, kDebugInfo, "MT done");
	g_ngi->quitGame();
}

// --start-movie=<actions> (NGI_TEST_SETUP): ';' separated, done once after the entrance queue:
//   state=Object:Value, item=ANI_INV_COIN, scroll=x,y, visit=1,2,1,3 (scenes in turn, 7 s each)
bool g_setupDone = false;
Common::Array<int> &visits() { // function-local statics: no global destructors
	static Common::Array<int> list;
	return list;
}
Common::Array<int> &visitEntrances() {
	static Common::Array<int> list;
	return list;
}
uint g_nextVisit = 0;
uint32 g_visitTimer = 0;
uint32 g_firstVisit = 7000; // visitdelay=MS: the wait before the first visit
int g_itemAt = -1; // itemat=MS:ITEM: the item is put into the inventory after MS ms
Common::String &itemAtName() { // function-local static: no global destructor
	static Common::String name;
	return name;
}
uint32 g_setupTime = 0;
// saveload=MS: MS ms after the setup the game is saved, Dude is moved away and the save is loaded
int g_saveLoadAt = -1;
uint32 g_saveLoadTime = 0;
int g_saveLoadPhase = 0;
bool g_saveLoadMutate = false; // savemutate=1: the managers are cleaned between the save and the load
bool g_saveLoadFilesToo = false; // savefiles=1: also compare the files that the loaded game writes
bool g_saveLoadMenu = false; // saveloadmenu=1: the main menu is on the stack when the save is loaded
// saveloadfile=PATH: nothing is saved, the file is loaded (a save of an older build)
Common::String &saveLoadFile() { // function-local static: no global destructor
	static Common::String path;
	return path;
}
uint32 g_saveLoadFrames = 0;
int g_visitScene = 0; // visitscene=N: the visit timer only runs while scene N is shown
struct LadderStep {
	int step;
	uint32 delay;
};
// ladder=STEP@MS: the ladder of scene 4 goes to the step MS ms after the previous action
Common::Array<LadderStep> &ladderSteps() {
	static Common::Array<LadderStep> list;
	return list;
}
uint g_nextLadderStep = 0;
Common::StringArray &watched() {
	static Common::StringArray list;
	return list;
}
bool &watchPositions() {
	static bool positions = false;
	return positions;
}

Common::Array<uint> &watchedHash() {
	static Common::Array<uint> list;
	return list;
}
int g_shootX = -1; // shootx=X: DoShootKozawka judges the shot by this x
const int kNoPlankJump = -1000;
int g_plankJump = kNoPlankJump; // plankjump=N: the hero jumps when the kozawka walks at its frame N (N < 0: on its way up)
uint32 g_ladderTimer = 0;

Common::String toGameEncoding(const Common::String &utf8) {
	return Common::U32String(utf8, Common::kUtf8).encode(Common::kWindows1251);
}

// dialog=friends,fake: two friends for CSettings::m_friends, made through GetXmlData and SetXmlData
void addFakeFriends() {
	Common::Array<Fullpipe::Friend *> &friends = Fullpipe::settingsFriends();
	if (!friends.empty())
		return;

	const char *names[] = { "Anna", "Boris" };
	for (int i = 0; i < 2; i++) {
		Fullpipe::Friend original(names[i], Common::String::format("id%d", i + 1), Common::String::format("http://example.invalid/%d.png", i + 1));
		Common::String text = "<?xml version=\"1.0\"?>";
		original.getXmlData(text);
		XmlNode *document = parseXmlDocument(text, "friend");
		Fullpipe::Friend *person = new Fullpipe::Friend();
		if (document)
			person->setXmlData((*document)["FB_FRIEND"]);
		delete document;
		warning("TESTMODE: friend %s %s %s chapter %d: xml %s", person->getName().c_str(), person->getId().c_str(), person->getUrl().c_str(),
			person->getUnlockedChapter(), person->getName() == original.getName() && person->getUrl() == original.getUrl() ? "ok" : "differs");
		if (i == 1)
			person->setUnlockedChapter(3); // chapter unlocked already: not shown
		friends.push_back(person);
	}
}

void runSetup() {
	if (!ConfMan.hasKey("start_movie") || !g_ngi->_currentScene)
		return;
	const Common::String setup = ConfMan.get("start_movie");
	Common::StringTokenizer actions(setup, ";");
	while (!actions.empty()) {
		const Common::String action = actions.nextToken();
		const int equals = action.findFirstOf('=');
		if (equals == (int)Common::String::npos)
			continue;
		const Common::String key = action.substr(0, equals);
		const Common::String value = action.substr(equals + 1);
		if (key == "state") {
			const int colon = value.findFirstOf(':');
			if (colon == (int)Common::String::npos)
				continue;
			const Common::String object = toGameEncoding(value.substr(0, colon));
			const Common::String state = toGameEncoding(value.substr(colon + 1));
			warning("TESTMODE: state %s = %s", value.substr(0, colon).c_str(), value.substr(colon + 1).c_str());
			g_ngi->setState(object, g_ngi->getStateValue(object, state.c_str()));
		} else if (key == "type") {
			// type=WORD: the characters go to CGame::OnChar like typed ones (type=cheater)
			for (uint i = 0; i < value.size(); i++)
				g_ngi->onChar(value[i]);
		} else if (key == "key") {
			// key=CODE: an Android key code is pressed and released (4 back, 68 grave = the debug scene);
			// keydown=CODE and keyup=CODE do one half (132 = F2 steps the wait mode)
			g_ngi->onKeyDown(atoi(value.c_str()));
			g_ngi->onKeyUp(atoi(value.c_str()));
		} else if (key == "keydown") {
			g_ngi->onKeyDown(atoi(value.c_str()));
		} else if (key == "keyup") {
			g_ngi->onKeyUp(atoi(value.c_str()));
		} else if (key == "shotnow") {
			testShotNow();
		} else if (key == "shotnext") {
			testShotNext();
		} else if (key == "movetest") {
			runMoveTest(value);
		} else if (key == "watchpos") {
			watchPositions() = value != "0";
		} else if (key == "watch") {
			// watch=ANI_NAME: a log line whenever its statics or movement changes
			watched().push_back(value);
			watchedHash().push_back(0);
		} else if (key == "showstate") {
			// showstate=Object: logs the number of its state
			warning("TESTMODE: state of %s is %d", value.c_str(), g_ngi->getStateId(toGameEncoding(value)));
		} else if (key == "status") {
			// status=1: the story state as the notebook and the inventory hold it
			Common::String tasks;
			for (uint i = 0; i < g_ngi->_taskManager->getNumTasks(); i++) {
				const Fullpipe::Task *task = g_ngi->_taskManager->getTask(i);
				if (task->getState() != Fullpipe::Task::kStateInactive)
					tasks += Common::String::format(" %s:%d", task->_id.c_str(), task->getState());
			}
			debugC(1, kDebugInfo, "INFO t %u STATUS chapter %d bonuses %d items %d tasks%s", g_system->getMillis(), g_ngi->_chapterManager->getActiveChapter(),
				g_ngi->_taskManager->getBonuses(), g_ngi->_inventory->getNumRealItems(), tasks.c_str());
		} else if (key == "item") {
			warning("TESTMODE: item %s", value.c_str());
			g_ngi->_inventory->addItem(value, 1);
		} else if (key == "task") {
			// task=ID: its chapter becomes the active one (a scene boot has none) and the task is activated
			Fullpipe::Task *task = g_ngi->_taskManager->findTask(value);
			warning("TESTMODE: task %s%s", value.c_str(), task ? "" : " is unknown");
			if (task) {
				g_ngi->_chapterManager->setActiveChapter(task->_enableChapter);
				g_ngi->_taskManager->activateTask(task);
			}
		} else if (key == "bonuses") {
			// bonuses=N: the hints that are left (the timer of the hints starts when they are used up)
			g_ngi->_taskManager->setBonuses(atoi(value.c_str()));
		} else if (key == "purchase") {
			// purchase=N: product N (1 ... 3) is bought, the notebook applies it at its next update
			static_cast<Fullpipe::Notebook *>(g_ngi->findScene(SC_NOTEBOOK)->_controller.get())->onPurchaseCompleted(g_ngi->settings().getAdditionalUnlockId(atoi(value.c_str())), false);
		} else if (key == "achievements") {
			// achievements=N[,all]: the first N achievements are reached, the list is pushed (,all: all)
			const int comma = value.findFirstOf(',');
			const uint count = atoi(value.c_str());
			Common::Array<Fullpipe::Achievement *> &all = g_ngi->_achievementsManager->_achievements;
			for (uint i = 0; i < count && i < all.size(); i++)
				all[i]->_state = Fullpipe::Achievement::kReached;
			warning("TESTMODE: %u achievements are reached", count);
			g_ngi->pushScene(SC_ACHIEVEMENTS);
			if (comma != (int)Common::String::npos && value.substr(comma + 1) == "all")
				static_cast<Fullpipe::AchievementsController *>(g_ngi->findScene(SC_ACHIEVEMENTS)->_controller.get())->onGuiEvent("BTN_SC_ACHIEVEMENTS_SHOW_ALL", "unpress");
		} else if (key == "achievement") {
			// achievement=N[,reached|fb]: the card of the N-th achievement is pushed, as the list does
			const int comma = value.findFirstOf(',');
			const Common::String how = comma == (int)Common::String::npos ? Common::String() : value.substr(comma + 1);
			const uint index = atoi(value.c_str());
			if (index < g_ngi->_achievementsManager->_achievements.size()) {
				Fullpipe::Achievement *achievement = g_ngi->_achievementsManager->_achievements[index];
				if (how == "reached" || how == "fb")
					achievement->_state = Fullpipe::Achievement::kReached;
				achievement->_isFB = how == "fb";
				warning("TESTMODE: achievement %u (%s) %s", index, achievement->_id.c_str(), how.empty() ? "not reached" : how.c_str());
				static_cast<Fullpipe::AchievementController *>(g_ngi->findScene(SC_ACHIEVEMENT)->_controller.get())->setAchievement(achievement);
				g_ngi->pushScene(SC_ACHIEVEMENT);
			}
		} else if (key == "dialog") {
			// dialog=review|upsell|friends|help[,confirm|fake|purchase]: pushes the dialog scene
			// (confirm: friends after an invitation, fake: two friends, purchase: the store answers)
			const int comma = value.findFirstOf(',');
			const Common::String name = comma == (int)Common::String::npos ? value : value.substr(0, comma);
			const Common::String option = comma == (int)Common::String::npos ? Common::String() : value.substr(comma + 1);
			const bool confirm = option == "confirm";
			warning("TESTMODE: dialog %s", value.c_str());
			if (name == "help") {
				// the helper button of the inventory (no data shows it): CHelp::Show for the active chapter
				g_ngi->_help->setChapter(g_ngi->_chapterManager->getActiveChapter());
				g_ngi->_help->show();
			} else if (name == "review") {
				g_ngi->pushScene(SC_REVIEW);
			} else if (name == "upsell") {
				g_ngi->pushScene(SC_UPSELL);
				if (option == "purchase") // the store answers: CUpsellController::OnMessage
					g_ngi->findScene(SC_UPSELL)->message("PURCHASE_COMPLETED", g_ngi->settings().getUnlockId(), nullptr);
			} else if (name == "friends") {
				if (option == "fake")
					addFakeFriends();
				Fullpipe::FBFriendsDlgController::_confirmUnlock = confirm;
				g_ngi->pushScene(SC_FB_FRIENDS);
			}
		} else if (key == "restart") {
			// restart=1: CMainMenu::RestartGame, the new game of the menu
			warning("TESTMODE: the game restarts");
			static_cast<Fullpipe::MainMenuController *>(g_ngi->findScene(SC_MAINMENU)->_controller.get())->restartGame();
		} else if (key == "scroll") {
			int x = 0;
			int y = 0;
			if (sscanf(value.c_str(), "%d,%d", &x, &y) == 2) {
				warning("TESTMODE: camera %d, %d", x, y);
				g_ngi->_currentScene->_x = x;
				g_ngi->_currentScene->_y = y;
				if (g_ngi->_gameVersion < 201501)
					g_ngi->_sceneRect.moveTo(x, y);
			}
		} else if (key == "ladder") {
			LadderStep ladder;
			ladder.step = atoi(value.c_str());
			const int at = value.findFirstOf('@');
			ladder.delay = at == (int)Common::String::npos ? 0 : atoi(value.substr(at + 1).c_str());
			ladderSteps().push_back(ladder);
		} else if (key == "physics") {
			runPhysicsTest(value);
		} else if (key == "plankjump") {
			g_plankJump = atoi(value.c_str());
		} else if (key == "shootx") {
			g_shootX = atoi(value.c_str());
		} else if (key == "itemat") {
			// itemat=MS:ITEM
			g_itemAt = atoi(value.c_str());
			const int colon = value.findFirstOf(':');
			if (colon != (int)Common::String::npos)
				itemAtName() = value.substr(colon + 1);
		} else if (key == "saveloadfile") {
			saveLoadFile() = value;
		} else if (key == "savemutate") {
			g_saveLoadMutate = atoi(value.c_str()) != 0;
		} else if (key == "saveloadmenu") {
			g_saveLoadMenu = atoi(value.c_str()) != 0;
		} else if (key == "savefiles") {
			g_saveLoadFilesToo = atoi(value.c_str()) != 0;
		} else if (key == "saveload") {
			g_saveLoadAt = atoi(value.c_str());
		} else if (key == "visitscene") {
			g_visitScene = atoi(value.c_str());
		} else if (key == "visitdelay") {
			g_firstVisit = atoi(value.c_str());
		} else if (key == "visit") {
			Common::StringTokenizer scenes(value, ",");
			while (!scenes.empty()) {
				// SCENE or SCENE/ENTRANCE (4/696 = SC_4 TrubaRight)
				const Common::String token = scenes.nextToken();
				const int slash = token.findFirstOf('/');
				visits().push_back(atoi(token.c_str()));
				visitEntrances().push_back(slash == (int)Common::String::npos ? 0 : atoi(token.substr(slash + 1).c_str()));
			}
			g_visitTimer = 7000;
		}
	}
}

int g_frame = 0;
int g_spot = 0;
int g_idleFrames = 0;
uint32 g_elapsed = 0;
uint g_lastHeroState = 0;
int g_lastCameraX = -99999;
uint g_lastEaterState = 0;

const Spot *findSpot(int sceneId, int spot) {
	for (const Spot &candidate : kSpots) {
		if (candidate.sceneId == sceneId && candidate.spot == spot)
			return &candidate;
	}
	return nullptr;
}

Common::String name(int id) {
	if (!g_ngi->_gameProject)
		return Common::String::format("%d", id);
	Common::String symbol = g_ngi->_gameProject->_objectIds.findName(id);
	return symbol.empty() ? Common::String::format("%d", id) : Common::String::format("%d %s", id, symbol.c_str());
}

Common::String heroState(const TestInfo &info) {
	if (!info.hero)
		return "no hero";
	Common::String state = Common::String::format("hero %d,%d z %d flags %02x%s mq %d | %s %s", info.heroPos.x, info.heroPos.y, info.heroZ, info.heroFlags,
		info.heroMirror ? " MIRROR" : "", info.heroQueue, info.heroMoving ? "movement" : "statics", info.heroAction.c_str());
	if (info.heroMoving)
		state += Common::String::format(" phase %d/%d mov xy %d,%d", info.phase, info.phases, info.movementPos.x, info.movementPos.y);
	state += Common::String::format(" size %dx%d anchor %d,%d | quad %d,%d - %d,%d", info.size.x, info.size.y, info.anchor.x, info.anchor.y,
		info.quad.left, info.quad.top, info.quad.right, info.quad.bottom);
	return state;
}

} // End of anonymous namespace

bool loadSceneXmlFile(Scene &scene, const Common::String &path) {
	Common::FSNode file(Common::Path(path, '/'));
	scene._xmlDocument.reset(loadXmlDocument(file.createReadStream(), path));
	if (!scene._xmlDocument)
		return false;
	// the test scene has no controller: the builder of CFPController stands in for it
	if (!scene._objectBuilder)
		scene.setObjectBuilder(new Fullpipe::FPObjectBuilder(&scene));
	scene.initFromDocument();
	return true;
}

bool testmode_active() {
	return g_spot || testmode_updatesPerFrame() > 1;
}

int testmode_updatesPerFrame() {
	return DebugMan.isDebugChannelEnabled(kDebugFast) ? 6 : 1;
}

void testmode_setSpot(int spot) {
	g_spot = spot;
	g_idleFrames = 0;
}

void testmode_getInfo(TestInfo &info) {
	info.frame = g_frame;
	info.step = g_elapsed;
	info.fast = testmode_updatesPerFrame() > 1;
	if (g_spot && g_ngi->_currentScene) {
		const Spot *spot = findSpot(g_ngi->_currentScene->_sceneId, g_spot);
		info.pendingSpot = spot ? spot->name : Common::String::format("no spot %d", g_spot);
	}

	Scene *scene = g_ngi->_currentScene;
	if (!scene)
		return;
	info.sceneId = scene->_sceneId;
	info.sceneName = name(scene->_sceneId);
	info.camera = Common::Point(scene->_x, scene->_y);
	info.mouse = g_ngi->_mouseScreenPos;
	info.mouseInScene = info.mouse + info.camera;

	if (g_ngi->_gameVersion >= 201501) {
		// the queues belong to the scene: the ones that run (the made ones have no name)
		for (const MessageQueue *queue : scene->_messageQueues) {
			if (queue->_state != 0)
				info.queues.push_back(name(queue->_id));
		}
		for (const MessageQueue *queue : scene->_madeQueues) {
			if (queue->_state != 0)
				info.queues.push_back(name(queue->_id));
		}
	} else {
		for (const MessageQueue *queue : *g_ngi->_globalMessageQueueList) {
			if (!queue->_isFinished)
				info.queues.push_back(name(queue->_id));
		}
	}

	AniObject *hero = g_ngi->_aniMan;
	if (!hero)
		return;
	info.hero = true;
	info.heroPos = Common::Point(hero->pivotX(), hero->pivotY());
	info.heroZ = hero->_z;
	info.heroFlags = hero->_flags;
	info.heroQueue = hero->_queue ? hero->_queue->_listId : hero->_messageQueueId;
	info.heroMirror = (hero->_flags & 8) != 0;
	if (hero->currMovement()) {
		const Movement *movement = hero->currMovement();
		info.heroMoving = true;
		info.heroAction = name(movement->_id);
		info.phase = movement->_curFrame;
		info.phases = movement->_phases.size();
		info.loopDelay = movement->_loopDelay;
		info.movementPos = Common::Point(movement->_x, movement->_y);
		if (movement->_curPhase) {
			const Dims size = movement->_curPhase->getDimensions();
			info.size = Common::Point(size.x, size.y);
			info.anchor = Common::Point(movement->_curPhase->_someX, movement->_curPhase->_someY);
		}
	} else if (hero->currStatics()) {
		info.heroAction = name(hero->currStatics()->_id);
		const Dims size = hero->currStatics()->getDimensions();
		info.size = Common::Point(size.x, size.y);
		info.anchor = Common::Point(hero->currStatics()->_someX, hero->currStatics()->_someY);
	}
	info.quad = hero->getBounds();
}

// saveload=MS: the hero and the pictures have to come back, the animations are only logged
// (a plain ANI is written by its top left and read as a pivot: F2BC4, F2CC8)
Common::String saveLoadState(const char *what) {
	const Scene *scene = g_ngi->_currentScene;
	Common::String hero = "no hero";

	if (g_ngi->_aniMan) {
		const AniObject *ani = g_ngi->_aniMan;
		hero = Common::String::format("%d,%d z %g visible %d statics %d", ani->getCenter().x, ani->getCenter().y, ani->_z, (ani->_flags & 4) != 0,
			ani->currStatics() ? ani->currStatics()->_id : -1);
	}
	uint32 hash = 0;
	uint count = 0;
	for (const AniObject *ani : scene->_aniObjects) {
		if (ani->currMovement())
			continue;
		const Common::String line = Common::String::format("%d/%d %d,%d %02x %d", ani->_id, ani->_copyId, ani->pivotX(), ani->pivotY(),
			ani->_flags, ani->currStatics() ? ani->currStatics()->_id : -1);
		debugC(1, kDebugInfo, "SAVELOADOBJ %s ANI %s", what, line.c_str());
	}
	for (const PictureObject *picture : scene->_pictureObjects) {
		const Common::String line = Common::String::format("%d/%d %d,%d %02x", picture->_id, picture->_copyId, picture->pivotX(), picture->pivotY(),
			picture->_flags);
		debugC(1, kDebugInfo, "SAVELOADOBJ %s PIC %s", what, line.c_str());
		hash = hash * 31 + Common::hashit(line.c_str());
		count++;
	}
	return Common::String::format("scene %d hero %s objects %u hash %08x", scene ? scene->_sceneId : 0, hero.c_str(), count, hash);
}

// the files of the save: the loaded game has to write the same text again
Common::HashMap<Common::String, Common::String> &saveLoadFiles() {
	static Common::HashMap<Common::String, Common::String> files;
	return files;
}

void splitLines(const Common::String &text, Common::StringArray &lines) {
	uint start = 0;

	for (uint i = 0; i <= text.size(); i++) {
		if (i == text.size() || text[i] == '\n') {
			lines.push_back(text.substr(start, i - start));
			start = i + 1;
		}
	}
}

// the timers that run on between the two saves and the animations that move
Common::String saveLoadNormalise(const Common::String &line) {
	static const char *const kTimes[] = {"activityDelay=\"", "presentDelay=\"", "time_code=\"", "waitTime=\"", "timeStart=\""};
	Common::String result = line;

	// Dude stays in the compare (his place, static and mirror come back with the load)
	if (result.contains("<ANI ") || ((result.contains("<ADDANI ") || result.contains("<ROAMING_PARAMS ")) && !result.contains("ANI_MAN\"") && !result.contains("id=\"322\"")))
		return Common::String();
	for (const char *time : kTimes) {
		const int pos = result.find(time);
		if (pos != (int)Common::String::npos) {
			const uint start = pos + strlen(time);
			const uint end = result.find('"', start);
			result = result.substr(0, start) + (end == (uint)Common::String::npos ? Common::String() : result.substr(end));
		}
	}
	return result;
}

void saveLoadCompareFiles() {
	SaveFiles &files = g_ngi->saveFiles();
	uint same = 0;
	uint differs = 0;

	// the same save path as the first save, into another slot
	if (g_ngi->saveGameState(8, "saveload2", false).getCode() != Common::kNoError)
		warning("TESTMODE: the second save failed");
	Common::Array<Common::String> paths;
	for (Common::HashMap<Common::String, Common::String>::const_iterator file = saveLoadFiles().begin(); file != saveLoadFiles().end(); ++file)
		paths.push_back(file->_key);
	Common::sort(paths.begin(), paths.end());
	for (const Common::String &path : paths) {
		Common::String after;
		const Common::String &before = saveLoadFiles()[path];

		if (!files.read(path, after)) {
			debugC(1, kDebugInfo, "SAVELOAD file %s missing after the load", path.c_str());
			differs++;
		} else if (after == before) {
			same++;
		} else {
			// every line that differs (at most 12 per file)
			Common::StringArray linesBefore;
			Common::StringArray linesAfter;
			splitLines(before, linesBefore);
			splitLines(after, linesAfter);
			for (uint i = 0; i < linesBefore.size(); i++)
				linesBefore[i] = saveLoadNormalise(linesBefore[i]);
			for (uint i = 0; i < linesAfter.size(); i++)
				linesAfter[i] = saveLoadNormalise(linesAfter[i]);
			if (path.hasSuffix("game.sav")) {
				// the load list is longer after a load (the save trims it): only the scene to enter counts
				const Common::String lastBefore = linesBefore.size() > 1 ? linesBefore[linesBefore.size() - 2] : Common::String();
				const Common::String lastAfter = linesAfter.size() > 1 ? linesAfter[linesAfter.size() - 2] : Common::String();
				linesBefore.clear();
				linesAfter.clear();
				linesBefore.push_back(lastBefore);
				linesAfter.push_back(lastAfter);
			}
			uint shown = 0;
			bool equal = linesBefore.size() == linesAfter.size();
			for (uint i = 0; equal && i < linesBefore.size(); i++)
				equal = linesBefore[i] == linesAfter[i];
			if (equal) {
				same++;
				continue;
			}
			if (linesBefore.size() != linesAfter.size())
				debugC(1, kDebugInfo, "SAVELOAD file %s differs: %u lines saved, %u lines loaded, last loaded lines [%s] [%s]", path.c_str(), (uint)linesBefore.size(),
					(uint)linesAfter.size(), linesAfter.size() > 2 ? linesAfter[linesAfter.size() - 3].c_str() : "", linesAfter.size() > 1 ? linesAfter[linesAfter.size() - 2].c_str() : "");
			for (uint i = 0; i < linesBefore.size() && i < linesAfter.size() && shown < 12; i++) {
				if (linesBefore[i] != linesAfter[i]) {
					debugC(1, kDebugInfo, "SAVELOAD file %s line %u: saved [%s] loaded [%s]", path.c_str(), i, linesBefore[i].substr(0, 240).c_str(),
						linesAfter[i].substr(0, 240).c_str());
					shown++;
				}
			}
			differs++;
		}
	}
	debugC(1, kDebugInfo, "SAVELOAD files same %u differs %u", same, differs);
}

Common::String &saveLoadSaved() {
	static Common::String state;
	return state;
}

void updateSaveLoad(uint32 elapsed) {
	if (!g_setupDone || g_saveLoadAt < 0 || !g_ngi->_currentScene)
		return;

	switch (g_saveLoadPhase) {
	case 0:
		g_saveLoadTime += elapsed;
		// the hero has to stand: a moving one is saved at the place he came from
		if (g_saveLoadTime < static_cast<uint32>(g_saveLoadAt) || (g_ngi->_aniMan && g_ngi->_aniMan->currMovement()))
			return;
		saveLoadSaved() = saveLoadState("saved");
		debugC(1, kDebugInfo, "INFO t %u SAVELOAD saved %s", g_system->getMillis(), saveLoadSaved().c_str());
		if (saveLoadFile().empty() && g_ngi->saveGameState(9, "saveload", false).getCode() != Common::kNoError)
			warning("TESTMODE: the save failed");
		saveLoadFiles().clear();
		{
			const Common::Array<Common::String> paths = g_ngi->saveFiles().listAll();
			for (const Common::String &path : paths) {
				Common::String text;
				g_ngi->saveFiles().read(path, text);
				saveLoadFiles().setVal(path, text);
			}
		}
		g_saveLoadPhase = 1;
		g_saveLoadFrames = 0;
		break;
	case 1:
		// the shot of the saved scene comes first, then the hero goes away
		if (++g_saveLoadFrames == 60 && g_ngi->_aniMan)
			g_ngi->_aniMan->setPos(150, 150);
		// savemutate=1: the managers go back to the start, the load must bring everything back
		if (g_saveLoadFrames == 60 && g_saveLoadMutate) {
			g_ngi->_stateManager->cleanXml();
			g_ngi->_exitManager->cleanXml();
			g_ngi->_taskManager->cleanXml();
			g_ngi->_tutorialManager->cleanXml();
			g_ngi->_achievementsManager->cleanXml();
			g_ngi->_chapterManager->cleanXml();
			g_ngi->_catalogManager->cleanXml();
			g_ngi->_map->cleanXml();
			g_ngi->_hintManager->cleanXml();
			g_ngi->_inventory->cleanXml();
			g_ngi->_taskManager->setBonuses(0);
			Common::String tasks;
			g_ngi->_taskManager->getXmlData(tasks);
			debugC(1, kDebugInfo, "SAVELOAD mutated: chapter %d bonuses %d, task file %u bytes, last task %s", g_ngi->_chapterManager->getActiveChapter(),
				g_ngi->_taskManager->getBonuses(), (uint)tasks.size(), g_ngi->_taskManager->getLastActiveTask().c_str());
		}
		if (g_saveLoadFrames < 70)
			return;
		warning("TESTMODE: load the save");
		{
			// the Event Recorder only serves the saves that existed at the recording
			const Common::FSNode file = saveLoadFile().empty() ? Common::FSNode(ConfMan.getPath("savepath")).getChild(g_ngi->getSaveStateName(9)) :
				Common::FSNode(Common::Path(saveLoadFile()));
			Common::ScopedPtr<Common::SeekableReadStream> stream(Common::wrapCompressedReadStream(file.createReadStream()));

			g_ngi->deleteModalObject();
			// the stack of a load from the game menu (CSettings::Load removes the first scene of it)
			if (g_saveLoadMenu)
				g_ngi->pushScene(SC_MAINMENU);
			if (!stream)
				warning("TESTMODE: cannot read %s", file.getPath().toString().c_str());
			else if (!g_ngi->_gameLoader->readSavegame(*stream))
				warning("TESTMODE: the load failed");
		}
		g_saveLoadPhase = 2;
		g_saveLoadFrames = 0;
		break;
	case 2:
		// the scene is entered again and the entrance queue is over
		if (g_ngi->_gameLoader->_preloadSceneId || ++g_saveLoadFrames < 120)
			return;
		{
			const Common::String state = saveLoadState("loaded");
			debugC(1, kDebugInfo, "INFO t %u SAVELOAD loaded %s", g_system->getMillis(), state.c_str());
			debugC(1, kDebugInfo, "INFO t %u SAVELOAD %s", g_system->getMillis(), state == saveLoadSaved() ? "same" : "differs");
			if (g_saveLoadFilesToo)
				saveLoadCompareFiles();
		}
		g_saveLoadPhase = 3;
		break;
	default:
		break;
	}
}

void testmode_update(uint32 elapsed) {
	g_frame++;
	g_elapsed = elapsed;

	// --start-movie=dumpload=DIR: before anything else runs in the first update
	if (g_frame == 1 && ConfMan.hasKey("start_movie")) {
		Common::StringTokenizer actions(ConfMan.get("start_movie"), ";");
		while (!actions.empty()) {
			const Common::String action = actions.nextToken();
			if (action.hasPrefix("dumpload=")) {
				runLoadDump(action.substr(9));
				return;
			}
			if (action.hasPrefix("dumpclean=")) {
				runLoadDump(action.substr(10), true);
				return;
			}
			if (action.hasPrefix("dumpentry=")) {
				runEntryDump(action.substr(10));
				return;
			}
			if (action.hasPrefix("dumprevisit=")) {
				startRevisitDump(action.substr(12));
				break;
			}
			if (action.hasPrefix("xmlcheck=")) {
				runXmlCheck(action.substr(9));
				return;
			}
		}
	}

	updateRevisitDump(g_frame);

	AniObject *hero = g_ngi->_aniMan;

	// --debugflags=info: a log line whenever Dude's movement or phase changes
	if (DebugMan.isDebugChannelEnabled(kDebugInfo) && g_ngi->_currentScene) {
		TestInfo info;
		testmode_getInfo(info);
		const Common::String state = heroState(info);
		const uint stateHash = Common::hashit(state.c_str());
		if (info.camera.x != g_lastCameraX) {
			g_lastCameraX = info.camera.x;
			debugC(1, kDebugInfo, "INFO f %d t %u CAMERA %d,%d", g_frame, g_system->getMillis(), info.camera.x, info.camera.y);
		}
		if (stateHash != g_lastHeroState) {
			g_lastHeroState = stateHash;
			debugC(1, kDebugInfo, "INFO f %d t %u scene %d %s", g_frame, g_system->getMillis(), info.sceneId, state.c_str());
		}

		// follow the statics of Egggulper: after each egg it must be MID1, MID2, FAT
		uint32 eaterId = 0;
		if (g_ngi->_gameProject && g_ngi->_gameProject->_objectIds.findId("ANI_EGGEATER", eaterId)) {
			const AniObject *eater = g_ngi->_currentScene->findAniObjectById(eaterId, 0);
			if (eater) {
				const Common::String eaterState = eater->currMovement() ? Common::String::format("movement %d %s", eater->currMovement()->_id, name(eater->currMovement()->_id).c_str()) :
					eater->currStatics() ? Common::String::format("statics %d %s", eater->currStatics()->_id, name(eater->currStatics()->_id).c_str()) : Common::String("none");
				const Common::String line = Common::String::format("%s flags %02x z %g center %d,%d", eaterState.c_str(), eater->_flags, eater->_z, eater->getCenter().x, eater->getCenter().y);
				const uint eaterHash = Common::hashit(Common::String::format("%s %02x %g", eaterState.c_str(), eater->_flags, eater->_z).c_str());
				if (eaterHash != g_lastEaterState) {
					g_lastEaterState = eaterHash;
					debugC(1, kDebugInfo, "INFO f %d t %u EGGEATER %s", g_frame, g_system->getMillis(), line.c_str());
				}
			}
		}
	}

	for (uint i = 0; i < watched().size() && g_ngi->_currentScene && g_ngi->_gameProject; i++) {
		uint32 id = 0;
		if (!g_ngi->_gameProject->_objectIds.findId(watched()[i], id))
			continue;
		const AniObject *ani = g_ngi->_currentScene->findAniObjectById(id, 0);
		if (!ani)
			continue;
		const Common::String line = ani->currMovement() ? Common::String::format("movement %s", name(ani->currMovement()->_id).c_str()) :
			ani->currStatics() ? Common::String::format("statics %s", name(ani->currStatics()->_id).c_str()) : Common::String("none");
		const Common::Point topLeft(static_cast<int>(ani->getPositionF().x), static_cast<int>(ani->getPositionF().y));
		const int frame = ani->currMovement() ? ani->currMovement()->_curFrame : -1;
		const Common::String state = Common::String::format("%s flags %02x z %g at %d,%d topleft %d,%d frame %d", line.c_str(), ani->_flags, ani->_z, ani->pivotX(), ani->pivotY(),
			topLeft.x, topLeft.y, frame);
		// watchpos=1: also a line for every frame and position change
		const uint hash = watchPositions() ? Common::hashit(state.c_str()) : Common::hashit(Common::String::format("%s %02x", line.c_str(), ani->_flags).c_str());
		if (hash != watchedHash()[i]) {
			watchedHash()[i] = hash;
			debugC(1, kDebugInfo, "INFO t %u WATCH %s %s", g_system->getMillis(), watched()[i].c_str(), state.c_str());
		}
	}

	updateSaveLoad(elapsed);

	if (g_setupDone && g_itemAt >= 0) {
		g_setupTime += elapsed;
		if (g_setupTime >= (uint32)g_itemAt) {
			warning("TESTMODE: item %s", itemAtName().c_str());
			g_ngi->_inventory->addItem(itemAtName(), 1);
			g_itemAt = -1;
		}
	}

	if (g_setupDone && g_nextVisit < visits().size() && (!g_visitScene || (g_ngi->_currentScene && g_ngi->_currentScene->_sceneId == g_ngi->convertScene(g_visitScene)))) {
		g_visitTimer += elapsed;
		if (g_visitTimer >= (g_nextVisit == 0 ? g_firstVisit : 7000)) {
			g_visitTimer = 0;
			const int entranceId = visitEntrances()[g_nextVisit];
			const int sceneId = g_ngi->convertScene(visits()[g_nextVisit++]);
			warning("TESTMODE: visit scene %d entrance %d", sceneId, entranceId);
			// with an entrance it is the SETSCENE command of the game (scene change at the end of the frame)
			if (entranceId)
				g_ngi->_gameLoader->preloadScene(sceneId, entranceId);
			else
				g_ngi->_gameLoader->setScene(sceneId, 0);
			return;
		}
	}

	if (g_setupDone && g_nextLadderStep < ladderSteps().size() && g_ngi->_currentScene && g_ngi->_currentScene->_sceneId == SC_4) {
		Fullpipe::Sc04Controller &controller = static_cast<Fullpipe::Sc04Controller &>(Fullpipe::sceneController(*g_ngi->_currentScene));
		// the delay runs while the hero stands on the ladder without a queue
		if (controller.testLadderReady()) {
			g_ladderTimer += elapsed;
			if (g_ladderTimer >= ladderSteps()[g_nextLadderStep].delay) {
				g_ladderTimer = 0;
				const int step = ladderSteps()[g_nextLadderStep++].step;
				warning("TESTMODE: ladder step %d", step);
				controller.testLadderStep(step);
			}
		}
	}

	if (g_setupDone && g_plankJump != kNoPlankJump && g_ngi->_currentScene && g_ngi->_currentScene->_sceneId == SC_4) {
		Fullpipe::Sc04Controller &controller = static_cast<Fullpipe::Sc04Controller &>(Fullpipe::sceneController(*g_ngi->_currentScene));
		controller._testShootX = g_shootX;
		if (controller.testPlankJump(g_plankJump))
			warning("TESTMODE: plank jump");
	}

	if ((g_setupDone && !g_spot) || !hero || !g_ngi->_currentScene)
		return;

	// Dude has to stand after the entrance queue
	g_idleFrames = hero->currMovement() || hero->_messageQueueId || hero->_queue ? 0 : g_idleFrames + 1;
	if (g_idleFrames < 10)
		return;

	if (!g_setupDone) {
		g_setupDone = true;
		runSetup();
		// an earlier scene leaves Dude in the shared animation handler, a direct boot has to do it
		if (g_ngi->_gameVersion >= 201501 && g_ngi->_aniHandler)
			g_ngi->_aniHandler->attachObject(hero->_id);
	}
	if (!g_spot)
		return;

	const Spot *spot = findSpot(g_ngi->_currentScene->_sceneId, g_spot);
	if (!spot) {
		warning("TESTMODE: no spot %d in scene %d", g_spot, g_ngi->_currentScene->_sceneId);
	} else {
		warning("TESTMODE: Dude goes to %s (%d, %d)", spot->name, spot->x, spot->y);
		Scene &scene = *g_ngi->_currentScene;
		// the motion controller must know where Dude is
		if (!scene._motionController || !scene._motionController->setPosImmediate(hero, spot->x, spot->y))
			hero->setPos(spot->x, spot->y);
		const int margin = scene._dims.x > g_ngi->gameWidth() ? g_ngi->_wideOfs : 0;
		scene._x = CLIP(spot->cameraX, margin, MAX(margin, scene._dims.x - g_ngi->gameWidth() - margin));
		scene._y = 0;
		if (g_ngi->_gameVersion < 201501)
			g_ngi->_sceneRect.moveTo(scene._x, scene._y);
		// a test run does not wait for the demo scroll of scene 4
		if (spot->sceneId == SC_4)
			g_ngi->setState(SC4_DEMO_SCROLL_STATE, g_ngi->getStateValue(SC4_DEMO_SCROLL_STATE, SC4_DEMO_SCROLL_DONE));
		if (spot->item) {
			if (g_ngi->usesXMLProject()) {
				g_ngi->_inventory->addItem(g_ngi->_gameProject->_objectIds.findName(spot->item), 1);
			} else {
				Inventory2 *inventory = getGameLoaderInventory();
				inventory->addItem(spot->item, 1);
				inventory->recalcItemPos();
			}
		}
	}
	g_spot = 0;
}

} // End of namespace NGI
