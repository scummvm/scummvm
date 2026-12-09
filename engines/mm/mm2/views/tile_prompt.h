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

#ifndef MM_MM2_VIEWS_TILE_PROMPT_H
#define MM_MM2_VIEWS_TILE_PROMPT_H

#include "mm/mm2/gfx/animation.h"
#include "mm/mm2/maps/event_script.h"
#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {
namespace Views {

class TilePrompt : public CommandDialog {
	Maps::TileEventState _tile;
	Maps::CharacterScriptState _character = {};
	uint16 _partySlots[8] = {};
	Gfx::AnimationPlayback _animation;
	uint32 _nextPollMillis = 0;
	uint32 _delayStartTime = 0;
	uint32 _delayStartTick = 0;
	uint _pollsLeft = 0;
	uint _textLength = 0;
	bool _stepping = false;

	void startInput();
	uint32 delayClock() const;
	bool advanceDelay(uint32 elapsedTicks);
	void queueInput(const Common::Event &event) override;
	bool readAnswer(uint16 &key);
	bool advance();

public:
	TilePrompt() : CommandDialog("TilePrompt") {}
	bool startTileEvent();
	bool isWaiting() const { return _tile.phase != Maps::TileEventState::kStart; }
	bool isAnimating() const { return _animation.isWaiting(); }
	bool tick() override;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
