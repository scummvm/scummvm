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

#include "engines/advancedDetector.h"

#include "engines/nancy/detection.h"
#include "engines/nancy/nancy.h"
#include "engines/nancy/graphics.h"
#include "engines/nancy/input.h"
#include "engines/nancy/state/scene.h"

#include "common/translation.h"
#include "common/config-manager.h"

#include "graphics/scaler.h"

static const ADExtraGuiOptionsMap optionsList[] = {
	{
		GAMEOPTION_PLAYER_SPEECH,
		{
			_s("Player Speech"),
			_s("Enable player speech. Only works if speech is enabled in the Audio settings."),
			"player_speech",
			true,
			0,
			0
		}
	},
	{
		GAMEOPTION_CHARACTER_SPEECH,
		{
			_s("Character Speech"),
			_s("Enable NPC speech. Only works if speech is enabled in the Audio settings."),
			"character_speech",
			true,
			0,
			0
		}
	},
	{
		GAMEOPTION_AUTO_MOVE,
		{
			_s("Auto Move"),
			_s("Automatically rotate the viewport when the mouse reaches an edge."),
			"auto_move",
			true,
			0,
			0
		}
	},
	{
		GAMEOPTION_FIX_SOFTLOCKS,
		{
			_s("Fix softlocks"),
			_s("Fix instances where missing something earlier in the game blocks you from progressing any further."),
			"softlocks_fix",
			true,
			0,
			0
		}
	},
	{
		GAMEOPTION_FIX_ANNOYANCES,
		{
			_s("Fix annoyances"),
			_s("Fix various minor annoyances."),
			"annoyances_fix",
			true,
			0,
			0
		}
	},
	{
		GAMEOPTION_NANCY2_TIMER,
		{
			_s("Extend endgame timer"),
			_s("Get a little more time before failing the final puzzle. This is an official patch by HeR Interactive."),
			"final_timer",
			false,
			0,
			0
		}
	},
	{
		GAMEOPTION_ORIGINAL_SAVELOAD,
		{
			_s("Use original save/load screens"),
			_s("Use the original save/load screens instead of the ScummVM ones"),
			"originalsaveload",
			true,
			0,
			0
		}
	},
	{
		GAMEOPTION_BONUS_EDITION,
		{
			_s("Enable bonus edition content"),
			_s("Enable the extra content of the Bonus Editions, such as the charms to collect and the cellphone games"),
			"bonus_edition",
			false,
			0,
			0
		}
	},
	AD_EXTRA_GUI_OPTIONS_TERMINATOR
};

class NancyMetaEngine : public AdvancedMetaEngine<ADGameDescription> {
public:
	const char *getName() const override {
		return "nancy";
	}

	bool hasFeature(MetaEngineFeature f) const override;
	Common::Error createInstance(OSystem *syst, Engine **engine, const ADGameDescription *gd) const override;

	int getMaximumSaveSlot() const override;
	SaveStateDescriptor querySaveMetaInfos(const char *target, int slot) const override;

	Common::KeymapArray initKeymaps(const char *target) const override;

	void getSavegameThumbnail(Graphics::Surface &thumb) override;

	void registerDefaultSettings(const Common::String &target) const override;

	const ADExtraGuiOptionsMap *getAdvancedExtraGuiOptions() const override;

	Common::AchievementsPlatform getAchievementsPlatform(const Common::String &target) const override;
	const Common::AchievementDescriptionList *getAchievementDescriptionList() const override;

	Nancy::GameType getGameType(const char *gameId) const;
};

Common::KeymapArray NancyMetaEngine::initKeymaps(const char *target) const {
	Common::KeymapArray keymaps = MetaEngine::initKeymaps(target);
	Nancy::InputManager::initKeymaps(keymaps, target);
	return keymaps;
}

bool NancyMetaEngine::hasFeature(MetaEngineFeature f) const {
	return
		(f == kSupportsLoadingDuringStartup) ||
		checkExtendedSaves(f);
}

Nancy::GameType NancyMetaEngine::getGameType(const char *gameId) const {
	const Nancy::GameIdToType *gameInfo = Nancy::gameIdToType;

	while (gameInfo->gameId != nullptr) {
		if (!strcmp(gameId, gameInfo->gameId))
			return gameInfo->gameType;
		gameInfo++;
	}

	error("Unknown game ID: %s", gameId);
}

Common::Error NancyMetaEngine::createInstance(OSystem *syst, Engine **engine, const ADGameDescription *gd) const {
	if (!gd) {
		return Common::Error(Common::kUnsupportedGameidError, _s("Game description is null"));
	}

	Nancy::GameType gameType = getGameType(gd->gameId);

#ifndef ENABLE_NANCY_V3A
	if (gameType == Nancy::kGameTypeNancy18) {
		return Common::Error(Common::kUnsupportedGameidError, _s("Support for Nancy Drew 18 is not compiled in"));
	}
#endif

#ifndef ENABLE_NANCY_V4
	if (gameType >= Nancy::kGameTypeNancy19) {
		return Common::Error(Common::kUnsupportedGameidError, _s("Support for Nancy Drew 19 and newer is not compiled in"));
	}
#endif

	// Nancy26 needs the scripts of Nancy19 as well
#if !defined(ENABLE_NANCY_V4) || !defined(ENABLE_NANCY_V5)
	if (gameType >= Nancy::kGameTypeNancy26) {
		return Common::Error(Common::kUnsupportedGameidError, _s("Support for Nancy Drew 26 and newer is not compiled in"));
	}
#endif

	*engine = Nancy::NancyEngine::create(gameType, syst, gd);
	return Common::kNoError;
}

int NancyMetaEngine::getMaximumSaveSlot() const { int r = ConfMan.getInt("nancy_max_saves"); return r ? r : AdvancedMetaEngine::getMaximumSaveSlot(); }

SaveStateDescriptor NancyMetaEngine::querySaveMetaInfos(const char *target, int slot) const {
	SaveStateDescriptor ret = AdvancedMetaEngine::querySaveMetaInfos(target, slot);
	if (slot == getMaximumSaveSlot()) {
		// We do not allow the second chance slot to be overwritten
		ret.setWriteProtectedFlag(true);
	}

	return ret;
}

void NancyMetaEngine::getSavegameThumbnail(Graphics::Surface &thumb) {
	// A picture a script took for the saved game it asked for
	Graphics::ManagedSurface savePicture;
	if (Nancy::g_nancy->_graphics->takeSavePicture(savePicture) && createThumbnail(&thumb, &savePicture)) {
		return;
	}

	if (Nancy::g_nancy->getState() == Nancy::NancyState::kLoadSave) {
		// Do not screenshot the screen if we're in the engine's original menus,
		// since that would just screenshot the menu itself
		if (Nancy::State::Scene::hasInstance()) {
			Graphics::ManagedSurface &screenshot = Nancy::State::Scene::instance().getLastScreenshot();
			if (!screenshot.empty() && createThumbnail(&thumb, &screenshot)) {
				return;
			}
		}
	}

	// Make sure we always trigger a screen redraw to support second chance saves
	Graphics::ManagedSurface screenshotSurf;
	Nancy::g_nancy->_graphics->screenshotScreen(screenshotSurf);
	if (!screenshotSurf.empty() && createThumbnail(&thumb, &screenshotSurf)) {
		return;
	}
}

void NancyMetaEngine::registerDefaultSettings(const Common::String &target) const {
	ConfMan.registerDefault("music_volume", 54 * 255 / 100);
	ConfMan.registerDefault("speech_volume", 54 * 255 / 100);
	ConfMan.registerDefault("sfx_volume", 51 * 255 / 100);
	ConfMan.registerDefault("subtitles", true);

	ConfMan.registerDefault("player_speech", true);
	ConfMan.registerDefault("character_speech", true);
	ConfMan.registerDefault("nancy_max_saves", 999);
	ConfMan.registerDefault("originalsaveload", true);
	ConfMan.registerDefault("bonus_edition", false);
}

// Nancy28 is the only game with Steam achievements. The other games with
// achievements keep them in a file.
Common::AchievementsPlatform NancyMetaEngine::getAchievementsPlatform(const Common::String &target) const {
	if (ConfMan.get("gameid", target) == "nancy28") {
		return Common::STEAM_ACHIEVEMENTS;
	}

	return Common::UNK_ACHIEVEMENTS;
}

const Common::AchievementDescriptionList *NancyMetaEngine::getAchievementDescriptionList() const {
	static const Common::AchievementDescriptionList achievementDescriptionList[] = {
		{ "nancy21", Common::UNK_ACHIEVEMENTS, "nancy21" },
		{ "nancy28", Common::STEAM_ACHIEVEMENTS, "226820" },
		{ "nancy29", Common::UNK_ACHIEVEMENTS, "nancy29" },
		{ "nancy30", Common::UNK_ACHIEVEMENTS, "nancy30" },
		{ "nancy31", Common::UNK_ACHIEVEMENTS, "nancy31" },
		{ "nancy32", Common::UNK_ACHIEVEMENTS, "nancy32" },
		ACHIEVEMENT_DESC_TABLE_END_MARKER
	};

	return achievementDescriptionList;
}

const ADExtraGuiOptionsMap *NancyMetaEngine::getAdvancedExtraGuiOptions() const {
	return optionsList;
}

#if PLUGIN_ENABLED_DYNAMIC(NANCY)
	REGISTER_PLUGIN_DYNAMIC(NANCY, PLUGIN_TYPE_ENGINE, NancyMetaEngine);
#else
	REGISTER_PLUGIN_STATIC(NANCY, PLUGIN_TYPE_ENGINE, NancyMetaEngine);
#endif
