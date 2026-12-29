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
#include "backends/keymapper/keymap.h"
#include "common/config-manager.h"
#include "common/translation.h"
#include "engines/advancedDetector.h"
#include "engines/dialogs.h"
#include "graphics/thumbnail.h"

#include "hollywood/monsters/hollywood.h"
#include "hollywood/monsters/metaengine.h"
#include "hollywood/runaway/engine.h"
#include "hollywood/runaway/runaway1/detection.h"
#include "hollywood/runaway/runaway1/engine.h"
#include "hollywood/runaway/runaway2/engine.h"
#include "hollywood/runaway/runaway3/engine.h"
#include "hollywood/tnbt/engine.h"

namespace Hollywood {

static const char kDisableAchievementOSD[] = "disable_achievement_unlocked_osd";
static const char kShowAchievementNotifications[] = "runaway_show_achievement_notifications";

static bool showAchievementNotifications(const Common::String &target, bool ios) {
	const Common::String domains[] = {target, Common::ConfigManager::kApplicationDomain};
	for (const Common::String &domain : domains) {
		if (ConfMan.hasKey(kShowAchievementNotifications, domain))
			return ConfMan.getBool(kShowAchievementNotifications, domain);
		if (ConfMan.hasKey(kDisableAchievementOSD, domain))
			return !ConfMan.getBool(kDisableAchievementOSD, domain);
	}
	return ios;
}

class HollywoodMetaEngine : public AdvancedMetaEngine<ADGameDescription> {
public:
	const char *getName() const override {
		return "hollywood";
	}

	const ADExtraGuiOptionsMap *getAdvancedExtraGuiOptions() const override {
		return getMonstersExtraGuiOptions();
	}

	const Common::AchievementsInfo getAchievementsInfo(const Common::String &target) const override {
		Common::AchievementsInfo info;
		if (ConfMan.get("gameid", target) == "runaway")
			info.appId = "runaway";
		return info;
	}

	Common::Error createInstance(OSystem *syst, Engine **engine, const ADGameDescription *desc) const override;
	bool hasFeature(MetaEngineFeature f) const override;
	void registerDefaultSettings(const Common::String &target) const override;
	GUI::OptionsContainerWidget *buildEngineOptionsWidget(GUI::GuiObject *boss, const Common::String &name, const Common::String &target) const override;
	Common::Array<Common::Keymap *> initKeymaps(const char *target) const override;

protected:
	void getSavegameThumbnail(Graphics::Surface &thumb) override;

private:
	enum Game { kMonsters, kRunaway, kRunaway2, kRunaway3, kNextBigThing };
	mutable Game _game = kMonsters;
};

Common::Error HollywoodMetaEngine::createInstance(OSystem *syst, Engine **engine, const ADGameDescription *desc) const {
	if (!strcmp(desc->gameId, "tnbt")) {
#if defined(USE_BINK) && defined(USE_MAD) && defined(USE_JPEG) && defined(USE_PNG)
		_game = kNextBigThing;
		*engine = new NextBigThing::NextBigThingEngine(syst);
		return Common::kNoError;
#else
		return Common::Error(Common::kUnsupportedGameidError, _s("The Next BIG Thing requires Bink video, MP3 audio, JPEG and PNG support."));
#endif
	}
	if (!strcmp(desc->gameId, "runaway3")) {
#if defined(USE_BINK) && defined(USE_MAD)
		_game = kRunaway3;
		*engine = new Runaway3::RunawayEngine(syst, desc->language, (desc->flags & ADGF_DEMO) != 0);
		return Common::kNoError;
#else
		return Common::Error(Common::kUnsupportedGameidError, _s("Runaway 3 requires Bink video and MP3 audio support."));
#endif
	}
	if (!strcmp(desc->gameId, "runaway2")) {
#if defined(USE_BINK) && defined(USE_MAD)
		_game = kRunaway2;
		*engine = new Runaway2::RunawayEngine(syst, desc->language, (desc->flags & ADGF_DEMO) != 0);
		return Common::kNoError;
#else
		return Common::Error(Common::kUnsupportedGameidError, _s("Runaway 2 requires Bink video and MP3 audio support."));
#endif
	}
	_game = !strcmp(desc->gameId, "runaway") ? kRunaway : kMonsters;
	if (_game == kRunaway) {
		const RunawayGameType game = (desc->flags & GF_RUNAWAY_MUSEUM_DEMO) ? kRunawayMuseumDemo :
			(desc->flags & ADGF_DEMO) ? kRunawayCabinDemo : kRunawayFullGame;
		const bool ios = desc->platform == Common::kPlatformIOS;
		Common::Language language = desc->language;
		if (ios) {
#if defined(USE_MPEG4) && defined(USE_MAD)
			const Common::Language selected = Common::parseLanguage(ConfMan.get("language"));
			language = runawayIOSLanguageIndex(selected) >= 0 ? selected : Common::EN_ANY;
#else
			return Common::Error(Common::kUnsupportedGameidError, _s("Runaway for iOS requires MPEG-4 video and MP3 audio support."));
#endif
		}
		if (game == kRunawayFullGame && !ConfMan.isKeyTemporary(kDisableAchievementOSD)) {
			const bool showNotifications = showAchievementNotifications(ConfMan.getActiveDomainName(), ios);
			ConfMan.setBool(kDisableAchievementOSD, !showNotifications, Common::ConfigManager::kTransientDomain);
		}
		*engine = new RunawayEngine(syst, language, game, ios);
	} else
		*engine = new HollywoodEngine(syst, desc);
	return Common::kNoError;
}

bool HollywoodMetaEngine::hasFeature(MetaEngineFeature f) const {
	return checkExtendedSaves(f) ||
		f == kSupportsLoadingDuringStartup;
}

void HollywoodMetaEngine::registerDefaultSettings(const Common::String &) const {
	ConfMan.registerDefault("subtitles", true);
	registerMonstersDefaultSettings();
	RunawayEngine::registerDefaultSettings();
}

GUI::OptionsContainerWidget *HollywoodMetaEngine::buildEngineOptionsWidget(GUI::GuiObject *boss, const Common::String &name, const Common::String &target) const {
	const Common::String guiOptions = ConfMan.get("guioptions", target);
	if (!Common::checkGameGUIOption(GAMEOPTION_ACHIEVEMENT_NOTIFICATIONS, guiOptions))
		return MetaEngine::buildEngineOptionsWidget(boss, name, target);

	const bool ios = Common::checkGameGUIOptionPlatform(Common::kPlatformIOS, guiOptions);
	ExtraGuiOptions options = getExtraGuiOptions(target);
	options.push_back({
		_s("Show achievement notifications"),
		_s("Display an on-screen message when an achievement is unlocked"),
		kShowAchievementNotifications, showAchievementNotifications(target, ios), 0, 0
	});
	return new GUI::ExtraGuiOptionsWidget(boss, name, target, options);
}

void HollywoodMetaEngine::getSavegameThumbnail(Graphics::Surface &thumb) {
	if (g_engine && _game == kMonsters) {
		getMonstersSavegameThumbnail(thumb);
		return;
	}
	if (g_engine && _game != kMonsters && static_cast<RunawayEngineBase *>(g_engine)->copySaveThumbnail(thumb)) {
		return;
	}

	Graphics::createThumbnail(thumb);
}

Common::Array<Common::Keymap *> HollywoodMetaEngine::initKeymaps(const char *target) const {
	const Common::String id = getGameId(target);
	Common::KeymapArray keymaps = (id == "runaway" || id == "runaway2" || id == "runaway3" || id == "tnbt") ?
		RunawayEngineBase::initKeymaps(id) : MetaEngine::initKeymaps(target);
	if (hotspotsEnabled(target)) {
		keymaps[0]->addAction(createHotspotAction());
	}
	return keymaps;
}

} // End of namespace Hollywood

#if PLUGIN_ENABLED_DYNAMIC(HOLLYWOOD)
	REGISTER_PLUGIN_DYNAMIC(HOLLYWOOD, PLUGIN_TYPE_ENGINE, Hollywood::HollywoodMetaEngine);
#else
	REGISTER_PLUGIN_STATIC(HOLLYWOOD, PLUGIN_TYPE_ENGINE, Hollywood::HollywoodMetaEngine);
#endif
