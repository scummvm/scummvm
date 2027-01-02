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
#include "engines/advancedDetector.h"
#include "engines/game.h"

#include "hollywood/debug.h"
#include "hollywood/monsters/detection.h"
#include "hollywood/runaway/runaway1/detection.h"

namespace Hollywood {

const PlainGameDescriptor plainGameDescriptors[] = {
	{"hollywood", "Hollywood Monsters"},
	{"runaway", "Runaway: A Road Adventure"},
	{"runaway2", "Runaway 2: The Dream of the Turtle"},
	{"runaway3", "Runaway 3: A Twist of Fate"},
	{"tnbt", "The Next BIG Thing"},
	{nullptr, nullptr}
};

const char *const directoryGlobs[] = {
	"resource",
	nullptr
};

const DebugChannelDef debugFlagList[] = {
	{Hollywood::kDebugGeneral, "general", "General debug level"},
	{Hollywood::kDebugResources, "resources", "Resource archive loading"},
	{Hollywood::kDebugScene, "scene", "Scene state and presentation"},
	{Hollywood::kDebugPath, "path", "Pathfinding and actor route tracing"},
	DEBUG_CHANNEL_END
};

const ADGameDescription gameDescriptions[] = {
#include "hollywood/runaway/runaway1/detection_tables.h"
#include "hollywood/runaway/runaway2/detection_tables.h"
#include "hollywood/runaway/runaway3/detection_tables.h"
#include "hollywood/tnbt/detection_tables.h"
#include "hollywood/monsters/detection_tables.h"

	AD_TABLE_END_MARKER
};

class HollywoodMetaEngineDetection : public AdvancedMetaEngineDetection<ADGameDescription> {
public:
	HollywoodMetaEngineDetection() : AdvancedMetaEngineDetection(Hollywood::gameDescriptions, plainGameDescriptors) {
		_flags = kADFlagPreferFallbackDetection;
		_maxScanDepth = 2;
		_directoryGlobs = directoryGlobs;
	}

	ADDetectedGames detectGame(const Common::FSNode &parent, const FileMap &allFiles, Common::Language language,
			Common::Platform platform, const Common::String &extra, uint32 skipADFlags, bool skipIncomplete) override {
#ifdef USE_TRANSLATION
		// The German catalog uses the Spanish game files and speech.
		if (language == Common::DE_DEU && allFiles.contains("MONSTERS.EXE")) {
			language = Common::ES_ESP;
			skipADFlags |= ADGF_DEMO;
		}
#endif
		// GOG replaces Runaway 3's language files in place. Older targets
		// also recorded Spanish for every installation.
		if (allFiles.contains("RESOURCE.F03") && allFiles.contains("RESOURCE.005"))
			language = Common::UNK_LANG;
		return AdvancedMetaEngineDetection::detectGame(parent, allFiles, language, platform, extra, skipADFlags, skipIncomplete);
	}

	DetectedGame toDetectedGame(const ADDetectedGame &adGame, ADDetectedGameExtraInfo *extraInfo) const override {
		DetectedGame game = AdvancedMetaEngineDetection::toDetectedGame(adGame, extraInfo);
		if (game.gameId == "hollywood" && (adGame.desc->flags & kMonstersTranslationFlags))
			game.appendGUIOptions(Common::getGameGUIOptionsDescriptionLanguage(Common::DE_DEU));
		if (game.gameId == "runaway" && !(adGame.desc->flags & ADGF_DEMO))
			game.appendGUIOptions(Common::getGameGUIOptionsDescription(GAMEOPTION_ACHIEVEMENT_NOTIFICATIONS));
		if (adGame.desc->platform == Common::kPlatformIOS) {
			for (const auto &entry : kRunawayIOSLanguages)
				game.appendGUIOptions(Common::getGameGUIOptionsDescriptionLanguage(entry.language));
		}
		return game;
	}

	ADDetectedGame fallbackDetect(const FileMap &allFiles, const Common::FSList &fslist,
			ADDetectedGameExtraInfo **extra) const override {
		ADDetectedGame game = detectGameFilebased(allFiles, monstersFileBasedFallback);
		if (!game.desc)
			return ADDetectedGame();

		game.desc = detectMonstersVariant(allFiles);
		if (!game.desc)
			return ADDetectedGame();

		return game;
	}

	const char *getName() const override {
		return "hollywood";
	}

	const char *getEngineName() const override {
		return "Hollywood Monsters & Runaway";
	}

	const char *getOriginalCopyright() const override {
		return "Hollywood Monsters and Runaway (C) Pendulo Studios";
	}

	const DebugChannelDef *getDebugChannels() const override {
		return debugFlagList;
	}
};

} // End of namespace Hollywood

REGISTER_PLUGIN_STATIC(HOLLYWOOD_DETECTION, PLUGIN_TYPE_ENGINE_DETECTION, Hollywood::HollywoodMetaEngineDetection);
