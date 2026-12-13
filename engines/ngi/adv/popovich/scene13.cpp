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
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/sound.h"

namespace NGI {

namespace Popovich {

namespace {

enum {
	PIC_CSR_DEFAULT = 311,
	PIC_CSR_MOVE = 1128,
	QU_SC11_SC13 = 5301,
	ANI_SC13_FIRE = 5305,
	MV_SC13_FIRE = 5306,
	ANI_SC13_MORDA = 5310,
	MV_SC13_MORD_BEGIN = 5311,
	ST_SC13_MORD_W = 5312,
	ST_SC13_MORD_F = 5313,
	MV_SC13_MORD_FORW = 5314,
	MV_SC13_MORD_BACK = 5315,
	MV_SC13_MORD_BOOM = 5316,
	MV_SC13_MORD_LOOSE = 5317,
	ST_SC13_MORD_LOOSE = 5318,
	MV_SC13_MORD_F_LEFT = 5319,
	MV_SC13_MORD_F_RIGHT = 5320,
	MV_SC13_MORD_BL1 = 5321,
	MV_SC13_MORD_BL2 = 5322,
	ST_AL_FIGHT = 5325,
	MV_AL_STEP_FORW = 5326,
	MV_AL_STEP_BACK = 5327,
	MV_AL_BOOM = 5328,
	MV_AL_LOOSE = 5329,
	ST_AL_LOOSE = 5330,
	MV_AL_F_LEFT = 5331,
	MV_AL_F_RIGHT = 5332,
	MV_AL_BL1 = 5333,
	MV_AL_BL2 = 5335,
	MSG_M_FIGHT = 5338,
	MSG_A_FIGHT = 5340,
	PIC_SC13_IND = 5344,
	PIC_SC13_BLOCK_AL = 5350,
	PIC_SC13_BLOCK_M = 5351,
	ANI_SC13_SC11 = 5352,
	SND_13_007 = 5992,
	SC_11 = 6087,
	SND_13_010 = 6121,
	PIC_SC13_LIGHT1 = 7490,
	PIC_SC13_LIGHT2 = 7689
};

// the globals 47ED08 to 47ED84
AniObject *scene13_enemyAni; // 47ED08
AniObject *scene13_fireAni; // 47ED0C
PictureObject *scene13_indAlPic; // 47ED10
PictureObject *scene13_indEnemyPic; // 47ED14
PictureObject *scene13_blockAlPic; // 47ED18
PictureObject *scene13_blockEnemyPic; // 47ED1C
int scene13_alHits; // 47ED20: the hits Alesha has taken
int scene13_enemyHits; // 47ED24: the hits the enemy has taken
int scene13_alAction; // 47ED28
int scene13_enemyAction; // 47ED2C
int scene13_reactionTimer; // 47ED30
int scene13_power; // 47ED34
int scene13_powerTimer; // 47ED38
PSound *scene13_sound1; // 47ED3C
PSound *scene13_sound2; // 47ED40
PictureObject *scene13_light1; // 47ED44
PictureObject *scene13_light2; // 47ED48
double scene13_amp; // 47ED50
double scene13_phase; // 47ED58
double scene13_step; // 47ED60
double scene13_base; // 47ED68
double scene13_jitter; // 47ED70
int scene13_jitterEvery; // 47ED78
int scene13_endTimer; // 47ED7C
MctlCompound *scene13_compound; // 47ED80
AniObject *scene13_exitAni; // 47ED84

int scene13_rand() {
	return g_ngi->_rnd.getRandomNumber(32767);
}

}

// scene13_flickerLights (40C110)
static void scene13_flickerLights() {
	const byte alpha = static_cast<byte>(static_cast<int64>(sin(scene13_phase) * scene13_amp + scene13_base));

	scene13_phase = scene13_step + scene13_phase;

	if (!(static_cast<uint>(g_ngi->_updateTicks) % static_cast<uint>(scene13_jitterEvery)))
		scene13_phase = scene13_rand() * scene13_jitter * 0.00003051850947599719 + scene13_phase;

	if (scene13_phase > 6.28)
		scene13_phase = scene13_phase - 6.28;

	scene13_light1->_picture->setAlpha(alpha);
	scene13_light2->_picture->setAlpha(alpha);
}

// scene13_hoverHighlight (40C1C0): walking is on only over the sleeping enemy and the exit
static void scene13_hoverHighlight() {
	uint32 pixel;

	if (scene13_enemyAni->getPixelAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY, &pixel)) {
		if (!scene13_enemyAni->_staticsId)
			return;

		if (scene13_enemyAni->_staticsId == ST_SC13_MORD_W) {
			scene13_compound->activate();
			return;
		}
	} else if (scene13_exitAni->getPixelAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY, &pixel)) {
		scene13_compound->activate();
		return;
	}

	scene13_compound->deactivate();
}

// scene13_isAlBlocking (40C360)
static bool scene13_isAlBlocking() {
	Movement *mov = g_alesha->currMovement();

	if (mov && (mov->_id == MV_AL_BL1 || mov->_id == MV_AL_BL2))
		return true;

	return false;
}

// scene13_updateZ (40C250)
static void scene13_updateZ() {
	if (scene13_isAlBlocking()) {
		scene13_enemyAni->_z = -2;
		return;
	}

	Movement *mov = scene13_enemyAni->currMovement();

	if (mov && (mov->_id == MV_SC13_MORD_F_LEFT || mov->_id == MV_SC13_MORD_F_RIGHT))
		scene13_enemyAni->_z = -2;
	else
		scene13_enemyAni->_z = 1;

	mov = g_alesha->currMovement();

	if (mov && (mov->_id == MV_AL_F_LEFT || mov->_id == MV_AL_F_RIGHT))
		scene13_enemyAni->_z = 1;
}

// scene13_setStaticAligned (40C2C0)
static void scene13_setStaticAligned(AniObject *ani, int staticsId) {
	Movement *mov = ani->currMovement();

	if (!mov || (mov->_id != MV_AL_STEP_FORW && mov->_id != MV_AL_STEP_BACK && mov->_id != MV_SC13_MORD_FORW && mov->_id != MV_SC13_MORD_BACK)) {
		ani->setStatic(staticsId);
		return;
	}

	const Common::Point size = mov->getMovementSize(1, staticsId & 0xFFFF);

	ani->setStatic(staticsId);

	const Common::Point pos = ani->getPos();

	ani->setPos(pos.x - size.x, pos.y);
}

// scene13_changePower (40C470)
static void scene13_changePower(int delta) {
	if (delta > 0) {
		scene13_power += delta;

		if (scene13_power > 1000)
			scene13_power = 1000;
	}

	if (delta < 0)
		scene13_power = scene13_power + delta < 0 ? 0 : scene13_power + delta;
}

// scene13_playerAct (40C7E0)
static void scene13_playerAct(int action) {
	if (logicVar_get(kVar_Mordovorot)) {
		if (scene13_alHits == 9) {
			scene13_indAlPic->_flags &= ~4;
			scene13_indEnemyPic->_flags &= ~4;
			g_alesha->stopMovement();
			g_alesha->startMovement(MV_AL_LOOSE, 0x6D, -1);
			scene13_alHits = 0;
			logicVar_set(kVar_Mordovorot, 2);
			scene13_enemyAni->stopMovement();
			scene13_enemyAni->startMovement(MV_SC13_MORD_BACK, 0x6E, -1);
			return;
		}

		switch (action) {
		case 1:
			if (scene13_rand() % 2 == 0)
				g_alesha->startMovement(MV_AL_BL1, 0x6F, -1);
			else
				g_alesha->startMovement(MV_AL_BL2, 0x70, -1);
			break;

		case 5:
			g_alesha->startMovement(MV_AL_BOOM, 0x71, -1);
			scene13_alAction = 0;
			scene13_alHits++;
			return;

		case 2:
			if (scene13_rand() % 2 == 0)
				g_alesha->startMovement(MV_AL_F_LEFT, 0x72, -1);
			else
				g_alesha->startMovement(MV_AL_F_RIGHT, 0x73, -1);
			break;

		default:
			break;
		}
	}

	scene13_alAction = 0;
}

// scene13_enemyAct (40C620)
static void scene13_enemyAct(int action) {
	if (logicVar_get(kVar_Mordovorot) != 1)
		return;

	if (scene13_enemyHits == 9) {
		scene13_indAlPic->_flags &= ~4;
		scene13_indEnemyPic->_flags &= ~4;
		scene13_enemyAni->stopMovement();
		scene13_enemyAni->startMovement(MV_SC13_MORD_LOOSE, 0x64, -1);
		logicVar_set(kVar_Mordovorot, 3);
		g_alesha->stopMovement();

		if (g_alesha->getPosX() - 150 > 0)
			g_alesha->startMovement(MV_AL_STEP_BACK, 0x65, -1);

		return;
	}

	switch (action) {
	case 1:
		scene13_setStaticAligned(scene13_enemyAni, ST_SC13_MORD_F);

		if (scene13_rand() % 2 == 0)
			scene13_enemyAni->startMovement(MV_SC13_MORD_BL1, 0x66, -1);
		else
			scene13_enemyAni->startMovement(MV_SC13_MORD_BL2, 0x67, -1);
		break;

	case 5: {
		scene13_setStaticAligned(scene13_enemyAni, ST_SC13_MORD_F);

		const int value = scene13_rand() % 6;

		if (value == 0) {
			scene13_enemyAni->startMovement(MV_SC13_MORD_BL1, 0x68, -1);
		} else if (value != 1) {
			scene13_enemyAni->startMovement(MV_SC13_MORD_BOOM, 0x6A, -1);
			scene13_enemyAction = 0;
			scene13_enemyHits++;
			scene13_changePower(-2);
			return;
		} else {
			scene13_enemyAni->startMovement(MV_SC13_MORD_BL2, 0x69, -1);
		}

		break;
	}

	case 2:
		if (scene13_rand() % 2 == 0)
			scene13_enemyAni->startMovement(MV_SC13_MORD_F_LEFT, 0x6B, -1);
		else
			scene13_enemyAni->startMovement(MV_SC13_MORD_F_RIGHT, 0x6C, -1);
		break;

	default:
		break;
	}

	scene13_enemyAction = 0;
	scene13_changePower(-2);
}

// scene13_inputRight (40C390)
static void scene13_inputRight() {
	if (logicVar_get(kVar_Mordovorot) != 1)
		return;

	scene13_alAction = 2;

	Movement *mov = g_alesha->currMovement();

	if (mov && mov->_id != MV_AL_F_LEFT && mov->_id != MV_AL_F_RIGHT)
		scene13_setStaticAligned(g_alesha, ST_AL_FIGHT);

	scene13_playerAct(scene13_alAction);
}

// scene13_inputLeft (40C3F0)
static void scene13_inputLeft() {
	if (logicVar_get(kVar_Mordovorot) != 1)
		return;

	scene13_alAction = 1;
	scene13_setStaticAligned(g_alesha, ST_AL_FIGHT);
	scene13_playerAct(scene13_alAction);
}

// scene13_skipPhase (40C430)
static void scene13_skipPhase() {
	if (logicVar_get(kVar_Mordovorot) != 1)
		return;

	Movement *mov = g_alesha->currMovement();

	if (mov && mov->_curPhase->_delay)
		mov->setCurFrame(mov->_curFrame + 1);
}

// scene13_drawHud (40C4C0)
static void scene13_drawHud() {
	if (logicVar_get(kVar_Mordovorot) != 1)
		return;

	hintButton_render(g_hintButton);
	scene13_indAlPic->renderAtPos(10, 34);
	scene13_indEnemyPic->renderAtPos(463, 34);

	int i = 9;

	if (scene13_alHits < 9) {
		int x = 44;

		do {
			scene13_blockAlPic->renderAtPos(x, 48);
			i--;
			x += 28;
		} while (i > scene13_alHits);
	}

	i = 9;

	if (scene13_enemyHits < 9) {
		int x = 496;

		do {
			scene13_blockEnemyPic->renderAtPos(x, 48);
			i--;
			x += 28;
		} while (i > scene13_enemyHits);
	}
}

// scene13_checkEnd (40C570)
static void scene13_checkEnd() {
	if ((g_alesha->_flags & 4) && (scene13_enemyAni->_flags & 4) && !g_alesha->currMovement() && !scene13_enemyAni->currMovement()) {
		if (g_alesha->_staticsId == ST_AL_LOOSE) {
			if (scene13_endTimer <= 0)
				g_ngi->_gameLoader->preloadScene(SC_11, QU_SC11_SC13);
			else
				scene13_endTimer--;
		} else if (scene13_enemyAni->_staticsId == ST_SC13_MORD_LOOSE) {
			if (logicVar_get(kVar_Hozyain_balagana) != 1)
				g_alesha->setStatic(345);

			logicVar_set(kVar_Hozyain_balagana, 1);
		}
	}
}

// scene13_enemyAI (40C930)
static void scene13_enemyAI() {
	if (logicVar_get(kVar_Mordovorot) != 1)
		return;

	if (static_cast<double>(scene13_power) < 400.0)
		scene13_changePower(600);

	Movement *mov = g_alesha->currMovement();

	if (mov && mov->_id == MV_AL_BOOM) {
		scene13_enemyAction = 0;
	} else if (static_cast<double>(scene13_power) <= 800.0) {
		if (scene13_powerTimer) {
			scene13_enemyAction = 0;
			scene13_powerTimer--;
		} else {
			scene13_enemyAction = 2;
			scene13_powerTimer = 30;
		}
	} else {
		scene13_enemyAction = 2;
	}
}

// scene13_cursorCallback (40C9D0)
int scene13_cursorCallback(int *cursor, int objectId, CObject *arg3) {
	if (*cursor == PIC_CSR_MOVE)
		*cursor = PIC_CSR_DEFAULT;

	return 0;
}

// scene13_update (40C9F0)
void scene13_update() {
	scene13_updateZ();
	scene13_drawHud();
	scene13_enemyAI();
	scene13_playerAct(scene13_alAction);
	scene13_enemyAct(scene13_enemyAction);
	scene13_checkEnd();

	if (scene13_reactionTimer > 0)
		scene13_reactionTimer--;
}

// sceneHandler13 (40CA30, not a function in the IDB)
int sceneHandler13(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case 108:
		scene13_alAction = 0;
		scene13_skipPhase();
		return 0;

	case kMsgLButtonDown:
		scene13_inputRight();
		return 0;

	case kMsgUpdate:
		if (settings_getDetailLevel() != 1)
			scene13_flickerLights();

		scene13_hoverHighlight();
		return 0;

	case kMsgRButtonDown2004:
		scene13_inputLeft();
		return 0;

	case 109:
		scene13_enemyHits = 9;
		return 0;

	case MSG_M_FIGHT:
		// guard: the original calls the sound without a test
		if (scene13_sound1)
			scene13_sound1->play(0, 0, -1);

		if (!scene13_isAlBlocking()) {
			scene13_alAction = 5;
			scene13_setStaticAligned(g_alesha, ST_AL_FIGHT);
			scene13_playerAct(scene13_alAction);
		}

		return 0;

	case MSG_A_FIGHT:
		// guard: the original calls the sound without a test
		if (scene13_sound2)
			scene13_sound2->play(0, 0, -1);

		if (static_cast<double>(scene13_power) <= 800.0) {
			scene13_setStaticAligned(scene13_enemyAni, ST_SC13_MORD_F);
			scene13_enemyAni->stopQueue();

			const int action = scene13_reactionTimer <= 0 ? 5 : 1;

			scene13_reactionTimer = 20;
			scene13_enemyAction = action;
			scene13_enemyAct(action);
		}

		return 0;

	default:
		return 0;
	}
}

// scene13_initScene (40CB80)
void scene13_initScene(Scene *sc) {
	scene13_light1 = sc->findPictureObjectById(PIC_SC13_LIGHT1, 0);
	scene13_light2 = sc->findPictureObjectById(PIC_SC13_LIGHT2, 0);
	scene13_base = 180.0;
	scene13_amp = 50.0;
	scene13_step = 0.8;
	scene13_phase = 0.0;
	scene13_jitter = 3.0;
	scene13_jitterEvery = 4;

	scene13_enemyAni = sc->findAniObjectByCopy(ANI_SC13_MORDA, -1);

	if (scene13_enemyAni->currMovement())
		scene13_enemyAni->stopMovement();

	if (scene13_enemyAni->_staticsId == ST_SC13_MORD_F)
		scene13_enemyAni->show1(558, 450, MV_SC13_MORD_BEGIN, 0);

	scene13_fireAni = new AniObject(sc->findAniObjectByCopy(ANI_SC13_FIRE, -1));
	sc->addStaticAni(scene13_fireAni, true);
	scene13_fireAni->show1(370, 136, MV_SC13_FIRE, 0);
	scene13_fireAni->startAnimEx(MV_SC13_FIRE, 10, -1, -1);

	scene13_alHits = 0;
	scene13_enemyHits = 0;
	scene13_alAction = 0;
	scene13_enemyAction = 0;
	scene13_reactionTimer = 0;
	scene13_power = 0;
	scene13_powerTimer = 0;

	scene13_blockAlPic = sc->findPictureObjectById(PIC_SC13_BLOCK_AL, 0);
	scene13_blockEnemyPic = sc->findPictureObjectById(PIC_SC13_BLOCK_M, 0);
	scene13_blockAlPic->_flags &= ~4;
	scene13_blockEnemyPic->_flags &= ~4;
	scene13_indAlPic = sc->findPictureObjectById(PIC_SC13_IND, 0);
	scene13_indAlPic->_flags &= ~4;
	scene13_indEnemyPic = new PictureObject(sc->findPictureObjectById(PIC_SC13_IND, 0));
	sc->_pictureObjects.push_back(scene13_indEnemyPic);

	scene13_endTimer = 30;
	logicVar_set(kVar_Mordovorot, 2);
	scene13_sound1 = sound_findById(SND_13_007);
	scene13_sound2 = sound_findById(SND_13_010);

	hintButton_resetPos(g_hintButton);
	hintButton_setState(g_hintButton, 2);

	scene13_compound = getSc2MctlCompoundBySceneId(sc->_sceneId);
	scene13_exitAni = sc->findAniObjectByCopy(ANI_SC13_SC11, -1);
}

} // End of namespace Popovich

} // End of namespace NGI
