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

#include "backends/keymapper/action.h"
#include "backends/keymapper/keymap.h"
#include "backends/keymapper/standard-actions.h"
#include "base/plugins.h"
#include "common/config-manager.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/translation.h"
#include "engines/advancedDetector.h"
#include "graphics/managed_surface.h"
#include "graphics/palette.h"
#include "graphics/scaler.h"
#include "twine/achievements_tables.h"
#include "twine/detection.h"
#include "twine/input.h"
#include "twine/renderer/screens.h"
#include "twine/scene/savelba2.h"
#include "twine/twine.h"

namespace TwinE {

static const ADExtraGuiOptionsMap twineOptionsList[] = {
	{
		GAMEOPTION_WALL_COLLISION,
		{
			_s("Enable wall collisions"),
			_s("Enable the original wall collision damage"),
			"wallcollision",
			false,
			0,
			0
		}
	},
	{
		// this only changes the menu and doesn't change the autosave behaviour - as scummvm is handling this now
		GAMEOPTION_DISABLE_SAVE_MENU,
		{
			_s("Disable save menu"),
			_s("The original only had autosaves. This allows you to save whenever you want."),
			"useautosaving",
			false,
			0,
			0
		}
	},
	{
		GAMEOPTION_DEBUG,
		{
			_s("Enable debug mode"),
			_s("Enable the debug mode"),
			"debug",
			false,
			0,
			0
		}
	},
	{
		GAMEOPTION_SOUND,
		{
			_s("Enable sound"),
			_s("Enable the sound for the game"),
			"sound",
			true,
			0,
			0
		}
	},
	{
		GAMEOPTION_TEXT,
		{
			_s("Enable text"),
			_s("Enable the text for the game"),
			"subtitles",
			true,
			0,
			0
		}
	},
	{
		GAMEOPTION_MOVIES,
		{
			_s("Enable movies"),
			_s("Enable the cutscenes for the game"),
			"movie",
			true,
			0,
			0
		}
	},
	{
		GAMEOPTION_MOUSE,
		{
			_s("Enable mouse"),
			_s("Enable the mouse for the UI"),
			"mouse",
			true,
			0,
			0
		}
	},
	{
		GAMEOPTION_USA_VERSION,
		{
			_s("Use the USA version"),
			_s("Enable the USA specific version flags"),
			"version",
			false,
			0,
			0
		}
	},
	{
		GAMEOPTION_HIGH_RESOLUTION,
		{
			_s("Enable high resolution"),
			_s("Enable a higher resolution for the game"),
			"usehighres",
			false,
			0,
			0
		}
	},
#ifdef USE_TTS
	{
		GAMEOPTION_TEXT_TO_SPEECH,
		{
			_s("TTS Narrator"),
			_s("Use TTS to read the descriptions (if TTS is available)"),
			"tts_narrator",
			false,
			0,
			0
		}
	},
#endif
	AD_EXTRA_GUI_OPTIONS_TERMINATOR
};

class TwinEMetaEngine : public AdvancedMetaEngine<ADGameDescription> {
public:
	const char *getName() const override {
		return "twine";
	}

	const ADExtraGuiOptionsMap *getAdvancedExtraGuiOptions() const override {
		return twineOptionsList;
	}

	int getMaximumSaveSlot() const override {
		return 6;
	}

	Common::Error createInstance(OSystem *syst, Engine **engine, const ADGameDescription *desc) const override {
		TwineGameType gameType = TwineGameType::GType_LBA;
		const Common::String gameId = desc->gameId;
		if (gameId == "lba") {
			gameType = TwineGameType::GType_LBA;
		} else if (gameId == "lba2") {
			gameType = TwineGameType::GType_LBA2;
		} else if (gameId == "lbashow") {
			gameType = TwineGameType::GType_LBASHOW;
		}
		*engine = new TwinE::TwinEEngine(syst, desc->language, desc->flags, desc->platform, gameType);
		return Common::kNoError;
	}

	Common::Array<Common::Keymap *> initKeymaps(const char *target) const override;

	const Common::AchievementDescriptionList *getAchievementDescriptionList() const override {
		return TwinE::achievementDescriptionList;
	}

	SaveStateDescriptor querySaveMetaInfos(const char *target, int slot) const override;
	void getSavegameThumbnail(Graphics::Surface &thumb) override;
};

SaveStateDescriptor TwinEMetaEngine::querySaveMetaInfos(const char *target, int slot) const {
	SaveStateDescriptor desc = AdvancedMetaEngine::querySaveMetaInfos(target, slot);
	if (desc.getSaveSlot() >= 0 || ConfMan.get("gameid", target) != "lba2") {
		return desc;
	}

	Common::ScopedPtr<Common::InSaveFile> file(g_system->getSavefileManager()->openForLoading(getSavegameFile(slot, target)));
	Common::String name;
	int32 cube;
	bool compressed;
	if (file && readLba2SaveHeader(*file, name, cube, compressed)) {
		desc = SaveStateDescriptor(this, slot, name);
	}
	return desc;
}

void TwinEMetaEngine::getSavegameThumbnail(Graphics::Surface &thumb) {
	TwinEEngine *engine = (TwinEEngine *)g_engine;
	const Graphics::ManagedSurface &managedSurface = engine->snapshotWorkBuffer();
	const Graphics::Surface &screenSurface = managedSurface.rawSurface();
	Graphics::Palette *pal = &engine->_screens->_ptrPal;
	if (engine->_screens->_flagPalettePcx) {
		pal = &engine->_screens->_palettePcx;
	}
	::createThumbnail(&thumb, (const uint8 *)screenSurface.getPixels(), screenSurface.w, screenSurface.h, pal->data());
}

Common::KeymapArray TwinEMetaEngine::initKeymaps(const char *target) const {
	using namespace Common;
	Action *act;

	const String &gameId = ConfMan.get("gameid", target);
	const bool lba1 = gameId.equalsIgnoreCase("lba");
	const bool lba2 = gameId.equalsIgnoreCase("lba2");
	KeymapArray array(4);

	{
		Keymap *gameKeyMap = new Keymap(Keymap::kKeymapTypeGame, mainKeyMapId, "Little Big Adventure");
		act = new Action("PAUSE", _("Pause"));
		act->setCustomEngineActionEvent(TwinEActionType::Pause);
		act->addDefaultInputMapping("p");
		gameKeyMap->addAction(act);

		act = new Action("DEBUGGRIDCAMERAPRESSUP", _("Debug grid camera up"));
		act->setCustomEngineActionEvent(TwinEActionType::DebugGridCameraPressUp);
		if (lba1)
			act->addDefaultInputMapping("s");
		gameKeyMap->addAction(act);

		act = new Action("DEBUGGRIDCAMERAPRESSDOWN", _("Debug grid camera down"));
		act->setCustomEngineActionEvent(TwinEActionType::DebugGridCameraPressDown);
		if (lba1)
			act->addDefaultInputMapping("x");
		gameKeyMap->addAction(act);

		act = new Action("DEBUGGRIDCAMERAPRESSLEFT", _("Debug grid camera left"));
		act->setCustomEngineActionEvent(TwinEActionType::DebugGridCameraPressLeft);
		act->addDefaultInputMapping("y");
		if (lba1)
			act->addDefaultInputMapping("z");
		gameKeyMap->addAction(act);

		act = new Action("DEBUGGRIDCAMERAPRESSRIGHT", _("Debug grid camera right"));
		act->setCustomEngineActionEvent(TwinEActionType::DebugGridCameraPressRight);
		if (lba1)
			act->addDefaultInputMapping("c");
		gameKeyMap->addAction(act);

		act = new Action("CHANGETONORMALBEHAVIOUR", _("Normal behavior"));
		act->setCustomEngineActionEvent(TwinEActionType::ChangeBehaviourNormal);
		act->addDefaultInputMapping(lba2 ? "F5" : "1");
		gameKeyMap->addAction(act);

		act = new Action("CHANGETOATHLETICBEHAVIOUR", _("Athletic behavior"));
		act->setCustomEngineActionEvent(TwinEActionType::ChangeBehaviourAthletic);
		act->addDefaultInputMapping(lba2 ? "F6" : "2");
		gameKeyMap->addAction(act);

		act = new Action("CHANGETOAGGRESSIVEBEHAVIOUR", _("Aggressive behavior"));
		act->setCustomEngineActionEvent(TwinEActionType::ChangeBehaviourAggressive);
		act->addDefaultInputMapping(lba2 ? "F7" : "3");
		gameKeyMap->addAction(act);

		act = new Action("CHANGETODISCREETBEHAVIOUR", _("Discreet behavior"));
		act->setCustomEngineActionEvent(TwinEActionType::ChangeBehaviourDiscreet);
		act->addDefaultInputMapping(lba2 ? "F8" : "4");
		gameKeyMap->addAction(act);

		act = new Action("NORMALBEHAVIOUR", _("Normal behavior"));
		act->setCustomEngineActionEvent(TwinEActionType::QuickBehaviourNormal);
		if (lba1)
			act->addDefaultInputMapping("F1");
		gameKeyMap->addAction(act);

		act = new Action("ATHLETICBEHAVIOUR", _("Athletic behavior"));
		act->setCustomEngineActionEvent(TwinEActionType::QuickBehaviourAthletic);
		if (lba1)
			act->addDefaultInputMapping("F2");
		gameKeyMap->addAction(act);

		act = new Action("AGGRESSIVEBEHAVIOUR", _("Aggressive behavior"));
		act->setCustomEngineActionEvent(TwinEActionType::QuickBehaviourAggressive);
		if (lba1)
			act->addDefaultInputMapping("F3");
		gameKeyMap->addAction(act);

		act = new Action("DISCREETBEHAVIOUR", _("Discreet behavior"));
		act->setCustomEngineActionEvent(TwinEActionType::QuickBehaviourDiscreet);
		if (lba1)
			act->addDefaultInputMapping("F4");
		gameKeyMap->addAction(act);

		act = new Action("BEHAVIOURACTION", _("Behavior action"));
		act->setCustomEngineActionEvent(TwinEActionType::ExecuteBehaviourAction);
		act->addDefaultInputMapping("SPACE");
		if (lba2)
			act->addDefaultInputMapping("KP5");
		act->addDefaultInputMapping(lba2 ? "JOY_X" : "JOY_A");
		gameKeyMap->addAction(act);

		act = new Action("CHANGEBEHAVIOUR", _("Change behavior"));
		act->setCustomEngineActionEvent(TwinEActionType::BehaviourMenu);
		act->addDefaultInputMapping(lba2 ? "LSHIFT" : "LCTRL");
		act->addDefaultInputMapping(lba2 ? "RSHIFT" : "RCTRL");
		act->addDefaultInputMapping(lba2 ? "JOY_LEFT_SHOULDER" : "JOY_X");
		gameKeyMap->addAction(act);

		act = new Action("MENU", _("Global Main Menu"));
		if (lba1)
			act->addDefaultInputMapping("F5");
		act->setEvent(EVENT_MAINMENU);
		gameKeyMap->addAction(act);

		act = new Action("OPTIONSMENU", _("Options menu"));
		act->setCustomEngineActionEvent(TwinEActionType::OptionsMenu);
		if (lba2) {
			act->addDefaultInputMapping("F4");
			act->addDefaultInputMapping("o");
		} else {
			act->addDefaultInputMapping("F6");
		}
		gameKeyMap->addAction(act);

		act = new Action("CENTER", _("Center"));
		act->setCustomEngineActionEvent(TwinEActionType::RecenterScreenOnTwinsen);
		act->addDefaultInputMapping("RETURN");
		act->addDefaultInputMapping("KP_ENTER");
		act->addDefaultInputMapping("JOY_RIGHT_STICK");
		if (lba2) {
			act->addDefaultInputMapping("MOUSE_MIDDLE");
			act->addDefaultInputMapping("JOY_LEFT_STICK");
		}
		gameKeyMap->addAction(act);

		act = new Action("USESELECTEDOBJECT", _("Use selected object"));
		act->setCustomEngineActionEvent(TwinEActionType::UseSelectedObject);
		act->addDefaultInputMapping("S+RETURN");
		act->addDefaultInputMapping("S+KP_ENTER");
		gameKeyMap->addAction(act);

		act = new Action("THROWMAGICBALL", _("Throw magic ball"));
		act->setCustomEngineActionEvent(TwinEActionType::ThrowMagicBall);
		act->addDefaultInputMapping("LALT");
		act->addDefaultInputMapping("RALT");
		act->addDefaultInputMapping(lba2 ? "JOY_RIGHT_SHOULDER" : "JOY_LEFT_STICK");
		gameKeyMap->addAction(act);

		act = new Action("MOVEFORWARD", _("Move forward"));
		act->setCustomEngineActionEvent(TwinEActionType::MoveForward);
		act->addDefaultInputMapping("UP");
		act->addDefaultInputMapping("KP8");
		act->addDefaultInputMapping("JOY_UP");
		if (lba2)
			act->addDefaultInputMapping("JOY_LEFT_STICK_Y-");
		gameKeyMap->addAction(act);

		act = new Action("MOVEBACKWARD", _("Move backwards"));
		act->setCustomEngineActionEvent(TwinEActionType::MoveBackward);
		act->addDefaultInputMapping("DOWN");
		act->addDefaultInputMapping("KP2");
		act->addDefaultInputMapping("JOY_DOWN");
		if (lba2)
			act->addDefaultInputMapping("JOY_LEFT_STICK_Y+");
		gameKeyMap->addAction(act);

		act = new Action("TURNRIGHT", _("Turn right"));
		act->setCustomEngineActionEvent(TwinEActionType::TurnRight);
		act->addDefaultInputMapping("RIGHT");
		act->addDefaultInputMapping("KP6");
		act->addDefaultInputMapping("JOY_RIGHT");
		if (lba2)
			act->addDefaultInputMapping("JOY_LEFT_STICK_X+");
		gameKeyMap->addAction(act);

		act = new Action("TURNLEFT", _("Turn left"));
		act->setCustomEngineActionEvent(TwinEActionType::TurnLeft);
		act->addDefaultInputMapping("LEFT");
		act->addDefaultInputMapping("KP4");
		act->addDefaultInputMapping("JOY_LEFT");
		if (lba2)
			act->addDefaultInputMapping("JOY_LEFT_STICK_X-");
		gameKeyMap->addAction(act);

		act = new Action("USEPROTOPACK", _("Use Protopack"));
		act->setCustomEngineActionEvent(TwinEActionType::UseProtoPack);
		act->addDefaultInputMapping("j");
		gameKeyMap->addAction(act);

		act = new Action("OPENHOLOMAP", _("Open Holomap"));
		act->setCustomEngineActionEvent(TwinEActionType::OpenHolomap);
		act->addDefaultInputMapping("h");
		if (lba2) {
			act->addDefaultInputMapping("TAB");
			act->addDefaultInputMapping("JOY_BACK");
		}
		gameKeyMap->addAction(act);

		act = new Action("INVENTORY", _("Inventory"));
		act->setCustomEngineActionEvent(TwinEActionType::InventoryMenu);
		if (!lba2) {
			act->addDefaultInputMapping("LSHIFT");
			act->addDefaultInputMapping("RSHIFT");
		}
		act->addDefaultInputMapping("JOY_Y");
		act->addDefaultInputMapping("i");
		gameKeyMap->addAction(act);

		act = new Action("SPECIALACTION", _("Special action"));
		act->setCustomEngineActionEvent(TwinEActionType::SpecialAction);
		act->addDefaultInputMapping("w");
		if (lba2) {
			act->addDefaultInputMapping("z");
			act->addDefaultInputMapping("END");
		} else {
			act->addDefaultInputMapping("JOY_LEFT_SHOULDER");
		}
		gameKeyMap->addAction(act);

		act = new Action("SCENERYZOOM", _("Scenery zoom"));
		act->setCustomEngineActionEvent(TwinEActionType::SceneryZoom);
		gameKeyMap->addAction(act);

		act = new Action("ESCAPE", _("Escape"));
		act->setCustomEngineActionEvent(TwinEActionType::Escape);
		act->addDefaultInputMapping("ESCAPE");
		if (lba2)
			act->addDefaultInputMapping("F10");
		act->addDefaultInputMapping("JOY_B");
		if (!lba2)
			act->addDefaultInputMapping("JOY_BACK");
		gameKeyMap->addAction(act);

		if (lba2) {
			const auto addShortcut = [&](const char *id, const U32String &label, TwinEActionType action, const char *key) -> Action * {
				Action *shortcut = new Action(id, label);
				shortcut->setCustomEngineActionEvent(action);
				shortcut->addDefaultInputMapping(key);
				gameKeyMap->addAction(shortcut);
				return shortcut;
			};
			addShortcut("CAMERATURN", _("Rotate camera"), TwinEActionType::CameraTurn, "BACKSPACE");
			addShortcut("CAMERALEFT", _("Rotate camera left"), TwinEActionType::CameraLeft, "LEFTBRACKET")->addDefaultInputMapping("JOY_RIGHT_STICK_X-");
			addShortcut("CAMERARIGHT", _("Rotate camera right"), TwinEActionType::CameraRight, "RIGHTBRACKET")->addDefaultInputMapping("JOY_RIGHT_STICK_X+");
			act = addShortcut("CAMERAUP", _("Raise camera"), TwinEActionType::CameraUp, "KP_PLUS");
			act->addDefaultInputMapping("PAGEUP");
			act->addDefaultInputMapping("JOY_RIGHT_STICK_Y-");
			act = addShortcut("CAMERADOWN", _("Lower camera"), TwinEActionType::CameraDown, "KP_MINUS");
			act->addDefaultInputMapping("PAGEDOWN");
			act->addDefaultInputMapping("JOY_RIGHT_STICK_Y+");
			addShortcut("CAMERAZOOMIN", _("Zoom in"), TwinEActionType::CameraZoomIn, "KP_DIVIDE")->addDefaultInputMapping("MOUSE_WHEEL_UP");
			addShortcut("CAMERAZOOMOUT", _("Zoom out"), TwinEActionType::CameraZoomOut, "KP_MULTIPLY")->addDefaultInputMapping("MOUSE_WHEEL_DOWN");
			addShortcut("CAMERADRAG", _("Drag camera"), TwinEActionType::CameraDrag, "MOUSE_RIGHT");
			addShortcut("CONTROLS", _("Configure controls"), TwinEActionType::ConfigureControls, "F1");
			addShortcut(kStandardActionSave, _("Save game"), TwinEActionType::SaveGame, "F2")->addDefaultInputMapping("s");
			addShortcut(kStandardActionLoad, _("Load game"), TwinEActionType::LoadGame, "F3")->addDefaultInputMapping("l");
			addShortcut("SELECTMAGICBALL", _("Select magic ball"), TwinEActionType::SelectMagicBall, "1");
			addShortcut("SELECTDARTS", _("Select darts"), TwinEActionType::SelectDarts, "2");
			addShortcut("SELECTBLOWPIPE", _("Select blowpipe"), TwinEActionType::SelectBlowpipe, "3");
			addShortcut("SELECTCONCH", _("Select conch"), TwinEActionType::SelectConch, "4");
			addShortcut("SELECTGLOVE", _("Select glove"), TwinEActionType::SelectGlove, "5");
			addShortcut("SELECTLASER", _("Select laser pistol"), TwinEActionType::SelectLaser, "6");
			addShortcut("SELECTSABRE", _("Select sabre"), TwinEActionType::SelectSabre, "7");
			addShortcut("RELEASEPENGUIN", _("Release meca penguin"), TwinEActionType::ReleasePenguin, "n");
			addShortcut("CASTPROTECTION", _("Toggle protection spell"), TwinEActionType::CastProtection, "c");
			addShortcut("CASTLIGHTNING", _("Cast lightning spell"), TwinEActionType::CastLightning, "f");
			addShortcut("DODGE", _("Dodge"), TwinEActionType::Dodge, "x");
		}

		array[0] = gameKeyMap;
	}

	{
		Keymap *uiKeyMap = new Keymap(Keymap::kKeymapTypeGame, uiKeyMapId, "Little Big Adventure UI");

		act = new Action("ACCEPT", _("Accept"));
		act->setCustomEngineActionEvent(TwinEActionType::UIEnter);
		act->addDefaultInputMapping("RETURN");
		act->addDefaultInputMapping("KP_ENTER");
		act->addDefaultInputMapping("MOUSE_LEFT");
		act->addDefaultInputMapping("JOY_A");
		uiKeyMap->addAction(act);

		act = new Action("ABORT", _("Abort"));
		act->setCustomEngineActionEvent(TwinEActionType::UIAbort);
		act->addDefaultInputMapping("ESCAPE");
		act->addDefaultInputMapping("MOUSE_RIGHT");
		act->addDefaultInputMapping("JOY_BACK");
		act->addDefaultInputMapping("JOY_B");
		uiKeyMap->addAction(act);

		if (lba2) {
			act = new Action("ATTRACT", _("Play demo"));
			act->setCustomEngineActionEvent(TwinEActionType::UIAttract);
			act->addDefaultInputMapping("S+d");
			uiKeyMap->addAction(act);
		}

		act = new Action("UP", _("Up"));
		act->setCustomEngineActionEvent(TwinEActionType::UIUp);
		act->addDefaultInputMapping("UP");
		act->addDefaultInputMapping("KP8");
		act->addDefaultInputMapping("JOY_UP");
		uiKeyMap->addAction(act);

		act = new Action("DOWN", _("Down"));
		act->setCustomEngineActionEvent(TwinEActionType::UIDown);
		act->addDefaultInputMapping("DOWN");
		act->addDefaultInputMapping("KP2");
		act->addDefaultInputMapping("JOY_DOWN");
		uiKeyMap->addAction(act);

		act = new Action("RIGHT", _("Right"));
		act->setCustomEngineActionEvent(TwinEActionType::UIRight);
		act->addDefaultInputMapping("RIGHT");
		act->addDefaultInputMapping("KP6");
		act->addDefaultInputMapping("MOUSE_WHEEL_UP");
		act->addDefaultInputMapping("JOY_RIGHT");
		uiKeyMap->addAction(act);

		act = new Action("LEFT", _("Left"));
		act->setCustomEngineActionEvent(TwinEActionType::UILeft);
		act->addDefaultInputMapping("LEFT");
		act->addDefaultInputMapping("KP4");
		act->addDefaultInputMapping("MOUSE_WHEEL_DOWN");
		act->addDefaultInputMapping("JOY_LEFT");
		uiKeyMap->addAction(act);

		act = new Action("NEXTPAGE", _("Next page"));
		act->setCustomEngineActionEvent(TwinEActionType::UINextPage);
		act->addDefaultInputMapping("SPACE");
		act->addDefaultInputMapping("PAGEDOWN");
		act->addDefaultInputMapping("JOY_B");
		act->addDefaultInputMapping("JOY_BACK");
		uiKeyMap->addAction(act);

		array[1] = uiKeyMap;
	}

	{
		Keymap *cutsceneKeyMap = new Keymap(Keymap::kKeymapTypeGame, cutsceneKeyMapId, "Little Big Adventure Cutscenes");

		act = new Action("ABORT", _("Abort"));
		act->setCustomEngineActionEvent(TwinEActionType::CutsceneAbort);
		act->addDefaultInputMapping("RETURN");
		act->addDefaultInputMapping("KP_ENTER");
		act->addDefaultInputMapping("ESCAPE");
		act->addDefaultInputMapping("SPACE");
		act->addDefaultInputMapping("JOY_B");
		act->addDefaultInputMapping("JOY_BACK");
		cutsceneKeyMap->addAction(act);

		array[2] = cutsceneKeyMap;
	}

	{
		Keymap *holomapKeyMap = new Keymap(Keymap::kKeymapTypeGame, holomapKeyMapId, "Little Big Adventure Holomap");

		act = new Action("ABORT", _("Abort"));
		act->setCustomEngineActionEvent(TwinEActionType::HolomapAbort);
		act->addDefaultInputMapping("ESCAPE");
		act->addDefaultInputMapping("JOY_B");
		act->addDefaultInputMapping("JOY_BACK");
		holomapKeyMap->addAction(act);

		act = new Action("UP", _("Up"));
		act->setCustomEngineActionEvent(TwinEActionType::HolomapUp);
		act->addDefaultInputMapping(lba2 ? "UP" : "C+UP");
		act->addDefaultInputMapping("KP8");
		act->addDefaultInputMapping("MOUSE_WHEEL_UP");
		act->addDefaultInputMapping("JOY_UP");
		holomapKeyMap->addAction(act);

		act = new Action("DOWN", _("Down"));
		act->setCustomEngineActionEvent(TwinEActionType::HolomapDown);
		act->addDefaultInputMapping(lba2 ? "DOWN" : "C+DOWN");
		act->addDefaultInputMapping("KP2");
		act->addDefaultInputMapping("MOUSE_WHEEL_DOWN");
		act->addDefaultInputMapping("JOY_DOWN");
		holomapKeyMap->addAction(act);

		act = new Action("RIGHT", _("Right"));
		act->setCustomEngineActionEvent(TwinEActionType::HolomapRight);
		act->addDefaultInputMapping(lba2 ? "RIGHT" : "C+RIGHT");
		act->addDefaultInputMapping("KP6");
		act->addDefaultInputMapping("JOY_RIGHT");
		holomapKeyMap->addAction(act);

		act = new Action("LEFT", _("Left"));
		act->setCustomEngineActionEvent(TwinEActionType::HolomapLeft);
		act->addDefaultInputMapping(lba2 ? "LEFT" : "C+LEFT");
		act->addDefaultInputMapping("KP4");
		act->addDefaultInputMapping("JOY_LEFT");
		holomapKeyMap->addAction(act);

		if (lba2) {
			act = new Action("ZOOM", _("Zoom"));
			act->setCustomEngineActionEvent(TwinEActionType::HolomapZoom);
			act->addDefaultInputMapping("RETURN");
			act->addDefaultInputMapping("SPACE");
			act->addDefaultInputMapping("JOY_A");
			holomapKeyMap->addAction(act);
		} else {
			act = new Action("PREV", _("Previous location"));
			act->setCustomEngineActionEvent(TwinEActionType::HolomapPrev);
			act->addDefaultInputMapping("LEFT");
			holomapKeyMap->addAction(act);

			act = new Action("NEXT", _("Next location"));
			act->setCustomEngineActionEvent(TwinEActionType::HolomapNext);
			act->addDefaultInputMapping("RIGHT");
			holomapKeyMap->addAction(act);
		}

		array[3] = holomapKeyMap;
	}

	return array;
}

} // namespace TwinE

#if PLUGIN_ENABLED_DYNAMIC(TWINE)
REGISTER_PLUGIN_DYNAMIC(TWINE, PLUGIN_TYPE_ENGINE, TwinE::TwinEMetaEngine);
#else
REGISTER_PLUGIN_STATIC(TWINE, PLUGIN_TYPE_ENGINE, TwinE::TwinEMetaEngine);
#endif
