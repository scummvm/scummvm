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
	ANI_ALESHA = 317,
	ANI_INV_JEWEL = 379,
	ST_TIH_S = 1056,
	MV_TIH_ST_S = 1132,
	MV_TIH_ST_NW = 1135,
	MSG_SHOW_VIDEO = 2507,
	ANI_SC_11_KOROB = 5000,
	ANI_SC11_DOOR_CLOSED = 5001,
	ANI_SC11_BABKA = 5005,
	ANI_SC11_TETKA = 5022,
	MV_SC11_TET_TALK = 5023,
	ST_SC11_TET_LF = 5024,
	MV_SC11_TET_BEGIN = 5025,
	ST_SC11_TET_FW = 5026,
	ANI_SC11_DOG = 5031,
	ANI_SC11_HOZ = 5041,
	ANI_SC11_LUBAVA = 5048,
	ST_SC11_LUB_ST = 5051,
	MV_SC11_LUB_OPEN = 5059,
	ST_SC11_LUB_CLOSED = 5060,
	ST_SC11_LUB_OPENED = 5061,
	MV_SC11_DOOR_CLOSED = 5064,
	PIC_SC11_SAMOVAR = 5066,
	ANI_SC11_DOOR_OPENED = 5072,
	ANI_SC11_WINDOW_OPENED = 5075,
	MV_AL_THROW_NUT = 5090,
	ANI_INV_SAP_DOG = 5109,
	ANI_SC11_SC14 = 5163,
	MV_SC11_SC14 = 5164,
	ANI_SC11_SC13 = 5166,
	ANI_SC11_SC16 = 5169,
	MV_SC11_SC16 = 5170,
	MV_SC11_SAPOG_TET = 5363,
	ANI_SC11_SAPOG_TET = 5364,
	SND_11_018 = 5978,
	SC_11 = 6087,
	ANI_SC11_NUT = 6236,
	MV_SC11_NUT = 6237,
	TK_SC11_HRS = 6811,
	QU_SC11_TIH_3 = 7011,
	QU_SC11_TIH_4 = 7012,
	ANI_SC11_COVER = 7073,
	MV_SC11_COVER = 7074,
	ANI_INV_JEWELS = 7076,
	MSG_TAKE_JWL = 7090,
	MV_AL_ENTER_SC13 = 7097,
	MSG_TIH_TALK = 7303,
	ANI_INV_SAP_TET = 7394,
	ANI_INV_SAPS = 7438,
	QU_SC11_TALK_1 = 7483,
	QU_SC11_TALK_2 = 7484,
	QU_SC11_TAKE_JWL = 7512,
	PIC_SC11_HORSE_BGR = 7522,
	MSG_STOP_HORSE = 7523
};

// the globals 47ECA8 to 47ECD8
AniObject *scene11_tetkaAni; // 47ECA8
AniObject *scene11_sapogTetAni; // 47ECAC
AniObject *scene11_dogAni; // 47ECB0
AniObject *scene11_nutAni; // 47ECB4
AniObject *scene11_korobAni; // 47ECB8
AniObject *scene11_lubavaAni; // 47ECBC
AniObject *scene11_hozAni; // 47ECC0
AniObject *scene11_babkaAni; // 47ECC4
PictureObject *scene11_samovarPic; // 47ECC8
MctlGrid *scene11_cellGrid; // 47ECCC
MotionController *scene11_tihonMotion; // 47ECD0
int scene11_unused; // 47ECD4
PictureObject *scene11_horsePic; // 47ECD8

// scene11_video_ctor (40B730), scene11_video_init (40B860): the video modal (vtable 4705C4)
class Scene11Video : public ModalVideoPlayer {
public:
	Scene11Video();
	~Scene11Video() override;

	bool init(int counterdiff) override;
};

}

// scene11_updateZ (40AA20)
static void scene11_updateZ() {
	if (g_alesha->getPosY() >= 420)
		scene11_korobAni->_z = 2;
	else
		scene11_korobAni->_z = -2;

	if (!logicVar_get(kVar_Yarmarka))
		g_tihonAni->_z = 100;

	scene11_hozAni->_z = 100;

	Movement *mov = g_alesha->currMovement();

	if (mov && mov->_id == MV_AL_ENTER_SC13 && mov->_curFrame >= 6)
		scene11_hozAni->_z = -2;
}

// scene11_followNutThrow (40AAA0)
static void scene11_followNutThrow() {
	Movement *mov = g_alesha->currMovement();

	if (!mov || mov->_id != MV_AL_THROW_NUT)
		return;

	switch (mov->_curFrame - 10) {
	case 0:
		scene11_nutAni->show1(313, 303, MV_SC11_NUT, 0);
		break;

	case 1:
		scene11_nutAni->setPos(273, 208);
		break;

	case 2:
		scene11_nutAni->setPos(218, 156);
		break;

	case 3:
		scene11_nutAni->setPos(253, 164);
		break;

	case 4:
		scene11_nutAni->setPos(353, 286);
		break;

	case 5:
		scene11_nutAni->hide();
		break;

	default:
		break;
	}
}

// scene11_updateWalkCells (40AB80)
static void scene11_updateWalkCells() {
	Scene *scene = g_ngi->_currentScene;

	if (scene11_lubavaAni->_flags & 4) {
		const int staticsId = scene11_lubavaAni->_staticsId;

		if (staticsId == ST_SC11_LUB_ST) {
			scene11_cellGrid->fillCells(9, 46, 12, 52, 1);
		} else if (staticsId == ST_SC11_LUB_CLOSED || staticsId == ST_SC11_LUB_OPENED) {
			scene11_cellGrid->fillCells(9, 46, 12, 52, 0);

			if (!(scene->findAniObjectByCopy(ANI_SC11_DOOR_CLOSED, -1)->_flags & 4)) {
				scene->findAniObjectByCopy(ANI_SC11_DOOR_OPENED, -1)->hide();
				scene->findAniObjectByCopy(ANI_SC11_DOOR_CLOSED, -1)->show1(207, 380, MV_SC11_DOOR_CLOSED, 0);
			}
		}
	}

	if (!(scene->findAniObjectByCopy(ANI_SC_11_KOROB, -1)->_flags & 4)) {
		scene11_cellGrid->fillCells(16, 50, 19, 50, 0);
		scene11_cellGrid->fillCells(14, 46, 21, 49, 0);
	}
}

// scene11_tetkaReaction (40AC90)
static void scene11_tetkaReaction() {
	MessageQueue *queue = g_alesha->getMessageQueue();

	if (!queue)
		return;

	// guard: the original reads the last command of an empty queue
	if (!queue->getCount())
		return;

	const uint last = queue->getCount() - 1;
	Command *cmd = queue->getCommandByIndex(last);

	if (!cmd)
		return;

	if (cmd->_cmd != kCmdObjectInteraction || cmd->_x != ANI_SC11_SAPOG_TET || cmd->_y != 0)
		return;

	g_ngi->_behaviorManager->enableAni(scene11_tetkaAni, ST_SC11_TET_LF, MV_SC11_TET_BEGIN, 0);
	g_ngi->_behaviorManager->enableAni(scene11_tetkaAni, ST_SC11_TET_FW, MV_SC11_TET_BEGIN, 0);

	Movement *mov = scene11_tetkaAni->currMovement();

	if (mov && mov->_id == MV_SC11_TET_BEGIN) {
		scene11_tetkaAni->stopQueue();
		scene11_tetkaAni->show1(1055, 354, MV_SC11_TET_TALK, 0);
		scene11_sapogTetAni->show1(1085, 351, MV_SC11_SAPOG_TET, 0);
	}
}

// scene11_checkJewelItems (40AD80)
static void scene11_checkJewelItems() {
	Inventory2 *inventory = getGameLoaderInventory();

	if (static_cast<uint16>(inventory->getCountItemsWithId(ANI_INV_JEWEL)) == 2)
		inventory_joinItems(ANI_INV_JEWEL, ANI_INV_JEWEL, ANI_INV_JEWELS);

	if (logicVar_get(kVar_Lyubava)) {
		if (logicVar_get(kVar_Lyubava) == 3) {
			if (static_cast<uint16>(inventory->getCountItemsWithId(ANI_INV_JEWELS)) == 1) {
				logicVar_set(kVar_Lyubava, 1);
				logicVar_set(kVar_Babka, 2);
			}
		}
	} else if (static_cast<uint16>(inventory->getCountItemsWithId(ANI_INV_JEWEL)) == 1) {
		logicVar_set(kVar_Lyubava, 3);
	}
}

// scene11_checkSapItems (40AE30)
static void scene11_checkSapItems() {
	Inventory2 *inventory = getGameLoaderInventory();

	if (static_cast<uint16>(inventory->getCountItemsWithId(ANI_INV_SAP_DOG)) == 1) {
		if (static_cast<uint16>(inventory->getCountItemsWithId(ANI_INV_SAP_TET)) == 1)
			inventory_joinItems(ANI_INV_SAP_DOG, ANI_INV_SAP_TET, ANI_INV_SAPS);
	}
}

// scene11_video_ctor (40B730)
Scene11Video::Scene11Video() {
	scene11_horsePic->_z = -50;
	scene11_horsePic->setPos(g_ngi->_sceneRect.left, g_ngi->_sceneRect.top);
	scene11_horsePic->setFlags(scene11_horsePic->_flags | 4);

	scene11_tetkaAni->stopMovement();
	clearMessages();
	sound_stopById(SND_11_018);

	// dialogCursorId (47D454) = 0: the cursor of the dialogs, not used here
}

// the destructor (40B800)
Scene11Video::~Scene11Video() {
	sound_stopById(SND_11_018);
}

// scene11_video_init (40B860)
bool Scene11Video::init(int counterdiff) {
	if (!ModalVideoPlayer::init(counterdiff)) {
		delete this;

		g_horse = new Horse();
		g_horse->startTalk(-1, TK_SC11_HRS, PIC_SC11_HORSE_BGR);
	}

	return true;
}

// sceneHandler11 (40AE80)
int sceneHandler11(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_TAKE_JWL:
		if (!(scene11_hozAni->_flags & 4))
			return 0;

		if (logicVar_get(kVar_Hozyain_balagana) != 1)
			return 0;

		{
			MessageQueue *queue = g_ngi->_currentScene->findMessageQueue(QU_SC11_TAKE_JWL);

			if (!queue)
				return 0;

			g_alesha->setFlags(g_alesha->_flags & 0xFEFF);

			Command *interaction = new Command();

			interaction->_cmd = kCmdObjectInteraction;
			interaction->_wait = 1;
			interaction->_parentId = ANI_ALESHA;
			interaction->_param = 0;
			interaction->_x = ANI_SC11_HOZ;
			interaction->_y = 0;
			interaction->_invId = 0;
			interaction->_z = 1;
			queue->addCommandToEnd(interaction);

			queue->setFlags(queue->getFlags() & 0xFE);
		}

		return 0;

	case kMsgUpdate: {
		const Common::Rect &rc = g_ngi->_sceneRect;

		if (g_heroAni) {
			if (g_heroAni->getPosX() < rc.left + 200)
				g_ngi->_currentScene->_x = -300 - rc.left + g_heroAni->getPosX();

			if (g_heroAni->getPosX() > rc.right - 200)
				g_ngi->_currentScene->_x = 300 - rc.right + g_heroAni->getPosX();
		}

		if (logicVar_get(kVar_Yarmarka) == 1) {
			tihon_update(g_tihon);
			g_ngi->_behaviorManager->enableAni(g_tihonAni, ST_TIH_S, QU_SC11_TIH_3, 1);
			g_ngi->_behaviorManager->enableAni(g_tihonAni, ST_TIH_S, QU_SC11_TIH_4, 1);
		}

		scene11_updateZ();
		scene11_updateWalkCells();
		scene11_tetkaReaction();
		scene11_followNutThrow();
		scene11_checkSapItems();
		scene11_checkJewelItems();

		return 1;
	}

	case MSG_SHOW_VIDEO: {
		video_clearScreen();

		Scene11Video *video = new Scene11Video();

		video->_parentObj = nullptr;
		g_ngi->_modalObject = video;

		scene_playVideo(video, "movie01.avi");

		stopAllSoundStreams();
		music_setTrackEnabled(0, false);
		music_setTrackEnabled(1, true);

		return 0;
	}

	case MSG_TIH_TALK:
		if (logicVar_get(kVar_Yarmarka))
			Horse::runQueueCopy(QU_SC11_TALK_2, 200);
		else
			Horse::runQueueCopy(QU_SC11_TALK_1, 100);

		return 0;

	case MSG_STOP_HORSE:
		scene11_horsePic->_flags &= ~4;
		return 0;

	default:
		return 0;
	}
}

// scene11_initScene (40B1D0)
void scene11_initScene(Scene *sc) {
	if (logicVar_get(kVar_Alesha)) {
		if (logicVar_get(kVar_Yarmarka) == 1) {
			music_setTrackEnabled(0, false);
			music_setTrackEnabled(1, false);
			music_setTrackEnabled(2, true);
		}
	} else {
		music_playTrack(0);
	}

	if (!logicVar_get(kVar_Hozyain_balagana))
		logicVar_set(kVar_Hozyain_balagana, 2);

	if (!logicVar_get(kVar_Sapog_u_sobaki))
		logicVar_set(kVar_Sapog_u_sobaki, 1);

	if (!logicVar_get(kVar_Korobejnik))
		logicVar_set(kVar_Korobejnik, 1);

	if (!logicVar_get(kVar_Babka))
		logicVar_set(kVar_Babka, 2);

	if (!logicVar_get(kVar_Nozhki_visyachie))
		logicVar_set(kVar_Nozhki_visyachie, 3);

	if (!logicVar_get(kVar_Alesha))
		logicVar_set(kVar_Alesha, 1);

	scene11_tetkaAni = sc->findAniObjectByCopy(ANI_SC11_TETKA, -1);
	scene11_dogAni = sc->findAniObjectByCopy(ANI_SC11_DOG, -1);
	scene11_sapogTetAni = sc->findAniObjectByCopy(ANI_SC11_SAPOG_TET, -1);
	scene11_nutAni = sc->findAniObjectByCopy(ANI_SC11_NUT, -1);
	scene11_korobAni = sc->findAniObjectByCopy(ANI_SC_11_KOROB, -1);
	scene11_lubavaAni = sc->findAniObjectByCopy(ANI_SC11_LUBAVA, -1);
	scene11_hozAni = sc->findAniObjectByCopy(ANI_SC11_HOZ, -1);
	scene11_babkaAni = sc->findAniObjectByCopy(ANI_SC11_BABKA, -1);
	scene11_samovarPic = sc->findPictureObjectById(PIC_SC11_SAMOVAR, 0);

	if (logicVar_get(kVar_Torgovka_chaem) == 1) {
		scene11_sapogTetAni->hide();
		g_ngi->_behaviorManager->enableAni(scene11_tetkaAni, ST_SC11_TET_LF, MV_SC11_TET_BEGIN, 0);
		g_ngi->_behaviorManager->enableAni(scene11_tetkaAni, ST_SC11_TET_FW, MV_SC11_TET_BEGIN, 0);
	}

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);

	scene11_cellGrid = static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0));
	scene11_tihonMotion = MctlCompound_getMotionController(compound, 1);

	tihon_setMotion(g_tihon, scene11_tihonMotion);
	tihon_setCellGrid(g_tihon, scene11_cellGrid);
	tihon_loadScenePositions(g_tihon, SC_11);

	Scene *previous = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	scene11_tihonMotion->attachObject(g_tihonAni);
	g_ngi->_currentScene = previous;

	if (logicVar_get(kVar_Yarmarka)) {
		if (!(g_tihonAni->_flags & 4)) {
			g_tihonAni->show1(1330, 500, MV_TIH_ST_NW, 0);
			g_ngi->_behaviorManager->enableAni(g_tihonAni, ST_TIH_S, QU_SC11_TIH_3, 1);
			g_ngi->_behaviorManager->enableAni(g_tihonAni, ST_TIH_S, QU_SC11_TIH_4, 1);
		}
	} else {
		g_tihonAni->show1(915, 385, MV_TIH_ST_S, 0);
		g_ngi->_behaviorManager->enableAni(g_tihonAni, ST_TIH_S, QU_SC11_TIH_3, 0);
		g_ngi->_behaviorManager->enableAni(g_tihonAni, ST_TIH_S, QU_SC11_TIH_4, 0);
	}

	if (logicVar_get(kVar_Vyhod_sc14) == 1) {
		sc->findAniObjectByCopy(ANI_SC11_SC14, -1)->_z = 100;
		sc->findAniObjectByCopy(ANI_SC11_SC14, -1)->show1(1925, 534, MV_SC11_SC14, 0);
	}

	if (logicVar_get(kVar_Vyhod_sc16) == 1) {
		sc->findAniObjectByCopy(ANI_SC11_SC16, -1)->_z = 100;
		sc->findAniObjectByCopy(ANI_SC11_SC16, -1)->show1(79, 522, MV_SC11_SC16, 0);
	}

	if (logicVar_get(kVar_Hozyain_balagana) == 4) {
		scene11_hozAni->hide();
	} else if (logicVar_get(kVar_Hozyain_balagana) == 1) {
		sc->findAniObjectByCopy(ANI_SC11_SC13, -1)->hide();
		sc->findAniObjectByCopy(ANI_SC11_COVER, -1)->_z = 300;
		sc->findAniObjectByCopy(ANI_SC11_COVER, -1)->show1(1277, 312, MV_SC11_COVER, 0);
	}

	if (logicVar_get(kVar_Lyubava) == 4) {
		scene11_lubavaAni->show1(224, 154, MV_SC11_LUB_OPEN, 0);
		sc->findAniObjectByCopy(ANI_SC11_WINDOW_OPENED, -1)->hide();
	}

	if (logicVar_get(kVar_Babka) == 5 && (scene11_babkaAni->_flags & 4)) {
		scene11_babkaAni->hide();
		logicVar_set(kVar_Nozhka, 1);
		logicVar_set(kVar_Nozhki_visyachie, 1);
	}

	scene11_babkaAni->setFlags(scene11_babkaAni->_flags & 0xFFFD);
	scene11_korobAni->setFlags(scene11_korobAni->_flags & 0xFFFD);

	scene11_unused = 0;
	scene11_horsePic = sc->findPictureObjectById(PIC_SC11_HORSE_BGR, 0);
	scene11_horsePic->_flags &= ~4;
}

// the video of a scene (ModalVideoPlayer_play 428080 with the modal set by the caller)
void scene_playVideo(ModalVideoPlayer *player, const char *name) {
	debugC(1, kDebugInfo, "INFO t %u video %s", g_system->getMillis(), transCyrillic(name));

	// the headless recorder cannot time a video: the flag skipIntro ends it at once
	if (DebugMan.isDebugChannelEnabled(kDebugSkipIntro))
		return;

	player->play(name);
}

} // End of namespace Popovich

} // End of namespace NGI
