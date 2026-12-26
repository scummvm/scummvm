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

#include "common/translation.h"

#include "castlx/metaengine.h"
#include "castlx/detection.h"
#include "castlx/castlx.h"
#include "graphics/scaler.h"

namespace Castlx {

static const ADExtraGuiOptionsMap optionsList[] = {
	{
		GAMEOPTION_ORIGINAL_SAVELOAD,
		{
			_s("Use original save/load screens"),
			_s("Use the original save/load screens instead of the ScummVM ones"),
			"original_menus",
			false,
			0,
			0
		}
	},
	AD_EXTRA_GUI_OPTIONS_TERMINATOR
};

} // End of namespace Castlx

const char *CastlxMetaEngine::getName() const {
	return "castlx";
}

const ADExtraGuiOptionsMap *CastlxMetaEngine::getAdvancedExtraGuiOptions() const {
	return Castlx::optionsList;
}

Common::Error CastlxMetaEngine::createInstance(OSystem *syst, Engine **engine, const ADGameDescription *desc) const {
	*engine = new Castlx::CastlxEngine(syst, desc);
	return Common::kNoError;
}

bool CastlxMetaEngine::hasFeature(MetaEngineFeature f) const {
	return checkExtendedSaves(f) ||
		(f == kSupportsLoadingDuringStartup);
}

/**
 * @brief A savegame made from the Options menu shows the room as it was before the menu opened
 */
void CastlxMetaEngine::getSavegameThumbnail(Graphics::Surface &thumb) {
	if (Castlx::g_engine && Castlx::g_engine->_menuScreenCopy.getPixels()) {
		const Graphics::Surface &screen = Castlx::g_engine->_menuScreenCopy;
		createThumbnail(&thumb, (const uint8 *)screen.getPixels(), screen.w, screen.h, Castlx::g_engine->_menuPaletteCopy);
	} else {
		MetaEngine::getSavegameThumbnail(thumb);
	}
}

#if PLUGIN_ENABLED_DYNAMIC(CASTLX)
REGISTER_PLUGIN_DYNAMIC(CASTLX, PLUGIN_TYPE_ENGINE, CastlxMetaEngine);
#else
REGISTER_PLUGIN_STATIC(CASTLX, PLUGIN_TYPE_ENGINE, CastlxMetaEngine);
#endif
