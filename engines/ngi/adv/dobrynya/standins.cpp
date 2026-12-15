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
#include "ngi/modal.h"
#include "ngi/adv/dobrynya/framework.h"

// Stand-ins of the menus, the dialogs and the engine core; each one goes when the real function
// is ported.

namespace NGI {

namespace Dobrynya {

BaseModalObject *menu_ctor(int flag, int arg) {
	warning("STUB/untested: Dobrynya::menu_ctor");

	return nullptr;
}

BaseModalObject *credits_ctor() {
	warning("STUB/untested: Dobrynya::credits_ctor");

	return nullptr;
}

BaseModalObject *yesNoDlg_ctor(int sceneId, int yesId, int noId) {
	warning("STUB/untested: Dobrynya::yesNoDlg_ctor");

	return nullptr;
}

BaseModalObject *options_ctor() {
	warning("STUB/untested: Dobrynya::options_ctor");

	return nullptr;
}

BaseModalObject *slotScreen_ctor(int mode) {
	warning("STUB/untested: Dobrynya::slotScreen_ctor");

	return nullptr;
}

BaseModalObject *modalObject_ctor(int pictureId, int arg) {
	warning("STUB/untested: Dobrynya::modalObject_ctor");

	return nullptr;
}

bool modalObject_init(BaseModalObject *modal) {
	warning("STUB/untested: Dobrynya::modalObject_init");

	return false;
}

bool menu_isKindOf(BaseModalObject *modal) {
	warning("STUB/untested: Dobrynya::menu_isKindOf");

	return false;
}

int behavior_pickRandomMoveForAni(int aniId) {
	warning("STUB/untested: Dobrynya::behavior_pickRandomMoveForAni");

	return -1;
}

void GameLoader_setField376(int value) {
	warning("STUB/untested: Dobrynya::GameLoader_setField376");
}

void scene370_initScene() {
	warning("STUB/untested: Dobrynya::scene370_initScene");
}

void mainmenu_drawBackground() {
	warning("STUB/untested: Dobrynya::mainmenu_drawBackground");
}

} // End of namespace Dobrynya

} // End of namespace NGI
