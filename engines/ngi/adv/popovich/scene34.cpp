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
	SC_34 = 941,
	ANI_SC34_SVGOR = 942,
	MV_SC34_SV_TALK = 949,
	PIC_SC34_TO_SC33 = 956,
	PIC_CSR_MOVE = 1128,
	ANI_SC34_ARMOR = 1207,
	MV_SC34_ARMOR = 1208,
	SC_51 = 1292,
	MSG_SHOW_VIDEO = 2507,
	GD_SC34_SV = 2533,
	MSG_SC34_STOPMUSIC = 10054,
	MSG_SC34_STARTMUSIC = 10062
	// consts end
};

AniObject *g_svgor; // 47F314
GridObject *g_guardGrid; // 47F318

// the video modal of movie09 (vtable 4707C8): the scene goes on with SC_51 when it is over
class Scene34VideoPlayer : public ModalVideoPlayer {
public:
	// scene34_videoPlayerCtor (4153A0)
	Scene34VideoPlayer() {
		g_ngi->_cursorId = 0;
	}

	// 4153E0 with the deleting dtor 4153C0
	~Scene34VideoPlayer() override {
		g_ngi->_gameLoader->preloadScene(SC_34, SC_51);
	}
};

// scene34_updateGuard (415280)
void scene34_updateGuard() {
	if (logicVar_get(kVar_Svyatogor) != 0)
		g_guardGrid->_objectFlags &= ~0x100;
}

}

// scene34_updateCursor (415080)
int scene34_updateCursor(int *cursor, int objectId, CObject *arg3) {
	if (objectId == PIC_SC34_TO_SC33 && logicVar_get(kVar_Vyhod_sc34) == 0)
		*cursor = PIC_CSR_MOVE;

	return 0;
}

// scene34_handler (4150B0)
int scene34_handler(Command *cmd) {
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

		scene34_updateGuard();
		g_ngi->_behaviorManager->update();
		return 1;
	}
	case MSG_SHOW_VIDEO: {
		stopAllSoundStreams();
		video_clearScreen();

		Scene34VideoPlayer *player = new Scene34VideoPlayer();

		player->_parentObj = nullptr;

		// the headless recorder cannot time a video: the flag skipIntro ends it at once
		if (!DebugMan.isDebugChannelEnabled(kDebugSkipIntro))
			player->play("movie09.avi");

		g_ngi->_modalObject = player;
		return 0;
	}
	case MSG_SC34_STOPMUSIC:
		stopAllSoundStreams();
		music_setTrackEnabled(0, false);
		music_setTrackEnabled(1, false);
		return 0;
	case MSG_SC34_STARTMUSIC:
		music_setTrackEnabled(0, false);
		music_setTrackEnabled(1, true);
		return 0;
	default:
		return 0;
	}
}

// scene34_initScene (4152A0)
void scene34_initScene(Scene *sc) {
	g_svgor = sc->findAniObjectById(ANI_SC34_SVGOR, -1);
	g_guardGrid = static_cast<PopScene *>(sc)->getGridObjectById(GD_SC34_SV);

	// unusedSceneDy (4809AC) is only written (resetGlobals_4809A8)
	if (logicVar_get(kVar_Svyatogor) != 0) {
		g_svgor->show1(645, 410, MV_SC34_SV_TALK, 0);

		AniObject *armor = sc->findAniObjectById(ANI_SC34_ARMOR, -1);

		armor->show1(599, 430, MV_SC34_ARMOR, 0);
		armor->_z = 200;
		music_setTrackEnabled(0, false);
		music_setTrackEnabled(1, true);
	}

	if (logicVar_get(kVar_Vyhod_sc34) == 0)
		logicVar_set(kVar_Vyhod_sc34, 1);

	if (logicVar_get(kVar_Svyatogor) == 5)
		logicVar_set(kVar_Vyhod_sc34, 0);
}

} // End of namespace Popovich

} // End of namespace NGI
