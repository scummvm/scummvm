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

#include "hollywood/runaway/menu.h"
#include "hollywood/runaway/runaway1/audio.h"
#include "hollywood/runaway/runaway1/detection.h"
#include "hollywood/runaway/runaway1/graphics.h"
#include "hollywood/runaway/runaway1/presentation.h"

namespace Hollywood {

class RoadMenu final : public RunawayMenu {
public:
	RoadMenu(Audio::Mixer *mixer, const RunawayStrings &strings) : RunawayMenu(strings), _audio(mixer) {}
	bool load(RunawayGameType game, bool multilingual, bool restoredContent);
	Common::Language nextLanguage(bool forward) const override;
	void refreshLanguage() override;
	void close() override;
	void release() override;
	Command cancel() override;
	void tick(uint32 now) override;
	void draw(Graphics::ManagedSurface &screen) override;
	Common::U32String text(RunawayStrings::TextId id) const override { return _strings.menuText(id, _fullGame); }

private:
	Command activate(Control control) override;
	Control controlAt(Common::Point mouse) const override;
	Common::U32String caption() const override;
	bool languageSelectorActive() const override;
	bool canDelete() const override { return !_museum; }
	Common::Rect saveRect(uint index) const override;
	Common::Rect saveArrowRect(bool previous) const override;
	void drawSaveArrow(Graphics::ManagedSurface &screen, bool previous) override;
	void drawSaveNumber(Graphics::ManagedSurface &screen, const Common::Rect &rect, uint number, bool selected) override;
	int chapterAt(Common::Point mouse) const override;
	void drawChapters(Graphics::ManagedSurface &screen) override;
	Common::Rect chapterRect(uint chapter) const;
	void drawSaves(Graphics::ManagedSurface &screen);
	Common::Rect toggleRect(RunawayStrings::TextId id, int y, bool on) const;
	RunawayStrings::TextId toggleLabel(RunawayStrings::TextId id, bool on) const;
	Common::Rect labelRect(RunawayStrings::TextId id, int center, int y) const;
	void drawLabel(Graphics::ManagedSurface &screen, RunawayStrings::TextId id, int center, int y,
		bool enabled, Control control = kNoControl);
	void drawToggle(Graphics::ManagedSurface &screen, RunawayStrings::TextId id, int y,
		bool selected, Control on, Control off, bool enabled = true);

	RunawayAudio _audio;
	bool _museum = false, _fullGame = false, _multilingual = false, _restoredContent = false;
	byte _optionsFrame = 0, _inventoryFrame = 0;
	RunawayFont _font;
	Graphics::ManagedSurface _returnButton, _inventoryButton, _inventoryReturnButton, _logo;
	Graphics::ManagedSurface _chapters[7][2], _optionsButton;
	RunawayAnimation _volumeDial;
	RunawayCredits _credits;
};

} // End of namespace Hollywood

#endif
