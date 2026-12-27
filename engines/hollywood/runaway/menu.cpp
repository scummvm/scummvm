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
#include "backends/keymapper/keymapper.h"
#include "backends/keymapper/standard-actions.h"
#include "common/config-manager.h"
#include "common/events.h"
#include "common/fs.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/translation.h"
#include "engines/metaengine.h"
#include "hollywood/runaway/menu.h"

namespace Hollywood {

void RunawayMenuEngine::initializePath(const Common::FSNode &path) {
	const Common::FSNode root = path.getName().equalsIgnoreCase("Resource") ? path.getParent() : path;
	Engine::initializePath(root);
	SearchMan.addSubDirectoryMatching(root, "Resource");
	SearchMan.addSubDirectoryMatching(root, "Dataa");
	SearchMan.addSubDirectoryMatching(root, "Datav");
}

void RunawayMenuEngine::syncSoundSettings() {
	Engine::syncSoundSettings();
	const bool mute = ConfMan.hasKey("mute") && ConfMan.getBool("mute");
	_mixer->muteSoundType(Audio::Mixer::kMusicSoundType, mute || ConfMan.getBool("music_mute"));
	_mixer->muteSoundType(Audio::Mixer::kSFXSoundType, mute || ConfMan.getBool("sfx_mute"));
}

RunawayMenu::Settings RunawayMenuEngine::readSettings() const {
	RunawayMenu::Settings settings;
	settings.music = !ConfMan.getBool("music_mute");
	settings.subtitles = !ConfMan.hasKey("subtitles") || ConfMan.getBool("subtitles");
	settings.antialias = ConfMan.getBool("runaway_antialias");
	settings.volume = MAX(ConfMan.getInt("music_volume"), MAX(ConfMan.getInt("sfx_volume"), ConfMan.getInt("speech_volume")));
	return settings;
}

void RunawayMenuEngine::applySettings(const RunawayMenu::Settings &settings, bool restoreDefaults) {
	const RunawayMenu::Settings previous = readSettings();
	ConfMan.setBool("music_mute", !settings.music);
	ConfMan.setBool("subtitles", settings.subtitles);
	ConfMan.setBool("runaway_antialias", settings.antialias);
	// Preserve independent channel levels until the master dial is adjusted
	// or the player explicitly restores defaults.
	if (restoreDefaults || previous.volume != settings.volume) {
		ConfMan.setInt("music_volume", settings.volume);
		ConfMan.setInt("sfx_volume", settings.volume);
		ConfMan.setInt("speech_volume", settings.volume);
	}
	syncSoundSettings();
}

void RunawayMenuEngine::present(const Graphics::ManagedSurface &screen) {
	_system->copyRectToScreen(screen.getPixels(), screen.pitch, 0, 0, screen.w, screen.h);
	drawHotspots();
	_system->updateScreen();
}

byte RunawayMenuEngine::unlockedChapter() const {
	return CLIP(ConfMan.getInt("runaway_last_chapter", _targetName), 0, (int)_maxChapter);
}

void RunawayMenuEngine::unlockChapter(byte chapter) {
	if (chapter <= _maxChapter && chapter > unlockedChapter()) {
		// Both games write progress to RESOURCE.000. Keep it in the target configuration.
		ConfMan.setInt("runaway_last_chapter", chapter, _targetName);
		ConfMan.flushToDisk();
	}
}

int RunawayMenuEngine::pauseMenu(RunawayMenu &menu, Graphics::ManagedSurface &screen, byte chapters) {
	// Existing gameplay channels and clocks stay paused; new menu preview
	// music is owned separately and stopped before gameplay resumes.
	PauseToken pauseToken = pauseEngine();
	RunawayMenu::Settings settings = readSettings();
	menu.open(screen, settings, canSaveGameStateCurrently(), canLoadGameStateCurrently(), chapters, menuInventoryOpen());
	menu.update(_eventMan->getMousePos());
	// Never draw options into the scene: its image is also the save thumbnail.
	Graphics::ManagedSurface menuScreen(screen.w, screen.h, screen.format);
	Common::Keymap *keymap = _eventMan->getKeymapper()->getKeymap(_keymapId);
	const bool keymapEnabled = keymap && keymap->isEnabled();
	const bool virtualKeyboard = _system->hasFeature(OSystem::kFeatureVirtualKeyboard) &&
		_system->getFeatureState(OSystem::kFeatureVirtualKeyboard);
	bool enteringName = false;
	bool finished = false, changed = false;
	int chapter = -1;
	while (!shouldQuit() && !finished) {
		if (chapters) {
			menu.setChapterCount(MAX<byte>(1, unlockedChapter()));
		}
		menu.tick(_system->getMillis());
		Common::Event event;
		while (!finished && _eventMan->pollEvent(event)) {
			if (_loadedGame) {
				finished = true;
				break;
			}
			RunawayMenu::Command command = RunawayMenu::kNone;
			if (event.type == Common::EVENT_MOUSEMOVE) {
				command = menu.update(event.mouse);
			} else if (event.type == Common::EVENT_LBUTTONDOWN || event.type == Common::EVENT_RBUTTONDOWN) {
				menu.update(event.mouse);
				command = menu.click(event.type == Common::EVENT_RBUTTONDOWN);
			} else if (event.type == Common::EVENT_LBUTTONUP) {
				command = menu.update(event.mouse);
				menu.release();
			} else if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START) {
				switch (event.customType) {
				case kPauseMenu: case kCancelAction:
					command = menu.cancel();
					break;
				case kSkip: command = menu.key(Common::KeyState(Common::KEYCODE_RETURN)); break;
				case kScrollLeft: command = menu.key(Common::KeyState(Common::KEYCODE_LEFT)); break;
				case kScrollRight: command = menu.key(Common::KeyState(Common::KEYCODE_RIGHT)); break;
				case kScrollStart: command = menu.key(Common::KeyState(Common::KEYCODE_HOME)); break;
				case kScrollEnd: command = menu.key(Common::KeyState(Common::KEYCODE_END)); break;
				case kToggleInventory: command = menu.key(Common::KeyState(Common::KEYCODE_i, 'i')); break;
				default: break;
				}
			} else if (event.type == Common::EVENT_KEYDOWN) {
				if (!event.kbdRepeat || menu.enteringName())
					command = menu.key(event.kbd);
			} else if (event.type == Common::EVENT_WHEELUP || event.type == Common::EVENT_WHEELDOWN) {
				command = menu.adjust(event.type == Common::EVENT_WHEELUP ? 4 : -4);
			}
			if (settings != menu.settings() || command == RunawayMenu::kRestoreDefaults) {
				settings = menu.settings();
				applySettings(settings, command == RunawayMenu::kRestoreDefaults);
				changed = true;
			}
			if (command == RunawayMenu::kBrowseLoad || command == RunawayMenu::kBrowseSave || command == RunawayMenu::kBrowseDelete) {
				const SaveStateList saves = getMetaEngine()->listSaves(_targetName.c_str());
				int freeSlot = -1;
				if (command == RunawayMenu::kBrowseSave) {
					for (int slot = 0; slot <= getMetaEngine()->getMaximumSaveSlot(); ++slot) {
						if (slot != getMetaEngine()->getAutosaveSlot() && !_saveFileMan->exists(getSaveStateName(slot))) {
							freeSlot = slot;
							break;
						}
					}
				}
				menu.browse(command, saves, freeSlot);
				if (command == RunawayMenu::kBrowseSave && freeSlot < 0)
					menu.showMessage(menu.text(RunawayStrings::kNoFreeSlots));
			} else if (command == RunawayMenu::kSaveGame) {
				const Common::Error result = saveGameState(menu.selectedSlot(), menu.saveDescription());
				menu.operationDone(result.getCode() == Common::kNoError);
				if (result.getCode() != Common::kNoError)
					menu.showMessage(menu.text(RunawayStrings::kSaveFailed));
			} else if (command == RunawayMenu::kLoadGame) {
				const Common::Error result = loadGameState(menu.selectedSlot());
				finished = result.getCode() == Common::kNoError;
				if (!finished)
					menu.showMessage(menu.text(RunawayStrings::kLoadFailed));
			} else if (command == RunawayMenu::kDeleteGame) {
				const bool success = getMetaEngine()->removeSaveState(_targetName.c_str(), menu.selectedSlot());
				menu.operationDone(success);
				if (!success)
					menu.showMessage(menu.text(RunawayStrings::kDeleteFailed));
			} else if (command == RunawayMenu::kPreviousLanguage || command == RunawayMenu::kNextLanguage) {
				if (changeLanguage(menu.nextLanguage(command == RunawayMenu::kNextLanguage))) {
					menu.refreshLanguage();
					changed = true;
				} else {
					menu.showMessage(_("Could not load the selected language."));
				}
			} else if (command == RunawayMenu::kCreditsMovie || command == RunawayMenu::kPreviously) {
				if (!playMenuPresentation(command))
					menu.showMessage(menu.text(RunawayStrings::kCreditsFailed));
			} else if (command == RunawayMenu::kStartChapter) {
				chapter = menu.selectedChapter();
				finished = true;
			} else if (command == RunawayMenu::kSaveSettings) {
				ConfMan.flushToDisk();
				menu.showMessage(menu.text(RunawayStrings::kSettingsSaved));
			} else if (command == RunawayMenu::kInventory) {
				toggleMenuInventory();
				finished = true;
			} else if (command == RunawayMenu::kResume || command == RunawayMenu::kQuit) {
				if (command == RunawayMenu::kQuit)
					quitGame();
				finished = true;
			}
			if (enteringName != menu.enteringName()) {
				enteringName = menu.enteringName();
				// Space, I, Tab and remapped game shortcuts must remain text
				// while entering a name, rather than triggering game actions.
				if (keymap)
					keymap->setEnabled(keymapEnabled && !enteringName);
				if (_system->hasFeature(OSystem::kFeatureVirtualKeyboard))
					_system->setFeatureState(OSystem::kFeatureVirtualKeyboard, enteringName || virtualKeyboard);
			}
		}
		if (finished || shouldQuit() || _loadedGame) {
			break;
		}
		menu.draw(menuScreen);
		present(menuScreen);
		_system->delayMillis(16);
	}
	menu.close();
	if (keymap)
		keymap->setEnabled(keymapEnabled);
	if (_system->hasFeature(OSystem::kFeatureVirtualKeyboard))
		_system->setFeatureState(OSystem::kFeatureVirtualKeyboard, virtualKeyboard);
	if (changed)
		ConfMan.flushToDisk();
	return chapter;
}

Common::Array<Common::Keymap *> RunawayMenuEngine::initKeymaps(const Common::String &id) {
	using namespace Common;
	const char *title = id == "runaway3" ? "Runaway 3: A Twist of Fate" :
		id == "runaway2" ? "Runaway 2: The Dream of the Turtle" : "Runaway: A Road Adventure";
	Keymap *keymap = new Keymap(Keymap::kKeymapTypeGame, id.c_str(), title);
	keymap->setPartialMatchAllowed(false);

	Action *action = new Action(kStandardActionLeftClick, _("Perform action"));
	action->setLeftClickEvent();
	action->addDefaultInputMapping("MOUSE_LEFT");
	action->addDefaultInputMapping("JOY_A");
	keymap->addAction(action);

	action = new Action(kStandardActionRightClick, _("Next action / Cancel"));
	action->setRightClickEvent();
	action->addDefaultInputMapping("MOUSE_RIGHT");
	action->addDefaultInputMapping("JOY_B");
	keymap->addAction(action);

	action = new Action("SCROLL_LEFT", _("Scroll left"));
	action->setCustomEngineActionEvent(kScrollLeft);
	action->addDefaultInputMapping("LEFT");
	keymap->addAction(action);

	action = new Action("SCROLL_RIGHT", _("Scroll right"));
	action->setCustomEngineActionEvent(kScrollRight);
	action->addDefaultInputMapping("RIGHT");
	keymap->addAction(action);

	action = new Action("SCROLL_START", _("Scroll to the left edge"));
	action->setCustomEngineActionEvent(kScrollStart);
	action->addDefaultInputMapping("HOME");
	keymap->addAction(action);

	action = new Action("SCROLL_END", _("Scroll to the right edge"));
	action->setCustomEngineActionEvent(kScrollEnd);
	action->addDefaultInputMapping("END");
	keymap->addAction(action);

	action = new Action(kStandardActionOpenMainMenu, _("Game menu"));
	action->setCustomEngineActionEvent(kPauseMenu);
	action->addDefaultInputMapping("F5");
	if (id == "runaway3")
		action->addDefaultInputMapping("F4");
	action->addDefaultInputMapping("JOY_START");
	keymap->addAction(action);

	action = new Action("CANCEL_ACTION", _("Skip cutscene / Cancel action / Menu"));
	action->setCustomEngineActionEvent(kCancelAction);
	action->addDefaultInputMapping("ESCAPE");
	keymap->addAction(action);

	action = new Action("INVENTORY", _("Inventory"));
	action->setCustomEngineActionEvent(kToggleInventory);
	action->addDefaultInputMapping("i");
	if (id == "runaway3")
		action->addDefaultInputMapping("TAB");
	action->addDefaultInputMapping("JOY_Y");
	keymap->addAction(action);

	if (id == "runaway3") {
		action = new Action("HINTS", _("Show hints"));
		action->setCustomEngineActionEvent(kShowHints);
		action->addDefaultInputMapping("F1");
		keymap->addAction(action);

		action = new Action("ALMANAC", _("Show game progress"));
		action->setCustomEngineActionEvent(kShowAlmanac);
		action->addDefaultInputMapping("F3");
		keymap->addAction(action);

		action = new Action("LOCATE", _("Show/hide hotspots"));
		action->setCustomEngineActionEvent(kToggleHotspots);
		action->addDefaultInputMapping("F2");
	} else {
		action = new Action("CYCLE_ACTION", _("Next action / Cancel"));
		action->setCustomEngineActionEvent(kCycleAction);
		action->addDefaultInputMapping("TAB");
	}
	keymap->addAction(action);

	action = new Action(kStandardActionSkip, _("Skip line"));
	action->setCustomEngineActionEvent(kSkip);
	action->addDefaultInputMapping("SPACE");
	action->addDefaultInputMapping("RETURN");
	action->addDefaultInputMapping("JOY_X");
	keymap->addAction(action);

	return Keymap::arrayOf(keymap);
}

} // End of namespace Hollywood
