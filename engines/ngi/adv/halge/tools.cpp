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
#include "ngi/adv/barmalei/cursor.h"
#include "ngi/adv/halge/help.h"
#include "ngi/adv/halge/inventory.h"
#include "ngi/adv/halge/statusbar.h"
#include "ngi/adv/halge/tools.h"

namespace NGI {

namespace Halge {

AniObject *aniOf(Game &game, int id, int copy) {
	return game._scene ? game._scene->aniById(id, copy) : nullptr;
}

// the field +84 of the movement (the phases of its own movement or of the one it mirrors, and one)
int phaseCount(AniObject *ani, int movementId) {
	Movement *movement = ani ? ani->getMovement(movementId) : nullptr;

	if (!movement)
		return 1;

	return (movement->_currMovement ? movement->_currMovement->_phases.size() : movement->_phases.size()) + 1;
}

void showHelpPage(Game &game, int page, int type) {
	game._help->openPage(page, type);
	game._help->open(new Message(0, 0, 0, 0, 0, 1, 0, 0, 0), new Message(0, 0, 0, 0, 0, 1, 0, 0, 0));
}

void sendGlobal(Game &game, int kind) {
	Message message(0, kind, 0, 0, 0, 1, 0, 0, 0);

	Game::globalHandler(game, &message);
}

Common::Point backgroundSize(Scene *scene) {
	if (!scene || scene->_pictureObjects.empty())
		return Common::Point(0, 0);

	const Common::Point size = scene->_pictureObjects[0]->getFullSize();

	return Common::Point(size.x, size.y);
}

int heldItemId(Game &game) {
	PictureObject *held = game._statusBar->_inventory->held();

	return held ? (held->_id & 0xFFFF) : 0;
}

void dropHeldAfterClick(Game &game) {
	if (heldItemId(game))
		game._statusBar->_inventory->dropHeld(false);
}

// ScrollLimits_chooseEdgeCursor (4504B0)
int edgeCursor(Game &game, int x, int y) {
	const Common::Rect &view = g_ngi->_sceneRect;
	const Barmalei::ScrollLimits &limits = game._scrollLimits;

	if (y >= view.bottom)
		return game._statusBar->_inventory->cursor();

	if (x >= view.left + 150 || view.left < limits._left) {
		if (x > view.right - 150 && view.right <= limits._right)
			return Barmalei::kCursorRight;
	} else {
		return Barmalei::kCursorLeft;
	}

	return Barmalei::kCursorPointer;
}

} // End of namespace Halge

} // End of namespace NGI
