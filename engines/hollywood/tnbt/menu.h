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

#ifndef HOLLYWOOD_TNBT_MENU_H
#define HOLLYWOOD_TNBT_MENU_H

#include "hollywood/runaway/graphics.h"
#include "hollywood/runaway/menu.h"
#include "hollywood/tnbt/font.h"
#include "hollywood/tnbt/room.h"
#include "hollywood/tnbt/statistics.h"

namespace Hollywood {
namespace NextBigThing {

// The bar at the top has no help from the second level on, and no hotspots in the third one.
enum Difficulty { kEasy = 1, kMedium, kHard };

// The credits are a long picture with the names, that goes up. Each row of its borders is less transparent than the last one.
void drawNames(Graphics::ManagedSurface &screen, const Graphics::ManagedSurface &names, const Common::Rect &area, int top,
	int fadeStep);

// A round button of the menus. It lights up little by little under the mouse.
class MenuButton {
public:
	bool load(ChunkArchive &archive, uint chunk, Common::Point center = Common::Point(), uint radius = 0);
	bool isEnabled() const { return _frame != kDisabled; }
	void enable(bool enabled) { _frame = enabled ? kDark : kDisabled; }
	bool isLit() const { return _frame == kLit; }
	bool contains(Common::Point point) const { return point.sqrDist(_center) < _radius * _radius; }
	void advance(bool selected);
	void draw(Graphics::ManagedSurface &screen) const { _graphic.draw(screen, Common::Point(), _frame); }

private:
	enum { kDark, kLit = 7, kDisabled };

	RoomGraphic _graphic;
	Common::Point _center;
	uint _radius = 0;
	byte _frame = kDark;
};

// What the menus tell about the player. In the original it has a name and chooses its picture: ScummVM needs no players,
// and here there is Liz.
class PlayerPanel {
public:
	bool load(ChunkArchive &archive);
	// How much of the help and of the hotspots the player has not used goes from 0 to 100.
	void draw(Graphics::ManagedSurface &screen, Common::Point place, Common::Point sign, Difficulty difficulty,
		uint help = 100, uint hotspots = 100) const;

private:
	RoomGraphic _portraitGraphic, _barGraphic, _iconGraphic, _signGraphic;
};

// The page where a new game starts.
class DifficultyMenu {
public:
	enum Control { kBack, kPlay, kEasier, kHarder, kNoControl };

	bool load();
	Difficulty difficulty() const { return _difficulty; }
	void setDifficulty(Difficulty difficulty) { _difficulty = difficulty; }
	// The panel and Dan move to the new level, one after the other. The rest of the page changes when they are there.
	bool isMoving() const { return _shown != _difficulty; }
	Control controlAt(Common::Point mouse) const;
	// The number of the text at the bottom.
	uint caption(Common::Point mouse) const;
	void advance(uint elapsed, Common::Point mouse);
	void draw(Graphics::ManagedSurface &screen, bool blinking) const;

private:
	void showDifficulty();

	Graphics::ManagedSurface _background;
	RoomGraphic _panelGraphic, _danGraphic;
	PlayerPanel _player;
	MenuButton _buttons[kNoControl];
	Difficulty _difficulty = kEasy, _shown = kEasy;
	byte _panel = 0, _dan = 0;
	uint _panelTime = 0, _danTime = 0;
};

// The menu of the game is a dashboard. The scene is in its windscreen, that goes up to show the saved games.
class BigMenu : public RunawayMenu {
public:
	BigMenu(const RunawayStrings &strings, const TextStore &texts, const Font &font, Statistics &statistics,
		Common::RandomSource &random) :
		RunawayMenu(strings), _texts(texts), _textFont(font), _statistics(statistics), _random(random) {}
	bool load(const Graphics::ManagedSurface &cursors);
	void setPlayer(Difficulty difficulty, uint help, uint hotspots);
	void draw(Graphics::ManagedSurface &screen) override;
	Command click(bool right) override;
	Command cancel() override;
	void tick(uint32 now) override;
	void browse(Command mode, const SaveStateList &saves, int newSlot) override;
	Common::U32String text(RunawayStrings::TextId id) const override;

private:
	enum { kButtonCount = 13, kColumns = 3, kMenuTexts = 93, kUsualVolume = 192 };

	void captureThumbnail(const Graphics::ManagedSurface &screen) override;
	Control controlAt(Common::Point mouse) const override;
	Common::U32String caption() const override;
	int savePageSize() const override { return kColumns; }
	Common::Rect saveRect(uint index) const override;
	// The arrows are on the dashboard, and the saved games have no number.
	Common::Rect saveArrowRect(bool) const override { return Common::Rect(); }
	void drawSaveArrow(Graphics::ManagedSurface &, bool) override {}
	void drawSaveNumber(Graphics::ManagedSurface &, const Common::Rect &, uint, bool) override {}
	int buttonAt(Common::Point mouse) const;
	Control buttonControl(uint button) const;
	bool isAvailable(Control control) const;
	bool isActive(Control control) const;
	bool openPage(Page page, uint chunk);
	int lift() const;
	Common::U32String menuText(uint index) const;
	uint volumePercent() const;
	void step();
	void setPicture(Graphics::ManagedSurface &picture, const Graphics::Surface &source) const;
	void drawSavedGames(Graphics::ManagedSurface &screen) const;
	void drawWindscreen(Graphics::ManagedSurface &screen);
	int drawText(Graphics::ManagedSurface &screen, const Common::Array<Common::U32String> &texts, int y, int width,
		bool middle) const;

	const TextStore &_texts;
	const Font &_textFont;
	Statistics &_statistics;
	Common::RandomSource &_random;
	Statistics::Page _statistic;
	Graphics::ManagedSurface _pointers, _picture, _board, _roll;
	Common::Array<byte> _mask;
	RoomMap _areas;
	RoomGraphic _frameGraphic, _shadeGraphic, _needleGraphic, _subtitlesGraphic, _noGraphic, _yesGraphic;
	MenuButton _buttons[kButtonCount], _mutedButton;
	PlayerPanel _player;
	Difficulty _difficulty = kEasy;
	uint _help = 100, _hotspots = 100, _phrase = 0;
	// The saved game in the windscreen.
	int _pictured = -1;
	int _rollTop = 0;
	byte _lift = 0, _needle = 0, _subtitlesFrame = 0;
};

} // End of namespace NextBigThing
} // End of namespace Hollywood

#endif
