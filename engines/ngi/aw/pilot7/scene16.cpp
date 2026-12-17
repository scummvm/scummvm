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
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"

namespace NGI {

namespace Pilot7 {

namespace {

enum {
	SC_S16_316 = 316,
	ANI_S16_2302 = 2302,
	ANI_S16_2310 = 2310,
	QU_S16_2327 = 2327,
	QU_S16_2329 = 2329,
	QU_S16_2331 = 2331,
	QU_S16_2332 = 2332,
	MSG_S16_2323 = 2323,
	MSG_S16_2324 = 2324,
	MSG_S16_2325 = 2325,
	MSG_S16_2326 = 2326,
	MSG_S16_2328 = 2328,
	MSG_S16_2330 = 2330,
	SND_S16_3106 = 3106,
	SND_S16_3390 = 3390,
};

} // End of anonymous namespace


// The boxer (0x58 bytes); scene16_Boxer_ctor (41F710) zeroes it and sets the timer to 0xFFFF
struct Boxer {
	int _mouseSensivity = 0;     // +4
	int _flags = 0;              // +8: bit 0 played by the computer, bit 1 busy
	int _hits = 0;               // +12
	int _timer = 0xFFFF;              // +16
	AniObject *_ani = nullptr;         // +20
	Boxer *_opponent = nullptr;        // +24
	int _aniId = 0;              // +28
	int _stepForward = 0;        // +32
	int _kick = 0;               // +36
	int _block = 0;              // +40
	int _wound = 0;              // +44
	int _die = 0;                // +48
	int _staticsNorm = 0;        // +52
	int _stateDelay = 0;         // +56
	int _offenseParam = 0;       // +60
	int _defenseParam = 0;       // +64
	int _vulnerability = 0;      // +68
	int _blockPercent = 0;       // +72
	int _maxBlocks = 0;          // +76
	int _delay = 0;              // +80
	int _blocks = 0;             // +84
};

static void scene16_Boxer_block(Boxer *boxer);
static void scene16_Boxer_kick(Boxer *boxer);

static Boxer g_boxer2302;
static Boxer g_boxer2310;
static int g_nKolStartPos;
static int g_nKarbStartPos;
static int g_fightActive;
static AniObject *g_ani2302;
static AniObject *g_ani2310;

// scene16_Boxer_bind (41F800)
static void scene16_Boxer_bind(Boxer *boxer) {
	boxer->_ani = g_ngi->_currentScene->findAniObjectById(boxer->_aniId, -1);
}

// scene16_Boxer_load (41F820)
static void scene16_Boxer_load(Boxer *boxer, GameVar *var) {
	scene_applyDifficultyOverrides(var);

	boxer->_aniId = GameVar_getAttrAsInt(var, "id");
	boxer->_stepForward = GameVar_getAttrAsInt(var, "uIdStepFw");
	boxer->_kick = GameVar_getAttrAsInt(var, "uIdKick");
	boxer->_block = GameVar_getAttrAsInt(var, "uIdBlock");
	boxer->_wound = GameVar_getAttrAsInt(var, "uIdWound");
	boxer->_die = GameVar_getAttrAsInt(var, "uIdDie");
	boxer->_staticsNorm = GameVar_getAttrAsInt(var, "uIdStaticsNorm");
	boxer->_mouseSensivity = GameVar_getAttrAsInt(var, "nMouseSensivity");
	boxer->_stateDelay = GameVar_getAttrAsInt(var, "nStateDelay");
	boxer->_offenseParam = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nOffenseParam"), "value");
	boxer->_defenseParam = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nDefenseParam"), "value");
	boxer->_vulnerability = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nVulnerabilityDelay"), "value");
	boxer->_blockPercent = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nBlockPercent"), "value");
	boxer->_maxBlocks = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nMaxBlocksInarow"), "value");
}

// scene16_Boxer_block (41F9C0)
static void scene16_Boxer_block(Boxer *boxer) {
	if ((boxer->_flags & 1) || !boxer->_ani->currMovement()) {
		boxer->_ani->setStatic(boxer->_staticsNorm);
		boxer->_ani->startMovement(boxer->_block, 0, -1);
		boxer->_blocks++;
	}
}

// scene16_Boxer_receivePunch (41FA00)
static int scene16_Boxer_receivePunch(Boxer *boxer) {
	Movement *movement = boxer->_ani->currMovement();

	if (movement && boxer->_block == movement->_id)
		return 0;

	if ((boxer->_flags & 1) && (boxer->_timer >= boxer->_vulnerability ||
			(boxer->_blocks < boxer->_maxBlocks && 100 * static_cast<int>(g_ngi->_rnd.getRandomNumber(32767)) < 0x7FFF * boxer->_blockPercent))) {
		scene16_Boxer_block(boxer);
		return 0;
	}

	boxer->_ani->setStatic(boxer->_staticsNorm);

	boxer->_hits--;

	if (boxer->_hits <= 0)
		boxer->_ani->startMovement(boxer->_die, 0, -1);
	else
		boxer->_ani->startMovement(boxer->_wound, 0, -1);

	boxer->_blocks = 0;

	return 1;
}

// scene16_Boxer_reactToKick (41FAB0)
static void scene16_Boxer_reactToKick(Boxer *boxer) {
	if (!(boxer->_flags & 1))
		return;

	if (boxer->_timer >= boxer->_vulnerability) {
		scene16_Boxer_block(boxer);
		return;
	}

	if (boxer->_blocks < boxer->_maxBlocks) {
		if (4 * (25 * static_cast<int>(g_ngi->_rnd.getRandomNumber(32767))) < 0x7FFF * boxer->_blockPercent)
			scene16_Boxer_block(boxer);
	}
}

// scene16_Boxer_kick (41F980)
static void scene16_Boxer_kick(Boxer *boxer) {
	Movement *movement = boxer->_ani->currMovement();

	if (!movement || boxer->_block == movement->_id) {
		boxer->_ani->setStatic(boxer->_staticsNorm);
		boxer->_ani->startMovement(boxer->_kick, 0, -1);

		scene16_Boxer_reactToKick(boxer->_opponent);
	}
}

// scene16_Boxer_aiTick (41FB00)
static void scene16_Boxer_aiTick(Boxer *boxer) {
	if (boxer->_flags & 1) {
		if (boxer->_delay > 0) {
			boxer->_delay--;
			boxer->_timer++;
			return;
		}

		// guard: the original divides without a test
		if (boxer->_offenseParam > 0 && static_cast<int>(g_ngi->_rnd.getRandomNumber(32767)) % boxer->_offenseParam == 0)
			scene16_Boxer_kick(boxer);

		boxer->_delay = boxer->_stateDelay;
	}

	boxer->_timer++;
}

// scene16_Boxer_punchLands (41FB50)
static bool scene16_Boxer_punchLands(Boxer *boxer) {
	Movement *movement = boxer->_ani->currMovement();

	return movement && boxer->_kick == movement->_id && scene16_Boxer_receivePunch(boxer->_opponent) != 0;
}

// scene16_startFight (41FB80)
static void scene16_startFight() {
	scene16_Boxer_bind(&g_boxer2302);
	scene16_Boxer_bind(&g_boxer2310);

	g_boxer2310._hits = g_nKarbStartPos;
	g_boxer2302._hits = g_nKolStartPos;
	g_fightActive = 1;

	InfoPanel_setProgress(g_infoPanel, 0, 100 * g_nKolStartPos / (g_nKolStartPos + g_nKarbStartPos));
	InfoPanel_setProgress(g_infoPanel, 1, 100 * g_boxer2310._hits / (g_boxer2310._hits + g_boxer2302._hits));
}

// scene16_stopFight (41FC00)
static void scene16_stopFight() {
	game_setState(1, 0);
	g_fightActive = 0;
}

// scene16_restart (41FC20)
static void scene16_restart() {
	g_ngi->_gameLoader->preloadScene(SC_S16_316, SC_S16_316);
}

// a copy of the queue of the scene for the ani of the boxer who is hit
static MessageQueue *scene16_copyQueue(int queueId) {
	MessageQueue *queue = g_ngi->_currentScene->findMessageQueue(queueId);

	// guard: the original copies without a test
	if (!queue)
		return nullptr;

	return new MessageQueue(queue, 0, 0);
}

// sceneHandler16 (41FC40)
int sceneHandler16(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	MessageQueue *queue;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		if ((g_gameState & 4) && !(g_boxer2302._flags & 2))
			scene16_Boxer_kick(&g_boxer2302);
		break;

	case kMsgUpdate:
		if (g_fightActive) {
			scene16_Boxer_aiTick(&g_boxer2302);
			scene16_Boxer_aiTick(&g_boxer2310);
		}

		g_ngi->_behaviorManager->update();
		break;

	case kMsgRButtonDown2004:
		if ((g_gameState & 4) && !(g_boxer2302._flags & 2))
			scene16_Boxer_block(&g_boxer2302);
		break;

	case MSG_S16_2323:
		scene16_restart();
		break;

	case MSG_S16_2324:
		scene16_startFight();
		break;

	case MSG_S16_2325:
		g_boxer2310._timer = 0;

		if (!g_fightActive)
			break;

		if (!scene16_Boxer_punchLands(&g_boxer2310)) {
			g_ngi->playSound(SND_S16_3390, 0);
			break;
		}

		if (g_boxer2302._hits <= 0) {
			g_ngi->_currentScene->_x = -200;
			queue = scene16_copyQueue(QU_S16_2331);
			scene16_stopFight();
		} else {
			g_boxer2310._hits++;
			queue = scene16_copyQueue(QU_S16_2329);
		}

		profile_addScore(g_profile, 1, 1);
		profile_addScore(g_profile, 0, 0);
		InfoPanel_setProgress(g_infoPanel, 0, 100 * g_boxer2302._hits / (g_boxer2310._hits + g_boxer2302._hits));
		InfoPanel_setProgress(g_infoPanel, 1, 100 * g_boxer2310._hits / (g_boxer2310._hits + g_boxer2302._hits));

		if (queue)
			g_boxer2310._ani->setQueue(queue);
		break;

	case MSG_S16_2326:
		if (!g_fightActive)
			break;

		g_ngi->playSound(SND_S16_3106, 0);

		if (!scene16_Boxer_punchLands(&g_boxer2302)) {
			g_ngi->playSound(SND_S16_3390, 0);
			break;
		}

		if (g_boxer2310._hits <= 0) {
			g_ngi->_currentScene->_x = 200;
			queue = scene16_copyQueue(QU_S16_2332);
			scene16_stopFight();
		} else {
			g_boxer2302._hits++;
			queue = scene16_copyQueue(QU_S16_2327);
		}

		profile_addScore(g_profile, 0, 1);
		profile_addScore(g_profile, 1, 0);
		InfoPanel_setProgress(g_infoPanel, 0, 100 * g_boxer2302._hits / (g_boxer2302._hits + g_boxer2310._hits));
		InfoPanel_setProgress(g_infoPanel, 1, 100 * g_boxer2310._hits / (g_boxer2302._hits + g_boxer2310._hits));

		if (queue)
			g_boxer2302._ani->setQueue(queue);
		break;

	case MSG_S16_2328:
		g_boxer2302._flags &= 0xFD;
		break;

	case MSG_S16_2330:
		g_boxer2310._flags &= 0xFD;
		break;

	default:
		break;
	}

	return 0;
}

// scene16_loadSettings (4200F0)
void scene16_loadSettings(Scene *sc, GameVar *var) {
	g_nKolStartPos = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nKolStartPos"), "value");
	g_nKarbStartPos = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nKarbStartPos"), "value");

	scene16_Boxer_load(&g_boxer2302, GameVar_getChildByAttrInt(var, "id", ANI_S16_2302));
	scene16_Boxer_load(&g_boxer2310, GameVar_getChildByAttrInt(var, "id", ANI_S16_2310));
}

// scene16_initScene (420190)
void scene16_initScene(Scene *sc, int entrance) {
	g_ani2302 = sc->findAniObjectById(ANI_S16_2302, -1);
	g_ani2310 = sc->findAniObjectById(ANI_S16_2310, -1);
	g_fightActive = 0;
	g_boxer2302._flags = 0;
	g_boxer2302._opponent = &g_boxer2310;
	g_boxer2310._flags = 1;
	g_boxer2310._opponent = &g_boxer2302;

	profile_setPlayerFlag(g_profile, 0, 1);
	profile_setPlayerFlag(g_profile, 1, 1);
}

int scene16_updateCursor() {
	return NGI::defaultUpdateCursor();
}

} // End of namespace Pilot7

} // End of namespace NGI
