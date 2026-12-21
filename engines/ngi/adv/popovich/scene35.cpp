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
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/motion.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"

namespace NGI {

namespace Popovich {

namespace {

enum {
	// consts begin
	SC_35 = 846,
	PIC_SC35_LIGHT = 848,
	ANI_SC35_FIRE = 855,
	MV_SC35_FIRE = 856,
	MV_SC35_SMOKE = 859,
	ANI_SC35_SMOKE = 912,
	SC_34 = 941,
	ANI_SC35_CART = 1256,
	MSG_SHOW_VIDEO = 2507,
	PIC_SC35_HRS_BGR = 7528
	// consts end
};

AniObject *g_fire; // 47F320
AniObject *g_smoke; // 47F324
AniObject *g_cart; // 47F328
PictureObject *g_light; // 47F32C
double g_lightBase; // 47F330
double g_lightAmplitude; // 47F338
double g_lightStep; // 47F340
double g_lightPhase; // 47F348
double g_lightJump; // 47F350
int g_lightPeriod; // 47F358
PictureObject *g_hrsBgr; // 47F35C

// the video modal of movie08 (vtable 4707EC): the scene goes on with SC_34 when it is over
class Scene35VideoPlayer : public ModalVideoPlayer {
public:
	// scene35_videoPlayerCtor (4158F0)
	Scene35VideoPlayer() {
		g_ngi->_cursorId = 0;
	}

	// scene35_videoPlayerDtor (415930) with the deleting dtor 415910
	~Scene35VideoPlayer() override {
		g_ngi->_gameLoader->preloadScene(SC_35, SC_34);
	}
};

// scene35_openPassage (4154E0)
void scene35_openPassage(Scene *scene) {
	MctlCompound *compound = getSc2MctlCompoundBySceneId(scene->_sceneId);
	MctlGrid *grid = static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0));

	grid->fillCells(21, 38, 24, 45, 0);
}

// scene35_flickerLight (415440): the light of the fire flickers
void scene35_flickerLight() {
	const int alpha = static_cast<int>(sin(g_lightPhase) * g_lightAmplitude + g_lightBase);

	g_lightPhase = g_lightStep + g_lightPhase;

	if (!(static_cast<uint>(g_ngi->_updateTicks) % static_cast<uint>(g_lightPeriod)))
		g_lightPhase = static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * g_lightJump * 0.00003051850947599719 + g_lightPhase;

	if (g_lightPhase > 6.28)
		g_lightPhase = g_lightPhase - 6.28;

	g_light->_picture->setAlpha(static_cast<byte>(alpha));
}

}

// scene35_update (415510): the thunk of scene35_flickerLight
void scene35_update() {
	scene35_flickerLight();
}

// scene35_handler (415520)
int scene35_handler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgUpdate: {
		const Common::Rect &rc = g_ngi->_sceneRect;

		if (g_heroAni) {
			if (g_heroAni->getPos().x < rc.left + 200)
				g_ngi->_currentScene->_x = -300 - rc.left + g_heroAni->getPos().x;

			if (g_heroAni->getPos().x > rc.right - 200)
				g_ngi->_currentScene->_x = 300 - rc.right + g_heroAni->getPos().x;
		}

		tihon_update(g_tihon);
		return 1;
	}
	case 109:
		if (static_cast<uint>(logicVar_get(kVar_Svyatogor)) < 2) {
			g_cart->hide();
			logicVar_set(kVar_Tihon, 7);
			logicVar_set(kVar_Cygan, 2);
			logicVar_set(kVar_Svyatogor, 2);
			scene35_openPassage(g_ngi->_currentScene);
		}
		return 0;
	case MSG_SHOW_VIDEO: {
		video_clearScreen();

		Scene35VideoPlayer *player = new Scene35VideoPlayer();

		player->_parentObj = nullptr;

		// the headless recorder cannot time a video: the flag skipIntro ends it at once
		if (!DebugMan.isDebugChannelEnabled(kDebugSkipIntro))
			player->play("movie08.avi");

		g_ngi->_modalObject = player;
		return 0;
	}
	default:
		return 0;
	}
}

// scene35_initScene (415700)
void scene35_initScene(Scene *sc) {
	g_cart = sc->findAniObjectById(ANI_SC35_CART, -1);
	g_fire = sc->findAniObjectById(ANI_SC35_FIRE, -1);
	g_fire->startAnimEx(MV_SC35_FIRE, 10, -1, -1);

	if (settings_getDetailLevel() != 1) {
		g_smoke = sc->findAniObjectById(ANI_SC35_SMOKE, -1);
		g_smoke->startAnimEx(MV_SC35_SMOKE, 11, -1, -1);
	}

	g_light = sc->findPictureObjectById(PIC_SC35_LIGHT, 0);
	g_lightBase = 180.0;
	g_lightAmplitude = 50.0;
	g_lightStep = 0.8;
	g_lightPhase = 0.0;
	g_lightJump = 3.0;
	g_lightPeriod = 4;

	// unusedSceneDy (4809AC) is only written (resetGlobals_4809A8)
	if (logicVar_get(kVar_Svyatogor) <= 1) {
		logicVar_set(kVar_Perehod_k_Yage, 1);
	} else {
		g_cart->hide();
		scene35_openPassage(sc);
		logicVar_set(kVar_Perehod_k_Yage, 2);
	}

	logicVar_set(kVar_Tihon, 7);

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);
	Scene *current = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	MctlCompound_getMotionController(compound, 1)->attachObject(g_tihonAni);
	g_ngi->_currentScene = current;

	tihon_setMotion(g_tihon, MctlCompound_getMotionController(compound, 1));
	tihon_setCellGrid(g_tihon, static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0)));
	tihon_loadScenePositions(g_tihon, SC_35);
	g_hrsBgr = sc->findPictureObjectById(PIC_SC35_HRS_BGR, 0);
	g_hrsBgr->_flags &= ~4;
}

} // End of namespace Popovich

} // End of namespace NGI
