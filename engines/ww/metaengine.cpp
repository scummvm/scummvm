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

#include "ww/detection.h"
#include "ww/ww.h"

#include "engines/advancedDetector.h"

#include "common/config-manager.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/translation.h"

namespace WW {
static const ADExtraGuiOptionsMap optionsList[] = {
	{
		GAMEOPTION_ORIGINAL_SAVELOAD,
		{
			_s("Use original save/load screens"),
			_s("Use the original save/load screens instead of the ScummVM ones"),
			"originalsaveload",
			false,
			0,
			0
		}
	},

	AD_EXTRA_GUI_OPTIONS_TERMINATOR
};

uint32 WWEngine::getFeatures() const {
	return _gameDescription->desc.flags;
}

int WWEngine::getGameId() const {
	return _gameDescription->gameID;
}
} // namespace WW

class WWMetaEngine : public AdvancedMetaEngine<WW::WWGameDescription> {
public:
	const char *getName() const override {
		return "ww";
	}
	const ADExtraGuiOptionsMap *getAdvancedExtraGuiOptions() const override {
		return WW::optionsList;
	}

	Common::Error createInstance(OSystem *syst, Engine **engine, const WW::WWGameDescription *desc) const override;
	bool hasFeature(MetaEngineFeature f) const override;
	SaveStateList listSaves(const char *target) const override;
	SaveStateDescriptor querySaveMetaInfos(const char *target, int slot) const override;
	int getMaximumSaveSlot() const override { return 99; }
};

bool WWMetaEngine::hasFeature(MetaEngineFeature f) const {
	return (f == kSupportsListSaves) ||
		   (f == kSupportsLoadingDuringStartup) ||
		   (f == kSavesSupportMetaInfo) ||
		   (f == kSavesSupportThumbnail) ||
		   (f == kSavesSupportCreationDate) ||
		   (f == kSavesSupportPlayTime);
}

Common::Error WWMetaEngine::createInstance(OSystem *syst, Engine **engine, const WW::WWGameDescription *desc) const {
	*engine = new WW::WWEngine(syst, desc);

	return Common::kNoError;
}

// The savegames keep the filename and the data of the original games (ww##.sav, dh##.sav),
// followed by the ScummVM header. Savegames of the original games don't have this header.
static void getSavegameFormat(const char *target, Common::String &prefix, int &originalSize) {
	const Common::ConfigManager::Domain *domain = ConfMan.getDomain(target);
	if (domain && domain->getValOrDefault("gameid") == "darkhalf") {
		prefix = "dh";
		originalSize = 700;
	} else {
		prefix = "ww";
		originalSize = 1135;
	}
}

// Returns true if the savegame has a ScummVM header, which is then read
static bool readScummVMHeader(Common::InSaveFile *file, int originalSize, WW::SavegameHeader &header, bool skipThumbnail) {
	char buffer[kWWSavegameStrSize + 1];
	if (file->size() < originalSize + 5)
		return false;

	file->seek(originalSize);
	file->read(buffer, kWWSavegameStrSize + 1);
	return !strncmp(buffer, WW::savegameStr, kWWSavegameStrSize + 1) && WW::WWEngine::readSavegameHeader(file, header, skipThumbnail);
}

SaveStateList WWMetaEngine::listSaves(const char *target) const {
	Common::String prefix;
	int originalSize;
	getSavegameFormat(target, prefix, originalSize);

	Common::SaveFileManager *saveFileMan = g_system->getSavefileManager();
	const Common::String pattern = prefix + "##.sav";
	Common::StringArray filenames = saveFileMan->listSavefiles(pattern);

	SaveStateList saveList;
	for (const auto &filename : filenames) {
		// Obtain the 2 digits from the filename, since they correspond to the save slot
		Common::String numb = filename.substr(2, 2);
		const int slotNum = atoi(numb.c_str());

		if (slotNum >= 0 && slotNum <= 99) {
			Common::InSaveFile *file = saveFileMan->openForLoading(filename);
			if (file) {
				WW::SavegameHeader header;
				if (readScummVMHeader(file, originalSize, header, true))
					saveList.push_back(SaveStateDescriptor(this, slotNum, header.saveName));
				else if (file->size() < originalSize + 5)
					// Savegame of the original game
					saveList.push_back(SaveStateDescriptor(this, slotNum, "Unknown"));
				delete file;
			}
		}
	}

	// Sort saves based on slot number.
	Common::sort(saveList.begin(), saveList.end(), SaveStateDescriptorSlotComparator());
	return saveList;
}

SaveStateDescriptor WWMetaEngine::querySaveMetaInfos(const char *target, int slot) const {
	Common::String prefix;
	int originalSize;
	getSavegameFormat(target, prefix, originalSize);

	Common::String fileName = Common::String::format("%s%02d.sav", prefix.c_str(), slot);
	Common::InSaveFile *f = g_system->getSavefileManager()->openForLoading(fileName);

	if (f) {
		WW::SavegameHeader header;
		const bool hasHeader = readScummVMHeader(f, originalSize, header, false);
		delete f;

		if (!hasHeader) {
			// Original savegame perhaps?
			SaveStateDescriptor desc(this, slot, "Unknown");
			return desc;
		}

		// Create the return descriptor
		SaveStateDescriptor desc(this, slot, header.saveName);
		desc.setThumbnail(header.thumbnail);
		desc.setSaveDate(header.saveYear, header.saveMonth, header.saveDay);
		desc.setSaveTime(header.saveHour, header.saveMinutes);

		if (header.playTime) {
			desc.setPlayTime(header.playTime * 1000);
		}

		return desc;
	}

	return SaveStateDescriptor();
}

#if PLUGIN_ENABLED_DYNAMIC(WW)
	REGISTER_PLUGIN_DYNAMIC(WW, PLUGIN_TYPE_ENGINE, WWMetaEngine);
#else
	REGISTER_PLUGIN_STATIC(WW, PLUGIN_TYPE_ENGINE, WWMetaEngine);
#endif
