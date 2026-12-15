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

#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/dobrynya/framework.h"

namespace NGI {

namespace Dobrynya {

namespace {

enum {
	SC_COMMON = 300,
	PIC_HINT_BUTTON = 1206,
	PIC_HINT_BUTTONS = 1207,
	PIC_HINT_KEYBOARD = 1208,
	PIC_HINT_KEYBOARD_2 = 1215
};

// the dough items (4828E8): the first 10 are counted, the last 3 are in the recipes
const int kDoughItems[13] = {
	682, 688, 685, 692, 697, 694, 709, 706, 723, 726, 703, 700, 5253
};

// the logic variable of the dough, windows-1251: Тесто
const char kVarTesto[] = "\xD2\xE5\xF1\xF2\xEE";

}

// blink_init (407C30)
bool Blink::init(Scene *scene) {
	PictureObject *picture = scene->findPictureObjectById(static_cast<int16>(_pictureId), 0);

	if (picture) {
		_texture = picture->_picture;

		if (_texture)
			return true;

		warning("CBlinkController:Init : cannot get picture from object %i", _pictureId);
		return false;
	}

	AniObject *ani = scene->findAniObjectById(_pictureId, -1);

	if (!ani) {
		warning("CBlinkController:Init : picture %i not found in scene,m_nPicId", _pictureId);
		return false;
	}

	Movement *movement = ani->getMovementByIndex(1);

	// guard: the original reads the statics without a test
	if (!movement || !movement->_nextStatic)
		return false;

	_texture = movement->_nextStatic->getTexture();

	return true;
}

// blink_update (407CD0)
void Blink::update(int ms) {
	const byte alpha = static_cast<byte>(static_cast<int64>(sin(_phase) * _amplitude + _centre));

	_phase = _step + _phase;

	if (!(static_cast<uint>(g_ngi->_updateTicks) % static_cast<uint>(_period)))
		_phase = static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * _jitter * 0.00003051850947599719 + _phase;

	if (_phase > 6.28)
		_phase = _phase - 6.28;

	// guard: the original sets the alpha without a test
	if (_texture)
		_texture->setAlpha(alpha);
}

// hint_ctor (407820)
Hint::Hint(int mode) {
	Scene *common = g_ngi->findSceneEnsureLoaded(SC_COMMON);

	switch (mode) {
	case 0:
		break;

	case 1:
		_picture = common->findPictureObjectById(PIC_HINT_BUTTON, 0);
		break;

	case 2:
		_picture = common->findPictureObjectById(PIC_HINT_BUTTONS, 0);
		break;

	case 3:
		_picture = common->findPictureObjectById(PIC_HINT_KEYBOARD, 0);
		break;

	case 4:
		_picture = common->findPictureObjectById(PIC_HINT_KEYBOARD_2, 0);
		break;

	default:
		warning("CHint::SetMode: unknown mode!");
		break;
	}
}

// hint_render (407990)
void Hint::render() {
	const Common::Rect &rc = g_ngi->_sceneRect;

	if (_picture)
		_picture->renderAtPos(rc.left + _x, rc.top + _y);

	if (_marker)
		_marker->renderAtPos(rc.left + 570, rc.top + 570);
}

// hudBar_dtor (4147F0)
HudBar::~HudBar() {
	delete _ani;
}

// hudBar_render (414900)
void HudBar::render() {
	if (!_ani)
		return;

	const Common::Rect &rc = g_ngi->_sceneRect;

	_ani->setPos(rc.left + _x, rc.top + _y);
	_ani->render();
}

// hudBar_init (414850)
bool HudBar::init(Scene *scene) {
	AniObject *ani = scene->findAniObjectById(_aniId, -1);

	if (!ani) {
		Scene *common = g_ngi->findScene(SC_COMMON);

		// guard: the original does not test the scene
		if (common)
			ani = common->findAniObjectById(_aniId, -1);
	}

	if (ani)
		_ani = new AniObject(ani);

	applyFrame();

	return true;
}

// hudBar_setValue (414940)
void HudBar::setValue(int frame) {
	_frame = frame;
	applyFrame();
}

// hudBar_applyFrame (414950)
void HudBar::applyFrame() {
	if (!_ani)
		return;

	if (_ani->currMovement()) {
		_ani->currMovement()->setCurFrame(_frame);
		return;
	}

	Movement *movement = _ani->getMovementByIndex(1);

	if (!movement)
		return;

	const Common::Rect &rc = g_ngi->_sceneRect;
	const int movementId = static_cast<uint16>(movement->_id);

	_ani->show1(rc.left + _x, rc.top + _y, movementId, 0);
	_ani->startMovement(movementId, g_ngi->_globalMessageQueueList->compact(), -1);

	// guard: the original sets the frame without a test
	if (_ani->currMovement())
		_ani->currMovement()->setCurFrame(_frame);
}

// testoCtrl_init (40D4A0)
bool TestoCtrl::init(Scene *scene) {
	_state = Popovich::logicVar_get(kVarTesto);

	return true;
}

// testoCtrl_onFrame (40D4C0)
void TestoCtrl::update(int ms) {
	Inventory2 *inventory = getGameLoaderInventory();
	int state = 1;

	for (int i = 0; i < 10; i++) {
		if (static_cast<uint16>(inventory->getCountItemsWithId(kDoughItems[i])))
			state = 0;
	}

	if (_state == state)
		return;

	_state = state;
	Popovich::logicVar_set(kVarTesto, state);

	const int count = inventoryPool_getCount();

	for (int item = 0; item < count; item++) {
		for (int k = 10; k < 13; k++) {
			if (kDoughItems[k] != static_cast<uint16>(inventoryPool_getItemId(item)))
				continue;

			const int recipes = inventoryPool_getRecipeCount(item);

			for (int recipe = 0; recipe < recipes; recipe++) {
				for (int m = 10; m < 13; m++) {
					if (kDoughItems[m] != static_cast<uint16>(inventoryPool_getRecipeItemId(item, recipe)))
						continue;

					int flags = inventoryPool_getRecipeFlags(item, recipe);

					if (_state)
						flags &= ~4;
					else
						flags |= 4;

					inventoryPool_setRecipeFlags(item, recipe, flags);
				}
			}
		}
	}
}

} // End of namespace Dobrynya

} // End of namespace NGI
