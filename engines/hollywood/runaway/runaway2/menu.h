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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY2_MENU_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY2_MENU_H

#include "hollywood/runaway/runaway1/menu.h"
#include "hollywood/runaway/runaway2/audio.h"
#include "hollywood/runaway/runaway2/graphics.h"

namespace Hollywood {
namespace Runaway2 {

const byte kEpilogue = 7;

class MenuButtons {
public:
	bool load(Common::File &file);
	static int at(Common::Point mouse);
	void draw(Graphics::ManagedSurface &screen, Common::Point mouse, uint32 now, bool visible, bool showInventory = true);

private:
	Graphics::ManagedSurface _images[2];
	byte _buttonFrame[2] = {};
	int8 _buttonDirection[2] = {1, 1};
	uint32 _buttonTick = 0;
};

class TurtleMenu : public RunawayMenu {
public:
	TurtleMenu(Audio::Mixer *mixer, const RunawayStrings &strings, RunawayAudio &audio, MenuButtons &buttons, Common::RandomSource &random) :
		RunawayMenu(mixer, strings), _gameAudio(audio), _buttons(buttons), _random(random) {}
	bool load(const Graphics::ManagedSurface &cursors, const RunawayFont &captionFont);
	void draw(Graphics::ManagedSurface &screen) override;
	Command update(Common::Point mouse) override;
	Command click(bool right) override;
	void release() override;
	void tick(uint32 now) override;
	Common::U32String text(RunawayStrings::TextId id) const override;

protected:
	RunawayAudio &_gameAudio;
	MenuButtons &_buttons;

private:
	struct Button { Control control; int x, y, width; uint bank; const char *label; };
	static const Button _controls[14];
	Control controlAt(Common::Point mouse) const override;
	Control buttonControl(Control control) const;
	Common::U32String caption() const override;
	void captureThumbnail(const Graphics::ManagedSurface &screen) override;
	Common::Rect saveRect(uint index) const override;
	Common::Rect saveArrowRect(bool previous) const override;
	void drawSaveArrow(Graphics::ManagedSurface &screen, bool previous) override;
	uint saveColumns() const override;
	void drawSaveFrame(Graphics::ManagedSurface &screen, const Common::Rect &rect, bool selected) override;
	void drawSaveNumber(Graphics::ManagedSurface &screen, const Common::Rect &rect, uint number, bool selected) override;
	void drawSprite(Graphics::ManagedSurface &screen, uint bank, uint frame = 0, int x = 0, int y = 0) const;
	Common::RandomSource &_random;
	SoundChannel _previewEffect;
	uint _previewSample = 0;
	RoomGraphic _sprites[18];
	Graphics::ManagedSurface _tint, _slider;
	byte _frames[ARRAYSIZE(_controls)] = {};
};

} // End of namespace Runaway2
} // End of namespace Hollywood

#endif
