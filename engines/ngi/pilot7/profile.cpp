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

#include "common/hashmap.h"
#include "common/hash-ptr.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/utils.h"
#include "ngi/pilot7/pilot7.h"
#include "ngi/pilot7/framework.h"

namespace NGI {

namespace Pilot7 {

static Profile g_profileObject;
Profile *g_profile = &g_profileObject;

// GameVar_getAttr (44CCE0)
GameVar *varGetAttr(GameVar *var, const char *name) {
	if (!var)
		return nullptr;

	for (GameVar *attr = var->_firstChild; attr; attr = attr->_nextVarObj) {
		if (!scumm_stricmp(attr->_varName.c_str(), name))
			return attr;
	}

	return nullptr;
}

// GameVar_getAttrAsInt (44CD20)
int varGetAttrAsInt(GameVar *var, const char *name) {
	GameVar *attr = varGetAttr(var, name);

	if (!attr || attr->_varType)
		return 0;

	return attr->_value.intValue;
}

// GameVar_getAttrAsFloat (44CD40)
double varGetAttrAsFloat(GameVar *var, const char *name) {
	GameVar *attr = varGetAttr(var, name);

	if (!attr || attr->_varType != 1)
		return 0.0;

	return attr->_value.floatValue;
}

// GameVar_getAttrAsString (44CD70)
const char *varGetAttrAsString(GameVar *var, const char *name) {
	GameVar *attr = varGetAttr(var, name);

	if (!attr || attr->_varType != 2)
		return nullptr;

	return attr->_value.stringValue;
}

// GameVar_getChildByAttrInt (44CAA0)
GameVar *varGetChildByAttrInt(GameVar *var, const char *name, int value) {
	if (!var)
		return nullptr;

	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
		GameVar *attr = varGetAttr(child, name);

		if (attr && attr->_value.intValue == value)
			return child;
	}

	return nullptr;
}

// GameVar_addAttr (44CD90)
bool varAddAttr(GameVar *var, GameVar *attr) {
	if (!var)
		return false;

	GameVar *last = var->_firstChild;

	if (last) {
		while (last->_nextVarObj)
			last = last->_nextVarObj;

		last->_nextVarObj = attr;
		attr->_prevVarObj = last;
	} else {
		var->_firstChild = attr;
	}

	attr->_parentVarObj = var;

	return true;
}

// GameVar_setAttrAsInt (44CDD0)
bool varSetAttrAsInt(GameVar *var, const char *name, int value) {
	if (!var)
		return false;

	GameVar *attr = varGetAttr(var, name);

	if (attr) {
		if (attr->_varType)
			return false;

		attr->_value.intValue = value;
		return true;
	}

	attr = new GameVar();
	attr->_varType = 0;
	attr->_value.intValue = value;
	attr->_varName = name;

	if (varAddAttr(var, attr))
		return true;

	delete attr;
	return false;
}

// the index of the entry of a room or scene: the first of the 20 whose field matches
static int entryIndex(const Profile *p, int id, bool scene) {
	for (int i = 0; i < 20; i++) {
		if ((scene ? p->entries[i].scene : p->entries[i].room) == id)
			return i;
	}

	return -1;
}

// the last entry of the room of the current entry (the entries of a room follow each other)
static int roomLastEntry(const Profile *p) {
	int i = p->cur;

	if (i < 20) {
		const int room = p->entries[p->cur].room;

		do {
			if (p->entries[i].room != room)
				break;
			i++;
		} while (i < 20);
	}

	return i - 1;
}

// profile_addScore (42DE30)
int profile_addScore(Profile *p, int player, int value) {
	if (p->cur < 0)
		return 0;

	int score = 0;
	const int type = varGetAttrAsInt(p->sceneNode, "type");

	switch (type) {
	case 1:
	case 4:
	case 5:
		score = varGetAttrAsInt(p->sceneNode, Common::String::format("nScore%02i", value).c_str());
		break;
	case 2:
		if (varGetAttrAsInt(p->sceneNode, "nScoreOnFinish")) {
			score = varGetAttrAsInt(p->sceneNode, "nScoreOnFinish");
		} else {
			const int bestTime = varGetAttrAsInt(p->sceneNode, "nBestTime");
			const int bestScore = varGetAttrAsInt(p->sceneNode, "nBestScore");

			score = (int64)((double)bestScore - (double)(value - bestTime) * varGetAttrAsFloat(p->sceneNode, "fPenalty"));
		}
		break;
	case 3:
		score = varGetAttrAsInt(p->sceneNode, "nScore");
		break;
	default:
		break;
	}

	ProfileEntry &entry = p->entries[p->cur];

	if (entry.score[player] == -1)
		entry.score[player] = 0;

	if (type == 4) {
		if (entry.score[player] < score)
			entry.score[player] = score;
	} else {
		entry.score[player] += score;
	}

	if (entry.score[player] < 0)
		entry.score[player] = 0;

	InfoPanel_refresh(g_infoPanel);

	return 1;
}

// profile_addBonus (42E090)
int profile_addBonus(Profile *p, int player) {
	if (p->cur < 0)
		return 0;

	p->entries[p->cur].score[player] += varGetAttrAsInt(p->sceneNode, "nBonusScore");

	InfoPanel_refresh(g_infoPanel);

	return 1;
}

// profile_useAmmo (42E0E0)
int profile_useAmmo(Profile *p, int player, int count) {
	if (p->cur < 0)
		return 0;

	ProfileEntry &entry = p->entries[p->cur];

	entry.ammo[player] -= count;

	if (entry.ammo[player] < 0)
		entry.ammo[player] = 0;

	InfoPanel_refresh(g_infoPanel);

	return 1;
}

// profile_enterScene (42E140)
int profile_enterScene(Profile *p, int id) {
	p->cur = -1;

	for (int i = 0; i < 20; i++) {
		if (p->entries[i].room == id) {
			p->cur = i;

			return profile_enterRoom(p, id);
		}

		if (p->entries[i].scene == id) {
			p->cur = i;
			break;
		}
	}

	if ((uint)p->cur >= 20)
		return 0;

	ProfileEntry &entry = p->entries[p->cur];

	p->roomNode = varGetChildByAttrInt(p->scoring, "id", entry.room);
	if (!p->roomNode)
		return 0;

	p->sceneNode = varGetChildByAttrInt(p->roomNode, "id", entry.scene);
	if (!p->sceneNode)
		return 0;

	p->playerFlag[0] = 0;
	p->playerFlag[1] = 0;

	for (int i = 0; i < 2; i++)
		entry.ammo[i] = varGetAttrAsInt(p->sceneNode, "nAmmo");

	entry.flags = 0;

	if (varGetAttrAsString(p->sceneNode, "flags")) {
		if (strstr(varGetAttrAsString(p->sceneNode, "flags"), "SCRCTL_DONTRESETPLAYER1"))
			entry.flags |= 1;

		if (strstr(varGetAttrAsString(p->sceneNode, "flags"), "SCRCTL_LINKTOPLAYER0"))
			entry.flags |= 2;

		if (strstr(varGetAttrAsString(p->sceneNode, "flags"), "SCRCTL_FORCERESETPLAYER1"))
			entry.flags |= 4;

		if (strstr(varGetAttrAsString(p->sceneNode, "flags"), "SCRCTL_UNBREAKABLE"))
			entry.flags |= 8;
	}

	for (int i = 0; i < 2; i++) {
		if (i != 1 || !(entry.flags & 1))
			entry.score[i] = 0;
	}

	InfoPanel_loadSettings(g_infoPanel, p->sceneNode);

	return 1;
}

// profile_init (42E340)
int profile_init(Profile *p, GameVar *project) {
	p->scoring = project->getSubVarByName("SCORING");

	if (!p->scoring)
		return 0;

	p->roomNode = nullptr;
	p->sceneNode = nullptr;
	p->cur = 0;

	memset(p->entries, 0, sizeof(p->entries));
	p->playerFlag[0] = 0;
	p->playerFlag[1] = 0;

	for (int i = 0; i < 20; i++) {
		for (int j = 0; j < 2; j++) {
			p->entries[i].score[j] = -1;
			p->entries[i].best[j] = -1;
		}
	}

	// the first room, then its first scene: the scenes in tree order
	GameVar *node = p->scoring->_subVars ? p->scoring->_subVars->_subVars : nullptr;
	int idx = 0;

	while (node) {
		if (node->_varName == "SCR_SCENE") {
			if (idx < 20) {
				p->entries[idx].room = varGetAttrAsInt(node->_parentVarObj, "id");
				p->entries[idx].scene = varGetAttrAsInt(node, "id");
				idx++;
			}
		}

		if (node->_nextVarObj) {
			node = node->_nextVarObj;
		} else {
			GameVar *next = node->_parentVarObj ? node->_parentVarObj->_nextVarObj : nullptr;

			if (!next)
				return 1;

			node = next->_subVars;
		}
	}

	return 1;
}

// profile_enterRoom (42E440)
int profile_enterRoom(Profile *p, int roomId) {
	p->roomNode = varGetChildByAttrInt(p->scoring, "id", roomId);
	p->sceneNode = nullptr;
	p->playerFlag[0] = 0;
	p->playerFlag[1] = 0;

	if (!p->roomNode)
		return 0;

	for (int i = 0; i < 20; i++) {
		if (p->entries[i].room == roomId) {
			p->cur = i;
			break;
		}
	}

	Scene *scene = findSceneEnsureLoaded(roomId);

	for (int i = 0; i < 2; i++)
		profile_showRoomScores(p, scene, i);

	InfoPanel_loadSettings(g_infoPanel, p->roomNode);
	InfoPanel_refresh(g_infoPanel);

	return 1;
}

// profile_setScore (42E4E0)
void profile_setScore(Profile *p, int player, int value) {
	if (p->cur < 0)
		return;

	p->entries[p->cur].score[player] = value;

	InfoPanel_refresh(g_infoPanel);
}

// profile_getAmmo (42E510)
int profile_getAmmo(Profile *p, int player) {
	if (p->cur < 0)
		return 0;

	return p->entries[p->cur].ammo[player];
}

// profile_isLeading (42E530)
int profile_isLeading(Profile *p, int player) {
	if (p->cur < 0)
		return 0;

	const ProfileEntry &entry = p->entries[p->cur];

	for (int i = 0; i < 2; i++) {
		if (i != player && entry.score[i] >= entry.score[player])
			return 0;
	}

	return 1;
}

// profile_getScore (42E580)
int profile_getScore(Profile *p, int player) {
	if (p->cur < 0)
		return 0;

	if (p->sceneNode)
		return p->entries[p->cur].score[player] != -1 ? p->entries[p->cur].score[player] : 0;

	return profile_getRoomTotal(p, player);
}

// profile_drawScoreDigits (42E5C0)
void profile_drawScoreDigits(Scene *scene, int oldValue, int newValue, int firstCopy) {
	Scene *saved = g_ngi->_currentScene;
	g_ngi->_currentScene = scene;

	const Common::String oldText = Common::String::format("%03i", oldValue);
	const Common::String newText = Common::String::format("%03i", newValue);
	int staticA = 1176;
	int staticB = 1175;

	for (int i = 0; i < 3; i++) {
		AniObject *ani = scene->findAniObjectById(1169, firstCopy + i);

		if (!ani)
			return;

		const char ch = newText[i];

		if (ch >= '0' && ch <= '9') {
			staticA = 1176 + 2 * (ch - '0');
			staticB = 1175 + 2 * (ch - '0');
		}

		if (oldText[i] == ch) {
			ani->setStatic(staticA);
		} else {
			ani->setStatic(1174);

			MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());

			Command *ex = new Command(1169, kCmdStartMovement, 1173, 0, 0, 0, 1, 0, 0, 0);
			ex->_excFlags |= 2;
			ex->_param = (uint16)ani->_copyId;
			mq->addCommandToEnd(ex);

			ex = new Command(1169, kCmdStartMovement, staticB, 0, 0, 0, 1, 0, 0, 0);
			ex->_excFlags |= 2;
			ex->_param = (uint16)ani->_copyId;
			mq->addCommandToEnd(ex);

			mq->run(ani);
		}
	}

	g_ngi->_currentScene = saved;
}

// profile_showRoomScores (42E8B0)
void profile_showRoomScores(Profile *p, Scene *scene, int player) {
	if (p->cur < 0)
		return;

	const int last = roomLastEntry(p);
	int totalOld = 0;
	int totalNew = 0;

	for (int i = p->cur; i <= last; i++) {
		ProfileEntry &entry = p->entries[i];
		int oldValue = entry.best[player];
		int newValue = entry.score[player];

		if (newValue <= oldValue)
			newValue = oldValue;

		if (player && (entry.flags & 4))
			newValue = entry.score[player];

		entry.best[player] = newValue;

		if (oldValue == -1)
			oldValue = 0;

		if (newValue == -1)
			newValue = 0;

		profile_drawScoreDigits(scene, oldValue, newValue, 3 * (i + player * (last - p->cur + 2) - p->cur) + 1);

		totalOld += oldValue;
		totalNew += newValue;
	}

	profile_drawScoreDigits(scene, totalOld, totalNew, 3 * (last + player * (last - p->cur + 2) - p->cur) + 4);

	InfoPanel_refresh(g_infoPanel);
}

// profile_setPlayerFlag (42EA00)
void profile_setPlayerFlag(Profile *p, int player, int value) {
	p->playerFlag[player] = value;

	InfoPanel_refresh(g_infoPanel);
}

// profile_getPlayerFlag (42EA20)
int profile_getPlayerFlag(Profile *p, int player) {
	return p->playerFlag[player];
}

// profile_relink (42EA30)
int profile_relink(Profile *p, GameVar *project) {
	p->scoring = project->getSubVarByName("SCORING");

	if (!p->scoring)
		return 0;

	p->roomNode = varGetChildByAttrInt(p->scoring, "id", p->entries[p->cur].room);

	if (!p->roomNode)
		return 0;

	p->sceneNode = varGetChildByAttrInt(p->roomNode, "id", p->entries[p->cur].scene);

	return p->sceneNode != nullptr;
}

// profile_getRoomOf (42EC20)
int profile_getRoomOf(Profile *p, int id) {
	for (int i = 0; i < 20; i++) {
		if (p->entries[i].scene == id || p->entries[i].room == id)
			return p->entries[i].room;
	}

	return 0;
}

// profile_getCurrentId (42EC50)
int profile_getCurrentId(Profile *p) {
	if (p->sceneNode)
		return varGetAttrAsInt(p->sceneNode, "id");

	if (p->roomNode)
		return varGetAttrAsInt(p->roomNode, "id");

	return 0;
}

// profile_playerBeat (42EC80)
int profile_playerBeat(Profile *p, int a, int b) {
	if (p->cur < 0)
		return 0;

	if (profile_isFinished(p))
		return 1;

	const int last = roomLastEntry(p);
	int sum[2] = { 0, 0 };

	for (int player = 0; player < 2; player++) {
		for (int i = p->cur; i <= last; i++) {
			if (p->entries[i].best[b] == -1)
				return 0;

			sum[player] += p->entries[i].best[player];
		}
	}

	return sum[a] > sum[b];
}

// profile_setRoomBest (42ED60)
void profile_setRoomBest(Profile *p, int player, int value) {
	if (p->cur < 0)
		return;

	const int last = roomLastEntry(p);

	for (int i = p->cur; i <= last; i++)
		p->entries[i].best[player] = value;
}

// profile_getRoomState (42EDB0)
int profile_getRoomState(Profile *p, int id) {
	return varGetAttrAsInt(varGetChildByAttrInt(p->scoring, "id", id), "state");
}

// profile_setRoomState (42EDE0)
int profile_setRoomState(Profile *p, int id, int state) {
	return varSetAttrAsInt(varGetChildByAttrInt(p->scoring, "id", id), "state", state);
}

// profile_getRoomTotal (42EE10)
int profile_getRoomTotal(Profile *p, int player) {
	if (p->cur < 0)
		return 0;

	const int last = roomLastEntry(p);
	int total = 0;

	for (int i = p->cur; i <= last; i++) {
		if (p->entries[i].best[player] != -1)
			total += p->entries[i].best[player];
	}

	return total;
}

// profile_setFinished (42EE70)
void profile_setFinished(Profile *p, int flag) {
	p->finished = flag;
}

// profile_isFinished (42EE80)
int profile_isFinished(Profile *p) {
	return p->finished;
}

// profile_abandonScene (42EE90)
int profile_abandonScene(Profile *p) {
	const int scene = p->entries[p->cur].scene;
	const int room = profile_getRoomOf(p, scene);

	if (scene == room)
		return 0;

	const int type = varGetAttrAsInt(p->sceneNode, "type");

	for (int i = 0; i < 2; i++) {
		if (!(p->entries[p->cur].flags & 8) && (i != 1 || (type != 1 && type != 4 && type != 5)))
			p->entries[p->cur].score[i] = -1;
	}

	g_ngi->_gameLoader->preloadScene(scene, room);

	return 1;
}

// profile_isSceneDone (42EF20)
int profile_isSceneDone(Profile *p, int player, int sceneId) {
	const int i = entryIndex(p, sceneId, true);

	if (i < 0)
		return 0;

	return p->entries[i].best[player] != -1;
}

} // End of namespace Pilot7

} // End of namespace NGI
