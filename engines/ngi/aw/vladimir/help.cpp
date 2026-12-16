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
#include "ngi/ngi32.h"
#include "ngi/statics.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/vladimir/ui.h"
#include "ngi/aw/vladimir/framework.h"

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

// menu_openDialog01 (41CFA0): Dialog01
void menu_openDialog01() {
	project_enterScene(421, 0);
}

// menu_openHelpDialog (41CFC0): DialogHelp1
void menu_openHelpDialog() {
	project_enterScene(7008, 1);
}

// drawTextGameFont (460620)
void drawTextGameFont(const char *text, int x, int y) {
	FontInfo *info = static_cast<CVladimirProject *>(getProject())->getGameFontInfo();

	if (info)
		vrtPutText(info, text, x, y);
}

// picture_isPixelOpaque (460670)
bool picture_isPixelOpaque(AniObject *ani, int x, int y) {
	Texture *texture = ani->getTexture();

	// guard: the original reads the texture without a test
	if (!texture)
		return false;

	const Common::Point pos = ani->getPos();
	const Common::Point phase = ani->getSomeXY();

	return texture->isPixelOpaqueAtPos(x + texture->_x - pos.x + phase.x, y + texture->_y - pos.y + phase.y);
}

// CAwPicture_assign (4669F0)
void CAwPicture_assign(CAwPicture *dest, const CAwPicture &src) {
	// CRegion_assign2 (45AAF0)
	dest->_id = src._id;
	dest->_name = src._name;
	dest->_flags = src._flags;
	dest->_unusedId = src._unusedId;
	dest->_region.setOrigin(src._region.getOrigin());
	dest->_region._data = src._region._data;
	dest->_region.updateBounds();
	dest->_idVis = src._idVis;
	dest->_visibleFlag = src._visibleFlag;

	dest->unload();

	dest->_useDirectX = src._useDirectX;
	dest->_n304 = src._n304;
	dest->_texture = nullptr;

	for (int i = 0; i < 4; i++)
		dest->_copy288[i] = src._copy288[i];

	dest->_file = src._file;
	dest->_tiles.clear();
}

} // End of namespace Vladimir

} // End of namespace NGI
