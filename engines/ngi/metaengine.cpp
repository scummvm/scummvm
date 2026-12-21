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
#include "engines/metaengine.h"
#include "common/file.h"

#include "graphics/surface.h"

#include "ngi/achievements_tables.h"
#include "ngi/ngi.h"
#include "ngi/detection.h"
#include "ngi/gameloader.h"

#include "common/translation.h"

#include "backends/keymapper/action.h"
#include "backends/keymapper/keymapper.h"
#include "backends/keymapper/standard-actions.h"

namespace NGI {

uint32 NGIEngine::getFeatures() const {
	return _gameDescription->desc.flags;
}

bool NGIEngine::isDemo() {
	return _gameDescription->desc.flags & ADGF_DEMO;
}

Common::Language NGIEngine::getLanguage() const {
	return _gameDescription->desc.language;
}

bool NGIEngine::isAndroidFullPipe() const {
	// the scenes of the 2015 revision differ (see ngi.h)
	return getGameGID() == GID_FULLPIPE && _gameVersion >= 201501;
}

Common::Platform NGIEngine::getPlatform() const {
	return _gameDescription->desc.platform;
}

const char *NGIEngine::getGameId() const {
	return _gameDescription->desc.gameId;
}

int NGIEngine::getGameGID() const {
	return _gameDescription->gameId;
}

const char *NGIEngine::getGameFile() const {
	// the first file of the detection entry is the start file of the game (*.gam)
	return _gameDescription->desc.filesDescriptions[0].fileName;
}

} // End of namspace Fullpipe

namespace NGI {

static const ADExtraGuiOptionsMap optionsList[] = {
	{
		GAMEOPTION_WIDESCREEN,
		{
			_s("Widescreen mode"),
			_s("Show a 16:9 screen with more of the scenery on both sides instead of the 4:3 game area"),
			"widescreen",
			true,
			0,
			0
		}
	},
	AD_EXTRA_GUI_OPTIONS_TERMINATOR
};

} // End of namespace NGI

class NGIMetaEngine : public AdvancedMetaEngine<NGI::NGIGameDescription> {
public:
	const char *getName() const override {
		return "ngi";
	}

	const ADExtraGuiOptionsMap *getAdvancedExtraGuiOptions() const override {
		return NGI::optionsList;
	}

	bool hasFeature(MetaEngineFeature f) const override;

	int getMaximumSaveSlot() const override { return 99; }

	const Common::AchievementDescriptionList *getAchievementDescriptionList() const override {
		return NGI::achievementDescriptionList;
	}

	Common::Error createInstance(OSystem *syst, Engine **engine, const NGI::NGIGameDescription *desc) const override;

	Common::KeymapArray initKeymaps(const char *target) const override;

	Common::String getSavegameFile(int saveGameIdx, const char *target) const override;
};

// Only the Windows Full Pipe keeps the save names of the original game (fullpipe.sNN, the format of
// the old engine); a target without a platform is a Windows one, as it was before the Android build
static bool usesWindowsSaveNames(const char *target) {
	if (!target || !ConfMan.hasKey("gameid", target) || ConfMan.get("gameid", target) != "fullpipe")
		return false;
	if (!ConfMan.hasKey("platform", target))
		return true;
	const Common::Platform platform = Common::parsePlatform(ConfMan.get("platform", target));
	return platform != Common::kPlatformAndroid && platform != Common::kPlatformIOS;
}

Common::String NGIMetaEngine::getSavegameFile(int saveGameIdx, const char *target) const {
	if (usesWindowsSaveNames(target)) {
		if (saveGameIdx == kSavegameFilePattern)
			return "fullpipe.s##";
		return Common::String::format("fullpipe.s%02d", saveGameIdx);
	}
	return AdvancedMetaEngine<NGI::NGIGameDescription>::getSavegameFile(saveGameIdx, target);
}

bool NGIMetaEngine::hasFeature(MetaEngineFeature f) const {
	return checkExtendedSaves(f) || (f == kSupportsLoadingDuringStartup);
}

bool NGI::NGIEngine::hasFeature(EngineFeature f) const {
	return
		(f == kSupportsReturnToLauncher) ||
		(f == kSupportsLoadingDuringRuntime) ||
		(f == kSupportsSavingDuringRuntime);
}


Common::Error NGIMetaEngine::createInstance(OSystem *syst, Engine **engine, const NGI::NGIGameDescription *desc) const {
	*engine = new NGI::NGIEngine(syst,desc);
	return Common::kNoError;
}

Common::KeymapArray NGIMetaEngine::initKeymaps(const char *target) const {
	using namespace Common;
	using namespace NGI;

	String extra = ConfMan.get("extra", target);
	const bool isDemo = extra.contains("Demo");

	Keymap *engineKeymap = new Keymap(Keymap::kKeymapTypeGame, "ngi-default", _("Default keymappings"));
	Keymap *mapKeymap = new Keymap(Keymap::kKeymapTypeGame, "map", _("Map keymappings"));
	Keymap *introKeymap = new Keymap(Keymap::kKeymapTypeGame, "intro", _("Intro keymappings"));
	Keymap *creditsKeymap = new Keymap(Keymap::kKeymapTypeGame, "credits", _("Credits keymappings"));
	// I18N: Keymap for various dialogs such as save game dialog.
	Keymap *dialogKeymap = new Keymap(Keymap::kKeymapTypeGame, "dialog", _("Dialog keymappings"));

	Common::Action *act;

	// the Android build takes all keys itself (CDebugger reads words): map only the pointer
	// these games read the keyboard themselves (ESC, space, F12, cheats)
	const Common::String gameId = ConfMan.get("gameid", target);
	const bool ownKeys = gameId == "pilot7" || gameId == "popovich" || gameId == "dobrynya" || gameId == "luntik" || gameId == "lostpilots"
			|| gameId == "vladimir" || gameId == "mdream" || gameId == "newrobinson" || gameId == "newbarmalei" || gameId == "barmalei2000"
			|| gameId == "halge" || gameId == "anigames";
	const Platform platform = parsePlatform(ConfMan.get("platform", target));
	const bool androidKeys = ownKeys || platform == kPlatformAndroid || platform == kPlatformIOS;

	act = new Action(kStandardActionLeftClick, _("Move / Interact"));
	act->setLeftClickEvent();
	act->addDefaultInputMapping("MOUSE_LEFT");
	act->addDefaultInputMapping("JOY_A");
	engineKeymap->addAction(act);

	act = new Action(kStandardActionRightClick, _("Deselect item"));
	act->setRightClickEvent();
	act->addDefaultInputMapping("MOUSE_RIGHT");
	act->addDefaultInputMapping("JOY_B");
	engineKeymap->addAction(act);

	if (!androidKeys) {
		act = new Action("PAUSE", _("Pause"));
		act->setCustomEngineActionEvent(kActionPause);
		act->addDefaultInputMapping("ESCAPE");
		act->addDefaultInputMapping("JOY_Y");
		engineKeymap->addAction(act);

		// I18N: Stops all currently playing sounds.
		act = new Action("STOPSOUNDS", _("Stop sounds"));
		act->setCustomEngineActionEvent(kActionStopSounds);
		act->addDefaultInputMapping("t");
		act->addDefaultInputMapping("JOY_LEFT");
		engineKeymap->addAction(act);

		act = new Action("TOGGLEMUTE", _("Toggle mute"));
		act->setCustomEngineActionEvent(kActionToggleMute);
		act->addDefaultInputMapping("u");
		act->addDefaultInputMapping("JOY_DOWN");
		engineKeymap->addAction(act);

		act = new Action("TOGGLEINV", _("Toggle inventory"));
		act->setCustomEngineActionEvent(kActionInventory);
		act->addDefaultInputMapping("SPACE");
		act->addDefaultInputMapping("JOY_X");
		engineKeymap->addAction(act);

		// I18N: Opens the help screen.
		act = new Action("TOGGLEHELP", _("Help"));
		act->setCustomEngineActionEvent(kActionHelp);
		act->addDefaultInputMapping("F1");
		act->addDefaultInputMapping("JOY_LEFT_SHOULDER");
		engineKeymap->addAction(act);
	}

	act = new Action("SKIP", _("Skip intro"));
	act->setCustomEngineActionEvent(kActionSkipIntro);
	act->addDefaultInputMapping("ESCAPE");
	act->addDefaultInputMapping("RETURN");
	act->addDefaultInputMapping("SPACE");
	act->addDefaultInputMapping("JOY_X");
	introKeymap->addAction(act);

	act = new Action("SKIPCREDITS", _("Skip credits"));
	act->setCustomEngineActionEvent(kActionSkipCredits);
	act->addDefaultInputMapping("ESCAPE");
	act->addDefaultInputMapping("JOY_X");
	creditsKeymap->addAction(act);

	// I18N: Closes any open dialogs, such as save game dialog.
	act = new Action("CLOSEDLG", _("Close dialog"));
	act->setCustomEngineActionEvent(kActionCloseDialog);
	act->addDefaultInputMapping("ESCAPE");
	act->addDefaultInputMapping("JOY_B");
	dialogKeymap->addAction(act);

	// Demo has no map
	if (!androidKeys && !(isDemo && parseLanguage(ConfMan.get("language", target)) == RU_RUS)) {
		act = new Action("OPENMAP", _("Open map"));
		act->setCustomEngineActionEvent(kActionMapOpen);
		act->addDefaultInputMapping("TAB");
		act->addDefaultInputMapping("JOY_RIGHT");
		engineKeymap->addAction(act);

		act = new Action("CLOSEMAP", _("Close map"));
		act->setCustomEngineActionEvent(kActionMapClose);
		act->addDefaultInputMapping("TAB");
		act->addDefaultInputMapping("ESCAPE");
		act->addDefaultInputMapping("JOY_RIGHT");
		mapKeymap->addAction(act);
	}

	if (ownKeys) {
		delete mapKeymap;
		delete introKeymap;
		delete creditsKeymap;
		delete dialogKeymap;

		KeymapArray ownKeymaps(1);
		ownKeymaps[0] = engineKeymap;
		return ownKeymaps;
	}

	KeymapArray keymaps(5);
	keymaps[0] = engineKeymap;
	keymaps[1] = mapKeymap;
	keymaps[2] = introKeymap;
	keymaps[3] = creditsKeymap;
	keymaps[4] = dialogKeymap;

	return keymaps;
}

#if PLUGIN_ENABLED_DYNAMIC(NGI)
	REGISTER_PLUGIN_DYNAMIC(NGI, PLUGIN_TYPE_ENGINE, NGIMetaEngine);
#else
	REGISTER_PLUGIN_STATIC(NGI, PLUGIN_TYPE_ENGINE, NGIMetaEngine);
#endif
