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

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"
#include "ngi/adv/popovich/ui.h"

namespace NGI {

namespace Popovich {

namespace {

// ids of gameobj.h
enum {
	PIC_SC46_MINISCREEN = 7266,
	PIC_SC46_MINI_CLOSE_INACT = 2449,
	PIC_SC46_MINI_CLOSE_ACT = 2450,
	MV_AL_HANDOWN = 936,
	PIC_CSR_DEFAULT = 311,
	QU_SC46_TIH_RUNOUT = 5728,
	QU_SC46_TIH_1 = 7063,
	QU_SC46_TIH_2 = 7064,
	QU_SC46_TIH_3 = 7065,
	QU_SC46_TIH_4 = 7066,
	QU_SC46_TIH_5 = 7474,
	QU_SC46_TIH_6 = 7473,
	TK_SC46_TIH_001 = 7231,
	TK_SC46_TIH_008 = 7404,
	TK_SC46_TIH_003 = 7311,
	TK_SC46_TIH_004 = 7312,
	ANI_TIHON = 400,
	TK_SC46_AL_006 = 7405,
	TK_SC46_AL_003 = 7230,
	TK_SC46_AL_005 = 7310,
	TK_SC46_AL_004 = 7309,
	ANI_ALESHA = 317,
	ST_TIH_W = 1134,
	QU_SC46_PUT_BOCHKA_E = 7232,
	QU_SC46_PUT_BOCHKA = 5704,
	QU_SC46_PUT_BOCHKA_FITIL_E = 7233,
	QU_SC46_PUT_BOCHKA_FITIL = 5813,
	MV_AL_PUT_BOCHKA = 5681,
	MV_AL_TAKE_BOCHKA = 5679,
	MV_AL_PUT_BOCHKA_WITH_FITIL = 5682,
	QU_SC46_LIFT_TO_UP = 5722,
	PIC_CSR_ITN = 312,
	TK_SC46_AL_007 = 7676,
	MSG_SHOW_MINISCREEN = 608,
	MSG_HIDE_KOST = 5659,
	MSG_KOST_UP = 5724,
	MV_SC46_KOST_UP = 5692,
	MSG_KOST_DOWN = 5725,
	MV_SC46_KOST_DOWN = 5694,
	MSG_HIDE_BOCHKA = 5727,
	ANI_SC46_BOCHKA = 5665,
	MSG_AL_TALK = 7304,
	MSG_TIH_GOTO = 7489,
	PIC_SC46_LIGHT1 = 5644,
	PIC_SC46_LIGHT2 = 7115,
	PIC_SC46_LIGHT3 = 5646,
	ANI_SC46_KOST = 5661,
	ANI_SC46_FITIL = 5650,
	ANI_SC46_DOOR = 5662,
	ANI_SC46_SMOKE = 7357,
	PIC_SC46_FORWARD = 7275,
	PIC_SC46_WALL = 5645,
	PIC_SC46_TABLE = 7265,
	PIC_SC46_ARR_UP_ACTV = 7271,
	PIC_SC46_ARR_UP_NORM = 7272,
	PIC_SC46_CRASHED = 7227
};
// end ids

PictureObject *g_light1; // 47F55C
PictureObject *g_light2; // 47F560
PictureObject *g_light3; // 47F564
AniObject *g_kost; // 47F568
AniObject *g_door; // 47F570
AniObject *g_smoke; // 47F574
PictureObject *g_forward; // 47F578
PictureObject *g_wall; // 47F57C
PictureObject *g_table; // 47F580
PictureObject *g_arrowActive; // 47F584
PictureObject *g_arrowNormal; // 47F588
PictureObject *g_crashed; // 47F58C
MotionController *g_grid; // 47F590
MotionController *g_motion; // 47F594
double g_flickerCenter; // 47F598
double g_flickerAmplitude; // 47F5A0
double g_flickerStep; // 47F5A8
double g_flickerPhase; // 47F5B0
double g_flickerRandom; // 47F5B8
uint g_flickerInterval; // 47F5C0
int g_tihonComment; // 47F5C4
int g_asideState; // 47F5CC

// rand ()
int randomNumber() {
	return static_cast<int>(g_ngi->_rnd.getRandomNumber(32767));
}

// miniScreen_closeModal (41AE70)
void miniScreen_closeModal() {
	delete g_ngi->_modalObject;
	g_ngi->_modalObject = nullptr;
}

// the mini screen over the scene (vtable 4708B8, 0x10 bytes)
class Scene46Mini : public BaseModalObject {
public:
	// scene46Mini_ctor (41ABA0)
	Scene46Mini();
	// scene46Mini_dtor (41ACE0)
	~Scene46Mini() override;

	bool pollEvent() override { return false; }
	// scene46Mini_handleMessage (41ADA0)
	bool handleMessage(Command *cmd) override;
	// scene46Mini_init (41AE40)
	bool init(int counterdiff) override;
	// scene46Mini_update (41AE20)
	void update() override;
	void saveload() override {}

	Scene *_scene; // +8
	UiButton *_button; // +12
};

// the pixels of a 32 bit picture as the image that menu_makeBackdrop takes
bool dibFromBitmap(const Bitmap *bitmap, DibImage &dib) {
	if (!bitmap || !bitmap->_surface || bitmap->_surface->format.bytesPerPixel != 4)
		return false;

	dib._width = bitmap->_width;
	dib._height = bitmap->_height;
	dib._pixels.resize(dib._width * dib._height);

	for (int y = 0; y < dib._height; y++)
		memcpy(&dib._pixels[y * dib._width], bitmap->_surface->getBasePtr(0, y), dib._width * 4);

	return true;
}

Scene46Mini::Scene46Mini() {
	_scene = new PopScene();

	PictureObject *mini = g_ngi->_currentScene->findPictureObjectById(PIC_SC46_MINISCREEN, 0);
	DibImage dib;

	menu_makeBackdrop(_scene, dibFromBitmap(mini->_picture->getPixelData(), dib) ? &dib : nullptr);

	PictureObject *close = g_ngi->_currentScene->findPictureObjectById(PIC_SC46_MINI_CLOSE_INACT, 0);

	close->setFlags(close->_flags | 4);
	_scene->addPicture(close);
	_button = new UiButton(g_ngi->_currentScene, PIC_SC46_MINI_CLOSE_ACT, PIC_SC46_MINI_CLOSE_ACT);
	_button->setEnabled(1);
	g_ngi->_sceneRect = Common::Rect(0, 0, 800, 600);
}

Scene46Mini::~Scene46Mini() {
	for (uint i = 0; i < _scene->_pictureObjects.size(); i++)
		_scene->_pictureObjects[i]->setFlags(_scene->_pictureObjects[i]->_flags & ~4);

	_scene->_pictureObjects.clear();
	delete _button;
	GameLoader_unloadScene(g_ngi->_gameLoader.get(), _scene->_sceneId);
	g_ngi->_sceneRect.translate(800, 0);
	_scene = nullptr;
}

bool Scene46Mini::handleMessage(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return false;

	const int msg = cmd->_messageNum;

	if (msg > kMsgRButtonDown2004) {
		if (msg != PIC_SC46_MINI_CLOSE_ACT)
			return false;
	} else if (msg != kMsgRButtonDown2004) {
		if (msg == kMsgLButtonDown) {
			_button->onLeftDown();

			return false;
		}

		if (msg != kMsgKeyDown || cmd->_param != 27)
			return false;
	}

	miniScreen_closeModal();
	g_alesha->startMovement(MV_AL_HANDOWN, 100, -1);

	return true;
}

bool Scene46Mini::init(int counterdiff) {
	g_ngi->_cursorId = PIC_CSR_DEFAULT;
	_button->updateHover();
	g_ngi->setCursor(g_ngi->_cursorId);

	return true;
}

void Scene46Mini::update() {
	_scene->draw();
	_button->draw();
}

// scene46_flickerLights (419800)
void scene46_flickerLights() {
	const int alpha = static_cast<int>(sin(g_flickerPhase) * g_flickerAmplitude + g_flickerCenter);

	g_flickerPhase = g_flickerStep + g_flickerPhase;

	if (static_cast<uint>(g_ngi->_updateTicks) % g_flickerInterval == 0)
		g_flickerPhase = static_cast<double>(randomNumber()) * g_flickerRandom * 0.00003051850947599719 + g_flickerPhase;

	if (g_flickerPhase > 6.28)
		g_flickerPhase = g_flickerPhase - 6.28;

	g_light1->_picture->setAlpha(alpha);
	g_light2->_picture->setAlpha(alpha);
	g_light3->_picture->setAlpha(alpha);
}

// scene46_updateMoveSpeed (4198C0)
void scene46_updateMoveSpeed() {
	g_scrollSpeed = 6;

	MessageQueue *queue = g_tihonAni->getMessageQueue();

	if (queue && queue->_id == QU_SC46_TIH_RUNOUT)
		g_scrollSpeed = 20;
}

// scene46_canShowArrow (419900)
bool scene46_canShowArrow() {
	if (!(g_alesha->_flags & 4) || (g_alesha->_flags & 0x100) || !g_alesha->isIdle())
		return false;

	Statics *statics = g_alesha->currStatics();

	if (!statics || statics->_x != 1334 || statics->_y != 301)
		return false;

	if (g_alesha->getPosX() <= 1377 || g_alesha->getPosX() >= 1417)
		return false;

	if (g_tihonAni->getPosX() <= 1253 || g_tihonAni->getPosX() >= 1293)
		return false;

	MessageQueue *queue = g_tihonAni->getMessageQueue();

	if (!queue)
		return true;

	const int id = queue->_listId;

	return id != QU_SC46_TIH_1 && id != QU_SC46_TIH_2 && id != QU_SC46_TIH_3 && id != QU_SC46_TIH_4 && id != QU_SC46_TIH_5
		&& id != QU_SC46_TIH_6;
}

// scene46_isArrowHovered (4199E0)
bool scene46_isArrowHovered(PictureObject *arrow) {
	return (g_arrowNormal->_flags & 4) && arrow->hit(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY);
}

// scene46_updateGrid (419A80)
void scene46_updateGrid() {
	MctlGrid *grid = static_cast<MctlGrid *>(g_grid);

	if (g_tihonAni->getPosX() <= 1250 || g_tihonAni->getPosX() >= 1300)
		grid->fillCells(37, 52, 40, 54, 0);
	else
		grid->fillCells(37, 52, 40, 54, 1);
}

// the line goes in front of the queue of the hero, or is posted (419AD0, 419C40)
void scene46_sayLine(AniObject *hero, int heroId, int talkId) {
	Command *cmd = new Command();

	cmd->_cmd = 11;
	cmd->_parentId = heroId;
	cmd->_param = -1;
	cmd->_messageNum = talkId;
	cmd->_wait = 1;
	cmd->_excFlags = 2;

	MessageQueue *queue = hero->getMessageQueue();

	if (queue)
		queue->addCommandToFront(cmd);
	else
		cmd->postMessage();
}

// scene46_tihonComment (419AD0)
void scene46_tihonComment() {
	if (!g_tihonComment)
		return;

	if (g_ngi->_currentScene->_popovichDialogs->isTalking(0))
		return;

	if (!(g_tihonAni->_flags & 4) || (g_tihonAni->_flags & 0x80) || !g_tihonAni->isIdle())
		return;

	int talkId;

	if (g_alesha->getPosX() - 100 < g_tihonAni->getPosX()) {
		if (g_alesha->getPosX() + 100 > g_tihonAni->getPosX()) {
			if (g_alesha->getPosY() < g_tihonAni->getPosY())
				talkId = TK_SC46_TIH_001;
			else
				talkId = TK_SC46_TIH_008;
		} else {
			talkId = TK_SC46_TIH_003;
		}
	} else {
		talkId = TK_SC46_TIH_004;
	}

	scene46_sayLine(g_tihonAni, ANI_TIHON, talkId);
	g_tihonComment = 0;
}

// scene46_aleshaComment (419C40)
void scene46_aleshaComment() {
	if (!(g_alesha->_flags & 4) || (g_alesha->_flags & 0x80) || !g_alesha->isIdle())
		return;

	int talkId;

	if (g_alesha->getPosX() - 100 < g_tihonAni->getPosX()) {
		if (g_alesha->getPosX() + 100 > g_tihonAni->getPosX()) {
			if (g_alesha->getPosY() < g_tihonAni->getPosY())
				talkId = TK_SC46_AL_006;
			else
				talkId = TK_SC46_AL_003;
		} else {
			talkId = TK_SC46_AL_005;
		}
	} else {
		talkId = TK_SC46_AL_004;
	}

	scene46_sayLine(g_alesha, ANI_ALESHA, talkId);
}

// scene46_moveTihonAside (419D90)
void scene46_moveTihonAside() {
	if (g_alesha->getPosX() <= 950 && g_asideState != 2) {
		g_tihonAni->stopQueue();

		if (g_motion->startMove(g_tihonAni, 300, 539, 1, ST_TIH_W))
			g_asideState = 2;
	}

	if (g_alesha->getPosX() > 950 && g_asideState != 1) {
		g_tihonAni->stopQueue();

		if (g_motion->startMove(g_tihonAni, 1273, 539, 1, ST_TIH_W))
			g_asideState = 1;
	}
}

// scene46_putKeg (419E50)
void scene46_putKeg(AniObject *keg) {
	getGameLoaderInventory()->removeItem(keg->_id, 1);
	g_kegPlaced = 1;
	g_kegAni = nullptr;

	MctlCompound *compound = getSc2MctlCompoundBySceneId(g_ngi->_currentScene->_sceneId);
	MessageQueue *queue = MctlCompound_startMove(compound, g_alesha, 249, 541, 1, 339);

	if (!queue)
		return;

	Command *cmd = new Command();

	cmd->_cmd = kCmdQueue;

	switch (logicVar_get(kVar_Bochka_sc46)) {
	case 0:
	case 1:
	case 2:
		cmd->_messageNum = QU_SC46_PUT_BOCHKA_E;
		break;
	case 3:
		cmd->_messageNum = QU_SC46_PUT_BOCHKA;
		break;
	case 4:
	case 5:
	case 6:
		cmd->_messageNum = QU_SC46_PUT_BOCHKA_FITIL_E;
		break;
	case 7:
		cmd->_messageNum = QU_SC46_PUT_BOCHKA_FITIL;
		break;
	default:
		break;
	}

	queue->addCommandToEnd(cmd);
	queue->setFlags(queue->getFlags() | 1);
	Horse::runQueueCopy(static_cast<uint16>(queue->_listId), 0);
}

// scene46_updatePriorities (419FA0)
void scene46_updatePriorities() {
	if (g_alesha->getPosY() + 10 >= g_tihonAni->getPosY() || g_tihonAni->getPosY() <= 434)
		g_tihonAni->_z = 1;
	else
		g_tihonAni->_z = -15;

	if (g_alesha->getPosY() >= 408 || g_alesha->getPosX() <= 1275 || g_alesha->getPosX() >= 1597) {
		g_door->_z = 10;
		g_forward->_z = 5;
		g_wall->_z = 1;

		if (settings_getDetailLevel() != 1)
			g_light2->_z = 0;

		g_table->_z = 0;
	} else {
		g_door->_z = -5;
		g_forward->_z = -10;
		g_wall->_z = -10;

		if (settings_getDetailLevel() != 1)
			g_light2->_z = -15;

		g_table->_z = -15;

		if (g_alesha->getPosY() + 10 < g_tihonAni->getPosY() && g_tihonAni->getPosY() > 434)
			g_tihonAni->_z = -15;
	}

	g_crashed->_z = 3;

	Movement *movement = g_alesha->currMovement();

	if (movement) {
		const int id = movement->_id;

		if (id == MV_AL_PUT_BOCHKA || id == MV_AL_TAKE_BOCHKA || id == MV_AL_PUT_BOCHKA_WITH_FITIL)
			g_crashed->_z = -5;
	}
}

// scene46_markAleshaInLift (41A130)
void scene46_markAleshaInLift() {
	if (g_alesha->_messageQueueId > 0) {
		MessageQueue *queue = g_alesha->getMessageQueue();

		if (queue && queue->_id == QU_SC46_LIFT_TO_UP)
			g_alesha->setFlags(g_alesha->_flags | 0x100);
	}
}

// scene46_hideSmokeIfIdle (41A480)
void scene46_hideSmokeIfIdle() {
	if ((g_smoke->_flags & 4) && !g_smoke->currMovement())
		g_smoke->hide();
}

} // End of anonymous namespace

// scene46_updateArrows (419A20): the frame callback
void scene46_updateArrows() {
	if (scene46_canShowArrow())
		g_arrowNormal->setFlags(g_arrowNormal->_flags | 4);
	else
		g_arrowNormal->_flags &= ~4;

	if (scene46_isArrowHovered(g_arrowNormal))
		g_arrowActive->setFlags(g_arrowActive->_flags | 4);
	else
		g_arrowActive->_flags &= ~4;
}

// scene46_updateCursor (41A4D0)
int scene46_updateCursor(int *cursor, int objectId, CObject *arg3) {
	if (g_ngi->_mouseVirtX < 300 && g_kegAni && logicVar_get(kVar_Kamen_s_rudoj) == 2)
		*cursor = PIC_CSR_ITN;

	if (keg_isReadyToPlace())
		*cursor = PIC_CSR_ITN;

	if (g_ngi->_modalObject)
		*cursor = PIC_CSR_ITN;

	return g_ngi->_modalObject != nullptr;
}

// scene46_handler (41A540)
int scene46_handler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage) {
		if (cmd->_cmd == 11) {
			const int talkId = cmd->_messageNum;

			if (talkId == TK_SC46_AL_003 || talkId == TK_SC46_AL_004 || talkId == TK_SC46_AL_005 || talkId == TK_SC46_AL_006)
				g_tihonComment = 1;
		}

		return 0;
	}

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		if (g_ngi->_mouseVirtX >= 300 || logicVar_get(kVar_Kamen_s_rudoj) != 2) {
			keg_aleshaComment(TK_SC46_AL_007);

			return 0;
		}

		if (g_kegAni)
			scene46_putKeg(g_kegAni);

		return 0;
	case kMsgUpdate:
		if ((g_heroAni->_flags & 4) && g_heroAni) {
			const Common::Rect &rc = g_ngi->_sceneRect;

			if (g_heroAni->getPos().x < rc.left + 200)
				g_ngi->_currentScene->_x = -300 - rc.left + g_heroAni->getPos().x;

			if (g_heroAni->getPos().x > rc.right - 200)
				g_ngi->_currentScene->_x = 300 - rc.right + g_heroAni->getPos().x;
		}

		if (settings_getDetailLevel() != 1)
			scene46_flickerLights();

		scene46_updateMoveSpeed();
		scene46_moveTihonAside();
		keg_updateInventory();
		scene46_updatePriorities();
		scene46_markAleshaInLift();
		scene46_tihonComment();
		scene46_updateGrid();
		scene46_hideSmokeIfIdle();

		return 1;
	case MSG_SHOW_MINISCREEN:
		g_ngi->_modalObject = new Scene46Mini();

		return 0;
	case MSG_HIDE_KOST:
		g_kost->hide();

		return 0;
	case MSG_KOST_UP:
		g_kost->show1(1300, 363, MV_SC46_KOST_UP, 0);

		return 0;
	case MSG_KOST_DOWN:
		g_kost->show1(1297, 401, MV_SC46_KOST_DOWN, 0);

		return 0;
	case MSG_HIDE_BOCHKA:
		g_ngi->_currentScene->findAniObjectById(ANI_SC46_BOCHKA, -1)->hide();
		g_scene46Fitil->hide();

		return 0;
	case MSG_AL_TALK:
		scene46_aleshaComment();

		return 0;
	case MSG_TIH_GOTO:
		g_tihonAni->stopQueue();

		return 0;
	default:
		return 0;
	}
}

// scene46_initScene (41A890)
void scene46_initScene(Scene *sc) {
	g_kegSelected = 0;
	g_kegState = 0;
	g_kegPlaced = (sc->findAniObjectById(ANI_SC46_BOCHKA, -1)->_flags & 4) != 0;
	g_light1 = sc->findPictureObjectById(PIC_SC46_LIGHT1, 0);
	g_light2 = sc->findPictureObjectById(PIC_SC46_LIGHT2, 0);
	g_light3 = sc->findPictureObjectById(PIC_SC46_LIGHT3, 0);
	g_flickerCenter = 180.0;
	g_flickerAmplitude = 50.0;
	g_flickerStep = 0.8;
	g_flickerPhase = 0.0;
	g_flickerRandom = 3.0;
	g_flickerInterval = 4;
	g_kost = sc->findAniObjectById(ANI_SC46_KOST, -1);
	g_scene46Fitil = sc->findAniObjectById(ANI_SC46_FITIL, -1);
	g_door = sc->findAniObjectById(ANI_SC46_DOOR, -1);
	g_smoke = sc->findAniObjectById(ANI_SC46_SMOKE, -1);
	g_forward = sc->findPictureObjectById(PIC_SC46_FORWARD, 0);
	g_wall = sc->findPictureObjectById(PIC_SC46_WALL, 0);
	g_table = sc->findPictureObjectById(PIC_SC46_TABLE, 0);
	sc->findAniObjectById(ANI_SC46_DOOR, -1)->_z = -10;

	if (logicVar_get(kVar_Ruda) == 0)
		logicVar_set(kVar_Ruda, 1);

	g_arrowActive = sc->findPictureObjectById(PIC_SC46_ARR_UP_ACTV, 0);
	g_arrowNormal = sc->findPictureObjectById(PIC_SC46_ARR_UP_NORM, 0);
	g_arrowActive->_z = -60;
	g_arrowNormal->_z = -50;
	g_arrowActive->setPos(1489, 284);
	g_arrowNormal->setPos(1489, 284);
	g_arrowActive->_flags &= ~4;
	g_arrowNormal->_flags &= ~4;
	g_tihonComment = 0;

	PictureObject *picture = sc->findPictureObjectById(PIC_SC46_MINISCREEN, 0);

	picture->setFlags(picture->_flags & ~4);
	picture = sc->findPictureObjectById(PIC_SC46_MINI_CLOSE_INACT, 0);
	picture->setFlags(picture->_flags & ~4);
	picture = sc->findPictureObjectById(PIC_SC46_MINI_CLOSE_ACT, 0);
	picture->setFlags(picture->_flags & ~4);

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);

	g_grid = MctlCompound_getMotionController(compound, 0);
	g_motion = MctlCompound_getMotionController(compound, 1);
	keg_loadState();
	g_crashed = sc->findPictureObjectById(PIC_SC46_CRASHED, 0);
	g_asideState = 0;

	Scene *prev = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	g_motion->attachObject(g_tihonAni);
	g_ngi->_currentScene = prev;

	const int flowing = logicVar_getState(kVar_Voda, kS4_StateTechet);

	if (logicVar_get(kVar_Voda) == flowing) {
		music_setTrackEnabled(0, false);
		music_setTrackEnabled(1, false);
		music_setTrackEnabled(2, true);
	}
}

} // End of namespace Popovich

} // End of namespace NGI
