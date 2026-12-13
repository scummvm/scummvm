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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY1_MENU_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY1_MENU_H

#include "common/keyboard.h"
#include "engines/savestate.h"
#include "hollywood/runaway/runaway1/detection.h"
#include "hollywood/runaway/runaway1/font.h"
#include "hollywood/runaway/runaway1/graphics.h"
#include "hollywood/runaway/runaway1/presentation.h"
#include "hollywood/runaway/runaway1/strings.h"

namespace Hollywood {

class RunawayMenu {
public:
	struct Settings {
		bool music = true, subtitles = true, antialias = true;
		bool fastScrolling = true, pointerSound = true;
		int volume = 192, brightness = 50;
		bool operator==(const Settings &other) const;
		bool operator!=(const Settings &other) const { return !(*this == other); }
	};
	enum Command { kNone, kResume, kInventory, kSettingsChanged, kSaveSettings, kRestoreDefaults, kQuit,
		kBrowseLoad, kBrowseSave, kBrowseDelete, kLoadGame, kSaveGame, kDeleteGame, kStartChapter, kPreviousLanguage, kNextLanguage, kCreditsMovie, kPreviously };

	RunawayMenu(Audio::Mixer *mixer, const RunawayStrings &strings) : _strings(&strings), _audio(mixer) {}
	virtual ~RunawayMenu();
	bool load(RunawayGameType game, bool multilingual, bool restoredContent);
	Common::Language nextLanguage(bool forward) const;
	void refreshLanguage();
	void open(const Graphics::ManagedSurface &screen, const Settings &settings, bool canSave = false, bool canLoad = true,
		byte chapters = 0, bool inventoryOpen = false);
	void close();
	virtual Command update(Common::Point mouse);
	virtual void tick(uint32 now);
	virtual Command click(bool right);
	virtual void release();
	Command cancel();
	Command key(uint32 ascii);
	Command key(const Common::KeyState &key);
	Command adjustVolume(int delta);
	virtual Command adjust(int delta);
	void browse(Command mode, const SaveStateList &saves, int newSlot = -1);
	void showMessage(const Common::U32String &message) { _notice = message; }
	void operationDone(bool success);
	int selectedSlot() const { return _selectedSlot; }
	int selectedChapter() const { return _selectedChapter; }
	void setChapterCount(byte chapters);
	Common::String saveDescription() const;
	bool enteringName() const { return _page == kName; }
	virtual void draw(Graphics::ManagedSurface &screen);
	virtual Common::U32String text(RunawayStrings::TextId id) const { return _strings->menuText(id, _fullGame); }
	const Settings &settings() const { return _settings; }

protected:
	explicit RunawayMenu(Audio::Mixer *mixer) : _strings(nullptr), _audio(mixer) {}
	enum Page { kOptions, kSaves, kName, kCredits, kChapters };
	enum Confirmation { kNoConfirmation, kConfirmExit, kConfirmDelete, kConfirmOverwrite, kConfirmSettings, kConfirmDefaults };
	enum Control { kNoControl, kPlay, kExit, kLoad, kSave, kDelete, kOpenInventory,
		kMusicOn, kMusicOff, kAntialiasOn, kAntialiasOff, kScrollFast, kScrollSlow,
		kPointerOn, kPointerOff, kSubtitlesOn, kSubtitlesOff, kVolume,
		kShowCredits, kStoreSettings, kDefaults, kPrevious, kNext, kAcceptName, kYes, kNo, kLanguageBack, kLanguageForward, kBrightness, kRecap, kVideoQuality, kAudioQuality };
	virtual Control controlAt(Common::Point mouse) const;
	virtual Common::U32String caption() const;
	uint32 shortcut(Control control) const;
	Common::Rect toggleRect(RunawayStrings::TextId id, int y, bool on) const;
	RunawayStrings::TextId toggleLabel(RunawayStrings::TextId id, bool on) const;
	Common::Rect labelRect(RunawayStrings::TextId id, int center, int y) const;
	Common::U32String confirmation() const;
	int confirmationY() const { return _page == kSaves ? 740 : 712; }
	Common::Rect answerRect(bool yes) const;
	virtual Common::Rect saveRect(uint index) const;
	virtual Common::Rect saveArrowRect(bool previous) const;
	virtual void drawSaveArrow(Graphics::ManagedSurface &screen, bool previous);
	virtual uint saveColumns() const { return 3; }
	virtual void drawSaveFrame(Graphics::ManagedSurface &screen, const Common::Rect &rect, bool selected) {}
	virtual void drawSaveNumber(Graphics::ManagedSurface &screen, const Common::Rect &rect, uint number, bool selected);
	Common::Rect chapterRect(uint chapter) const;
	int chapterAt(Common::Point mouse) const;
	int saveAt(Common::Point mouse) const;
	Command selectSave(int index);
	Command accept();
	void drawSaves(Graphics::ManagedSurface &screen);
	void drawSaveGrid(Graphics::ManagedSurface &screen);
	void drawFooter(Graphics::ManagedSurface &screen);
	void drawChapters(Graphics::ManagedSurface &screen);
	virtual void captureThumbnail(const Graphics::ManagedSurface &screen);
	void drawLabel(Graphics::ManagedSurface &screen, RunawayStrings::TextId id, int center, int y,
		bool enabled, Control control = kNoControl);
	void drawToggle(Graphics::ManagedSurface &screen, RunawayStrings::TextId id, int y,
		bool selected, Control on, Control off, bool enabled = true);

	const RunawayStrings *_strings;
	RunawayAudio _audio;
	bool _museum = false, _fullGame = false, _multilingual = false, _inventoryOpen = false;
	bool _restoredContent = false;
	RunawayFont _font, _captionFont;
	Graphics::ManagedSurface _background, _returnButton, _inventoryButton, _inventoryReturnButton, _logo, _cursor, _thumbnail;
	Graphics::ManagedSurface _chapters[7][2], _optionsButton;
	RunawayAnimation _volumeDial;
	RunawayCredits _credits;
	SaveStateList _saves;
	Common::U32String _name, _notice;
	Settings _settings;
	Common::Point _mouse;
	Page _page = kOptions;
	Confirmation _confirmation = kNoConfirmation;
	Command _browseMode = kBrowseLoad;
	Control _dragging = kNoControl;
	int _dragX = 0, _dragValue = 0, _selectedSlot = -1, _firstSave = 0, _newSlot = -1;
	int _focusedSave = -1;
	int _selectedChapter = -1;
	byte _chapterCount = 0, _optionsFrame = 0, _inventoryFrame = 0;
	uint32 _now = 0;
	bool _canSave = false, _canLoad = true, _cursorPushed = false;
};

} // End of namespace Hollywood

#endif
