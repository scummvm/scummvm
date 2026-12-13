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

#include <math.h>

#include "common/debug.h"

#include "ngi/ngi.h"
#include "ngi/debugchannels.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"
#include "ngi/adv/popovich/scenehelp5.h"

namespace NGI {

namespace Popovich {

int g_krukSelected = 0; // 47F8A0: ANI_INV_KRUK was the selected item

namespace {

enum {
	// consts begin
	ANI_TIHON = 400,
	ST_TIH_S = 1056,
	MSG_TIHON_OUT = 1264,
	SC_51 = 1292,
	PIC_SC51_LIGHT_WHITE = 1301,
	ANI_SC51_ROAD = 1311,
	ST_SC51_ROAD_SHOW2 = 1314,
	QU_SC51_ENTER = 1316,
	ANI_INV_FISHINGPOLE = 1320,
	ANI_INV_POLE = 1323,
	ANI_SC51_RING = 1336,
	ANI_INV_KRUK = 1359,
	PIC_SC51_LIGHT_VIOLET = 1450,
	TK_SC51_TIH_002_7 = 2218,
	TK_SC51_TIH_003_7 = 2219,
	TK_SC51_TIH_002_9 = 2220,
	TK_SC51_TIH_003_9 = 2221,
	MSG_SHOW_VIDEO = 2507,
	PIC_SC51_HRS_BGR = 2530,
	PIC_CSR_SML_8 = 7506
	// consts end
};

// The state of Леший_болотный that the whistle gives: "Уже отдал свисток"
const char kState_UzheOtdalSvistok[] = "\xD3\xE6\xE5 \xEE\xF2\xE4\xE0\xEB \xF1\xE2\xE8\xF1\xF2\xEE\xEA";

// The positions of the violet lights (41CED0: 47F730..47F7B4)
const int kLightCount = 17;
const int kLightPos[kLightCount][2] = {
	{ 12, 182 }, { 131, 261 }, { 228, 296 }, { 218, 306 }, { 426, 212 }, { 483, 195 },
	{ 612, 257 }, { 663, 224 }, { 733, 306 }, { 768, 359 }, { 720, 419 }, { 777, 519 },
	{ 558, 476 }, { 549, 486 }, { 179, 464 }, { 165, 468 }, { 18, 443 }
};

PictureObject *s_lightWhite; // 47F7B8
PictureObject *s_lightViolet; // 47F7BC
PictureObject *s_lights[kLightCount]; // 47F7C0: the clones of the violet light
PictureObject *s_horseBackground; // 47F808
AniObject *s_ring; // 47F804
MotionController *s_motion; // 47F80C
double s_flickerBase; // 47F810
double s_flickerAmp; // 47F818
double s_flickerStep; // 47F820
double s_flickerPhase; // 47F828
double s_flickerJitter; // 47F830
int s_flickerPeriod; // 47F838

// scene51_videoPlayerCtor (41D6F0), scalar deleting dtor (41D710), dtor (41D730): the scene
// changes when the movie is over
class Scene51VideoPlayer : public ModalVideoPlayer {
public:
	Scene51VideoPlayer() {
		g_ngi->_cursorId = 0;
	}

	~Scene51VideoPlayer() override {
		// guard: the player is deleted with the engine when the game ends
		if (!g_ngi->shouldQuit())
			gameLoaderPreloadScene(SC_51, QU_SC51_ENTER);
	}
};

// scene51_flickerLight (41D040): the phase advances for every picture
void scene51_flickerLight(PictureObject *picture) {
	const int value = static_cast<int>(sin(s_flickerPhase) * s_flickerAmp + s_flickerBase);

	s_flickerPhase = s_flickerStep + s_flickerPhase;

	if (!(static_cast<uint32>(g_ngi->_updateTicks) % static_cast<uint32>(s_flickerPeriod)))
		s_flickerPhase = static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * s_flickerJitter * 0.00003051850947599719 + s_flickerPhase;

	if (s_flickerPhase > 6.28)
		s_flickerPhase = s_flickerPhase - 6.28;

	if (picture && picture->getTexture())
		picture->getTexture()->setAlpha(static_cast<byte>(value));
}

} // End of anonymous namespace

// scene51_updateCursor (41D0F0): the road shows a small arrow cursor
int scene51_updateCursor(int *cursor, int objectId, CObject *arg3) {
	if (objectId == ANI_SC51_ROAD && arg3) {
		if (static_cast<AniObject *>(arg3)->_staticsId == ST_SC51_ROAD_SHOW2)
			*cursor = PIC_CSR_SML_8;
	}

	return 0;
}

// scene51_flickerLights (41D120)
void scene51_flickerLights() {
	for (int i = 0; i < kLightCount; i++)
		scene51_flickerLight(s_lights[i]);

	scene51_flickerLight(s_lightWhite);
}

// fishingPole_combineInventory (41D960): the hook and then the pole make the fishing pole
void fishingPole_combineInventory() {
	Inventory2 *inventory = getGameLoaderInventory();

	if (inventory->getSelectedItemId() == ANI_INV_KRUK) {
		g_krukSelected = 1;
	} else if (!g_krukSelected) {
		return;
	}

	if (inventory->getSelectedItemId() == ANI_INV_POLE) {
		inventory_joinItems(ANI_INV_KRUK, ANI_INV_POLE, ANI_INV_FISHINGPOLE);
		g_krukSelected = 0;
	} else if (g_krukSelected) {
		if (inventory->getSelectedItemId() != ANI_INV_KRUK)
			g_krukSelected = 0;
	}
}

// scene51_handler (41D150)
int scene51_handler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	if (cmd->_messageNum == kMsgUpdate) {
		fishingPole_combineInventory();
		tihon_update(g_tihon);

		return 0;
	}

	if (cmd->_messageNum != MSG_TIHON_OUT) {
		if (cmd->_messageNum == MSG_SHOW_VIDEO) {
			video_clearScreen();

			Scene51VideoPlayer *player = new Scene51VideoPlayer();

			player->_parentObj = nullptr;
			g_ngi->_modalObject = player;

			// the headless recorder cannot time a video: the flag skipIntro ends it at once
			if (!DebugMan.isDebugChannelEnabled(kDebugSkipIntro))
				player->play("movie10.avi");
		}

		return 0;
	}

	int talk;

	if (g_alesha->getPos().x == 301 && g_alesha->getPos().y == 347)
		talk = g_tihonAni->getPosX() <= s_ring->getPos().x ? TK_SC51_TIH_002_9 : TK_SC51_TIH_002_7;
	else
		talk = g_tihonAni->getPosX() <= s_ring->getPos().x ? TK_SC51_TIH_003_9 : TK_SC51_TIH_003_7;

	Command *say = new Command();

	say->_cmd = kCmdUnused11;
	say->_parentId = ANI_TIHON;
	say->_param = -1;
	say->_messageNum = talk;
	say->_wait = 1;
	say->_excFlags = 2;

	if (g_tihon->_walking) {
		const int targetX = g_tihon->_targetX;
		const int targetY = g_tihon->_targetY;
		Movement *movement = g_tihonAni->currMovement();

		// guard: the movement has no statics at its end
		if (movement && movement->_nextStatic) {
			const int endStatics = movement->_nextStatic->_id & 0xFFFF;
			const Common::Point size = movement->getMovementSize(1, endStatics);

			g_tihonAni->setStatic(endStatics);

			const int y = g_tihonAni->getPos().y - size.y;

			g_tihonAni->setPos(g_tihonAni->getPos().x - size.x, y);
		}

		tihon_startWalk(g_tihon, targetX, targetY, ST_TIH_S, say, nullptr);
	} else {
		say->postMessage();
	}

	return 0;
}

// scene51_initScene (41D400)
void scene51_initScene(Scene *sc) {
	s_ring = sc->findAniObjectById(ANI_SC51_RING, -1);
	s_lightWhite = sc->findPictureObjectById(PIC_SC51_LIGHT_WHITE, 0);
	s_lightViolet = sc->findPictureObjectById(PIC_SC51_LIGHT_VIOLET, 0);

	const Bitmap *bitmap = s_lightViolet ? s_lightViolet->getTexture()->getPixelData() : nullptr;

	if (bitmap) {
		for (int i = 0; i < kLightCount; i++) {
			PictureObject *light = new PictureObject(new Bitmap(*bitmap));

			light->_z = s_lightViolet->_z;
			light->setPos(kLightPos[i][0], kLightPos[i][1]);
			light->setHome(kLightPos[i][0], kLightPos[i][1]);
			light->setFlags(s_lightViolet->_flags);
			light->getTexture()->setFlag1(true);
			sc->addPicture(light);
			s_lights[i] = light;
		}
	} else {
		for (int i = 0; i < kLightCount; i++)
			s_lights[i] = nullptr;
	}

	s_flickerBase = 180.0;
	s_flickerAmp = 50.0;
	s_flickerStep = 0.4;
	s_flickerPhase = 0.0;
	s_flickerJitter = 3.0;
	s_flickerPeriod = 4;
	g_krukSelected = 0;

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);
	Scene *previous = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	MctlCompound_getMotionController(compound, 1)->attachObject(g_tihonAni);
	g_ngi->_currentScene = previous;

	s_motion = MctlCompound_getMotionController(compound, 1);
	tihon_setMotion(g_tihon, s_motion);
	tihon_setCellGrid(g_tihon, static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0)));
	tihon_loadScenePositions(g_tihon, SC_51);

	if (logicVar_get(kVar_Leshij_bolotnyj) == logicVar_getState(kVar_Leshij_bolotnyj, kState_UzheOtdalSvistok)) {
		music_setTrackEnabled(0, false);
		music_setTrackEnabled(1, false);
		music_setTrackEnabled(2, true);
	}

	s_horseBackground = sc->findPictureObjectById(PIC_SC51_HRS_BGR, 0);
	s_horseBackground->_flags &= ~4;
}

} // End of namespace Popovich

} // End of namespace NGI
