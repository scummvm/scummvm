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

#include "common/events.h"
#include "common/system.h"
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

static const int kVolumeCenter = 670;
static const int kVolumeTravel = 198;

static Common::Rect volumeSliderRect() {
	return Common::Rect(kVolumeCenter - 106, 340, kVolumeCenter + 106, 365);
}

const TurtleMenu::Button TurtleMenu::_controls[] = {
	{kLoad,           60, 288, 180, 270, "LOAD"},
	{kSave,           60, 328, 180, 270, "SAVE"},
	{kDelete,         60, 368, 180, 270, "ERASE"},
	{kExit,           60, 408, 180, 270, "EXIT"},
	{kMusicOn,       409,  24, 522, 275, "music"},
	{kSubtitlesOn,   409,  64, 522, 275, "subtitles"},
	{kAntialiasOn,   409, 104, 522, 275, "antialiasing Brian"},
	{kVideoQuality,  409, 144, 522, 275, "high quality video"},
	{kAudioQuality,  409, 184, 522, 275, "high quality audio"},
	{kVolume,        580, 224, 180, 278, "volume"},
	{kStoreSettings, 475, 396, 390, 280, "save configuration"},
	{kDefaults,      475, 436, 390, 280, "default configuration"},
	{kShowCredits,   409, 552, 180, 282, "credits"},
	{kRecap,         751, 552, 180, 282, "previously"}
};

bool MenuButtons::load(Common::File &file) {
	Common::Array<byte> pixels;
	for (uint i = 0; i < ARRAYSIZE(_images); ++i) {
		if (!readRunawayIndexedChunk(file, 24, 312, 120 + i, pixels) || !decodeRunawaySurface(pixels, 672, 336, _images[i]))
			return false;
	}
	return true;
}

bool TurtleMenu::load(const Graphics::ManagedSurface &cursors, const RunawayFont &captionFont) {
	if (!_cursor.empty())
		return true;
	Common::File file;
	Common::Array<byte> pixels, metrics;
	if (!file.open("RESOURCE.000") || !file.seek(20) || file.readUint32LE() != 312 * 4 ||
			!readRunawayIndexedChunk(file, 24, 312, 146, pixels) || !readRunawayIndexedChunk(file, 24, 312, 147, metrics) ||
			!_font.loadTurtleDemo(Common::move(pixels), metrics, _strings.windowsCodePage()) ||
			!readRunawayIndexedChunk(file, 24, 312, 269, pixels) ||
			!decodeRunawaySurface(pixels, 1024, 600, _tint) || !readRunawayIndexedChunk(file, 24, 312, 288, pixels) ||
			!decodeRunawaySurface(pixels, 202, 24, _slider))
		return false;
	for (uint i = 0; i < ARRAYSIZE(_sprites); ++i) {
		const uint bank = 270 + i;
		if (bank == 284) // Unused lamp animation
			continue;
		if (!readRunawayIndexedChunk(file, 24, 312, bank, pixels) || !_sprites[i].loadPackedAnimation(Common::move(pixels)))
			return false;
	}
	_captionFont = captionFont;
	_background.create(1024, 600, cursors.format);
	_thumbnail.create(204, 120, cursors.format);
	_cursor.create(60, 60, cursors.format);
	_cursor.copyRectToSurface(cursors, 0, 0, Common::Rect(60, 60));
	return true;
}

void TurtleMenu::captureThumbnail(const Graphics::ManagedSurface &screen) {
	RunawayMenu::captureThumbnail(screen);
	memset(_frames, 0, sizeof(_frames));
	for (int y = 0; y < _background.h; ++y) {
		const uint16 *src = (const uint16 *)screen.getBasePtr(0, y + kRunawayViewportTop);
		const uint16 *tint = (const uint16 *)_tint.getBasePtr(0, y);
		uint16 *dst = (uint16 *)_background.getBasePtr(0, y);
		for (int x = 0; x < _background.w; ++x) {
			const uint light = ((src[x] >> 11) + ((src[x] >> 6) & 31) + (src[x] & 31)) / 3;
			const uint p = tint[x];
			dst[x] = ((((p >> 11) * light + 15) / 31) << 11) | (((((p >> 5) & 63) * light + 15) / 31) << 5) |
				(((p & 31) * light + 15) / 31);
		}
	}
}

RunawayMenu::Control TurtleMenu::buttonControl(Control control) const {
	if ((control == kLoad && !_canLoad) || (control == kSave && !_canSave))
		return kNoControl;
	switch (control) {
	case kMusicOn: return _settings.music ? kMusicOff : kMusicOn;
	case kSubtitlesOn: return _settings.subtitles ? kSubtitlesOff : kSubtitlesOn;
	case kAntialiasOn: return _settings.antialias ? kAntialiasOff : kAntialiasOn;
	// These switches select the original DirectDraw display depth and Miles reverb provider.
	case kVideoQuality: case kAudioQuality: return kNoControl;
	default: return control;
	}
}

RunawayMenu::Control TurtleMenu::controlAt(Common::Point mouse) const {
	if (_confirmation != kNoConfirmation)
		return RunawayMenu::controlAt(mouse);
	if (_page == kName)
		return saveAt(mouse) == _focusedSave && _focusedSave >= 0 ? kAcceptName : kNoControl;
	const int top = MenuButtons::at(mouse);
	if (top >= 0)
		return top ? kPlay : _canSave ? kOpenInventory : kNoControl;
	if (_page == kChapters)
		return kNoControl;
	if (_page == kSaves)
		return RunawayMenu::controlAt(mouse);
	mouse.y -= kRunawayViewportTop;
	for (const Button &b : _controls) {
		if (Common::Rect(b.x, b.y, b.x + b.width, b.y + 24).contains(mouse))
			return buttonControl(b.control);
	}
	if (volumeSliderRect().contains(mouse))
		return kVolume;
	return kNoControl;
}

RunawayMenu::Command TurtleMenu::click(bool right) {
	if (!right && _page != kChapters && _confirmation == kNoConfirmation) {
		_notice.clear();
		const Control control = controlAt(_mouse);
		if (control == kPlay)
			return _chapterCount ? cancel() : kResume;
		if (control == kRecap || control == kShowCredits)
			return control == kRecap ? kPreviously : kCreditsMovie;
		if (control == kVolume) {
			_dragging = kVolume;
			const bool slider = _mouse.y >= kRunawayViewportTop + volumeSliderRect().top;
			_dragX = slider ? kVolumeCenter - kVolumeTravel / 2 : _mouse.x;
			_dragValue = slider ? 0 : _settings.volume;
			return update(_mouse);
		}
	}
	return RunawayMenu::click(right);
}

RunawayMenu::Command TurtleMenu::update(Common::Point mouse) {
	if (_dragging == kVolume) {
		_mouse = mouse;
		return adjustVolume(_dragValue + (mouse.x - _dragX) * 256 / kVolumeTravel - _settings.volume);
	}
	return RunawayMenu::update(mouse);
}

void TurtleMenu::release() {
	_previewEffect.stop();
	_previewSample = 0;
	RunawayMenu::release();
}

void TurtleMenu::tick(uint32 now) {
	if (_dragging == kVolume && !_previewEffect.isPlaying()) {
		// The demo supplies four sounds for the dial. Its chapter music preview (105) is empty.
		uint sample;
		do {
			const uint roll = _random.getRandomNumber(999);
			sample = roll < 300 ? 96 : roll < 720 ? 97 : roll < 958 ? 98 : 99;
		} while (sample == _previewSample);
		_previewSample = sample;
		_gameAudio.playMenuSample(sample, Audio::Mixer::kSFXSoundType, _previewEffect, 255);
	}
	const uint steps = MIN<uint>(12, now / 20 - _now / 20);
	const Control hover = controlAt(_mouse);
	for (uint i = 0; i < ARRAYSIZE(_controls); ++i) {
		const Control control = buttonControl(_controls[i].control);
		const bool active = _page == kOptions && control != kNoControl && (hover == control || _dragging == control);
		_frames[i] = active ? MIN<uint>(12, _frames[i] + steps) : MAX<int>(0, _frames[i] - (int)steps);
	}
	_now = now;
}

Common::U32String TurtleMenu::text(RunawayStrings::TextId id) const {
	switch (id) {
	case RunawayStrings::kPlay: return _strings.translate("PLAY");
	case RunawayStrings::kLoad: return _strings.translate("LOAD");
	case RunawayStrings::kSave: return _strings.translate("SAVE");
	case RunawayStrings::kDelete: return _strings.translate("ERASE");
	case RunawayStrings::kDeleteKey: return _strings.translate("E");
	case RunawayStrings::kQuitKey: return _strings.translate("X");
	case RunawayStrings::kConfirmQuit: return _strings.translate("ARE YOU SURE?");
	case RunawayStrings::kYes: return _strings.translate("YES");
	case RunawayStrings::kNo: return _strings.translate("NO");
	case RunawayStrings::kNewSave: return _strings.translate("NEW SAVED GAME");
	case RunawayStrings::kNoSaves: return _strings.translate("NO GAMES HAVE BEEN SAVED");
	case RunawayStrings::kEnterSaveName: return _strings.translate("ENTER DESCRIPTION:");
	case RunawayStrings::kGameSaved: return _strings.translate("GAME SAVED");
	case RunawayStrings::kSettingsSaved: return _strings.translate("CURRENT CONFIGURATION SAVED");
	case RunawayStrings::kDefaultsRestored: return _strings.translate("DEFAULT CONFIGURATION RESTORED");
	case RunawayStrings::kNoFreeSlots: return _strings.translate("YOU MAY NOT SAVE ANY MORE GAMES.");
	case RunawayStrings::kSaveFailed: return _strings.translate("COULD NOT SAVE THE GAME");
	case RunawayStrings::kLoadFailed: return _strings.translate("COULD NOT LOAD THE GAME");
	case RunawayStrings::kDeleteFailed: return _strings.translate("COULD NOT ERASE THE GAME");
	case RunawayStrings::kCreditsFailed: return _strings.translate("COULD NOT LOAD THE PRESENTATION");
	default: return Common::U32String();
	}
}

Common::U32String TurtleMenu::caption() const {
	if (!_notice.empty())
		return _notice;
	if (_page == kName)
		return text(RunawayStrings::kEnterSaveName);
	if (_dragging == kVolume) return _strings.translate("MOVE THE MOUSE LEFT AND RIGHT TO ADJUST THE VOLUME");
	if (_confirmation == kConfirmExit) return _strings.translate("CLOSE RUNAWAY");
	if (_confirmation == kConfirmDelete) return _strings.translate("ERASE GAME");
	if (_confirmation == kConfirmOverwrite) return _strings.translate("OVERWRITE THIS GAME");
	if (_confirmation == kConfirmDefaults) return _strings.translate("RESTORE DEFAULT CONFIGURATION");
	if (_confirmation == kConfirmSettings) return _strings.translate("SAVE CURRENT CONFIGURATION");
	switch (controlAt(_mouse)) {
	case kPlay: return _strings.translate("CONTINUE PLAYING");
	case kOpenInventory: return _strings.translate("INVENTORY");
	case kLoad: return _strings.translate("LOAD A GAME YOU HAVE SAVED");
	case kSave: return _strings.translate("SAVE CURRENT GAME OF RUNAWAY");
	case kDelete: return _strings.translate("ERASE A GAME YOU HAVE SAVED");
	case kExit: return _strings.translate("CLOSE RUNAWAY");
	case kMusicOn: return _strings.translate("TURN MUSIC ON");
	case kMusicOff: return _strings.translate("TURN MUSIC OFF");
	case kSubtitlesOn: return _strings.translate("TURN SUBTITLES ON");
	case kSubtitlesOff: return _strings.translate("TURN SUBTITLES OFF");
	case kAntialiasOn: return _strings.translate("TURN BRIAN ANTIALIAS ON (FAST COMPUTERS)");
	case kAntialiasOff: return _strings.translate("TURN BRIAN ANTIALIAS OFF (SLOW COMPUTERS)");
	case kShowCredits: return _strings.translate("SHOW CREDITS");
	case kRecap: return _strings.translate("PREVIOUSLY ON RUNAWAY");
	case kVolume: return _strings.translate("ADJUST AUDIO VOLUME");
	case kStoreSettings: return _strings.translate("SAVE CURRENT CONFIGURATION");
	case kDefaults: return _strings.translate("RESTORE DEFAULT CONFIGURATION");
	default: break;
	}
	if (_page == kSaves)
		return _strings.translate(_browseMode == kBrowseLoad ? "CHOOSE GAME TO LOAD" : _browseMode == kBrowseDelete ? "CHOOSE GAME TO ERASE" : "SELECT A SAVE SLOT");
	return Common::U32String();
}

void TurtleMenu::drawSprite(Graphics::ManagedSurface &screen, uint bank, uint frame, int x, int y) const {
	_sprites[bank - 270].draw(screen, Common::Point(x, y + kRunawayViewportTop), frame);
}

uint TurtleMenu::saveColumns() const {
	return _saves.size() < 2 ? 1 : _saves.size() < 7 ? 2 : 3;
}

Common::Rect TurtleMenu::saveRect(uint index) const {
	const uint n = _saves.size(), columns = saveColumns();
	const int x = (n < 2 ? 568 : n < 7 ? 454 : 340) + index % columns * 228;
	const int y = kRunawayViewportTop + (n < 3 ? 240 : n < 5 ? 168 : n < 10 ? 96 : 24) + index / columns * 144;
	return Common::Rect(x, y, x + 204, y + 120);
}

Common::Rect TurtleMenu::saveArrowRect(bool previous) const {
	const int y = kRunawayViewportTop + (previous ? 268 : 308);
	return Common::Rect(300, y, 324, y + 24);
}

void TurtleMenu::drawSaveArrow(Graphics::ManagedSurface &screen, bool previous) {
	const Common::Rect rect = saveArrowRect(previous);
	const bool active = controlAt(_mouse) == (previous ? kPrevious : kNext);
	drawSprite(screen, 274, active, rect.left - 9, rect.top - kRunawayViewportTop - 10);
	const uint32 arrow = previous ? 0xa4 : 0xf0;
	_font.drawChar(screen.surfacePtr(), arrow, rect.left + 13 - _font.getCharWidth(arrow) / 2,
		rect.top - (previous ? 3 : 1), active ? 0xffff : 0x9cd3);
}

void TurtleMenu::drawSaveFrame(Graphics::ManagedSurface &screen, const Common::Rect &rect, bool selected) {
	drawSprite(screen, 272, selected ? 0 : 1, rect.left - 13, rect.top - kRunawayViewportTop - 14);
}

void TurtleMenu::drawSaveNumber(Graphics::ManagedSurface &screen, const Common::Rect &rect, uint number, bool selected) {
	drawSprite(screen, 272, selected ? 3 : 2, rect.left - 13, rect.top - kRunawayViewportTop - 14);
	_font.drawMenuString(screen.surfacePtr(), Common::U32String::format("%u", number), rect.left + 158, rect.top + 83,
		48, selected ? 0xffff : 0x9cd3, Graphics::kTextAlignCenter);
}

void TurtleMenu::draw(Graphics::ManagedSurface &screen) {
	if (_page == kChapters) {
		drawChapters(screen);
		return;
	}
	screen.clear();
	screen.blitFrom(_background, Common::Point(0, kRunawayViewportTop));
	drawSprite(screen, 272, 0, 35, 118);
	screen.blitFrom(_thumbnail, Common::Point(48, kRunawayViewportTop + 132));
	drawSprite(screen, 273);
	for (uint i = 0; i < ARRAYSIZE(_controls); ++i) {
		const Button &b = _controls[i];
		const byte frame = _frames[i];
		if (_page != kOptions && b.bank != 270)
			continue;
		const Control action = buttonControl(b.control);
		const bool enabled = _page == kOptions && _confirmation == kNoConfirmation && action != kNoControl;
		const bool toggle = b.bank == 275;
		const bool on = action == kMusicOff || action == kSubtitlesOff || action == kAntialiasOff;
		drawSprite(screen, b.bank + (toggle ? on : enabled && frame > 0), frame, b.x - 34, b.y - 10);
		if (on)
			drawSprite(screen, 277, 0, b.x - 10 - 2 * frame, b.y - 10);
		if (b.control == kShowCredits || b.control == kRecap)
			drawSprite(screen, b.control == kShowCredits ? 286 : 287, frame);
		Common::String label(b.label);
		if (toggle)
			label += on ? " ON" : " OFF";
		_font.drawMenuString(screen.surfacePtr(), _strings.translate(label.c_str()), b.x - 20, kRunawayViewportTop + b.y - 3 + (frame + 1) / 2,
			b.width + 40, enabled ? 0xffff : 0x9cd3, Graphics::kTextAlignCenter);
	}
	if (_page == kOptions) {
		// The speaker sprite is positioned relative to its original centre at x = 499.
		drawSprite(screen, 285, 0, kVolumeCenter - 499);
		drawSprite(screen, 285, _dragging == kVolume ? 3 + (_now / 60) % 20 : 2, kVolumeCenter - 499);
		const int x = kVolumeCenter - _slider.w / 2;
		const int pos = (_settings.volume * kVolumeTravel + 128) / 256;
		drawSprite(screen, 278, 13, x - 23, 330);
		screen.copyRectToSurface(_slider, x, kRunawayViewportTop + 346, Common::Rect(202, 12));
		if (pos)
			screen.copyRectToSurface(_slider, x, kRunawayViewportTop + 346, Common::Rect(0, 12, pos + 4, 24));
		drawSprite(screen, 277, 1, x - 20 + pos, 330);
	} else {
		drawSaveGrid(screen);
	}
	_buttons.draw(screen, _mouse, _now, _mouse.y < kRunawayViewportTop && _confirmation == kNoConfirmation, !_chapterCount);
	drawFooter(screen);
	if (_page == kName) {
		Common::U32String description = _name;
		description += (_now / 500) % 2 ? U' ' : U'_';
		_captionFont.drawMenuString(screen.surfacePtr(), description, 0, 712, 1024, 0xffff, Graphics::kTextAlignCenter);
	}
}

// Keep the large preview animations alive only while choosing a chapter.
class ChapterMenu : public TurtleMenu {
public:
	ChapterMenu(Audio::Mixer *mixer, const RunawayStrings &strings, RunawayAudio &audio, MenuButtons &buttons, Common::RandomSource &random) :
		TurtleMenu(mixer, strings, audio, buttons, random) {}
	bool loadChapters(byte last);
	void tick(uint32 now) override;

private:
	int chapterAt(Common::Point mouse) const override;
	void drawChapters(Graphics::ManagedSurface &screen) override;
	void compose();

	struct Preview {
		RoomGraphic image, border;
		uint frame = 0;
	};
	Preview _previews[kEpilogue + 1];
	RoomGraphic _title;
	Graphics::ManagedSurface _backdrop, _view;
	SoundChannel _music;
	int _playing = -1;
};

bool ChapterMenu::loadChapters(byte last) {
	assert(last >= 1 && last <= kEpilogue);
	Common::File file;
	Common::Array<byte> data;
	if (!file.open("RESOURCE.000") || !readRunawayIndexedChunk(file, 24, 312, 79 + last, data) ||
			!decodeRunawaySurface(data, kRunawayScreenWidth, kRunawayViewportHeight, _backdrop))
		return false;
	for (uint i = 0; i <= last; ++i) {
		if (!readRunawayIndexedChunk(file, 24, 312, 87 + i, data) || !_previews[i].image.loadPackedAnimation(Common::move(data)))
			return false;
		if (i && (!readRunawayIndexedChunk(file, 24, 312, 94 + i, data) || !_previews[i].border.loadPatch(Common::move(data))))
			return false;
	}
	if (!readRunawayIndexedChunk(file, 24, 312, 102, data) || !_title.loadPatch(Common::move(data)))
		return false;
	_view.create(_backdrop.w, _backdrop.h, _backdrop.format);
	return true;
}

int ChapterMenu::chapterAt(Common::Point mouse) const {
	// The original builds its hit map from frame zero, with later pictures on top.
	for (int i = _chapterCount; i >= 0; --i) {
		if (_previews[i].image.covers(0, mouse.x, mouse.y - kRunawayViewportTop))
			return i;
	}
	return -1;
}

void ChapterMenu::compose() {
	_view.blitFrom(_backdrop);
	for (uint i = 0; i <= _chapterCount; ++i) {
		const Preview &preview = _previews[i];
		preview.border.draw(_view, Common::Point());
		preview.image.draw(_view, Common::Point(), preview.frame);
	}
	_title.draw(_view, Common::Point());
}

void ChapterMenu::tick(uint32 now) {
	const int selected = _page == kChapters ? _selectedChapter : -1;
	if (selected != _playing) {
		_music.stop();
		_playing = selected;
		if (selected >= 0)
			_gameAudio.playMenuSample(101 + selected, Audio::Mixer::kMusicSoundType, _music, 128, true);
	}
	if (!_now) {
		compose();
	} else if (selected >= 0 && now / 80 != _now / 80) {
		Preview &preview = _previews[selected];
		preview.frame = (preview.frame + 1) % preview.image.frameCount();
		compose();
	}
	TurtleMenu::tick(now);
}

void ChapterMenu::drawChapters(Graphics::ManagedSurface &screen) {
	screen.clear();
	screen.blitFrom(_view, Common::Point(0, kRunawayViewportTop));
	_buttons.draw(screen, _mouse, _now, _mouse.y < kRunawayViewportTop, false);
	Common::U32String label;
	if (_selectedChapter == 0)
		label = _strings.translate("PLAY RUNAWAY FROM THE VERY BEGINNING");
	else if (_selectedChapter == kEpilogue)
		label = _strings.translate("MALA ISLAND, THE MORNING AFTER");
	else if (_selectedChapter > 0)
		label = Common::U32String::format(_strings.translate("PLAY CHAPTER %d"), _selectedChapter);
	else if (MenuButtons::at(_mouse) == 1)
		label = _strings.translate("OPTIONS");
	_captionFont.drawMenuString(screen.surfacePtr(), label, 0, 684, kRunawayScreenWidth, 0xffff, Graphics::kTextAlignCenter);
}

int RunawayEngine::selectChapter() {
	ChapterMenu menu(_mixer, _strings, _audio, _buttons, _random);
	const byte last = MAX<byte>(1, unlockedChapter());
	if (!menu.load(_cursors, _font) || !menu.loadChapters(last)) {
		_error = Common::Error(Common::kReadingFailed, "Cannot load the Runaway 2 chapter menu");
		return -1;
	}
	_inMenu = true;
	_loadedGame = false;
	const int chapter = pauseMenu(menu, _screen, last);
	_scrollLeft = _scrollRight = false;
	_loadedGame = _inMenu = false;
	return chapter;
}

void RunawayEngine::applySettings(const RunawayMenu::Settings &settings, bool restoreDefaults) {
	RunawayMenuEngine::applySettings(settings, restoreDefaults);
	_antialias = settings.antialias;
}

void RunawayEngine::showPauseMenu() {
	_menuRequested = false;
	if (shouldQuit() || _done)
		return;
	if (!_menu.load(_cursors, _font)) {
		_error = Common::Error(Common::kReadingFailed, "Cannot load the Runaway 2 pause menu");
		return;
	}
	_inMenu = true;
	_loadedGame = false;
	const uint32 before = _system->getMillis();
	drawRoom();
	pauseMenu(_menu, _screen);
	const uint32 now = _system->getMillis();
	if (!_loadedGame) {
		_speechStart += now - before;
		_speechEnd += now - before;
		_animationTick += now - before;
	}
	_lastTick = now;
	_mouse = _eventMan->getMousePos();
	_scrollLeft = _scrollRight = false;
	_loadedGame = _inMenu = false;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
