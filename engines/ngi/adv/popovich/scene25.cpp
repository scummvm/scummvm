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

#include "common/debug.h"

#include "ngi/ngi.h"
#include "ngi/debugchannels.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/interaction.h"
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"

namespace NGI {

namespace Popovich {

namespace {

// ids of the authors (gameobj.h)
enum {
	SC_25 = 630,
	SC_31 = 696,
	ANI_SC25_LFEYE = 645,
	ANI_SC25_RTEYE = 646,
	ANI_SC25_SUNDUK = 632,
	ANI_SC25_VEDUN = 651,
	ANI_SC25_BEARD = 665,
	ANI_SC25_FIRE1 = 1779,
	ANI_SC25_FIRE2 = 1782,
	ANI_SC25_FIRE3 = 1785,
	MV_SC25_FIRE1 = 1780,
	MV_SC25_FIRE2 = 1783,
	MV_SC25_FIRE3 = 1786,
	PIC_SC25_LIGHT1 = 688,
	PIC_SC25_LIGHT2 = 1777,
	PIC_SC25_LIGHT3 = 1778,
	PIC_SC25_TO_SC31 = 2194,
	PIC_SC25_RZ_LEFT = 2467,
	PIC_SC25_RZ_RIGHT = 2468,
	MV_AL_TRY_OPEN_CHEST = 664,
	ST_SC25_SND_OPEN = 635,
	QU_SC25_ENTER = 677,
	QU_SC25_ENTER_FR_SAVE_1 = 2368,
	QU_SC25_ENTER_FR_SAVE_2 = 2369,
	QU_SC21_CHEST_DIALOG = 7707,
	TK_SC25_AL_005 = 1872,
	MSG_SHOW_VIDEO = 2507
};

AniObject *g_leftEye; // 47F078
AniObject *g_rightEye; // 47F07C
AniObject *g_chest; // 47F080
AniObject *g_vedun; // 47F084
AniObject *g_beard; // 47F088
PictureObject *g_toSc31; // 47F098
PictureObject *g_zoneLeft; // 47F09C
PictureObject *g_zoneRight; // 47F0A0
PictureObject *g_light1; // 47F0A4
PictureObject *g_light2; // 47F0A8
PictureObject *g_light3; // 47F0AC
MctlGrid *g_grid; // 47F0B0

// the flicker of the lights (47F0B8 to 47F0F0)
double g_flickerBase1;
double g_flickerBase2;
double g_flickerAmp1;
double g_flickerAmp2;
double g_flickerStep;
double g_flickerPhase;
double g_flickerRandom;
int g_flickerPeriod;

int g_eyesFound; // 47F0FC: the eyes are in their last places, the chest can be opened

// places of the eyes: scene25_initLeftEyePosTable (411F30), ...RightEyePosTable (411F80)
const Common::Point kLeftEyePos[3] = { Common::Point(243, 265), Common::Point(241, 271), Common::Point(240, 276) };
const Common::Point kRightEyePos[3] = { Common::Point(228, 259), Common::Point(226, 264), Common::Point(224, 269) };

// scene25_videoPlayerCtor (412810), the destructor body 412850 goes on with the scene 31
class VideoPlayer : public ModalVideoPlayer {
public:
	VideoPlayer() {
		g_ngi->_cursorId = 0;
	}

	~VideoPlayer() override {
		GameLoader_preloadScene(g_ngi->_gameLoader.get(), SC_25, SC_31);
	}
};

// scene25_enableEyeHotspots (412250)
void enableEyeHotspots() {
	g_zoneRight->_objectFlags &= ~0x100;
	g_zoneLeft->_objectFlags &= ~0x100;
	g_eyesFound = 1;
}

// scene25_disableEyeHotspots (412280)
void disableEyeHotspots() {
	g_zoneRight->_objectFlags |= 0x100;
	g_zoneRight->setFlags(4);
	g_zoneLeft->_objectFlags |= 0x100;
	g_zoneLeft->setFlags(4);
	g_eyesFound = 0;
}

// scene25_updateAleshaPriority (4120A0)
void updateAleshaPriority() {
	Movement *movement = g_alesha->currMovement();

	if (movement && movement->_id == MV_AL_TRY_OPEN_CHEST)
		g_alesha->_z = 25;
	else if (g_alesha->getPosX() <= 500 || g_alesha->getPosY() >= 380)
		g_alesha->_z = 15;
	else
		g_alesha->_z = 25;
}

// the eye goes to the next place of its table, after the last one to the first
void moveEye(AniObject *eye, const Common::Point *table) {
	int index = 0;

	// guard: the original runs over the table when the eye stands elsewhere
	while (index < 3 && (table[index].x != eye->pivotX() || table[index].y != eye->pivotY()))
		index++;

	if (index == 3)
		return;

	if (index == 2)
		eye->setPos(table[0].x, table[0].y);
	else
		eye->setPos(table[index + 1].x, table[index + 1].y);
}

// scene25_moveEyes (412100)
void moveEyes() {
	if (g_alesha->pivotX() == 293 && g_alesha->pivotY() == 357)
		moveEye(g_leftEye, kLeftEyePos);
	else if (g_alesha->pivotX() == 278 && g_alesha->pivotY() == 351)
		moveEye(g_rightEye, kRightEyePos);
}

// scene25_checkEyesFinal (4122D0)
void checkEyesFinal() {
	if (g_leftEye->pivotX() == kLeftEyePos[2].x && g_leftEye->pivotY() == kLeftEyePos[2].y) {
		if (g_rightEye->pivotX() == kRightEyePos[2].x && g_rightEye->pivotY() == kRightEyePos[2].y)
			enableEyeHotspots();
	}
}

// scene25_chestDialog (412210)
void chestDialog() {
	if (!g_chest->currMovement() && g_chest->getStaticsId() != ST_SC25_SND_OPEN) {
		runQueueByIdWithAni(nullptr, QU_SC21_CHEST_DIALOG, 0);
		tihon_loadScenePositions(g_tihon, SC_25);
	}
}

// scene25_flickerLights (411FC0)
void flickerLights() {
	const double sine = sin(g_flickerPhase);
	const byte alpha1 = static_cast<byte>(static_cast<int>(sine * g_flickerAmp1 + g_flickerBase1));
	const byte alpha2 = static_cast<byte>(static_cast<int>(sine * g_flickerAmp2 + g_flickerBase2));

	g_flickerPhase = g_flickerStep + g_flickerPhase;

	if (!(g_ngi->_updateTicks % static_cast<uint>(g_flickerPeriod)))
		g_flickerPhase = static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * g_flickerRandom * 0.00003051850947599719 + g_flickerPhase;

	if (g_flickerPhase > 6.28)
		g_flickerPhase = g_flickerPhase - 6.28;

	// guard: the original reads the textures without a test
	if (g_light1->_picture)
		g_light1->_picture->setAlpha(alpha2);

	if (g_light2->_picture)
		g_light2->_picture->setAlpha(alpha1);

	if (g_light3->_picture)
		g_light3->_picture->setAlpha(alpha1);
}

} // End of anonymous namespace

// scene25_initScene (4124E0)
void scene25_initScene(Scene *sc, const Entrance &entrance) {
	// unusedSceneDy (4809AC) = -80 is written and never read
	g_light1 = sc->findPictureObjectById(PIC_SC25_LIGHT1, 0);
	g_light2 = sc->findPictureObjectById(PIC_SC25_LIGHT2, 0);
	g_light3 = sc->findPictureObjectById(PIC_SC25_LIGHT3, 0);
	g_flickerBase1 = 100.0;
	g_flickerAmp1 = 30.0;
	g_flickerBase2 = 50.0;
	g_flickerAmp2 = 30.0;
	g_flickerStep = 0.8;
	g_flickerPhase = 0.0;
	g_flickerRandom = 3.0;
	g_flickerPeriod = 4;
	g_leftEye = sc->findAniObjectById(ANI_SC25_LFEYE, -1);
	g_rightEye = sc->findAniObjectById(ANI_SC25_RTEYE, -1);
	g_chest = sc->findAniObjectById(ANI_SC25_SUNDUK, -1);
	g_vedun = sc->findAniObjectById(ANI_SC25_VEDUN, -1);
	g_beard = sc->findAniObjectById(ANI_SC25_BEARD, -1);
	g_toSc31 = sc->findPictureObjectById(PIC_SC25_TO_SC31, 0);
	g_zoneRight = sc->findPictureObjectById(PIC_SC25_RZ_RIGHT, 0);
	g_zoneLeft = sc->findPictureObjectById(PIC_SC25_RZ_LEFT, 0);

	AniObject *fire1 = sc->findAniObjectById(ANI_SC25_FIRE1, -1);
	AniObject *fire2 = sc->findAniObjectById(ANI_SC25_FIRE2, -1);
	AniObject *fire3 = sc->findAniObjectById(ANI_SC25_FIRE3, -1);

	fire1->startAnimEx(MV_SC25_FIRE1, 10, -1, -1);
	fire2->startAnimEx(MV_SC25_FIRE2, 10, -1, -1);
	fire3->startAnimEx(MV_SC25_FIRE3, 10, -1, -1);

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);
	Scene *previous = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	MctlCompound_getMotionController(compound, 1)->attachObject(g_tihonAni);
	g_ngi->_currentScene = previous;

	g_grid = static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0));
	tihon_setMotion(g_tihon, MctlCompound_getMotionController(compound, 1));
	tihon_setCellGrid(g_tihon, g_grid);
	tihon_clearPositions(g_tihon);

	// the queue of the entrance is chosen here (the loader runs it after doSetScene)
	Entrance &entry = const_cast<Entrance &>(entrance);

	if (sc->findAniObjectById(ANI_SC25_BEARD, -1)->_flags & 4) {
		disableEyeHotspots();
		entry._queueId = QU_SC25_ENTER;
	} else {
		if (g_vedun->_flags & 4) {
			enableEyeHotspots();
			entry._queueId = QU_SC25_ENTER_FR_SAVE_2;
			tihon_loadScenePositions(g_tihon, SC_25);
		} else {
			disableEyeHotspots();
			entry._queueId = QU_SC25_ENTER_FR_SAVE_1;
		}

		if (logicVar_get(kVar_Vedun_nastoyaschij) == 2) {
			g_grid->fillCells(15, 48, 24, 49, 0);
			g_toSc31->_objectFlags |= 0x100;

			return;
		}
	}

	g_toSc31->_objectFlags &= ~0x100;
}

// scene25_handler (412330)
int scene25_handler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage) {
		if (cmd->_cmd == kCmdUnused11) {
			if (cmd->_messageNum == TK_SC25_AL_005) {
				g_grid->fillCells(15, 48, 24, 49, 0);
				g_toSc31->_objectFlags |= 0x100;
			}
		} else if (cmd->_cmd == kCmdPostQueueHead && !g_eyesFound) {
			moveEyes();
			checkEyesFinal();
		}

		return 0;
	}

	if (cmd->_messageNum == kMsgUpdate) {
		updateAleshaPriority();
		tihon_update(g_tihon);

		if (logicVar_get(kVar_Sunduk_sc25) != 1 && g_eyesFound)
			chestDialog();

		if (g_beard->_flags & 4)
			g_beard->setPos(g_chest->pivotX() + 31, g_chest->pivotY() - 1);

		return 0;
	}

	if (cmd->_messageNum != MSG_SHOW_VIDEO)
		return 0;

	video_clearScreen();

	VideoPlayer *player = new VideoPlayer();

	player->_parentObj = nullptr;
	g_ngi->_modalObject = player;

	// the headless recorder cannot time a video: the flag skipIntro ends it at once
	if (!DebugMan.isDebugChannelEnabled(kDebugSkipIntro))
		player->play("movie07.avi");

	return 0;
}

// scene25_update (412320), the frame callback
void scene25_update() {
	if (settings_getDetailLevel() != 1)
		flickerLights();
}

} // End of namespace Popovich

} // End of namespace NGI
