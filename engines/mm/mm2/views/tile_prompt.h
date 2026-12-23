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

#include "mm/mm2/maps/event_script.h"
#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {
namespace Views {

/** Runs a tile script until it needs input, a timed effect or a child view. */
class TilePrompt : public CommandDialog {
public:
	TilePrompt() : CommandDialog("TilePrompt") {}

	void draw() override;

	bool isAnimating() const { return _sceneKey.animation.isWaiting(); }

	bool isWaiting() const { return _tile.phase != Maps::TileEventState::kStart; }

	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;

	bool nextInputPoll(uint32 &deadline) const override;

	bool startTileEvent();

	bool tick() override;

private:
	Maps::TileEventState _tile;                ///< Script continuation, including the pending prompt.
	Maps::CharacterScriptState _character = {}; ///< Roster and party context for character operations.
	uint16 _partySlots[8] = {};                ///< Roster indices in party order at script entry.
	SceneKeyWait _sceneKey;                    ///< Scene animation and key polling state.
	uint32 _nextPollMillis = 0;                ///< Next cursor poll, or the start of a timed prompt.
	uint32 _delayStartTime = 0;                ///< Play time in milliseconds at delay start.
	uint32 _delayStartTick = 0;                ///< Corresponding game timer tick.
	uint _textLength = 0;                      ///< Bytes entered in the script input buffer.
	bool _starting = false;
	bool _stepping = false;                    ///< Prevents input from re-entering the interpreter.
	EffectPlayback _effect;                    ///< Playback state for a suspended sound command.
	bool _townOpened = false;                  ///< Service or encounter already started for this prompt.
	bool _innChoosing = false;                 ///< Awaiting party selection at the inn.
	bool _resumingDeath = false;               ///< Returning from Control Room death recovery.

	bool advance();

	bool advanceDelay(uint32 elapsedTicks);

	uint32 delayClock() const;

	void queueInput(const Common::Event &event) override;

	bool readAnswer(uint16 &key);

	void startInput();
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
