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
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/utils.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"
#include "ngi/adv/popovich/sound.h"
#include "ngi/adv/popovich/ui.h"

namespace NGI {

namespace Popovich {

namespace {

// ids of the authors (gameobj.h)
enum {
	SC_23 = 565,
	SC_23_MINI = 567,
	SC_25 = 630,
	ANI_SC23_FIRE = 560,
	ANI_SC23_EXIT = 573,
	ANI_SC23_DOOR_OPENABLE = 568,
	MV_SC23_FIRE = 995,
	ST_SC23_DOOR_OPENED = 571,
	PIC_SC23_LIGHT1 = 997,
	PIC_SC23_LIGHT_UP1 = 680,
	PIC_SC23_LIGHT_UP2 = 1788,
	PIC_SC23_LIGHT_TOPLEFT = 2488,
	PIC_SC23_LIGHT_TOPRIGHT = 2489,
	PIC_SC23_HRS_BGR = 7536,
	PIC_SC23_MINI_BAB_1 = 581,
	PIC_SC23_MINI_BAB_2 = 582,
	PIC_SC23_MINI_BAB_3 = 580,
	PIC_SC23_MINI_BUTTON = 622,
	PIC_SC23_MINI_BUTTON_PUSHED = 2148,
	PIC_SC23_MINI_CLOSE_ACT = 2442,
	PIC_SC23_MINI_TET_1 = 598,
	PIC_CSR_DEFAULT = 311,
	PIC_CSR_ITN = 312,
	PIC_CSR_BIG_7 = 7497,
	QU_SC23_OPEN_DOOR = 1851,
	TK_SC23_HRS_001 = 1850,
	SND_23_009 = 6291,
	SND_23_010 = 6292,
	SND_23_011 = 6293,
	SND_23_012 = 6294,
	MSG_SHOW_MINISCREEN = 608,
	MSG_SHOW_VIDEO = 2507,
	MSG_SHOW_HORSE = 5959
};

AniObject *g_exit; // 47EF30
AniObject *g_door; // 47EF34
PictureObject *g_light1; // 47EF38
PictureObject *g_lightUp2; // 47EF3C
PictureObject *g_lightUp1; // 47EF40
PictureObject *g_lightTopLeft; // 47EF44
PictureObject *g_lightTopRight; // 47EF48
AniObject *g_fire; // 47EF4C
AniObject *g_fireCopy; // 47EF50

// flicker of the lights: bases and amplitudes of the first light and of the others (47EF58..47EF90)
double g_flickerBase1;
double g_flickerBase2;
double g_flickerAmp1;
double g_flickerAmp2;
double g_flickerStep;
double g_flickerPhase;
double g_flickerRandom;
int g_flickerPeriod;

PSound *g_soundClick; // 47EF94
PSound *g_soundSolved; // 47EF98
PSound *g_soundMixed; // 47EF9C
PSound *g_soundOpen; // 47EFA0
PictureObject *g_horseBackground; // 47EFA4

// the places of the nine pieces (47EFA8 to 47EFEC)
const int kPiecePos[9][2] = {
	{ 241, 389 }, { 319, 389 }, { 403, 389 },
	{ 241, 252 }, { 319, 252 }, { 403, 252 },
	{ 237, 129 }, { 319, 133 }, { 403, 133 }
};

// scene23_videoPlayerCtor (411DE0), the destructor body 411E20 goes on with the scene 25
class VideoPlayer : public ModalVideoPlayer {
public:
	VideoPlayer() {
		g_ngi->_cursorId = 0;
	}

	~VideoPlayer() override {
		GameLoader_preloadScene(g_ngi->_gameLoader.get(), SC_23, SC_25);
	}
};

// SC_23_MINI (vtable 4706A0): the puzzle of the nine piles of three pieces, 0x74 bytes
class MiniGame : public BaseModalObject {
public:
	// scene23_miniGame_ctor (4110E0)
	MiniGame();
	// scene23_miniGame_dtor (411890)
	~MiniGame() override;

	bool pollEvent() override { return true; }
	// scene23Mini_handleMessage (411A60)
	bool handleMessage(Command *cmd) override;
	// scene23_miniGame_init (4119F0)
	bool init(int counterdiff) override;
	// scene23_miniGame_update (4119D0)
	void update() override;
	void saveload() override {}

private:
	// scene23_miniGame_loadPictures (411320)
	void loadPictures();
	// scene23_miniGame_shuffle (411650)
	void shuffle();
	// scene23Mini_cyclePiece (411C90)
	void cyclePiece(int16 id);
	// scene23Mini_checkSolved (411D30)
	bool checkSolved();
	// scene23Mini_close (411C80)
	void close() { _finished = 1; }

	Scene *_scene; // +8
	int _finished; // +12
	Common::Array<PictureObject *> _top; // +16
	Common::Array<PictureObject *> _middle; // +36
	Common::Array<PictureObject *> _bottom; // +56
	Common::Array<PictureObject *> _loaded; // +76
	PictureObject *_dragged; // +96
	int _dragX; // +100
	int _dragY; // +104
	UiButton *_button; // +108
	PictureObject *_background; // +112
};

MiniGame::MiniGame() {
	_scene = g_ngi->findScene(SC_23_MINI);

	const Bitmap *bitmap = _scene->getBigPicture(0, 0)->getPixelData();

	_background = new PictureObject(new Bitmap(*bitmap));
	_background->_z = 5;
	_background->setPos(160, 11);
	_background->setFlags(_background->_flags | 4);
	_background->_picture->setFlag1(true);
	_scene->Background::addPicture(_background);
	menu_makeBackdrop(_scene, nullptr);

	_dragged = nullptr;
	_finished = 0;
	loadPictures();
	shuffle();

	PictureObject *button = _scene->findPictureObjectById(PIC_SC23_MINI_BUTTON, 0);

	button->setFlags(button->_flags | 4);

	PictureObject *pushed = _scene->findPictureObjectById(PIC_SC23_MINI_BUTTON_PUSHED, 0);

	pushed->setFlags(pushed->_flags & 0xFFFB);

	_button = new UiButton(_scene, PIC_SC23_MINI_CLOSE_ACT, PIC_SC23_MINI_CLOSE_ACT);
	_button->setEnabled(1);
	_dragX = 0;
	_dragY = 0;
}

MiniGame::~MiniGame() {
	_top.clear();
	_middle.clear();
	_bottom.clear();
	_loaded.clear();

	delete _button;

	_scene->removePicture(_background);
	delete _background;

	GameLoader_unloadScene(g_ngi->_gameLoader.get(), _scene->_sceneId);
	_scene = nullptr;
}

void MiniGame::loadPictures() {
	const int ids[27] = {
		581, 582, 580, 583, 584, 585, 586, 587, 588,
		589, 590, 591, 592, 593, 594, 595, 596, 597,
		598, 599, 600, 601, 602, 603, 604, 605, 606
	};

	for (uint i = 0; i < ARRAYSIZE(ids); i++)
		_loaded.push_back(_scene->findPictureObjectById(ids[i], 0));
}

void MiniGame::shuffle() {
	for (int i = 0; i < 9; i++) {
		PictureObject *first = _loaded[i];
		PictureObject *second = _loaded[i + 9];
		PictureObject *third = _loaded[i + 18];
		const double value = static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * 0.0001831110568559832;

		if (value <= 1.0) {
			_top.push_back(first);
			_middle.push_back(third);
			_bottom.push_back(second);
		} else if (value <= 2.0) {
			_top.push_back(second);
			_middle.push_back(first);
			_bottom.push_back(third);
		} else if (value <= 3.0) {
			_top.push_back(third);
			_middle.push_back(first);
			_bottom.push_back(second);
		} else if (value <= 4.0) {
			_top.push_back(third);
			_middle.push_back(second);
			_bottom.push_back(first);
		} else if (value <= 5.0) {
			_top.push_back(first);
			_middle.push_back(second);
			_bottom.push_back(third);
		} else if (value <= 6.0) {
			_top.push_back(second);
			_middle.push_back(third);
			_bottom.push_back(first);
		}

		// scene23Mini_setPiecePos (411D00)
		_top[i]->setPos(kPiecePos[i][0], kPiecePos[i][1]);
		_middle[i]->setPos(kPiecePos[i][0], kPiecePos[i][1]);
		_bottom[i]->setPos(kPiecePos[i][0], kPiecePos[i][1]);
		_top[i]->_z = 10;
		_middle[i]->_z = 20;
		_bottom[i]->_z = 30;
	}

	_loaded.clear();
}

void MiniGame::cyclePiece(int16 id) {
	for (uint i = 0; i < _top.size(); i++) {
		PictureObject *piece = _top[i];

		if (id == static_cast<int16>(piece->_id)) {
			_top[i] = _middle[i];
			_middle[i] = _bottom[i];
			_bottom[i] = piece;
			_top[i]->_z = 10;
			_middle[i]->_z = 20;
			_bottom[i]->_z = 30;
		}
	}
}

bool MiniGame::checkSolved() {
	for (int i = 0; i < 9; i++) {
		if (static_cast<int16>(_top[i]->_id) != PIC_SC23_MINI_TET_1 + i)
			return false;
	}

	if (logicVar_get(kVar_Vyhod) != 2)
		logicVar_set(kVar_Vyhod, 1);

	return true;
}

bool MiniGame::handleMessage(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return false;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		_button->onLeftDown();

		if (static_cast<uint16>(_scene->getPictureObjectIdAtPos(cmd->_x, cmd->_y)) == PIC_SC23_MINI_BUTTON) {
			PictureObject *button = _scene->findPictureObjectById(PIC_SC23_MINI_BUTTON, 0);

			button->setFlags(button->_flags & 0xFFFB);

			PictureObject *pushed = _scene->findPictureObjectById(PIC_SC23_MINI_BUTTON_PUSHED, 0);

			pushed->setFlags(pushed->_flags | 4);
		} else if (static_cast<uint16>(_scene->getPictureObjectIdAtPos(cmd->_x, cmd->_y))) {
			cyclePiece(_scene->getPictureObjectIdAtPos(cmd->_x, cmd->_y));
		}

		if (g_soundClick)
			g_soundClick->play(0, 0, -1);

		return false;
	case kMsgLButtonUp:
		if (static_cast<uint16>(_scene->getPictureObjectIdAtPos(cmd->_x, cmd->_y)) == PIC_SC23_MINI_BUTTON_PUSHED) {
			PictureObject *pushed = _scene->findPictureObjectById(PIC_SC23_MINI_BUTTON_PUSHED, 0);

			pushed->setFlags(pushed->_flags & 0xFFFB);

			PictureObject *button = _scene->findPictureObjectById(PIC_SC23_MINI_BUTTON, 0);

			button->setFlags(button->_flags | 4);

			if (checkSolved()) {
				close();

				if (g_soundSolved)
					g_soundSolved->play(0, 0, -1);

				return false;
			}

			_top.clear();
			_middle.clear();
			_bottom.clear();
			loadPictures();
			shuffle();

			if (g_soundMixed)
				g_soundMixed->play(0, 0, -1);

			return false;
		}

		return false;
	case kMsgKeyDown:
		if (cmd->_param == 27) {
			close();

			return true;
		}

		return false;
	case kMsgRButtonDown2004:
	case PIC_SC23_MINI_CLOSE_ACT:
		close();

		return true;
	default:
		return false;
	}
}

bool MiniGame::init(int counterdiff) {
	if (_finished)
		return false;

	g_ngi->_cursorId = PIC_CSR_DEFAULT;

	if (_dragged) {
		_dragged->setPos(g_ngi->_mouseVirtX - _dragX, g_ngi->_mouseVirtY - _dragY);
		g_ngi->_cursorId = PIC_CSR_ITN;
	}

	_button->updateHover();
	g_ngi->setCursor(g_ngi->_cursorId);

	return true;
}

void MiniGame::update() {
	_scene->draw();
	_button->draw();
}

// the flicker of the lights (410A90)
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
		g_light1->_picture->setAlpha(alpha1);

	PictureObject *lights[] = { g_lightUp1, g_lightUp2, g_lightTopLeft, g_lightTopRight };

	for (uint i = 0; i < ARRAYSIZE(lights); i++) {
		if (lights[i]->_picture)
			lights[i]->_picture->setAlpha(alpha2);
	}
}

// the video of the door, the scene 25 follows (the modal is left when the movie ends)
void playMovie() {
	video_clearScreen();

	VideoPlayer *player = new VideoPlayer();

	player->_parentObj = nullptr;
	g_ngi->_modalObject = player;

	// the headless recorder cannot time a video: the flag skipIntro ends it at once
	if (!DebugMan.isDebugChannelEnabled(kDebugSkipIntro))
		player->play("movie06.avi");

	g_horseBackground->_flags &= ~4;
}

} // End of anonymous namespace

// scene23_initScene (410DC0)
void scene23_initScene(Scene *sc) {
	g_lightUp1 = sc->findPictureObjectById(PIC_SC23_LIGHT_UP1, 0);
	g_lightUp2 = sc->findPictureObjectById(PIC_SC23_LIGHT_UP2, 0);
	g_light1 = sc->findPictureObjectById(PIC_SC23_LIGHT1, 0);
	g_lightTopLeft = sc->findPictureObjectById(PIC_SC23_LIGHT_TOPLEFT, 0);
	g_lightTopRight = sc->findPictureObjectById(PIC_SC23_LIGHT_TOPRIGHT, 0);
	g_flickerBase1 = 20.0;
	g_flickerBase2 = 120.0;
	g_flickerAmp1 = 15.0;
	g_flickerAmp2 = 30.0;
	g_flickerStep = 0.8;
	g_flickerPhase = 0.0;
	g_flickerRandom = 3.0;
	g_flickerPeriod = 4;
	g_fire = sc->findAniObjectById(ANI_SC23_FIRE, -1);
	g_fire->startAnimEx(MV_SC23_FIRE, 10, -1, -1);

	g_fireCopy = new AniObject(g_fire);
	sc->addStaticAni(g_fireCopy, true);

	// util_unpackPoint (4107E0) of the id of the movement: x = 995, y = 0
	g_fireCopy->show1(MV_SC23_FIRE, 0, -1, 0);
	g_fireCopy->setPos(540, 82);
	g_fireCopy->startAnimEx(MV_SC23_FIRE, 11, -1, -1);

	g_exit = sc->findAniObjectById(ANI_SC23_EXIT, -1);
	g_door = sc->findAniObjectById(ANI_SC23_DOOR_OPENABLE, -1);

	// unusedSceneDy (4809AC) = -80 is written and never read
	if (logicVar_get(kVar_Vyhod) != 1 && logicVar_get(kVar_Vyhod) != 2)
		logicVar_set(kVar_Vyhod, 3);

	g_soundClick = sound_findById(SND_23_010);
	g_soundSolved = sound_findById(SND_23_011);
	g_soundMixed = sound_findById(SND_23_012);
	g_soundOpen = sound_findById(SND_23_009);

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);
	Scene *previous = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	MctlCompound_getMotionController(compound, 1)->attachObject(g_tihonAni);
	g_ngi->_currentScene = previous;

	tihon_setMotion(g_tihon, MctlCompound_getMotionController(compound, 1));
	tihon_setCellGrid(g_tihon, static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0)));
	tihon_loadScenePositions(g_tihon, SC_23);

	g_horseBackground = sc->findPictureObjectById(PIC_SC23_HRS_BGR, 0);
	g_horseBackground->_flags &= ~4;
}

// sceneHandler23 (410BF0)
int sceneHandler23(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgUpdate:
		// scene23_checkDoor (410BC0)
		if (logicVar_get(kVar_Vyhod) == 1) {
			runQueueByIdWithAni(nullptr, QU_SC23_OPEN_DOOR, 0);
			logicVar_set(kVar_Vyhod, 2);
		}

		tihon_update(g_tihon);
		break;
	case MSG_SHOW_MINISCREEN:
		g_ngi->_modalObject = new MiniGame();

		if (g_soundOpen)
			g_soundOpen->play(0, 0, -1);

		break;
	case MSG_SHOW_VIDEO:
		playMovie();
		break;
	case MSG_SHOW_HORSE:
		g_horse = new Horse();
		g_horse->startTalk(-1, TK_SC23_HRS_001, 0);
		break;
	default:
		break;
	}

	return 0;
}

// scene23_updateCursor (410B80)
int scene23_updateCursor(int *cursor, int objectId, CObject *arg3) {
	if (objectId == ANI_SC23_DOOR_OPENABLE) {
		if (g_door->currStatics() && g_door->getStaticsId() == ST_SC23_DOOR_OPENED)
			*cursor = PIC_CSR_BIG_7;
	}

	return 0;
}

// scene23_update (410BB0), the frame callback
void scene23_update() {
	if (settings_getDetailLevel() != 1)
		flickerLights();
}

} // End of namespace Popovich

} // End of namespace NGI
