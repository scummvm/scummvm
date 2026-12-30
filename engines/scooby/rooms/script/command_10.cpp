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

#include "scooby/rooms/script/command_executor.h"

#include "scooby/rooms/actor_facing_animation.h"
#include "scooby/common/optional.h"
#include "scooby/common/span_utils.h"
#include "scooby/graphics/genesis_asset_decoder.h"
#include "scooby/interactions/dialogue_text_source.h"

// Owns room-script command 0x10's dialogue and optional lead-actor transitions.

namespace Scooby {

void RoomScriptCommandExecutor::scriptCommand10Dialog(int mode) {
	int commandOffset = _state.roomScriptCurrentOffset;

	if (mode != 0) {
		uint16 commandFlags = _rom.readUInt16(commandOffset + 2);

		if ((commandFlags & 0x1000) != 0) {
			_state.actorAnimationHoldFlags |= kShaggyActorMask;
			_state.interactionFlags |= kInteractionTalkingAnimationMask;
		}

		int16 previousPositionIndex = 0;

		if ((commandFlags & 0x2000) != 0) {
			int16 temporaryPositionIndex = static_cast<int16>(commandFlags >> 14);
			previousPositionIndex = _state.actorPositionIndices[kShaggyActorSlot];
			_state.actorPositionIndices[kShaggyActorSlot] = temporaryPositionIndex;
			if (!playShaggyActorTurnAnimation(previousPositionIndex, temporaryPositionIndex)) {
				return;
			}
		}

		_dialogue.clearDialogueText();
		uint16 savedTileAttributes = _state.interfaceTileAttributes;
		_state.interfaceTileAttributes = static_cast<uint16>(
			(savedTileAttributes & kPaletteAttributePreservationMask) | ((commandFlags & 0x0030) << 9));
		generateDialogueMaskTiles(static_cast<uint8>(commandFlags & 0x000F));

		uint32 dialogueBaseOffset =
			_rom.readUInt32(_state.activeEpisodeDescriptorOffset + kDialogueBaseField);
		int dialogueOffset = static_cast<int>(dialogueBaseOffset + _rom.readUInt32(commandOffset + 4));
		Optional<SessionExit> requestedExit =
			_dialogue.presentDialogueAndWait(DialogueTextSource(dialogueOffset));
		if (requestedExit.hasValue()) {
			requestSessionExit(requestedExit.value());
			return;
		}

		_state.interactionFlags &= static_cast<uint8>(~kInteractionTalkingAnimationMask);
		_state.interfaceTileAttributes = savedTileAttributes;
		generateDialogueMaskTiles(0x0F);

		// Ghidra 0x00004E6E-0x00004EDD: preserve the second independent bit-13 test. Restore the saved
		// position before selecting the reverse matrix entry, then repeat both hold-state waits and restart
		// the restored position's steady animation. Original D7 restoration has no separate managed state.
		if ((commandFlags & 0x2000) != 0) {
			int16 temporaryPositionIndex = _state.actorPositionIndices[kShaggyActorSlot];
			_state.actorPositionIndices[kShaggyActorSlot] = previousPositionIndex;
			if (!playShaggyActorTurnAnimation(temporaryPositionIndex, previousPositionIndex)) {
				return;
			}
		}
	}

	// Ghidra 0x00004EDE-0x00004EE3: both modes consume the command, flags, and longword displacement.
	_state.roomScriptCurrentOffset = commandOffset + kCommand10RecordSize;
}

void RoomScriptCommandExecutor::generateDialogueMaskTiles(uint8 nonzeroPaletteIndex) {
	Common::Array<uint8> packedTiles = colorise4bppMaskTiles(
		_rom, nonzeroPaletteIndex, 1);
	int firstTileIndex = (_state.interfaceTileAttributes & 0x07FF) + kMaskTileBaseDelta;
	_scene.loadTilesAt(makeSpan(packedTiles), firstTileIndex);
}

bool RoomScriptCommandExecutor::playShaggyActorTurnAnimation(int16 previousPositionIndex,
																  int16 nextPositionIndex) {
	_state.actorAnimationOffsets[kShaggyActorSlot] =
		resolveShaggyTurnAnimation(previousPositionIndex, nextPositionIndex);
	_state.actorAnimationRestartFlags |= kShaggyActorMask;

	while (true) {
		_actorAnimator.updateActorAnimationFrames();
		if ((_state.actorAnimationHoldFlags & kShaggyActorMask) == 0) {
			break;
		}

		if (!waitForRoomVerticalBlank()) {
			return false;
		}
	}

	while (true) {
		_actorAnimator.updateActorAnimationFrames();
		if ((_state.actorAnimationHoldFlags & kShaggyActorMask) != 0) {
			break;
		}

		if (!waitForRoomVerticalBlank()) {
			return false;
		}
	}

	_state.actorAnimationOffsets[kShaggyActorSlot] = static_cast<int16>(_state.actorPositionIndices[kShaggyActorSlot] + 4);
	_state.actorAnimationRestartFlags |= kShaggyActorMask;
	return true;
}
} // namespace Scooby
