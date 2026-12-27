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

#ifndef SCOOBY_INTERACTIONS_DIALOGUE_CONTROLLER_H
#define SCOOBY_INTERACTIONS_DIALOGUE_CONTROLLER_H

#include "common/scummsys.h"

#include "common/array.h"
#include "common/func.h"

#include "scooby/assets/rom.h"
#include "scooby/common/optional.h"
#include "scooby/graphics/tile_scene.h"
#include "scooby/interactions/dialogue_text_source.h"
#include "scooby/presentation/frame_presenter.h"
#include "scooby/rooms/actor_animator.h"
#include "scooby/rooms/vblank/handler.h"
#include "scooby/runtime/runtime_state.h"

// Owns shared dialogue and interaction text rendering, dismissal, and cleanup boundaries.

namespace Scooby {

class InteractionController;

class DialogueController {
public:
	DialogueController(const ScoobyDooRom &rom, TileScene &scene,
					   RuntimeState &state,
					   FramePresenter &presenter,
					   RoomActorAnimator &actorAnimator,
					   RoomVBlankHandler &roomVBlank,
					   InteractionController &interactions)
		: _rom(rom), _scene(scene), _state(state), _presenter(presenter),
		  _actorAnimator(actorAnimator), _roomVBlank(roomVBlank), _interactions(interactions) {
	}

	// Clears the Window plane and draws centered, wrapped text from row one.
	// source: immutable cartridge text or one managed shared-buffer composition.
	void drawDialogueText(const DialogueTextSource &source);

	// Draws one wrapped interaction label and publishes its line-based display countdown.
	// source: NUL-terminated cartridge text or a managed composition.
	// row: signed row offset within the six-row interaction block.
	// horizontalOffset: signed column offset selecting the left or right interface half.
	// Returns the wrapping signed-word count of rendered lines.
	int16 drawTimedInteractionText(const DialogueTextSource &source, int16 row,
								   int16 horizontalOffset);

	// Clears the shared text source and redraws the Window from its empty contents.
	void clearDialogueText();

	// Draws one dialogue, waits for dismissal, and restores its hidden Window state.
	// source: immutable cartridge text or one managed shared-workspace composition.
	// Returns the managed handover from an original non-returning dismissal path, otherwise no value.
	Optional<SessionExit> presentDialogueAndWait(const DialogueTextSource &source);

	// Services room activity until dialogue timing, script state, or released input dismisses the text.
	// Returns the managed handover from a nested non-returning path, otherwise no value.
	Optional<SessionExit> waitForDialogueDismissal();

private:
	static const uint8 kActorZeroHoldMask = 0x01;
	static const int kCenteringWidth = 30;
	static const uint8 kDialogueDisplayMask = 0x08;
	static const uint8 kDialogueInteractionAnimationMask = 0x10;
	static const int kFirstTextCellAddress = 0xD042;
	static const uint8 kHyphen = 0x2D;
	static const uint8 kInitialWindowRowCount = 2;
	static const int kInteractionFirstTextCellAddress = 0xAA82;
	static const int kInteractionLineWidth = 30;
	static const int kInterfaceNameTableAddress = 0xA000;
	static const int kInterfacePlaneColumnCount = 64;
	static const int kInterfaceRowByteStride = 0x80;
	static const uint8 kInteractionRefreshMask = 0x02;
	static const uint8 kSpace = 0x20;
	static const int kWindowNameTableAddress = 0xD000;
	static const int kWindowRowByteStride = 0x40;

	static const Common::Array<uint8> kDialogueCountdownStepBytes;

	void writeInteractionLine(const DialogueTextSource &source, int &sourceIndex, int16 lineLength,
							  uint16 destinationAddress);
	void writeCenteredLine(const DialogueTextSource &source, int &sourceIndex, int16 lineLength,
						   int row);
	int16 measureNullTerminatedString(const DialogueTextSource &source);
	bool waitForRoomRetrace();

	const ScoobyDooRom &_rom;
	TileScene &_scene;
	RuntimeState &_state;
	FramePresenter &_presenter;
	RoomActorAnimator &_actorAnimator;
	RoomVBlankHandler &_roomVBlank;
	InteractionController &_interactions;
};
} // namespace Scooby

#endif // SCOOBY_INTERACTIONS_DIALOGUE_CONTROLLER_H
