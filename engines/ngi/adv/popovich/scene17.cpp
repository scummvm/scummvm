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
#include "ngi/adv/popovich/sound.h"

namespace NGI {

namespace Popovich {

namespace {

enum {
	QU_SC17_BOY_L = 5056,
	SC_17 = 5260,
	QU_SC17_BOY_R = 5265,
	QU_SC17_TET_L = 5266,
	QU_SC17_TET_R = 5267,
	QU_SC17_STR_L = 5268,
	QU_SC17_STR_R = 5269,
	MV_SC17_DOM_1 = 5271,
	MV_SC17_DOM_2 = 5274,
	MV_SC17_DOM_3 = 5277,
	MV_SC17_DOM_4 = 5280,
	ANI_SC17_NOGI = 5283,
	MV_SC17_NOGI = 5284,
	ANI_SC17_BOOM = 5288,
	MV_SC17_BOOM = 5291,
	ANI_SC17_STONE = 5302,
	MV_SC17_STONE = 5303,
	ANI_SC17_DOM = 5308,
	ANI_SC17_PEOPLE = 5334,
	SND_17_017 = 5974,
	SND_17_007 = 6032,
	SND_17_018 = 6251,
	SND_17_019 = 6256,
	ANI_SC17_TIMER = 7430,
	MV_SC17_TIMER = 7431,
	PIC_SC17_TIMERBGR = 7434,
	PIC_SC17_DOM = 7435,
	PIC_SC17_DOTS = 7436,
	PIC_SC17_HRS_BGR = 7525,
	TK_SC17_HRS_001 = 7526,
	PIC_SC17_TEXT_HINT = 7682
};

enum {
	kVkLeft = 0x25,
	kVkRight = 0x27
};

// the timer display (0x40 bytes): timerDisplay_ctor (40EA60), timerDisplay_init (40EAB0)
struct TimerDisplay {
	Scene *_scene; // +0
	Texture *_background; // +4
	Texture *_dots; // +8
	Phase *_digits[10]; // +12: the statics of the digit 0, the phases of the movement for 1 to 9
	Common::String _text; // +52
};

// the globals 47EDF8 to 47EE3C
AniObject *scene17_nogiAni; // 47EDF8
AniObject *scene17_stoneAni; // 47EDFC
AniObject *scene17_domAni; // 47EE00
AniObject *scene17_boomAni; // 47EE04
AniObject *scene17_peopleAni; // 47EE08
PictureObject *scene17_livesPic; // 47EE0C
int scene17_hits; // 47EE10
int scene17_steerLeft; // 47EE14
int scene17_steerRight; // 47EE18
int scene17_steerTicks; // 47EE1C
PSound *scene17_sound1; // 47EE20
PSound *scene17_sound2; // 47EE24
PSound *scene17_sound3; // 47EE28
PSound *scene17_sound4; // 47EE2C
int scene17_timer; // 47EE30: MMSS, -1 when the time is up
int scene17_timerPhase; // 47EE34
PictureObject *scene17_horsePic; // 47EE38
TimerDisplay *scene17_display; // 47EE3C

int scene17_rand() {
	return g_ngi->_rnd.getRandomNumber(32767);
}

// scene17_video_ctor (40EC10), scene17_video_init (40ECF0): the video modal (vtable 470658)
class Scene17Video : public ModalVideoPlayer {
public:
	Scene17Video();

	bool init(int counterdiff) override;
};

}

// timerDisplay_ctor (40EA60)
static void timerDisplay_ctor(TimerDisplay *display) {
	display->_scene = nullptr;
	display->_background = nullptr;
	display->_dots = nullptr;

	for (int i = 0; i < 10; i++)
		display->_digits[i] = nullptr;

	display->_text.clear();
}

// timerDisplay_init (40EAB0)
static void timerDisplay_init(TimerDisplay *display) {
	display->_scene = findScene(SC_17);
	display->_background = display->_scene->findPictureObjectById(PIC_SC17_TIMERBGR, 0)->_picture;
	display->_dots = display->_scene->findPictureObjectById(PIC_SC17_DOTS, 0)->_picture;

	AniObject *timer = display->_scene->findAniObjectByCopy(ANI_SC17_TIMER, -1);
	Movement *mov = timer->getMovement(MV_SC17_TIMER);

	display->_digits[0] = mov->_prevStatic;

	for (int i = 1; i < 10; i++)
		display->_digits[i] = mov->getPhase(i - 1);

	display->_text = Common::String::format("%04i", 0);
}

// timerDisplay_drawDigits (40EB90)
static void timerDisplay_drawDigits(TimerDisplay *display, int x, int y, const Common::String &text) {
	for (int i = 0; i < 4; i++) {
		// guard: the original reads four characters of the buffer
		const int digit = i < static_cast<int>(text.size()) ? text[i] - 48 : -48;

		if (digit < 0)
			display->_digits[0]->render(x, y, 0, 0);
		else
			display->_digits[digit]->render(x, y, 0, 0);

		x += 15;

		if (i == 1)
			x += 8;
	}
}

// timerDisplay_draw (40EB50)
static void timerDisplay_draw(TimerDisplay *display) {
	display->_background->render(30, 519, 0, 0);
	display->_dots->render(107, 551, 0, 0);
	timerDisplay_drawDigits(display, 75, 544, display->_text);
}

// timerDisplay_setValue (40EBF0)
static void timerDisplay_setValue(TimerDisplay *display, int value) {
	display->_text = Common::String::format("%04i", value);
}

// scene17_timerTick (40DB50)
static void scene17_timerTick() {
	if (scene17_timer) {
		if (scene17_timerPhase == static_cast<int>(static_cast<uint>(g_ngi->_updateTicks) % 0x18)) {
			const int seconds = scene17_timer % 100 + 60 * (scene17_timer / 100) - 1;

			scene17_timer = seconds % 60 + 100 * (seconds / 60);
		}
	} else {
		scene17_timer = -1;
	}
}

// scene17_getStoneDrift (40DBD0)
static int scene17_getStoneDrift(AniObject *ani) {
	Movement *mov = ani->currMovement();

	if (!mov)
		return 0;

	const int phase = mov->_curFrame;

	if (phase >= 11)
		return (ani->getPos().x - 400) / 20;

	return static_cast<int>(static_cast<double>((phase / 2 + 10) * (scene17_steerLeft - scene17_steerRight) + phase * (ani->getPos().x - 400) / 1000) * 1.2);
}

// scene17_countSteerTicks (40DC80)
static void scene17_countSteerTicks() {
	if (scene17_steerLeft || scene17_steerRight)
		scene17_steerTicks++;
	else
		scene17_steerTicks = 0;
}

// scene17_moveObjects (40DCB0)
static void scene17_moveObjects() {
	Movement *mov = scene17_peopleAni->currMovement();

	if (mov) {
		if (mov->_title.equalsIgnoreCase("L")) {
			const int y = scene17_peopleAni->getPos().y;
			const int drift = ABS(scene17_getStoneDrift(scene17_peopleAni));

			scene17_peopleAni->setPos(scene17_peopleAni->getPos().x - drift, y);
		}

		if (mov->_title.equalsIgnoreCase("R")) {
			const int y = scene17_peopleAni->getPos().y;
			const int drift = ABS(scene17_getStoneDrift(scene17_peopleAni));

			scene17_peopleAni->setPos(scene17_peopleAni->getPos().x + drift, y);
		}

		int y = scene17_peopleAni->getPos().y;
		int x = scene17_peopleAni->getPos().x;

		scene17_peopleAni->setPos(x + scene17_getStoneDrift(scene17_peopleAni), y);

		x = scene17_peopleAni->getPos().x;
		y = scene17_peopleAni->getPos().y;

		scene17_peopleAni->setPos(x, 6 * ABS(400 - x) / 400 + y);
	}

	if (scene17_domAni->_flags & 4) {
		const int y = scene17_domAni->getPos().y;
		const int x = scene17_domAni->getPos().x;

		scene17_domAni->setPos(x + scene17_getStoneDrift(scene17_domAni), y);
	}
}

// scene17_isLandedStatic (40DE70)
static bool scene17_isLandedStatic(AniObject *ani) {
	if (!(ani->_flags & 4))
		return false;

	// guard: the original reads the statics without a test
	Statics *statics = ani->currStatics();

	if (!statics || statics->_title.empty())
		return false;

	return Common::String(statics->_title.lastChar()).equalsIgnoreCase("E");
}

// scene17_resetThrow (40DF20)
static void scene17_resetThrow() {
	scene17_hits = 0;
	scene17_stoneAni->stopMovement();
	scene17_stoneAni->show1(400, 484, MV_SC17_STONE, 0);
	scene17_peopleAni->stopQueue();
	scene17_peopleAni->hide();
	scene17_domAni->stopQueue();
	scene17_domAni->hide();
	scene17_nogiAni->stopMovement();
}

// scene17_startRound (40DF90)
static void scene17_startRound() {
	logicVar_set(kVar_Kamen, 1);
	scene17_timer = 41;
	scene17_timerPhase = static_cast<uint>(g_ngi->_updateTicks) % 0x18;
	scene17_stoneAni->_objectFlags &= ~0x100;
}

// scene17_checkEnd (40DFD0)
static void scene17_checkEnd() {
	Common::String movie;

	if (scene17_timer >= 0) {
		if (scene17_hits >= 5 && !(scene17_boomAni->_flags & 4)) {
			logicVar_set(kVar_Kamen, 2);
			scene17_resetThrow();
			movie = "movie04.avi";
		}
	} else {
		logicVar_set(kVar_Kamen, 3);
		scene17_resetThrow();
		getGameLoaderInventory()->removeAllItems();
		getGameLoaderInventory()->recalcItemPos();
		hintButton_resetPos(g_hintButton);
		movie = "movie05.avi";
	}

	if (!movie.empty()) {
		scene17_stoneAni->_objectFlags |= 0x100;
		video_clearScreen();

		Scene17Video *video = new Scene17Video();

		video->_parentObj = nullptr;
		g_ngi->_modalObject = video;

		scene_playVideo(video, movie.c_str());
	}
}

// scene17_pickSpawnPos (40E340)
static Common::Point scene17_pickSpawnPos() {
	int x;

	if ((scene17_rand() & 1) == 0)
		x = scene17_rand() % 100 + 270;
	else
		x = scene17_rand() % 100 + 430;

	if (scene17_steerLeft && static_cast<uint>(scene17_steerTicks) >= 0x64)
		x = scene17_rand() % 100 + 130;
	else if (scene17_steerRight && static_cast<uint>(scene17_steerTicks) >= 0x64)
		x = scene17_rand() % 100 + 570;

	return Common::Point(x, 20 * ABS(400 - x) / 200 + 390);
}

// scene17_spawnHouseMovement (40E400)
static void scene17_spawnHouseMovement() {
	if (logicVar_get(kVar_Kamen) != 1 || scene17_timer > 37)
		return;

	const Common::Point pos = scene17_pickSpawnPos();

	scene17_domAni->_z = 20;

	switch (scene17_rand() % 50) {
	case 0:
		scene17_domAni->show1(pos.x, pos.y, MV_SC17_DOM_1, 0);
		scene17_domAni->startMovement(MV_SC17_DOM_1, 0x66, -1);
		break;

	case 1:
		scene17_domAni->show1(pos.x, pos.y, MV_SC17_DOM_2, 0);
		scene17_domAni->startMovement(MV_SC17_DOM_2, 0x67, -1);
		break;

	case 2:
		scene17_domAni->show1(pos.x, pos.y, MV_SC17_DOM_3, 0);
		scene17_domAni->startMovement(MV_SC17_DOM_3, 0x68, -1);
		break;

	case 3:
		scene17_domAni->show1(pos.x, pos.y, MV_SC17_DOM_4, 0);
		scene17_domAni->startMovement(MV_SC17_DOM_4, 0x69, -1);
		break;

	default:
		break;
	}
}

// scene17_randomCrowdQueue (40E530)
static void scene17_randomCrowdQueue() {
	if (logicVar_get(kVar_Kamen) != 1)
		return;

	switch (scene17_rand() % 50) {
	case 0:
		Horse::runQueueCopy(QU_SC17_BOY_L, 0);
		break;

	case 1:
		Horse::runQueueCopy(QU_SC17_BOY_R, 0);
		break;

	case 2:
		Horse::runQueueCopy(QU_SC17_TET_L, 0);
		break;

	case 3:
		Horse::runQueueCopy(QU_SC17_TET_R, 0);
		break;

	case 4:
		Horse::runQueueCopy(QU_SC17_STR_L, 0);
		break;

	case 5:
		Horse::runQueueCopy(QU_SC17_STR_R, 0);
		break;

	default:
		break;
	}
}

// the sound of a hit of the house
static void scene17_playSound(PSound *sound) {
	// guard: the original calls the sound without a test
	if (sound)
		sound->play(0, 0, -1);
}

// scene17_updateStone (40E5E0)
static void scene17_updateStone() {
	scene17_nogiAni->startMovement(MV_SC17_NOGI, 0x6A, -1);
	scene17_stoneAni->startMovement(MV_SC17_STONE, 0x6B, -1);

	if (!(scene17_peopleAni->_flags & 4))
		scene17_randomCrowdQueue();

	if (!(scene17_domAni->_flags & 4) && !(scene17_boomAni->_flags & 4)) {
		if ((scene17_rand() & 1) == 0)
			scene17_spawnHouseMovement();
	}

	scene17_checkEnd();

	AniObject *ani = scene17_domAni;

	if (!(scene17_domAni->_flags & 4)) {
		if (scene17_isLandedStatic(scene17_boomAni))
			scene17_boomAni->hide();

		if (scene17_peopleAni->_flags & 4)
			scene17_peopleAni->hide();

		return;
	}

	Movement *mov = scene17_domAni->currMovement();

	if (mov && mov->_curFrame >= 11) {
		if (scene17_domAni->getPos().x >= 225 && scene17_domAni->getPos().x <= 575) {
			switch (scene17_domAni->currMovement()->_id) {
			case MV_SC17_DOM_1:
				scene17_playSound(scene17_sound1);
				break;

			case MV_SC17_DOM_2:
				scene17_playSound(scene17_sound2);
				break;

			case MV_SC17_DOM_3:
				scene17_playSound(scene17_sound3);
				break;

			case MV_SC17_DOM_4:
				scene17_playSound(scene17_sound4);
				break;

			default:
				break;
			}

			scene17_domAni->stopMovement();
			scene17_hits++;
			scene17_boomAni->show1(399, 300, MV_SC17_BOOM, 0);
			scene17_domAni->hide();
			scene17_boomAni->startMovement(MV_SC17_BOOM, 0x64, -1);
			return;
		}
	}

	mov = ani->currMovement();

	if (mov && mov->_curFrame > 11) {
		if (ani->getPos().x < -800 || scene17_domAni->getPos().x > 1600) {
			scene17_domAni->hide();
		} else {
			const int y = scene17_domAni->getPos().y;
			const int x = scene17_domAni->getPos().x;

			scene17_domAni->setPos(x + scene17_getStoneDrift(scene17_domAni), y);
		}
	}

	if (!ani->currMovement())
		ani->hide();

	if (scene17_peopleAni->_flags & 4)
		scene17_peopleAni->hide();
}

// scene17_drawLives (40E650)
static void scene17_drawLives() {
	for (int i = 0; i < 5 - scene17_hits; i++)
		scene17_livesPic->renderAtPos(201 + 50 * i, 522);
}

// scene17_update (40E6A0): the frame callback
void scene17_update() {
	if (logicVar_get(kVar_Kamen) == 1) {
		hintButton_render(g_hintButton);
		scene17_updateStone();
		scene17_moveObjects();
		scene17_countSteerTicks();
		scene17_timerTick();

		if (logicVar_get(kVar_Kamen) == 1) {
			scene17_drawLives();
			timerDisplay_setValue(scene17_display, scene17_timer);
			timerDisplay_draw(scene17_display);
		}
	}

	if (scene17_peopleAni->_flags & 4) {
		// guard: the original reads the statics without a test
		Statics *statics = scene17_peopleAni->currStatics();

		if (statics && !statics->_title.empty() && Common::String(statics->_title.lastChar()).equalsIgnoreCase("B")
				&& !scene17_peopleAni->currMovement()) {
			scene17_peopleAni->stopMovement();
			scene17_peopleAni->hide();
		}
	}
}

// scene17_video_ctor (40EC10)
Scene17Video::Scene17Video() {
	if (scene17_timer >= 0) {
		scene17_startRound();
		return;
	}

	scene17_horsePic->_z = -50;
	scene17_horsePic->setPos(g_ngi->_sceneRect.left, g_ngi->_sceneRect.top);
	scene17_horsePic->setFlags(scene17_horsePic->_flags | 4);
}

// scene17_video_init (40ECF0)
bool Scene17Video::init(int counterdiff) {
	if (ModalVideoPlayer::init(counterdiff))
		return true;

	if (scene17_timer < 0) {
		delete this;

		g_horse = new Horse();
		g_horse->startTalk(-1, TK_SC17_HRS_001, PIC_SC17_HRS_BGR);
		return true;
	}

	return false;
}

// sceneHandler17 (40E7B0, not a function in the IDB)
int sceneHandler17(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		scene17_steerLeft = 1;
		scene17_steerRight = 0;
		return 0;

	case kMsgRButtonDown2004:
		scene17_steerRight = 1;
		scene17_steerLeft = 0;
		return 0;

	case kMsgLButtonUp:
		scene17_steerLeft = 0;
		return 0;

	case kMsgKeyUp:
		if (cmd->_param == kVkLeft)
			scene17_steerLeft = 0;
		else if (cmd->_param == kVkRight)
			scene17_steerRight = 0;

		return 0;

	case 108:
		scene17_steerRight = 0;
		return 0;

	case 109:
		scene17_timer = 0;
		return 0;

	default:
		return 0;
	}
}

// scene17_initScene (40E8A0)
void scene17_initScene(Scene *sc) {
	scene17_nogiAni = sc->findAniObjectByCopy(ANI_SC17_NOGI, -1);
	scene17_stoneAni = sc->findAniObjectByCopy(ANI_SC17_STONE, -1);
	scene17_domAni = sc->findAniObjectByCopy(ANI_SC17_DOM, -1);
	scene17_boomAni = sc->findAniObjectByCopy(ANI_SC17_BOOM, -1);
	scene17_peopleAni = sc->findAniObjectByCopy(ANI_SC17_PEOPLE, -1);
	scene17_hits = 0;
	scene17_steerTicks = 0;
	scene17_sound1 = sound_findById(SND_17_007);
	scene17_sound2 = sound_findById(SND_17_017);
	scene17_sound3 = sound_findById(SND_17_018);
	scene17_sound4 = sound_findById(SND_17_019);

	scene17_display = new TimerDisplay();
	timerDisplay_ctor(scene17_display);
	timerDisplay_init(scene17_display);

	sc->findPictureObjectById(PIC_SC17_TIMERBGR, 0)->_flags &= ~4;
	sc->findPictureObjectById(PIC_SC17_DOTS, 0)->_flags &= ~4;
	scene17_livesPic = sc->findPictureObjectById(PIC_SC17_DOM, 0);
	scene17_livesPic->_flags &= ~4;

	PictureObject *hintPic = sc->findPictureObjectById(PIC_SC17_TEXT_HINT, 0);

	hintPic->_flags &= ~4;
	hintButton_setState(g_hintButton, 2);
	g_hintButton->_marker = hintPic;
	hintButton_setPos(g_hintButton, 650, 510);

	scene17_horsePic = sc->findPictureObjectById(PIC_SC17_HRS_BGR, 0);
	scene17_horsePic->_flags &= ~4;

	scene17_startRound();
}

} // End of namespace Popovich

} // End of namespace NGI
