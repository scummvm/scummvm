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

#include "lasthalf/lasthalf.h"
#include "lasthalf/detection.h"

#include "base/plugins.h"
#include "common/translation.h"
#include "engines/advancedDetector.h"

namespace Lasthalf {

class LasthalfMetaEngine : public AdvancedMetaEngine<LasthalfGameDescription> {
public:
	const char *getName() const override {
		return "lasthalf";
	}

	Common::Error createInstance(OSystem *syst, Engine **engine, const LasthalfGameDescription *gd) const override;

	bool hasFeature(MetaEngineFeature f) const override;
};

Common::Error LasthalfMetaEngine::createInstance(OSystem *syst, Engine **engine, const LasthalfGameDescription *gd) const {
	*engine = new LasthalfEngine(syst, gd);
	return Common::kNoError;
}

// Save features: kSimpleSavesNames makes the metaengine's savefile naming
// ("%s.%03d") match Engine::getSaveStateName; kSavesUseExtendedFormat enables
// the default listSaves/querySaveMetaInfos (extended header appended by
// Engine::saveGameState); the meta-info features expose the header's
// description, thumbnail, date and play time to the save/load dialogs.
bool LasthalfMetaEngine::hasFeature(MetaEngineFeature f) const {
	return
		(f == kSupportsListSaves) ||
		(f == kSupportsLoadingDuringStartup) ||
		(f == kSupportsDeleteSave) ||
		(f == kSimpleSavesNames) ||
		(f == kSavesUseExtendedFormat) ||
		(f == kSavesSupportMetaInfo) ||
		(f == kSavesSupportThumbnail) ||
		(f == kSavesSupportCreationDate) ||
		(f == kSavesSupportPlayTime);
}

} // End of namespace Lasthalf

#if PLUGIN_ENABLED_DYNAMIC(LASTHALF)
	REGISTER_PLUGIN_DYNAMIC(LASTHALF, PLUGIN_TYPE_ENGINE, Lasthalf::LasthalfMetaEngine);
#else
	REGISTER_PLUGIN_STATIC(LASTHALF, PLUGIN_TYPE_ENGINE, Lasthalf::LasthalfMetaEngine);
#endif
