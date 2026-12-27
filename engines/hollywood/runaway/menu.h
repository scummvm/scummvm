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

#ifndef HOLLYWOOD_RUNAWAY_MENU_H
#define HOLLYWOOD_RUNAWAY_MENU_H

#include "common/keyboard.h"
#include "engines/savestate.h"
#include "graphics/managed_surface.h"
#include "hollywood/runaway/font.h"
#include "hollywood/runaway/strings.h"

namespace Hollywood {

class RunawayMenu {
public:
	struct Settings {
		bool music = true, subtitles = true, antialias = true;
		bool fastScrolling = true, pointerSound = true;
		int volume = 192;
		bool operator==(const Settings &other) const;
		bool operator!=(const Settings &other) const { return !(*this == other); }
	};
	enum Command { kNone, kResume, kInventory, kSettingsChanged, kSaveSettings, kRestoreDefaults, kQuit,
		kBrowseLoad, kBrowseSave, kBrowseDelete, kLoadGame, kSaveGame, kDeleteGame, kStartChapter, kPreviousLanguage, kNextLanguage, kCreditsMovie, kPreviously };

	explicit RunawayMenu(const RunawayStrings &strings) : _strings(strings) {}
	virtual ~RunawayMenu();
	virtual Common::Language nextLanguage(bool forward) const { return _strings.language(); }
	virtual void refreshLanguage() {}
	void open(const Graphics::ManagedSurface &screen, const Settings &settings, bool canSave = false, bool canLoad = true,
		byte chapters = 0, bool inventoryOpen = false);
	virtual void close();
	Command update(Common::Point mouse);
	virtual void tick(uint32 now) = 0;
	virtual Command click(bool right);
	virtual void release();
	virtual Command cancel();
	Command key(uint32 ascii);
	Command key(const Common::KeyState &key);
	Command adjustVolume(int delta);
	Command adjust(int delta);
	virtual void browse(Command mode, const SaveStateList &saves, int newSlot = -1);
	void showMessage(const Common::U32String &message) { _notice = message; }
	void operationDone(bool success);
	int selectedSlot() const { return _selectedSlot; }
	int selectedChapter() const { return _selectedChapter; }
	void setChapterCount(byte chapters);
	Common::String saveDescription() const;
	bool enteringName() const { return _page == kName; }
	virtual void draw(Graphics::ManagedSurface &screen) = 0;
	virtual Common::U32String text(RunawayStrings::TextId id) const { return _strings.text(id); }
	const Settings &settings() const { return _settings; }

protected:
	enum Page { kOptions, kSaves, kName, kCredits, kChapters, kStatistics };
	enum Confirmation { kNoConfirmation, kConfirmExit, kConfirmDelete, kConfirmOverwrite, kConfirmSettings, kConfirmDefaults };
	enum Control { kNoControl, kPlay, kExit, kLoad, kSave, kDelete, kOpenInventory,
		kMusicOn, kMusicOff, kAntialiasOn, kAntialiasOff, kScrollFast, kScrollSlow,
		kPointerOn, kPointerOff, kSubtitlesOn, kSubtitlesOff, kVolume,
		kShowCredits, kStoreSettings, kDefaults, kPrevious, kNext, kAcceptName, kYes, kNo, kLanguageBack, kLanguageForward, kRecap, kVideoQuality, kAudioQuality,
		kQuieter, kLouder, kMute, kShowStatistics };

	// Shared menu palette entries in RGB565.
	static const uint16 kNormal = 0xbd32, kHighlight = 0xfef9, kShortcut = 0xffff;
	static void drawShortcut(Graphics::ManagedSurface &screen, const RunawayFont &font, const Common::U32String &text,
		int x, int y, uint32 key);
	static void drawThumbnail(Graphics::ManagedSurface &screen, const Graphics::Surface &source, const Common::Rect &rect, bool dim = false);

	virtual Command activate(Control control);
	virtual bool languageSelectorActive() const { return false; }
	virtual bool canDelete() const { return true; }
	virtual int volumeTravel() const { return 100; }
	virtual Control controlAt(Common::Point mouse) const;
	virtual Common::U32String caption() const = 0;
	uint32 shortcut(Control control) const;
	Common::U32String confirmation() const;
	int confirmationY() const { return _page == kSaves ? 740 : 712; }
	Common::Rect answerRect(bool yes) const;
	virtual Common::Rect saveRect(uint index) const = 0;
	virtual Common::Rect saveArrowRect(bool previous) const = 0;
	virtual void drawSaveArrow(Graphics::ManagedSurface &screen, bool previous) = 0;
	virtual int savePageSize() const { return 12; }
	int lastSavePage() const;
	virtual uint saveColumns() const { return 3; }
	virtual void drawSaveFrame(Graphics::ManagedSurface &screen, const Common::Rect &rect, bool selected) {}
	virtual void drawSaveNumber(Graphics::ManagedSurface &screen, const Common::Rect &rect, uint number, bool selected) = 0;
	virtual int chapterAt(Common::Point mouse) const { return -1; }
	int saveAt(Common::Point mouse) const;
	Command selectSave(int index);
	Command accept();
	void drawSaveGrid(Graphics::ManagedSurface &screen);
	void drawFooter(Graphics::ManagedSurface &screen);
	virtual void drawChapters(Graphics::ManagedSurface &screen) {}
	virtual void captureThumbnail(const Graphics::ManagedSurface &screen);

	const RunawayStrings &_strings;
	RunawayFont _captionFont;
	Graphics::ManagedSurface _background, _cursor, _thumbnail;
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
	byte _chapterCount = 0;
	bool _inventoryOpen = false;
	uint32 _now = 0;
	bool _canSave = false, _canLoad = true, _cursorPushed = false;
};

} // End of namespace Hollywood

#endif
