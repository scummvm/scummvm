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

#include "base/plugins.h"

#include "common/savefile.h"
#include "common/system.h"
#include "common/translation.h"

#include "engines/advancedDetector.h"

#include "blueice/blueice.h"
#include "blueice/detection.h"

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
	{
		GAMEOPTION_ORIGINAL_SFX,
		{
			_s("Play sound effects as in the original"),
			_s("Play every sound effect as 11 kHz mono, like the original. A few stereo or 22 kHz sounds then play slowed down"),
			"originalsfx",
			false,
			0,
			0
		}
	},
	AD_EXTRA_GUI_OPTIONS_TERMINATOR
};

class BlueIceMetaEngine : public AdvancedMetaEngine<ADGameDescription> {
public:
	const char *getName() const override {
		return "blueice";
	}

	const ADExtraGuiOptionsMap *getAdvancedExtraGuiOptions() const override {
		return optionsList;
	}

	Common::Error createInstance(OSystem *syst, Engine **engine, const ADGameDescription *desc) const override {
		*engine = new BlueIce::BlueIceEngine(syst, desc);
		return Common::kNoError;
	}

	bool hasFeature(MetaEngineFeature f) const override {
		return f == kSupportsListSaves || f == kSupportsLoadingDuringStartup || f == kSavesSupportMetaInfo ||
		       f == kSavesSupportThumbnail || f == kSavesSupportCreationDate || f == kSavesSupportPlayTime;
	}

	int getMaximumSaveSlot() const override {
		return BlueIce::kMaxSaveSlot;
	}

	int getAutosaveSlot() const override {
		return BlueIce::kAutosaveSlot;
	}

	SaveStateList listSaves(const char *target) const override;
	SaveStateDescriptor querySaveMetaInfos(const char *target, int slot) const override;
};

// Returns true if the savegame has a ScummVM header (after the data of the original savegame),
// which is then read. Savegames of the original game don't have it.
static bool readScummVMHeader(Common::SeekableReadStream *file, BlueIce::SavegameHeader &header, bool skipThumbnail) {
	char signature[BlueIce::kSavegameSignatureSize + 1];
	if (file->size() < BlueIce::kOriginalSaveSize + (int)sizeof(signature))
		return false;

	file->seek(BlueIce::kOriginalSaveSize);
	if (file->read(signature, sizeof(signature)) != sizeof(signature))
		return false;
	return !memcmp(signature, BlueIce::kSavegameSignature, sizeof(signature)) &&
	       BlueIce::BlueIceEngine::readSavegameHeader(file, header, skipThumbnail);
}

SaveStateList BlueIceMetaEngine::listSaves(const char *target) const {
	Common::SaveFileManager *saveFileMan = g_system->getSavefileManager();
	Common::StringArray filenames = saveFileMan->listSavefiles("SAVE##.ICE");

	SaveStateList saveList;
	for (uint i = 0; i < filenames.size(); i++) {
		// The 2 digits of the name are the slot
		int slot = atoi(filenames[i].substr(4, 2).c_str());
		if (slot < 0 || slot > BlueIce::kMaxSaveSlot)
			continue;

		Common::InSaveFile *file = saveFileMan->openForLoading(filenames[i]);
		if (!file)
			continue;
		BlueIce::SavegameHeader header;
		if (readScummVMHeader(file, header, true))
			saveList.push_back(SaveStateDescriptor(this, slot, header.saveName));
		else if (file->size() >= BlueIce::kOriginalSaveSize)
			// Savegame of the original game
			saveList.push_back(SaveStateDescriptor(this, slot, "Unknown"));
		delete file;
	}

	Common::sort(saveList.begin(), saveList.end(), SaveStateDescriptorSlotComparator());
	return saveList;
}

SaveStateDescriptor BlueIceMetaEngine::querySaveMetaInfos(const char *target, int slot) const {
	Common::InSaveFile *file = g_system->getSavefileManager()->openForLoading(BlueIce::BlueIceEngine::getSavegameFilename(slot));
	if (!file)
		return SaveStateDescriptor();

	BlueIce::SavegameHeader header;
	bool hasHeader = readScummVMHeader(file, header, false);
	delete file;
	if (!hasHeader)
		return SaveStateDescriptor(this, slot, "Unknown");

	SaveStateDescriptor desc(this, slot, header.saveName);
	desc.setThumbnail(header.thumbnail);
	desc.setSaveDate(header.saveYear, header.saveMonth, header.saveDay);
	desc.setSaveTime(header.saveHour, header.saveMinutes);
	if (header.playTime)
		desc.setPlayTime(header.playTime * 1000);
	return desc;
}

#if PLUGIN_ENABLED_DYNAMIC(BLUEICE)
	REGISTER_PLUGIN_DYNAMIC(BLUEICE, PLUGIN_TYPE_ENGINE, BlueIceMetaEngine);
#else
	REGISTER_PLUGIN_STATIC(BLUEICE, PLUGIN_TYPE_ENGINE, BlueIceMetaEngine);
#endif
