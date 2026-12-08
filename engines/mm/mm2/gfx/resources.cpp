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
 */

#include "engines/engine.h"
#include "mm/mm2/gfx/text.h"
#include "common/file.h"
#include "common/str.h"
#include "common/translation.h"
#include "engines/util.h"
#include "mm/mm2/gfx/resources.h"

namespace MM {
namespace MM2 {
namespace Gfx {

bool Resources::loadFont() {
	Common::File file;
	if (!file.open("mm2.ch") || file.size() < 128 * kTextCellHeight) {
		GUIErrorMessage(_("Could not load the game font MM2.CH"));
		return false;
	}
	_font.resize(file.size());
	return file.read(_font.data(), _font.size()) == _font.size();
}

Common::Path Resources::imageName(const char *name, Common::RenderMode mode) const {
	Common::String filename(name);
	filename += mode == Common::kRenderCGA ? ".4" : ".16";
	return Common::Path(filename);
}

} // namespace Gfx
} // namespace MM2
} // namespace MM
