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

#include "common/config-manager.h"
#include "common/events.h"
#include "common/translation.h"
#include "graphics/cursorman.h"
#include "hollywood/tnbt/engine.h"

namespace Hollywood {
namespace NextBigThing {

static const char *const kMenuArchive = "RESOURCE.IFZ";
// The flag of the texts, in chunk 88.
static const uint kFlagChunk = 88, kEnglishFlag = 6;
static const int kStepTime = 40;

static int stepTo(int frame, int target, int step = 1) {
	return frame < target ? MIN(frame + step, target) : MAX(frame - step, target);
}

static bool loadGraphic(ChunkArchive &archive, uint chunk, RoomGraphic &graphic) {
	return graphic.load(archive, chunk, RoomGraphic::kWideAnimation);
}

static bool loadBackground(ChunkArchive &archive, uint chunk, Graphics::ManagedSurface &background) {
	RoomGraphic flag;
	if (!NextBigThingEngine::loadPicture(archive, chunk, background) || !loadGraphic(archive, kFlagChunk, flag))
		return false;
	flag.draw(background, Common::Point(), kEnglishFlag);
	return true;
}

bool MenuButton::load(ChunkArchive &archive, uint chunk, Common::Point center, uint radius) {
	_center = center;
	_radius = radius;
	return loadGraphic(archive, chunk, _graphic);
}

void MenuButton::advance(bool selected) {
	if (isEnabled())
		_frame = selected ? MIN<uint>(_frame + 1, kLit) : (uint)kDark;
}

bool PlayerPanel::load(ChunkArchive &archive) {
	const uint kPortraitChunk = 72, kIconChunk = 82, kBarChunk = 83, kSignChunk = 85;
	return loadGraphic(archive, kPortraitChunk, _portraitGraphic) && loadGraphic(archive, kIconChunk, _iconGraphic) &&
		loadGraphic(archive, kBarChunk, _barGraphic) && loadGraphic(archive, kSignChunk, _signGraphic);
}

void PlayerPanel::draw(Graphics::ManagedSurface &screen, Common::Point place, Common::Point sign, Difficulty difficulty,
		uint help, uint hotspots) const {
	const uint kLizPortrait = 11;
	const Common::Point below(place.x, place.y + 48);
	_portraitGraphic.draw(screen, place + Common::Point(8, -8), kLizPortrait);
	_signGraphic.draw(screen, sign, difficulty - kEasy);
	// Each bar has a picture for when it can be used, and one for when it cannot.
	_barGraphic.draw(screen, place, help);
	_iconGraphic.draw(screen, place, difficulty < kMedium ? 1 : 0);
	_barGraphic.draw(screen, below, hotspots);
	_iconGraphic.draw(screen, below, difficulty < kHard ? 3 : 2);
}

// The panel and Dan at rest, for each level.
static const byte panelFrames[] = {0, 8, 16}, danFrames[] = {0, 7, 16};

bool DifficultyMenu::load() {
	static const struct {
		byte chunk;
		int16 x, y;
		uint radius;
	} buttons[] = {{26, 146, 977, 75}, {81, 1777, 977, 75}, {79, 683, 800, 82}, {80, 1237, 800, 82}};
	const uint kBackgroundChunk = 77, kPanelChunk = 78, kDanChunk = 94;
	ChunkArchive archive;
	if (!NextBigThingEngine::openArchive(archive, kMenuArchive) || !loadBackground(archive, kBackgroundChunk, _background) ||
			!_player.load(archive) || !loadGraphic(archive, kPanelChunk, _panelGraphic) ||
			!loadGraphic(archive, kDanChunk, _danGraphic))
		return false;
	for (uint i = 0; i < kNoControl; ++i) {
		if (!_buttons[i].load(archive, buttons[i].chunk, Common::Point(buttons[i].x, buttons[i].y), buttons[i].radius))
			return false;
	}
	showDifficulty();
	return true;
}

void DifficultyMenu::showDifficulty() {
	_shown = _difficulty;
	_buttons[kEasier].enable(_shown != kEasy);
	_buttons[kHarder].enable(_shown != kHard);
}

DifficultyMenu::Control DifficultyMenu::controlAt(Common::Point mouse) const {
	for (uint i = 0; i < kNoControl && !isMoving(); ++i) {
		if (_buttons[i].isEnabled() && _buttons[i].contains(mouse))
			return (Control)i;
	}
	return kNoControl;
}

uint DifficultyMenu::caption(Common::Point mouse) const {
	const uint kBackText = 14, kPlayText = 15, kLevelTexts = 16;
	switch (controlAt(mouse)) {
	case kBack:
		return kBackText;
	case kPlay:
		return kPlayText;
	default:
		return kLevelTexts + _shown - kEasy;
	}
}

void DifficultyMenu::advance(uint elapsed, Common::Point mouse) {
	const uint kDanTime = 80;
	const byte panel = panelFrames[_difficulty - kEasy], dan = danFrames[_difficulty - kEasy];
	for (_panelTime += elapsed; _panelTime >= kStepTime; _panelTime -= kStepTime) {
		_panel = stepTo(_panel, panel);
		for (MenuButton &button : _buttons) {
			if (!isMoving())
				button.advance(button.contains(mouse));
		}
	}
	for (_danTime += elapsed; _danTime >= kDanTime; _danTime -= kDanTime) {
		if (_panel == panel)
			_dan = stepTo(_dan, dan);
	}
	if (isMoving() && _panel == panel && _dan == dan)
		showDifficulty();
}

void DifficultyMenu::draw(Graphics::ManagedSurface &screen, bool blinking) const {
	screen.copyFrom(_background);
	_player.draw(screen, Common::Point(746, 266), Common::Point(1001, 338), _shown);
	_panelGraphic.draw(screen, Common::Point(), _panel);
	_danGraphic.draw(screen, Common::Point(), _dan + (blinking && !isMoving()));
	for (const MenuButton &button : _buttons)
		button.draw(screen);
}

bool NextBigThingEngine::chooseDifficulty() {
	const uint kMenuTexts = 92;
	const Common::Rect line(460, 977, 1460, 1013);
	DifficultyMenu menu;
	if (!menu.load()) {
		fail("Cannot load the menu");
		return false;
	}

	_busy = _choosing = true;
	bool chosen = false;
	// A saved game can be loaded from here too.
	while (running() && !chosen && !_room.id) {
		DifficultyMenu::Control control = DifficultyMenu::kNoControl;
		RunawayAction action;
		while (pollGameInput(action)) {
			if (action == kLeftClick || action == kSkip)
				control = menu.controlAt(_mouse);
			else if (action == kPauseMenu)
				openMainMenuDialog();
		}
		Common::Event launcher;
		switch (control) {
		case DifficultyMenu::kBack:
			launcher.type = Common::EVENT_RETURN_TO_LAUNCHER;
			_eventMan->pushEvent(launcher);
			break;
		case DifficultyMenu::kPlay:
			chosen = true;
			break;
		case DifficultyMenu::kEasier:
			menu.setDifficulty((Difficulty)(menu.difficulty() - 1));
			break;
		case DifficultyMenu::kHarder:
			menu.setDifficulty((Difficulty)(menu.difficulty() + 1));
			break;
		default:
			break;
		}
		menu.draw(_closeup, isBlinking());
		_font.drawString(&_closeup, _texts.get(0, kMenuTexts, menu.caption(_mouse)), line.left, line.top, line.width(),
			_screen.format.RGBToColor(255, 255, 255), Graphics::kTextAlignCenter);
		_pointing = !menu.isMoving();
		const uint32 last = _time;
		tick();
		menu.advance(_time - last, _mouse);
	}
	_closeup.free();
	_busy = _choosing = _pointing = false;
	if (chosen)
		_state.difficulty = menu.difficulty();
	return chosen;
}

// The buttons of the dashboard, by their number in the map of its areas. Each one has a text.
static const struct {
	byte chunk, text;
} dashboard[] = {
	{25, 1}, {26, 2}, {27, 3}, {28, 4}, {30, 5}, {31, 6}, {32, 7}, {33, 8}, {34, 9}, {35, 0}, {36, 0}, {37, 12}, {84, 19}
};
enum { kExitText = 1, kReturnText, kSoundText = 5, kSaveText = 7, kLoadText, kDeleteText, kYesText = 14, kNoText, kNameText,
	kNoSpaceText, kNoSlotsText };
enum { kLiftSteps = 8, kSubtitlesOffFrame = 7 };

static Common::Rect windscreen() {
	return Common::Rect(598, 297, 1322, 705);
}

static Common::Rect rollArea() {
	return Common::Rect(627, 300, 1293, 702);
}

void drawNames(Graphics::ManagedSurface &screen, const Graphics::ManagedSurface &names, const Common::Rect &area, int top,
		int fadeStep) {
	Graphics::ManagedSurface part(area.width(), area.height(), names.format);
	part.simpleBlitFrom(names, Common::Rect(0, top, area.width(), top + area.height()), Common::Point());
	for (int y = 0; y < part.h; ++y) {
		const int visible = MIN(MIN(y, part.h - 1 - y) * fadeStep, 255);
		uint32 *pixel = (uint32 *)part.getBasePtr(0, y);
		for (int x = 0; x < part.w && visible < 255; ++x, ++pixel) {
			byte a, r, g, b;
			part.format.colorToARGB(*pixel, a, r, g, b);
			*pixel = part.format.ARGBToColor(a * visible / 255, r, g, b);
		}
	}
	screen.transBlitFrom(part, Common::Point(area.left, area.top));
}

static Graphics::Surface *scalePicture(const Graphics::Surface &source, int width, int height) {
	// The picture of a saved game has the shape of an old screen, with black bars.
	const int inside = MIN(source.w * 9 / 16, (int)source.h), top = (source.h - inside) / 2;
	return source.getSubArea(Common::Rect(0, top, source.w, top + inside)).scale(width, height, true);
}

static bool isInRoundBox(const Common::Rect &box, int x, int y) {
	const int kRadius = 10;
	const int dx = MAX(MAX(box.left + kRadius - x, x - (box.right - 1 - kRadius)), 0);
	const int dy = MAX(MAX(box.top + kRadius - y, y - (box.bottom - 1 - kRadius)), 0);
	return dx * dx + dy * dy <= kRadius * kRadius;
}

static void drawBorder(Graphics::ManagedSurface &screen, const Common::Rect &rect) {
	Common::Rect outside = rect, inside = rect;
	outside.grow(1);
	inside.grow(-2);
	for (int y = outside.top; y < outside.bottom; ++y) {
		for (int x = outside.left; x < outside.right; ++x) {
			if (isInRoundBox(outside, x, y) && !isInRoundBox(inside, x, y))
				screen.setPixel(x, y, screen.format.RGBToColor(255, 255, 255));
		}
	}
}

bool BigMenu::load(const Graphics::ManagedSurface &cursors) {
	const uint kBackgroundChunk = 20, kAreasChunk = 21, kFrameChunk = 23, kNeedleChunk = 24, kMutedChunk = 29,
		kSubtitlesChunk = 38, kMaskChunk = 39, kYesChunk = 40, kNoChunk = 41, kShadeChunk = 55, kMaskHeader = 18;
	const int kPointerSize = 96, kPointerCount = 8;
	if (!_cursor.empty())
		return true;
	ChunkArchive archive;
	if (!NextBigThingEngine::openArchive(archive, kMenuArchive) || !loadBackground(archive, kBackgroundChunk, _background) ||
			!_areas.load(archive, kAreasChunk, _background.w, _background.h) || !_player.load(archive) ||
			!archive.readChunkRange(kMaskChunk, kMaskHeader, windscreen().width() * windscreen().height(), _mask) ||
			!loadGraphic(archive, kFrameChunk, _frameGraphic) || !loadGraphic(archive, kNeedleChunk, _needleGraphic) ||
			!loadGraphic(archive, kSubtitlesChunk, _subtitlesGraphic) || !loadGraphic(archive, kShadeChunk, _shadeGraphic) ||
			!loadGraphic(archive, kYesChunk, _yesGraphic) || !loadGraphic(archive, kNoChunk, _noGraphic) ||
			!_mutedButton.load(archive, kMutedChunk))
		return false;
	for (uint i = 0; i < kButtonCount; ++i) {
		if (!_buttons[i].load(archive, dashboard[i].chunk))
			return false;
	}
	_pointers.copyFrom(cursors.getSubArea(Common::Rect(kPointerSize * kPointerCount, kPointerSize)));
	_cursor.copyFrom(_pointers.getSubArea(Common::Rect(kPointerSize, kPointerSize)));
	return true;
}

void BigMenu::setPlayer(Difficulty difficulty, uint help, uint hotspots) {
	_difficulty = difficulty;
	_help = help;
	_hotspots = hotspots;
}

void BigMenu::setPicture(Graphics::ManagedSurface &picture, const Graphics::Surface &source) const {
	// The corners of the windscreen are round. The mask starts from the bottom.
	Graphics::Surface *scaled = scalePicture(source, windscreen().width(), windscreen().height());
	picture.convertFrom(*scaled, _background.format);
	scaled->free();
	delete scaled;
	const byte *alpha = _mask.data();
	for (int y = picture.h - 1; y >= 0; --y) {
		uint32 *pixel = (uint32 *)picture.getBasePtr(0, y);
		for (int x = 0; x < picture.w; ++x, ++pixel, ++alpha) {
			byte r, g, b;
			picture.format.colorToRGB(*pixel, r, g, b);
			*pixel = picture.format.ARGBToColor(*alpha, r, g, b);
		}
	}
}

void BigMenu::captureThumbnail(const Graphics::ManagedSurface &screen) {
	setPicture(_thumbnail, screen.rawSurface());
	_pictured = -1;
	_lift = 0;
	_needle = volumePercent();
	_subtitlesFrame = _settings.subtitles ? 0 : kSubtitlesOffFrame;
	for (MenuButton &button : _buttons)
		button.enable(true);
}

static bool isMuted() {
	return ConfMan.hasKey("mute") && ConfMan.getBool("mute");
}

uint BigMenu::volumePercent() const {
	return isMuted() ? 0 : (_settings.volume * 100 + 128) / 256;
}

Common::U32String BigMenu::menuText(uint index) const {
	return _texts.get(0, kMenuTexts, index);
}

Common::U32String BigMenu::text(RunawayStrings::TextId id) const {
	switch (id) {
	case RunawayStrings::kQuitKey: return menuText(kExitText);
	case RunawayStrings::kPlay: return menuText(kReturnText);
	case RunawayStrings::kSave: return menuText(kSaveText);
	case RunawayStrings::kLoad: return menuText(kLoadText);
	case RunawayStrings::kDeleteKey: return menuText(kDeleteText);
	case RunawayStrings::kYes: return menuText(kYesText);
	case RunawayStrings::kNo: return menuText(kNoText);
	case RunawayStrings::kSaveFailed: return menuText(kNoSpaceText);
	case RunawayStrings::kNoFreeSlots: return menuText(kNoSlotsText);
	case RunawayStrings::kLoadFailed: return _("Could not load the saved game.");
	case RunawayStrings::kDeleteFailed: return _("Could not delete the saved game.");
	default: return Common::U32String();
	}
}

int BigMenu::buttonAt(Common::Point mouse) const {
	const byte area = _areas.at(RoomMap::kHotspot, mouse);
	return area && area <= kButtonCount && isAvailable(buttonControl(area - 1)) ? area - 1 : -1;
}

RunawayMenu::Control BigMenu::buttonControl(uint button) const {
	static const Control controls[] = {kExit, kPlay, kQuieter, kLouder, kMute, kShowCredits, kSave, kLoad, kDelete, kNext,
		kPrevious, kSubtitlesOff, kShowStatistics};
	return controls[button] == kSubtitlesOff && !_settings.subtitles ? kSubtitlesOn : controls[button];
}

bool BigMenu::isActive(Control control) const {
	const bool browsing = _page == kSaves || _page == kName;
	switch (control) {
	case kSave: return browsing && _browseMode == kBrowseSave;
	case kLoad: return browsing && _browseMode == kBrowseLoad;
	case kDelete: return browsing && _browseMode == kBrowseDelete;
	case kShowCredits: return _page == kCredits;
	default: return _dragging == control;
	}
}

bool BigMenu::isAvailable(Control control) const {
	if (_confirmation != kNoConfirmation || _page == kName)
		return isActive(control);
	switch (control) {
	case kSave: return _canSave;
	case kLoad: return _canLoad;
	case kPrevious: return _page == kSaves && _firstSave > 0;
	case kNext: return _page == kSaves && _firstSave < lastSavePage();
	default: return true;
	}
}

RunawayMenu::Control BigMenu::controlAt(Common::Point mouse) const {
	if (_confirmation != kNoConfirmation) {
		mouse.y += lift();
		if (Common::Rect(968, 415, 1141, 587).contains(mouse))
			return kYes;
		return Common::Rect(779, 415, 952, 587).contains(mouse) ? kNo : kNoControl;
	}
	if (_page == kName)
		return kAcceptName;
	const int button = buttonAt(mouse);
	return button < 0 ? kNoControl : buttonControl(button);
}

Common::U32String BigMenu::caption() const {
	if (!_notice.empty())
		return _notice;
	const Control control = controlAt(_mouse);
	if (_confirmation != kNoConfirmation) {
		// There are many reasons to go, and some not to.
		const bool leaving = _confirmation == kConfirmExit;
		if (control == kYes)
			return menuText(leaving ? 50 + _phrase % 15 : (uint)kYesText);
		if (control == kNo)
			return menuText(leaving ? 30 + _phrase % 11 : (uint)kNoText);
		return menuText(leaving ? kExitText : kDeleteText);
	}
	if (control == kMute && !volumePercent())
		return _texts.read(_texts.find(TextStore::textId(0, kMenuTexts, kSoundText) + 1));
	const int button = buttonAt(_mouse);
	if (button >= 0 && dashboard[button].text)
		return menuText(dashboard[button].text);
	if (_page == kSaves && _focusedSave >= 0 && _focusedSave < (int)_saves.size())
		return Common::U32String(_saves[_focusedSave].getDescription(), Common::kUtf8);
	return Common::U32String();
}

bool BigMenu::openPage(Page page, uint chunk) {
	const uint kRollChunk = 56;
	ChunkArchive archive;
	Graphics::ManagedSurface picture;
	if (!NextBigThingEngine::openArchive(archive, kMenuArchive) || !NextBigThingEngine::loadPicture(archive, chunk, picture) ||
			(page == kCredits && !NextBigThingEngine::loadPicture(archive, kRollChunk, _roll)))
		return false;
	_board.copyFrom(picture.getSubArea(windscreen()));
	_page = page;
	return true;
}

RunawayMenu::Command BigMenu::click(bool right) {
	const uint kTeamChunk = 86, kBoardChunk = 87;
	const Control control = right ? kNoControl : controlAt(_mouse);
	switch (control) {
	case kShowCredits:
		if (_page != kCredits && openPage(kCredits, kTeamChunk))
			_rollTop = 0;
		return kNone;
	case kShowStatistics:
		if (_page == kStatistics || openPage(kStatistics, kBoardChunk))
			_statistic = _statistics.next(_texts, _random);
		return kNone;
	case kNoControl:
		if (!right && (_page == kCredits || _page == kStatistics))
			return kNone;
		break;
	case kYes:
	case kNo:
	case kAcceptName:
	case kPrevious:
	case kNext:
		break;
	default:
		// All the others close what is open.
		_page = kOptions;
		break;
	}
	switch (control) {
	case kPlay:
		return kResume;
	case kQuieter:
	case kLouder:
		_dragging = control;
		return kNone;
	case kMute:
		// The music, the voices and the noises have a volume each, and it stays as it is.
		if (isMuted() || _settings.volume) {
			g_engine->flipMute();
			return kNone;
		}
		_settings.volume = kUsualVolume;
		return kSettingsChanged;
	case kExit:
		_phrase = _random.getRandomNumber(164);
		break;
	default:
		break;
	}
	return RunawayMenu::click(right);
}

RunawayMenu::Command BigMenu::cancel() {
	// There is no list behind the name of a new game.
	if (_page != kName)
		return RunawayMenu::cancel();
	_page = kOptions;
	return kNone;
}

void BigMenu::browse(Command mode, const SaveStateList &saves, int newSlot) {
	RunawayMenu::browse(mode, saves, newSlot);
	_firstSave = lastSavePage();
	if (mode == kBrowseSave && newSlot >= 0) {
		// A new game always has a place of its own, and its name starts with a number.
		selectSave(_saves.size() - 1);
		_name = Common::U32String::format("%u ", _saves.size());
		_name += 0xb7;
		_name += ' ';
	}
}

void BigMenu::tick(uint32 now) {
	for (uint steps = MIN<uint>(now / kStepTime - _now / kStepTime, kLiftSteps); steps; --steps)
		step();
	_now = now;
}

void BigMenu::step() {
	const int kRollStep = 3, kNeedleStep = 4;
	const int hovered = _confirmation == kNoConfirmation ? buttonAt(_mouse) : -1;
	for (int i = 0; i < kButtonCount; ++i) {
		const Control control = buttonControl(i);
		if (_buttons[i].isEnabled() != isAvailable(control))
			_buttons[i].enable(isAvailable(control));
		_buttons[i].advance(i == hovered || isActive(control));
		// The volume changes while its button is held.
		if (_dragging == control && _buttons[i].isLit() && (control == kQuieter || control == kLouder)) {
			const int percent = CLIP<int>(volumePercent() + (control == kLouder ? 1 : -1), 0, 100);
			if (isMuted()) {
				if (!percent)
					continue;
				g_engine->flipMute();
			}
			_settings.volume = percent * 256 / 100;
		}
	}
	_mutedButton.advance(hovered >= 0 && buttonControl(hovered) == kMute);
	_needle = stepTo(_needle, volumePercent(), kNeedleStep);
	_subtitlesFrame = stepTo(_subtitlesFrame, _settings.subtitles ? 0 : kSubtitlesOffFrame);
	_lift = stepTo(_lift, _page == kSaves || _page == kName ? kLiftSteps : 0);
	_rollTop += kRollStep;
	if (_rollTop + rollArea().height() > _roll.h)
		_rollTop = 0;
	if (_page != kCredits)
		_roll.free();
}

int BigMenu::lift() const {
	const int kLiftHeight = 29;
	return _lift * kLiftHeight;
}

Common::Rect BigMenu::saveRect(uint index) const {
	// The row in the middle is the one to choose from.
	const int x = 629 + index % kColumns * 224, y = 535 + index / kColumns * 131;
	return Common::Rect(x, y, x + 214, y + 121);
}

void BigMenu::drawSavedGames(Graphics::ManagedSurface &screen) const {
	// The rows above and below the middle one are half hidden, and in the shade.
	const int kBottom = 719, kRowHeight = 131;
	for (int i = -kColumns; i < 2 * kColumns; ++i) {
		const int index = _firstSave + i;
		if (index < 0 || index >= (int)_saves.size())
			continue;
		Common::Rect rect = saveRect(i + kColumns);
		rect.translate(0, -kRowHeight);
		const bool fresh = _saves[index].getSaveSlot() == _newSlot;
		const Graphics::Surface *source = fresh ? &_thumbnail.rawSurface() : _saves[index].getThumbnail();
		if (!source)
			continue;
		Graphics::Surface *picture = scalePicture(*source, rect.width(), rect.height());
		rect.bottom = MIN<int>(rect.bottom, kBottom);
		screen.blitFrom(*picture, Common::Rect(rect.width(), rect.height()), Common::Point(rect.left, rect.top));
		picture->free();
		delete picture;
		if (_page == kSaves && index == _focusedSave)
			drawBorder(screen, rect);
	}
}

void BigMenu::drawWindscreen(Graphics::ManagedSurface &screen) {
	const int kFadeStep = 11;
	const Common::Point up(0, -lift());
	Common::Rect rect = windscreen();
	rect.translate(up.x, up.y);
	if (_confirmation != kNoConfirmation) {
		const Control control = controlAt(_mouse);
		screen.fillRect(rect, screen.format.RGBToColor(0, 0, 0));
		_noGraphic.draw(screen, up, control == kNo);
		_yesGraphic.draw(screen, up, control == kYes);
	} else if (_page == kCredits || _page == kStatistics) {
		screen.transBlitFrom(_board, Common::Point(rect.left, rect.top));
		if (_page == kCredits)
			drawNames(screen, _roll, rollArea(), _rollTop, kFadeStep);
	} else {
		// The scene, or the one of the saved game under the mouse.
		const bool chosen = _page == kSaves && _focusedSave >= 0 && _focusedSave < (int)_saves.size();
		const Graphics::Surface *picture = chosen ? _saves[_focusedSave].getThumbnail() : nullptr;
		if (picture && _pictured != _saves[_focusedSave].getSaveSlot()) {
			setPicture(_picture, *picture);
			_pictured = _saves[_focusedSave].getSaveSlot();
		}
		screen.transBlitFrom(picture ? _picture : _thumbnail, Common::Point(rect.left, rect.top));
	}
	_frameGraphic.draw(screen, up);
}

int BigMenu::drawText(Graphics::ManagedSurface &screen, const Common::Array<Common::U32String> &texts, int y, int width,
		bool middle) const {
	// Each text can take some lines, that are a little nearer to each other.
	const int kLineHeight = 32, kCenter = 960;
	const int height = _textFont.getFontHeight();
	Common::Array<Common::Array<Common::U32String> > rows(texts.size());
	int total = 0;
	for (uint i = 0; i < texts.size(); ++i) {
		_textFont.wordWrapText(texts[i], width, rows[i]);
		total += (rows[i].size() - 1) * kLineHeight + height;
	}
	if (middle)
		y -= total / 2;
	for (const Common::Array<Common::U32String> &lines : rows) {
		for (const Common::U32String &line : lines) {
			_textFont.drawString(&screen, line, kCenter - width / 2, y, width, screen.format.RGBToColor(255, 255, 255),
				Graphics::kTextAlignCenter);
			y += kLineHeight;
		}
		y += height - kLineHeight;
	}
	return y;
}

void BigMenu::draw(Graphics::ManagedSurface &screen) {
	const uint32 kPointerTime = 80, kCursorTime = 1000;
	const int kPointers = _pointers.w / _pointers.h;
	screen.copyFrom(_background);
	_player.draw(screen, Common::Point(1414, 303), Common::Point(1669, 390), _difficulty, _help, _hotspots);
	if (_lift)
		drawSavedGames(screen);
	_shadeGraphic.draw(screen, Common::Point());
	for (uint i = 0; i < kButtonCount; ++i)
		(buttonControl(i) == kMute && !volumePercent() ? _mutedButton : _buttons[i]).draw(screen);
	_needleGraphic.draw(screen, Common::Point(), _needle);
	_subtitlesGraphic.draw(screen, Common::Point(), _subtitlesFrame);
	drawWindscreen(screen);

	if (_page == kStatistics) {
		const int kTitle = 421, kBottom = 701, kWidth = 705;
		int bottom = kTitle;
		if (!_statistic.title.empty())
			bottom = drawText(screen, Common::Array<Common::U32String>(1, _statistic.title), kTitle, kWidth, false);
		drawText(screen, _statistic.lines, (bottom + kBottom) / 2, kWidth, true);
	}
	Common::Array<Common::U32String> line;
	if (_page == kName) {
		line.push_back(menuText(kNameText));
		line.push_back(_name + Common::U32String(_now / kCursorTime % 2 ? "_" : " "));
	} else {
		line.push_back(caption());
	}
	drawText(screen, line, 995, 1000, true);

	// The cursor moves here too.
	const int frame = _now / kPointerTime % (2 * kPointers - 2);
	const int tile = frame < kPointers ? frame : 2 * kPointers - 2 - frame;
	Common::Rect rect(_cursor.w, _cursor.h);
	rect.translate(tile * _cursor.w, 0);
	CursorMan.replaceCursor(_pointers.getSubArea(rect), _cursor.w / 2, _cursor.h / 2, 0);
}

void NextBigThingEngine::showMenu() {
	const uint kHintCount = 145, kRoomCount = 43;
	if (!_menu.load(_cursors)) {
		fail("Cannot load the menu");
		return;
	}
	drawRoom();
	const uint hints = MIN<uint>(_state.hints, kHintCount), rooms = MIN<uint>(_state.helpedRooms.size(), kRoomCount);
	_menu.setPlayer(_state.difficulty, (kHintCount - hints) * 100 / kHintCount, (kRoomCount - rooms) * 100 / kRoomCount);
	_loadedGame = false;
	pauseMenu(_menu, _screen);
	_loadedGame = false;
	_mouse = _eventMan->getMousePos();
	_time = gameTime();
	_cursor = -1;
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
