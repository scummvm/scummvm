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
	ANI_INV_JEWEL = 379,
	MV_AL_DOWN = 5097,
	ANI_SC12_FLAG = 5213,
	MV_AL_LEZET_UP = 5219,
	ST_AL_LEZET = 5220,
	MV_AL_LEZET_BEGIN = 5221,
	MV_AL_TAKE_JEWEL = 5223,
	MV_AL_SLIDE = 5225,
	ANI_SC12_STOLB = 5229,
	PIC_SC12_BLOCK = 5250,
	PIC_SC12_IND = 5252,
	MSG_SLIDE = 5257,
	SND_12_009 = 6168,
	SND_12_010 = 6169,
	MV_AL_LEZET_END = 6607,
	ANI_INV_JEWELS = 7076
};

// the globals 47ECE0 to 47ED00
int scene12_poleCount; // 47ECE0
int scene12_slideCount; // 47ECE4
PictureObject *scene12_indPic; // 47ECE8
PictureObject *scene12_blockPic; // 47ECEC
AniObject *scene12_stolbAni; // 47ECF0
AniObject *scene12_flagAni; // 47ECF4
PSound *scene12_sound1; // 47ECF8
PSound *scene12_sound2; // 47ECFC
int scene12_soundPlaying; // 47ED00

}

// scene12_updateZ (40B8F0)
static void scene12_updateZ() {
	if (!logicVar_get(kVar_Stolb) || logicVar_get(kVar_Stolb) == 5) {
		if (g_alesha->getPosY() <= 1010)
			scene12_stolbAni->_z = -10;
		else
			scene12_stolbAni->_z = 10;
	} else {
		scene12_stolbAni->_z = 10;
	}

	Movement *mov = g_alesha->currMovement();

	if (mov) {
		if (mov->_id == MV_AL_LEZET_BEGIN || mov->_id == MV_AL_LEZET_END)
			scene12_stolbAni->_z = 10;
	}

	if (g_alesha->_staticsId == ST_AL_LEZET)
		scene12_stolbAni->_z = 10;
}

// scene12_giveJewel (40B9A0)
static void scene12_giveJewel() {
	Inventory2 *inventory = getGameLoaderInventory();

	if (static_cast<uint16>(inventory->getCountItemsWithId(ANI_INV_JEWEL)) || static_cast<uint16>(inventory->getCountItemsWithId(ANI_INV_JEWELS))) {
		if (logicVar_get(kVar_Lyubava) == 3) {
			if (static_cast<uint16>(inventory->getCountItemsWithId(ANI_INV_JEWEL)) == 1) {
				inventory->addItem(ANI_INV_JEWELS, 1);
				inventory->removeItem(ANI_INV_JEWEL, 2);
				inventory->recalcItemPos();
			}
		}
	} else {
		inventory->addItem(ANI_INV_JEWEL, 1);
		inventory->recalcItemPos();
	}
}

// scene12_takeJewel (40BA40)
static void scene12_takeJewel(int x, int y) {
	g_alesha->show1(x, y, MV_AL_TAKE_JEWEL, 0);
	g_alesha->startMovement(MV_AL_TAKE_JEWEL, 0x66, -1);

	scene12_giveJewel();
}

// scene12_playPoleSound (40BA80)
static void scene12_playPoleSound() {
	if (!scene12_soundPlaying) {
		// guard: the original calls the sound without a test
		if (scene12_sound2)
			scene12_sound2->play(1, 0, -1);

		scene12_soundPlaying = 1;
	}
}

// the sound of the pole stops
static void scene12_stopPoleSound() {
	// guard: the original calls the sound without a test
	if (scene12_sound2)
		scene12_sound2->stop();

	scene12_soundPlaying = 0;
}

// scene12_poleCounter (40BAB0)
static void scene12_poleCounter() {
	if (!logicVar_get(kVar_Stolb))
		return;

	if (logicVar_get(kVar_Stolb) == 5)
		return;

	if (scene12_poleCount >= 9)
		return;

	scene12_slideCount = 2;
	scene12_poleCount++;

	Movement *mov = g_alesha->currMovement();

	if (mov && mov->_curFrame == 7)
		scene12_slideCount = 3;

	if ((logicVar_get(kVar_Stolb) == 1 || logicVar_get(kVar_Stolb) == 2) && g_alesha->getPosY() - g_alesha->getSomeXY().y > 238) {
		int posY = g_alesha->getPosY();

		if (posY > 956)
			posY = 956;

		g_alesha->stopMovement();
		g_alesha->show1(378, posY, MV_AL_LEZET_UP, 0);
		g_alesha->startMovement(MV_AL_LEZET_UP, 0x64, -1);
	} else if (logicVar_get(kVar_Stolb) == 3) {
		logicVar_set(kVar_Stolb, 2);
	}
}

// scene12_poleAction (40BBE0)
static void scene12_poleAction(int x, int y, int state) {
	switch (state) {
	case 2:
		if (g_alesha->getPosY() - g_alesha->getSomeXY().y > 238) {
			if (g_alesha->startMovement(MV_AL_LEZET_UP, 0x65, -1)) {
				scene12_stopPoleSound();

				// guard: the original calls the sound without a test
				if (scene12_sound1)
					scene12_sound1->play(0, 0, -1);
			}

			return;
		}

		scene12_takeJewel(x, y);
		return;

	case 4:
		if (y >= 956) {
			g_alesha->startMovement(MV_AL_LEZET_END, 0x66, -1);
			scene12_stopPoleSound();
			logicVar_set(kVar_Stolb, 0);
		} else {
			g_alesha->show1(x, y + 10, MV_AL_DOWN, 0);
			scene12_playPoleSound();
			scene12_indPic->_flags &= ~4;
		}

		break;

	case 3:
		if (y <= 278) {
			scene12_takeJewel(x, y);
			return;
		}

		if (y >= 956) {
			g_alesha->startMovement(MV_AL_LEZET_END, 0x67, -1);
			scene12_stopPoleSound();
			logicVar_set(kVar_Stolb, 5);
			scene12_poleCount = 0;
			scene12_slideCount = 2;
			scene12_indPic->_flags &= ~4;
		} else {
			g_alesha->setStatic(ST_AL_LEZET);
			g_alesha->show1(378, y + 10, MV_AL_SLIDE, 0);
			scene12_playPoleSound();
		}

		break;

	default:
		break;
	}
}

// scene12_poleUpdate (40BE30)
static void scene12_poleUpdate() {
	if (logicVar_get(kVar_Stolb)) {
		if (logicVar_get(kVar_Stolb) != 5) {
			const int state = logicVar_get(kVar_Stolb);
			const Common::Point pos = g_alesha->getPos();

			scene12_poleAction(pos.x, pos.y, state);

			if (logicVar_get(kVar_Stolb)) {
				if (static_cast<uint>(logicVar_get(kVar_Stolb)) <= 3 && logicVar_get(kVar_Stolb) != 3 && !scene12_slideCount)
					logicVar_set(kVar_Stolb, 3);
			}
		}
	}

	if (g_alesha->_flags & 4) {
		if (logicVar_get(kVar_Stolb) == 5 && g_alesha->_staticsId == ST_AL_LEZET)
			logicVar_set(kVar_Stolb, 2);
	}
}

// the code at 40BD90 (not a function in the IDB): the hint button and the climb marks
static void scene12_drawHud() {
	if (!logicVar_get(kVar_Stolb) || logicVar_get(kVar_Stolb) == 4 || logicVar_get(kVar_Stolb) == 5)
		return;

	const Common::Rect &rc = g_ngi->_sceneRect;

	hintButton_render(g_hintButton);
	scene12_indPic->renderAtPos(0x28, rc.top + 7);

	int y = 0xFC;

	for (int i = 9; i > scene12_poleCount; i--) {
		scene12_blockPic->renderAtPos(0x37, y + rc.top + 14);
		y -= 0x1C;
	}
}

// scene12_update (40BF10): the frame callback
void scene12_update() {
	scene12_poleUpdate();
	scene12_drawHud();
}

// sceneHandler12 (40BF20)
int sceneHandler12(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_SLIDE:
		scene12_slideCount--;
		return 0;

	case 109:
		scene12_giveJewel();
		return 0;

	case kMsgLButtonDown:
		scene12_poleCounter();
		return 0;

	case kMsgUpdate: {
		scene12_updateZ();

		if (g_heroAni) {
			const Common::Rect &rc = g_ngi->_sceneRect;

			if (g_heroAni->getPos().y < rc.top + 200)
				g_ngi->_currentScene->_y = g_heroAni->getPos().y - rc.top - 300;

			if (g_heroAni->getPos().y > rc.bottom - 200)
				g_ngi->_currentScene->_y = g_heroAni->getPos().y - rc.bottom + 300;
		}

		return 1;
	}

	default:
		return 0;
	}
}

// scene12_initScene (40C010)
void scene12_initScene(Scene *sc) {
	scene12_poleCount = 0;
	scene12_indPic = sc->findPictureObjectById(PIC_SC12_IND, 0);
	scene12_blockPic = sc->findPictureObjectById(PIC_SC12_BLOCK, 0);
	scene12_indPic->_flags &= ~4;
	scene12_blockPic->_flags &= ~4;
	scene12_slideCount = 2;
	scene12_stolbAni = sc->findAniObjectByCopy(ANI_SC12_STOLB, -1);
	scene12_flagAni = sc->findAniObjectByCopy(ANI_SC12_FLAG, -1);
	scene12_flagAni->_z = 100;
	scene12_sound1 = sound_findById(SND_12_009);
	scene12_sound2 = sound_findById(SND_12_010);
	scene12_soundPlaying = 0;

	hintButton_resetPos(g_hintButton);
	hintButton_setState(g_hintButton, 1);

	if (logicVar_get(kVar_Yarmarka) == 1) {
		music_setTrackEnabled(0, false);
		music_setTrackEnabled(1, true);
	}
}

} // End of namespace Popovich

} // End of namespace NGI
