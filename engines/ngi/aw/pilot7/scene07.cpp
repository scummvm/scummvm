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

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/behavior.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"

namespace NGI {

namespace Pilot7 {

namespace {

enum {
	ANI_S07_1059 = 1059,	// the thrower of the second player
	ANI_S07_1029 = 1029,	// the thrower
	ANI_S07_1043 = 1043,	// Kol
	ANI_S07_1046 = 1046,	// the weight

	ST_S07_1032 = 1032,
	ST_S07_1045 = 1045,
	ST_S07_1048 = 1048,

	MV_S07_1047 = 1047,
	MV_S07_1049 = 1049,
	MV_S07_1052 = 1052,

	QU_S07_1203 = 1203,
	QU_S07_1206 = 1206,
	QU_S07_3307 = 3307,
	QU_S07_3408 = 3408,
	QU_S07_1204 = 1204,
	QU_S07_1197 = 1197,

	MSG_SC07_1198 = 1198,
	MSG_SC07_1202 = 1202,
	MSG_SC07_1205 = 1205,
	MSG_SC07_1207 = 1207,
	MSG_SC07_3306 = 3306,
	MSG_SC07_3316 = 3316,
	MSG_SC07_3385 = 3385,
	MSG_SC07_3683 = 3683,

	SND_S07_2929 = 2929,
	SND_S07_2933 = 2933,
	SND_S07_2932 = 2932
};

const double kTwoPi = 6.28318;

// a point of a path of the weight
struct PathPoint {
	int _x;
	int _y;
	int _z;
};

// Path (12 bytes): the points of one flight and the score it gives
struct Path {
	int _count = 0;
	int _nScore = 0;
	Common::Array<PathPoint> _points;
};

// a weight on its way (24 bytes)
struct Walker {
	AniObject *_ani = nullptr;
	int _done = 0;
	int _pathIdx = 0;
	int _step = 0;
	int _score = 0;
	int _queueId = 0;
};

// the weight path object at 4782A0: the paths at +8, the walkers at +28
struct PathSet {
	Common::Array<Path> _paths;
	Common::Array<Walker> _walkers;
};

PathSet *s_pathSet = nullptr;	// 4782A0

AniObject *s_ani1059;			// 4782D0
AniObject *s_ani1029;			// 4782D4
AniObject *s_ani1043;			// 4782D8
AniObject *s_ani1046;			// 4782DC
int scene07_nSpinPhases;		// 4782E0
int s_nSpinCycles;				// 4782E4
int s_nSpinCenterX;				// 4782E8
int s_nSpinCenterY;				// 4782EC
double s_fMinLength;			// 4782F0
double s_fMaxLength;			// 4782F8
int s_nScrollParamX1;			// 478300
int s_nScrollParamX2;			// 478304
int s_nScrollDelta;				// 478308
int s_nFallDx;					// 47830C
int s_nFallDy;					// 478310
int s_nBestCycle;				// 478314
int s_nKarbScore;				// 478318
int scene07_nKarbWeightQueue;	// 47831C
int s_bMakeEasyThrow;			// 478320
int s_nKolHitPath;				// 478324
int s_nKolHitX;					// 478328
int s_nWeightSpeed;				// 47832C
double scene07_spinAngle;		// 478330
double s_curLength;				// 478338
int s_pathIndex;				// 478340
int s_karbWeightX[4];			// 478344, 8 bytes apart with s_karbWeightY
int s_karbWeightY[4];			// 478348
int s_karbWeightZ[4];			// 478364
int s_buttonHeld;				// 478374

MessageQueue *copyQueue(int id) {
	return new MessageQueue(g_ngi->_currentScene->findMessageQueue(id), 0, 0);
}

int readSetting(GameVar *var, const char *name) {
	return GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", name), "value");
}

double readSettingFloat(GameVar *var, const char *name) {
	return GameVar_getAttrAsFloat(GameVar_getChildByAttrString(var, "name", name), "value");
}

int pathCount(const PathSet *set, int index) {
	// guard: the original reads the path without a test
	if (index < 0 || index >= (int)set->_paths.size())
		return 0;

	return set->_paths[index]._count;
}

} // End of anonymous namespace

// PathSet_buildPathPoints (4042D0)
static bool PathSet_buildPathPoints(Path &path, GameVar *node, int step) {
	path._points.clear();
	path._count = 0;
	path._nScore = GameVar_getAttrAsInt(node, "nScore");

	// guard: the original reads the children of the node without a test
	if (!node)
		return true;

	// the original keeps 300 points of 12 bytes and does not test the count
	path._points.resize(300);

	double carry = 0.0;
	bool first = false;
	int prevX = 0;
	int prevY = 0;
	int prevZ = 0;

	for (GameVar *child = node->_subVars; child; child = child->_nextVarObj) {
		if (child->_varName.compareToIgnoreCase("PATHNODE"))
			continue;

		if (!first) {
			prevX = GameVar_getAttrAsInt(child, "x");
			prevY = GameVar_getAttrAsInt(child, "y");
			prevZ = GameVar_getAttrAsInt(child, "z");
			first = true;
			continue;
		}

		const int x = GameVar_getAttrAsInt(child, "x");
		const int y = GameVar_getAttrAsInt(child, "y");
		const int z = GameVar_getAttrAsInt(child, "z");
		const int dx = x - prevX;
		const double length = sqrt((double)((y - prevY) * (y - prevY) + dx * dx));
		double pos = carry;

		while (pos < length) {
			// guard: no write behind the 300 points
			if (path._count < 300) {
				PathPoint &point = path._points[path._count];

				point._x = prevX + (int)(int64)((double)dx * pos / length);
				const int64 dy = (int64)((double)(y - prevY) * pos / length);

				point._y = prevY + (int)dy;
				point._z = prevZ;
			}

			pos = pos + (double)step;
			path._count++;
		}

		prevX = x;
		prevY = y;
		prevZ = z;
		carry = pos - length;
	}

	return true;
}

// PathSet_addPath (4044C0)
static bool PathSet_addPath(PathSet *set, GameVar *node, int step) {
	Path path;

	if (!PathSet_buildPathPoints(path, node, step))
		return false;

	set->_paths.push_back(path);
	return true;
}

// PathSet_setPath (404670)
static bool PathSet_setPath(PathSet *set, int index, GameVar *node, int step) {
	if (index <= (int)set->_paths.size() - 1)
		return PathSet_buildPathPoints(set->_paths[index], node, step);

	return PathSet_addPath(set, node, step);
}

// PathSet_addWalker (4046B0)
static bool PathSet_addWalker(PathSet *set, AniObject *ani, int pathIdx, int score, int queueId) {
	Walker walker;

	walker._ani = ani;
	walker._done = 0;
	walker._pathIdx = pathIdx;
	walker._step = 0;
	walker._score = score;
	walker._queueId = queueId;

	if (pathCount(set, pathIdx) > 0) {
		const PathPoint &point = set->_paths[pathIdx]._points[0];

		ani->setPos(point._x, point._y);
		ani->_z = point._z;
	}

	for (uint i = 0; i < set->_walkers.size(); i++) {
		if (set->_walkers[i]._done) {
			set->_walkers[i] = walker;
			return true;
		}
	}

	set->_walkers.push_back(walker);
	return true;
}

// PathSet_stepWalkers (4048C0)
static void PathSet_stepWalkers(PathSet *set) {
	for (uint i = 0; i < set->_walkers.size(); i++) {
		Walker &walker = set->_walkers[i];

		if (walker._done)
			continue;

		if (walker._step >= pathCount(set, walker._pathIdx) - 1) {
			walker._done = 1;

			if (walker._queueId)
				runQueue(walker._queueId, 0);

			profile_addScore(g_profile, walker._score, walker._pathIdx < (int)set->_paths.size() ? set->_paths[walker._pathIdx]._nScore : 0);
		} else {
			walker._step++;

			const PathPoint &point = set->_paths[walker._pathIdx]._points[walker._step];

			walker._ani->setPos(point._x, point._y);
			walker._ani->_z = point._z;
		}
	}
}

// PathSet_clearWalkers (4049A0)
static void PathSet_clearWalkers(PathSet *set) {
	set->_walkers.clear();
}

// scene07_runKarbWeightQueue (411E80)
static void scene07_runKarbWeightQueue() {
	runQueue(scene07_nKarbWeightQueue, 0);
}

// scene07_spawnKarbWeights (411E90)
static void scene07_spawnKarbWeights() {
	Scene *scene = g_ngi->_currentScene;
	int index = 1;

	for (int i = 0; i < 4; i++, index += 4) {
		AniObject *ani = new AniObject(scene->findAniObjectById(ANI_S07_1046, -1));

		scene->addStaticAni(ani, true);

		MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());

		Command *show = new Command(ani->_id, kCmdShow, MV_S07_1052, 0, 0, 0, 1, 0, 0, 0);

		show->_x = s_karbWeightX[i];
		show->_y = s_karbWeightY[i];
		show->_z = s_karbWeightZ[i];
		show->_param = ani->_copyId;
		show->_excFlags |= 2;
		mq->addCommandToEnd(show);

		Command *setQueue = new Command(ani->_id, kCmdSetAniQueue, index, 0, 0, 0, 1, 0, 0, 0);

		setQueue->_excFlags |= 2;
		setQueue->_param = ani->_copyId;
		mq->addCommandToEnd(setQueue);

		Command *start = new Command(ani->_id, kCmdStartMovement, MV_S07_1052, 0, 0, 0, 1, 0, 0, 0);

		start->_param = ani->_copyId;
		start->_excFlags |= 2;
		mq->addCommandToEnd(start);

		Command *msg = new Command(0, kCmdMessage, MSG_SC07_3385, 0, 0, 0, 1, 0, 0, 0);

		msg->_excFlags |= 3;
		mq->addCommandToEnd(msg);

		mq->run(ani);
	}
}

// scene07_hideWeightCopies (412130)
static void scene07_hideWeightCopies() {
	Scene *scene = g_ngi->_currentScene;

	for (uint i = 0; i < scene->_aniObjects.size(); i++) {
		if (scene->_aniObjects[i]->_id == ANI_S07_1046)
			scene->_aniObjects[i]->_flags = 0;
	}
}

static void resetScreenRect() {
	g_ngi->_sceneRect.top = 0;
	g_ngi->_sceneRect.left = 0;
	g_ngi->_sceneRect.right = 800;
	g_ngi->_sceneRect.bottom = 600;
}

// scene07_endTurn (412160)
static void scene07_endTurn() {
	s_ani1059->hide();
	s_ani1046->hide();
	scene07_hideWeightCopies();
	resetScreenRect();

	Command *cmd = new Command(g_ngi->_currentScene->findMessageQueue(QU_S07_1203)->getCommandByIndex(0));

	cmd->handleMessage();
	game_setState(2, 0);
}

// scene07_startSpin (412230)
static void scene07_startSpin() {
	game_setState(1, 1);
	runQueue(0x4B3, 0);
}

// an animation of the crowd: the statics, the movement and the sound
static void crowdReacts(int aniId, int copyId, int staticsId, int movementId) {
	AniObject *ani = g_ngi->_currentScene->findAniObjectById(aniId, copyId);

	// guard: the original calls the animation without a test
	if (!ani)
		return;

	ani->setStatic(staticsId);
	ani->startMovement(movementId, 0, -1);
}

// scene07_throw (412250)
static void scene07_throw() {
	Movement *mov = s_ani1029->currMovement();

	if (!mov)
		return;

	// guard: the original divides by the setting
	if (scene07_nSpinPhases == 0)
		return;

	int cycle = mov->_curFrame / scene07_nSpinPhases;

	if (cycle > s_nBestCycle)
		cycle = 2 * s_nBestCycle - cycle;

	s_ani1029->setStatic(ST_S07_1032);
	game_setState(1, 4);

	int queueId;

	if (scene07_spinAngle < kTwoPi / 8)
		queueId = 1208;
	else if (scene07_spinAngle >= kTwoPi * 3 / 8) {
		if (scene07_spinAngle < kTwoPi * 5 / 8)
			queueId = 1210;
		else if (scene07_spinAngle < kTwoPi * 7 / 8)
			queueId = 1211;
		else
			queueId = 1208;
	} else {
		queueId = 1209;
	}

	runQueueByIdWithAni(s_ani1029, queueId, 0);

	s_ani1046->setCurStatics(s_ani1046->getStatic(ST_S07_1048));
	s_ani1046->setCurMovement(nullptr);
	s_ani1046->_flags |= 4;

	const double turns = (double)scene07_nSpinPhases * scene07_spinAngle * (1.0 / kTwoPi);
	int phase = (int)(turns + (turns < 0.0 ? -0.5 : 0.5));

	if (phase < 0)
		phase = 0;

	if (phase > scene07_nSpinPhases - 1)
		phase = scene07_nSpinPhases - 1;

	int pathIdx = s_nBestCycle + phase * (s_nBestCycle + 1) - cycle;

	if (s_bMakeEasyThrow && (pathIdx == 48 || pathIdx == 56))
		pathIdx = 52;

	PathSet_addWalker(s_pathSet, s_ani1046, pathIdx, 0, QU_S07_1204);
	s_pathIndex = pathIdx;
	s_ani1046->startMovement(MV_S07_1047, 0, -1);
	g_ngi->_scrollSpeed = s_nScrollDelta;

	g_ngi->stopAllSoundInstances(0xB74);
	g_ngi->playSound(SND_S07_2933, 0);
	g_ngi->playSound(SND_S07_2929, 0);
	profile_useAmmo(g_profile, 0, 1);

	switch (pathIdx / 4) {
	case 0:
		crowdReacts(3719, 0, 3729, 3734);
		g_ngi->playSound(3739, 0);
		break;
	case 1:
		crowdReacts(3718, 0, 3727, 3733);
		crowdReacts(3717, 0, 3725, 3732);
		g_ngi->playSound(3738, 0);
		g_ngi->playSound(3737, 0);
		break;
	case 2:
		crowdReacts(3716, 0, 3723, 3731);
		crowdReacts(3715, 0, 3721, 3730);
		g_ngi->playSound(3736, 0);
		g_ngi->playSound(3735, 0);
		break;
	case 3:
		crowdReacts(3715, 0, 3721, 3730);
		g_ngi->playSound(3735, 0);
		break;
	case 11:
		crowdReacts(3719, 1, 3729, 3734);
		crowdReacts(3717, 1, 3725, 3732);
		g_ngi->playSound(3737, 0);
		g_ngi->playSound(3739, 0);
		break;
	default:
		break;
	}
}

// scene07_grabAngle (412660)
static void scene07_grabAngle() {
	Movement *mov = s_ani1029->currMovement();

	if (!mov)
		return;

	// guard: the original divides by the setting
	if (scene07_nSpinPhases == 0)
		return;

	const int frame = mov->_curFrame;

	s_curLength = s_fMinLength;
	scene07_spinAngle = (double)(frame % scene07_nSpinPhases) * kTwoPi / (double)scene07_nSpinPhases;
}

// scene07_kolHit (4126C0)
static void scene07_kolHit() {
	s_ani1043->setStatic(ST_S07_1045);
	runQueueByIdWithAni(s_ani1043, 0xCEB, 1);
}

// scene07_updateWeight (4126F0)
static void scene07_updateWeight() {
	const int x = s_ani1046->pivotX();

	if (!s_ani1046->currMovement())
		s_ani1046->startMovement(MV_S07_1047, 0, -1);

	if (x > g_ngi->_sceneRect.right - s_nScrollParamX1)
		g_ngi->_currentScene->_x = x + s_nScrollParamX2 - g_ngi->_sceneRect.right;

	PathSet_stepWalkers(s_pathSet);

	if (s_pathIndex == s_nKolHitPath && s_ani1046->pivotX() > s_nKolHitX && x <= s_nKolHitX)
		scene07_kolHit();
}

// scene07_landWeight (412780)
static void scene07_landWeight() {
	const int x = s_ani1046->pivotX();
	const int y = s_ani1046->pivotY();

	s_ani1046->setStatic(ST_S07_1048);
	s_ani1046->setPos(s_nFallDx + x, y + s_nFallDy);

	MessageQueue *mq = copyQueue(QU_S07_1206);

	s_ani1046->startMovement(MV_S07_1049, mq->_listId, -1);
	g_ngi->stopAllSoundInstances(0xB71);
}

// scene07_nextThrow (412840)
static void scene07_nextThrow() {
	if (profile_getAmmo(g_profile, 0) <= 0) {
		game_setState(1, 0);
		runQueue(0xD50, 0);
		return;
	}

	s_ani1059->hide();
	s_ani1046->hide();
	scene07_hideWeightCopies();
	resetScreenRect();

	Command *cmd = new Command(g_ngi->_currentScene->findMessageQueue(0x4B3)->getCommandByIndex(0));

	cmd->handleMessage();
	s_ani1043->setStatic(ST_S07_1045);
	game_setState(2, 0);
}

// scene07_updateCursor (412960)
int scene07_updateCursor() {
	updateCursorCommon();

	if ((g_gameState & 2) && g_ngi->_objectIdAtCursor == ANI_S07_1029)
		g_ngi->_cursorId = 381;

	return g_ngi->_cursorId;
}

// sceneHandler07 (412990)
int sceneHandler07(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		if ((g_gameState & 2) && g_ngi->_objectIdAtCursor == ANI_S07_1029)
			scene07_startSpin();

		s_buttonHeld = 1;
		break;
	case kMsgLButtonUp:
		if ((g_gameState & 4) && s_buttonHeld) {
			s_buttonHeld = 0;
			scene07_throw();
		}
		break;
	case kMsgUpdate:
		if (g_gameState & 4) {
			scene07_grabAngle();
		} else if ((g_gameState & 1) && g_gameSubState == 4) {
			scene07_updateWeight();
		}

		g_ngi->_behaviorManager->update();
		break;
	case MSG_SC07_1198:
		scene07_runKarbWeightQueue();
		break;
	case MSG_SC07_1202:
		scene07_endTurn();
		break;
	case MSG_SC07_1205:
		scene07_landWeight();
		break;
	case MSG_SC07_3306:
		PathSet_clearWalkers(s_pathSet);
		s_ani1046->setStatic(ST_S07_1048);
		s_ani1046->hide();
		scene07_hideWeightCopies();
		game_setState(1, 8);
		profile_addScore(g_profile, 0, 7);
		break;
	case MSG_SC07_3316:
		if (!profile_getScore(g_profile, 1)) {
			profile_setPlayerFlag(g_profile, 0, 0);
			profile_setPlayerFlag(g_profile, 1, 1);
			runQueue(QU_S07_1197, 1);
			break;
		}

		// fall through
	case MSG_SC07_1207:
		profile_setPlayerFlag(g_profile, 0, 1);
		profile_setPlayerFlag(g_profile, 1, 0);
		scene07_nextThrow();
		break;
	case MSG_SC07_3385:
		profile_addScore(g_profile, 1, s_nKarbScore);
		break;
	case MSG_SC07_3683:
		scene07_spawnKarbWeights();
		break;
	default:
		break;
	}

	return 0;
}

// scene07_loadPaths (412B90)
static void scene07_loadPaths(GameVar *var) {
	for (int i = 0; i < scene07_nSpinPhases * s_nSpinCycles; i++)
		PathSet_setPath(s_pathSet, i, GameVar_getChildByAttrString(var, "name", Common::String::format("path%02i", i).c_str()), s_nWeightSpeed);
}

// scene07_loadKarbWeights (412C10)
static void scene07_loadKarbWeights(GameVar *var) {
	for (int i = 0; i < 4; i++) {
		s_karbWeightX[i] = readSetting(var, Common::String::format("nKarbWeightX%i", i + 1).c_str());
		s_karbWeightY[i] = readSetting(var, Common::String::format("nKarbWeightY%i", i + 1).c_str());
		s_karbWeightZ[i] = readSetting(var, Common::String::format("nKarbWeightZ%i", i + 1).c_str());
	}
}

// scene07_loadSettings (412D00)
void scene07_loadSettings(Scene *sc, GameVar *var) {
	scene07_nSpinPhases = readSetting(var, "nSpinPhases");
	s_nSpinCycles = readSetting(var, "nSpinCycles");
	s_nSpinCenterX = readSetting(var, "nSpinCenterX");
	s_nSpinCenterY = readSetting(var, "nSpinCenterY");
	s_fMinLength = readSettingFloat(var, "fMinLength");
	s_fMaxLength = readSettingFloat(var, "fMaxLength");
	s_nScrollParamX1 = readSetting(var, "nScrollParamX1");
	s_nScrollParamX2 = readSetting(var, "nScrollParamX2");
	s_nScrollDelta = readSetting(var, "nScrollDelta");
	s_nWeightSpeed = readSetting(var, "nWeightSpeed");
	s_nFallDx = readSetting(var, "nFallDx");
	s_nFallDy = readSetting(var, "nFallDy");
	s_nBestCycle = readSetting(var, "nBestCycle");
	s_nKolHitPath = readSetting(var, "nKolhitPath");
	s_nKolHitX = readSetting(var, "nKolhitX");
	s_nKarbScore = readSetting(var, "nKarbScore");
	scene07_nKarbWeightQueue = readSetting(var, "nKarbWeightQueue");
	s_bMakeEasyThrow = readSetting(var, "bMakeEasyThrow");

	if (!s_pathSet)
		s_pathSet = new PathSet;

	scene07_loadPaths(var);
	scene07_loadKarbWeights(var);
}

// scene07_initScene (412FE0)
void scene07_initScene(Scene *sc, int entrance) {
	s_ani1059 = sc->findAniObjectById(ANI_S07_1059, -1);
	s_ani1029 = sc->findAniObjectById(ANI_S07_1029, -1);
	s_ani1043 = sc->findAniObjectById(ANI_S07_1043, -1);
	s_ani1046 = sc->findAniObjectById(ANI_S07_1046, -1);

	s_buttonHeld = 0;
	scene07_spinAngle = 0.0;
	s_curLength = 0.0;
	s_pathIndex = 0;

	if (profile_getScore(g_profile, 1))
		s_ani1059->hide();
	else
		s_ani1029->hide();
}

} // End of namespace Pilot7

} // End of namespace NGI
