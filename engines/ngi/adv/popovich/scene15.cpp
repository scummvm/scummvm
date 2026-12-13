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
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"
#include "ngi/adv/popovich/popovich.h"

namespace NGI {

namespace Popovich {

namespace {

enum {
	MSG_SHOW_VIDEO = 2507,
	ANI_SC15_LZHE_VEDUN = 5126,
	ST_SC15_LZHE_SHUT = 5128,
	MV_SC15_LZHE_ARM = 5131,
	ANI_SC15_SOVA = 5147,
	MV_SC15_SOVA = 5148,
	PIC_SC15_LIGHT1 = 5155,
	PIC_SC15_SHADOW = 5157,
	TK_SC15_HRS_001 = 6868,
	PIC_SC15_LIGHT2 = 7104,
	PIC_SC15_LIGHT3 = 7105,
	QU_SC15_TALK = 7222,
	MSG_START_TK_LZHE = 7223,
	MSG_STOP_HORSE = 7523,
	PIC_SC15_HORSE_BGR = 7524
};

// the globals 47ED98 to 47EDF0
PictureObject *scene15_light1; // 47ED98
PictureObject *scene15_light2; // 47ED9C
PictureObject *scene15_light3; // 47EDA0
PictureObject *scene15_shadow; // 47EDA4
AniObject *scene15_seerAni; // 47EDA8
AniObject *scene15_owlAni; // 47EDAC
double scene15_amp1; // 47EDB0
double scene15_amp2; // 47EDB8
double scene15_phase; // 47EDC0
double scene15_step; // 47EDC8
double scene15_base1; // 47EDD0
double scene15_base2; // 47EDD8
double scene15_jitter; // 47EDE0
int scene15_jitterEvery; // 47EDE8
PictureObject *scene15_horsePic; // 47EDEC
int scene15_owlFrame; // 47EDF0

// scene15_video_ctor (40D630), scene15_video_init (40D6F0): the video modal (vtable 470608)
class Scene15Video : public ModalVideoPlayer {
public:
	Scene15Video();

	bool init(int counterdiff) override;
};

}

// scene15_flickerLights (40D150)
static void scene15_flickerLights() {
	const double value = sin(scene15_phase);
	const byte alpha1 = static_cast<byte>(static_cast<int64>(value * scene15_amp1 + scene15_base1));
	const byte alpha2 = static_cast<byte>(static_cast<int64>(value * scene15_amp2 + scene15_base2));

	scene15_phase = scene15_step + scene15_phase;

	if (!(static_cast<uint>(g_ngi->_updateTicks) % static_cast<uint>(scene15_jitterEvery)))
		scene15_phase = g_ngi->_rnd.getRandomNumber(32767) * scene15_jitter * 0.00003051850947599719 + scene15_phase;

	if (scene15_phase > 6.28)
		scene15_phase = scene15_phase - 6.28;

	scene15_light1->_picture->setAlpha(alpha2);
	scene15_light2->_picture->setAlpha(alpha1);
	scene15_light3->_picture->setAlpha(alpha1);
}

// scene15_owlBlink (40D230)
static void scene15_owlBlink() {
	const uint elapsed = g_ngi->_updateTicks - scene15_owlFrame;

	if ((scene15_owlAni->_flags & 4) || elapsed <= 0x64) {
		if ((scene15_owlAni->_flags & 4) && elapsed > 0x19) {
			scene15_owlAni->hide();
			scene15_owlFrame = g_ngi->_updateTicks;
		}
	} else {
		scene15_owlAni->show1(660, 32, MV_SC15_SOVA, 0);
		scene15_owlFrame = g_ngi->_updateTicks;
	}
}

// scene15_fakeSeerPose (40D2A0)
static void scene15_fakeSeerPose() {
	if (logicVar_get(kVar_Lzhe_vedun) == 2)
		g_ngi->_behaviorManager->enableAni(scene15_seerAni, ST_SC15_LZHE_SHUT, MV_SC15_LZHE_ARM, 1);
	else
		g_ngi->_behaviorManager->enableAni(scene15_seerAni, ST_SC15_LZHE_SHUT, MV_SC15_LZHE_ARM, 0);
}

// scene15_video_ctor (40D630)
Scene15Video::Scene15Video() {
	scene15_horsePic->_z = -50;
	scene15_horsePic->setPos(g_ngi->_sceneRect.left, g_ngi->_sceneRect.top);
	scene15_horsePic->setFlags(scene15_horsePic->_flags | 4);
}

// scene15_video_init (40D6F0)
bool Scene15Video::init(int counterdiff) {
	if (!ModalVideoPlayer::init(counterdiff)) {
		delete this;

		g_horse = new Horse();
		g_horse->startTalk(-1, TK_SC15_HRS_001, scene15_horsePic->_id);
	}

	return true;
}

// sceneHandler15 (40D300)
int sceneHandler15(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_STOP_HORSE:
		scene15_horsePic->_flags &= ~4;
		return 0;

	case MSG_START_TK_LZHE:
		if (!logicVar_get(kVar_Vedun))
			Horse::runQueueCopy(QU_SC15_TALK, 0);

		return 0;

	case kMsgUpdate:
		if (settings_getDetailLevel() != 1)
			scene15_flickerLights();

		tihon_update(g_tihon);
		scene15_fakeSeerPose();
		scene15_owlBlink();
		return 0;

	case MSG_SHOW_VIDEO: {
		stopAllSoundStreams();
		video_clearScreen();

		Scene15Video *video = new Scene15Video();

		video->_parentObj = nullptr;
		g_ngi->_modalObject = video;

		scene_playVideo(video, "movie02.avi");

		return 0;
	}

	default:
		return 0;
	}
}

// scene15_initScene (40D480)
void scene15_initScene(Scene *sc) {
	scene15_light1 = sc->findPictureObjectById(PIC_SC15_LIGHT1, 0);
	scene15_light2 = sc->findPictureObjectById(PIC_SC15_LIGHT2, 0);
	scene15_light3 = sc->findPictureObjectById(PIC_SC15_LIGHT3, 0);
	scene15_shadow = sc->findPictureObjectById(PIC_SC15_SHADOW, 0);
	scene15_base1 = 180.0;
	scene15_base2 = 180.0;
	scene15_amp1 = 30.0;
	scene15_amp2 = 30.0;
	scene15_step = 0.8;
	scene15_phase = 0.0;
	scene15_jitter = 3.0;
	scene15_jitterEvery = 4;
	scene15_seerAni = sc->findAniObjectByCopy(ANI_SC15_LZHE_VEDUN, -1);
	scene15_owlAni = sc->findAniObjectByCopy(ANI_SC15_SOVA, -1);

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);
	MotionController *motion = MctlCompound_getMotionController(compound, 1);

	tihon_setMotion(g_tihon, motion);
	tihon_setCellGrid(g_tihon, static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0)));
	tihon_loadScenePositions(g_tihon, sc->_sceneId);

	Scene *previous = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	motion->attachObject(g_tihonAni);
	g_ngi->_currentScene = previous;

	scene15_horsePic = sc->findPictureObjectById(PIC_SC15_HORSE_BGR, 0);
	scene15_horsePic->_flags &= ~4;
}

} // End of namespace Popovich

} // End of namespace NGI
