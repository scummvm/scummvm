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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY3_MENU_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY3_MENU_H

#include "hollywood/runaway/runaway1/menu.h"
#include "hollywood/runaway/runaway2/audio.h"
#include "hollywood/runaway/runaway2/graphics.h"

namespace Hollywood {
namespace Runaway3 {

bool loadInterfaceMask(Common::File &file, uint chunk, uint map, Common::Array<byte> &buttons);
bool loadInterfaceBitmap(Common::File &file, uint chunk, int width, int height, Graphics::ManagedSurface &sheet);

class FateStrings : public RunawayStrings {
public:
	FateStrings() : RunawayStrings(Common::ES_ESP) {}
	bool loadCaptions(uint group);
	Common::U32String caption(uint type, uint room, uint object, uint verb = 0) const;
	Common::U32String label(uint id) const { return caption(7, 0, id); }

private:
	struct Caption {
		uint room, object, verb, type;
		Common::U32String text;
	};
	Common::Array<Caption> _captions;
};

class FateMenu : public RunawayMenu {
public:
	FateMenu(Audio::Mixer *mixer, const FateStrings &strings, Runaway2::RunawayAudio &audio) :
		RunawayMenu(mixer, strings), _labels(strings), _gameAudio(audio) {}
	bool load(const Graphics::ManagedSurface &cursors, const RunawayFont &font);
	bool isOpen() const { return _cursorPushed; }
	void stopPreview() { _preview.stop(); }
	void draw(Graphics::ManagedSurface &screen) override;
	Command click(bool right) override;
	Command update(Common::Point mouse) override;
	void tick(uint32 now) override;
	Common::U32String text(RunawayStrings::TextId id) const override;

private:
	void captureThumbnail(const Graphics::ManagedSurface &screen) override;
	Control controlAt(Common::Point mouse) const override;
	Common::U32String caption() const override;
	int savePageSize() const override { return 9; }
	Common::Rect saveRect(uint index) const override;
	Common::Rect saveArrowRect(bool previous) const override;
	void drawSaveArrow(Graphics::ManagedSurface &screen, bool previous) override;
	void drawSaveNumber(Graphics::ManagedSurface &screen, const Common::Rect &rect, uint number, bool selected) override;
	void drawPanel(Graphics::ManagedSurface &screen);
	bool startCredits();

	const FateStrings &_labels;
	Runaway2::RunawayAudio &_gameAudio;
	SoundChannel _preview;
	Runaway2::RoomGraphic _sprites[16];
	Graphics::ManagedSurface _roll;
	Common::Array<byte> _buttons;
	uint32 _creditsStart = 0;
	int _panelFrame = 0;
	bool _volume = false, _playing = false;
};

} // End of namespace Runaway3
} // End of namespace Hollywood

#endif
