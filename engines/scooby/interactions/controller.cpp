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

#include "scooby/interactions/controller.h"

#include "common/scummsys.h"

#include "scooby/interactions/action_menu_executor.h"
#include "scooby/common/contracts.h"
#include "scooby/rooms/room_object.h"
#include "scooby/rooms/script/controller.h"

namespace Scooby {

void InteractionController::snapshotInteractionState() {
	_state.previousInteraction = _state.currentInteraction;
	_state.previousDisplayFlags = _state.displayFlags;
	_state.previousInteractionFlags = _state.interactionFlags;
	_state.previousRoomNameTextOffset = _state.roomNameTextOffset;
	_state.previousActionIcon = _state.activeVerbIcon;
	_state.previousSecondaryInteraction = _state.secondaryInteraction;
}

Optional<SessionExit> InteractionController::updateAutomaticInteraction(bool &restartRoomLoop) {
	restartRoomLoop = false;
	_state.currentInteraction = _resolver.findAutomaticInteraction();
	if (_state.currentInteraction == 0) {
		return Optional<SessionExit>();
	}

	if (_state.currentInteraction != _state.previousInteraction) {
		_state.automaticInteractionFlags &= static_cast<uint8>(~kAutomaticInteractionDoneMask);
	}

	if (flagIsSet(_state.automaticInteractionFlags, kAutomaticInteractionDoneMask)) {
		return Optional<SessionExit>();
	}

	_state.selectedVerb = NO_SUGGESTED_VERB;
	_state.displayFlags |= kDisplayInteractionPendingMask;
	Optional<SessionExit> requestedExit = runSelectedInteraction();
	if (requestedExit.hasValue()) {
		return requestedExit;
	}

	_state.automaticInteractionFlags |= kAutomaticInteractionDoneMask;
	_state.displayFlags &= static_cast<uint8>(~kDisplayInteractionPendingMask);
	if (!_waitForRoomVerticalBlank()) {
		return Optional<SessionExit>(SessionExit::HostClosed);
	}

	restartRoomLoop = true;
	return Optional<SessionExit>();
}

void InteractionController::chooseRandomShaggyInteractionAnimation() {
	if (flagIsSet(_state.transitionFlags, kTransitionSuppressRandomAnimationMask)) {
		return;
	}

	if (flagIsSet(_state.transitionFlags, kTransitionShaggyAlternateModeMask)) {
		return;
	}

	int16 randomAnimationOffset = static_cast<int16>(_random.scaleNextRandomValue(7) - 3);
	if (randomAnimationOffset < 0) {
		randomAnimationOffset = 0;
	}

	if (_state.actorPositionIndices[kShaggyActorSlot] == 2) {
		_state.actorPositionIndices[kShaggyActorSlot] = 0;
	}

	int16 positionIndex = _state.actorPositionIndices[kShaggyActorSlot];
	if (positionIndex == 3) {
		positionIndex = 2;
	}

	int16 positionAnimationOffset = static_cast<int16>(positionIndex << 2);
	_state.actorAnimationOffsets[kShaggyActorSlot] =
		static_cast<int16>(positionAnimationOffset + randomAnimationOffset + 0x24);
	_state.actorAnimationRestartFlags |= kActorZeroRestartMask;
}

bool InteractionController::updateCursorInteraction() {
	if (_state.cursorY < 168) {
		if (_state.cursorY >= 8) {
			int16 selectedInteraction = _resolver.findAdjustedCursorInteraction();
			if (flagIsClear(_state.interactionFlags, kInteractionChoosingSecondObjectMask)) {
				_state.currentInteraction = selectedInteraction;
			} else {
				_state.secondaryInteraction = selectedInteraction == _state.currentInteraction
												  ? static_cast<int16>(0)
												  : selectedInteraction;
			}
		}
	} else if (!_actionMenu.updateActionMenu()) {
		return false;
	}

	_actionMenu.synchronizeActionIcon();
	return true;
}

Optional<SessionExit> InteractionController::runSelectedInteraction() {
	while (true) {
		_state.interactionActions.reset();
		_state.roomScriptFlags &= static_cast<uint8>(~kRoomScriptQueuedTalkMask);

		int32 descriptorOffset = _state.activeEpisodeDescriptorOffset;
		int interactionScriptBaseOffset =
			static_cast<int>(_rom.readUInt32(descriptorOffset + kEpisodeInteractionScriptBaseField));
		int interactionRecordTableOffset =
			static_cast<int>(_rom.readUInt32(descriptorOffset + kEpisodeInteractionRecordTableField));
		int16 objectIndex = static_cast<int16>(_state.currentInteraction - 3);
		if (objectIndex < 0) {
			return Optional<SessionExit>();
		}

		if (_state.selectedVerb == TAKE &&
			_state.roomObjects[objectIndex].roomId == kInventoryRoomId) {
			return Optional<SessionExit>();
		}

		int16 interactionRecordByteOffset = static_cast<int16>(objectIndex << 3);
		int interactionScriptHeaderOffset = interactionScriptBaseOffset + static_cast<int>(_rom.readUInt32(
																			  interactionRecordTableOffset + interactionRecordByteOffset));
		int interactionScriptStartOffset = interactionScriptHeaderOffset + kInteractionScriptHeaderByteCount;
		int interactionScriptEndOffset =
			interactionScriptHeaderOffset + _rom.readInt16(interactionScriptHeaderOffset);
		_state.interactionDescriptionFlags =
			_rom.readUInt16(interactionScriptHeaderOffset + static_cast<int>(sizeof(uint16)));
		_state.roomScriptCurrentOffset = interactionScriptStartOffset;
		_state.roomScriptEndOffset = interactionScriptEndOffset;
		Optional<SessionExit> initializationExit = _roomScripts.runRoomScriptInitializationCommands();
		if (initializationExit.hasValue()) {
			return initializationExit;
		}

		if (_state.interactionActions.count() != 0) {
			_actionMenu.refreshSelectedActionIcons();
		}

		_state.automaticInteractionFlags = kAutomaticInteractionVerbScanMask;
		VerbEnum verb = _state.selectedVerb;
		uint8 interactionFlags = _state.interactionFlags;
		Optional<SessionExit> scanExit = _roomScripts.invokeRoomScriptDispatchCallback(0);
		if (scanExit.hasValue()) {
			return scanExit;
		}

		if (flagIsSet(_state.automaticInteractionFlags, kAutomaticInteractionStopMask)) {
			_state.automaticInteractionFlags |= kAutomaticInteractionMatchedMask;
			int nestedScriptHeaderOffset = _state.roomScriptCurrentOffset;
			_state.roomScriptEndOffset = nestedScriptHeaderOffset + _rom.readInt16(nestedScriptHeaderOffset + 6);
			_state.roomScriptCurrentOffset =
				nestedScriptHeaderOffset + kNestedSelectedInteractionScriptHeaderByteCount;
			_state.automaticInteractionFlags &= static_cast<uint8>(~kAutomaticInteractionStopMask);
			_actionMenu.refreshSelectedActionIcons();
			Optional<SessionExit> executionExit = _roomScripts.invokeRoomScriptDispatchCallback(1);
			if (executionExit.hasValue()) {
				return executionExit;
			}
		}

		_state.roomScriptCurrentOffset = interactionScriptStartOffset;
		_state.roomScriptEndOffset = interactionScriptEndOffset;
		if (verb == TALK) {
			uint8 automaticInteractionFlags = _state.automaticInteractionFlags;
			Optional<SessionExit> menuExit = _interactionActionMenu.runInteractionActionMenu();
			if (menuExit.hasValue()) {
				return menuExit;
			}

			_state.automaticInteractionFlags = automaticInteractionFlags;
			if (_state.interactionActions.count() != 0) {
				_state.automaticInteractionFlags |= kAutomaticInteractionMatchedMask;
			}
		}

		if (flagIsClear(_state.automaticInteractionFlags, kAutomaticInteractionMatchedMask)) {
			bool applyInteractionToggle = false;
			if (verb == USE) {
				applyInteractionToggle = flagIsClear(_state.roomBehaviorFlags, kRoomBehaviorGiveInteractionMask);
				_state.roomBehaviorFlags &= static_cast<uint8>(~kRoomBehaviorGiveInteractionMask);
				if (!applyInteractionToggle) {
					_state.interactionFlags &= static_cast<uint8>(~kInteractionChoosingSecondObjectMask);
				}
			} else if (verb == GIVE) {
				_state.roomBehaviorFlags |= kRoomBehaviorGiveInteractionMask;
				applyInteractionToggle = flagIsClear(interactionFlags, kInteractionChoosingSecondObjectMask);
				if (!applyInteractionToggle) {
					_state.interactionFlags &= static_cast<uint8>(~kInteractionChoosingSecondObjectMask);
				}
			}

			if (applyInteractionToggle && flagIsClear(_state.automaticInteractionFlags, kAutomaticInteractionSecondObjectStartedMask)) {
				if (flagIsSet(_state.interactionFlags, kInteractionChoosingSecondObjectMask)) {
					_state.interactionFlags &= static_cast<uint8>(~kInteractionChoosingSecondObjectMask);
				} else {
					_state.secondaryInteraction = 0;
					_state.interactionFlags |= kInteractionChoosingSecondObjectMask;
				}
			}

			if (flagIsClear(_state.interactionFlags, kInteractionChoosingSecondObjectMask) &&
				verb != NO_SUGGESTED_VERB) {
				int16 templatePointerByteOffset = static_cast<int16>((verb - 1) << 2);
				int templateOffset = static_cast<int>(
					_rom.readUInt32(kInteractionDialogueTemplateTableOffset + templatePointerByteOffset));
				Common::String dialogueText;
				while (true) {
					uint8 value = _rom.readByte(templateOffset++);
					if (value == 0) {
						break;
					}

					if (value != kInteractionDescriptionPlaceholder) {
						dialogueText.push_back(static_cast<char>(value));
						continue;
					}

					int replacementOffset = kInteractionDescriptionNeutralOffset;
					if (flagIsSet(_state.interactionDescriptionFlags, kInteractionDescriptionPersonMask)) {
						replacementOffset =
							flagIsClear(_state.interactionDescriptionFlags, kInteractionDescriptionFeminineMask)
								? kInteractionDescriptionMasculineOffset
								: kInteractionDescriptionFeminineOffset;
					}

					copyNullTerminatedString(replacementOffset, dialogueText);
				}

				Optional<SessionExit> dialogueExit =
					_dialogue.presentDialogueAndWait(DialogueTextSource(dialogueText));
				if (dialogueExit.hasValue()) {
					return dialogueExit;
				}
			}
		}

		if (_state.activeVerbIcon != _state.selectedVerb) {
			_state.activeVerbIcon = NONE;
		}

		if (flagIsClear(_state.roomScriptFlags, kRoomScriptQueuedTalkMask)) {
			return Optional<SessionExit>();
		}

		_state.selectedVerb = TALK;
		_state.currentInteraction = _state.scriptedInteraction;
	}
}

void InteractionController::refreshInteractionDisplay() {
	if (flagIsClear(_state.displayFlags, kDisplayInteractionCursorMask)) {
		if (flagIsSet(_state.videoFlags, kVideoSuppressRoomNameRefreshMask)) {
			return;
		}

		if (flagIsSet(_state.interactionFlags, kInteractionRefreshMask)) {
			_state.interactionFlags &= static_cast<uint8>(~kInteractionRefreshMask);
		} else if (flagIsClear(_state.previousDisplayFlags, kDisplayInteractionCursorMask) &&
				   _state.roomNameTextOffset == _state.previousRoomNameTextOffset) {
			return;
		}

		_dialogue.drawDialogueText(DialogueTextSource(_state.roomNameTextOffset));
		return;
	}

	if (flagIsSet(_state.interactionFlags, kInteractionRefreshMask)) {
		_state.interactionFlags &= static_cast<uint8>(~kInteractionRefreshMask);
	} else if (flagIsSet(_state.previousDisplayFlags, kDisplayInteractionCursorMask) &&
			   _state.currentInteraction == _state.previousInteraction &&
			   _state.activeVerbIcon == _state.previousActionIcon &&
			   _state.secondaryInteraction == _state.previousSecondaryInteraction &&
			   (_state.interactionFlags & kInteractionChoosingSecondObjectMask) ==
				   (_state.previousInteractionFlags & kInteractionChoosingSecondObjectMask)) {
		return;
	}

	Common::String interactionText;

	if (_state.currentInteraction != 0) {
		int actionTextOffset = kInteractionActionTextTableOffset;

		if (_state.activeVerbIcon != 0) {
			int16 remainingPrefixes = static_cast<int16>(_state.activeVerbIcon - 1);
			do {
				while (_rom.readByte(actionTextOffset++) != 0) {
				}

				remainingPrefixes--;
			} while (remainingPrefixes != -1);
		}

		copyNullTerminatedString(actionTextOffset, interactionText);

		copyNullTerminatedString(resolveInteractionLabelAddress(_state.currentInteraction), interactionText);

		if (flagIsSet(_state.interactionFlags, kInteractionChoosingSecondObjectMask)) {
			copyNullTerminatedString(flagIsSet(_state.roomBehaviorFlags, kRoomBehaviorGiveInteractionMask)
										 ? kInteractionToConnectorOffset
										 : kInteractionWithConnectorOffset,
									 interactionText);
			if (_state.secondaryInteraction != 0) {
				copyNullTerminatedString(resolveInteractionLabelAddress(_state.secondaryInteraction),
										 interactionText);
			}
		}
	}

	_dialogue.drawDialogueText(DialogueTextSource(interactionText));
}

void InteractionController::copyNullTerminatedString(int sourceOffset, Common::String &destination) {
	while (true) {
		uint8 value = _rom.readByte(sourceOffset++);
		if (value == 0) {
			return;
		}

		destination.push_back(static_cast<char>(value));
	}
}

int InteractionController::resolveInteractionLabelAddress(int16 interaction) {
	int32 descriptorOffset = _state.activeEpisodeDescriptorOffset;
	int labelTableOffset = static_cast<int>(_rom.readUInt32(descriptorOffset + kEpisodeObjectLabelTableField));
	int labelBaseOffset = static_cast<int>(_rom.readUInt32(descriptorOffset + kEpisodeObjectLabelBaseField));

	int16 selector = static_cast<int16>(interaction - 1);
	if (selector < 0) {
		return labelBaseOffset;
	}

	if (selector == 0) {
		return kShaggyInteractionLabelOffset;
	}

	selector--;
	if (selector == 0) {
		return kScoobyInteractionLabelOffset;
	}

	selector--;
	int16 tableByteOffset = static_cast<int16>(selector << kObjectLabelRecordShift);
	int relativeLabelOffset = static_cast<int>(
		_rom.readUInt32(labelTableOffset + kObjectLabelDisplacementField + tableByteOffset));
	return labelBaseOffset + relativeLabelOffset;
}

Optional<SessionExit> InteractionController::processAutomaticInteractions() {
	uint8 automaticInteractionFlags = _state.automaticInteractionFlags;
	int32 scriptStartOffset = _state.roomScriptCurrentOffset;
	int32 scriptEndOffset = _state.roomScriptEndOffset;

	int32 descriptorOffset = _state.activeEpisodeDescriptorOffset;
	int interactionRecordTableOffset =
		static_cast<int>(_rom.readUInt32(descriptorOffset + kEpisodeInteractionRecordTableField));
	int interactionScriptBaseOffset =
		static_cast<int>(_rom.readUInt32(descriptorOffset + kEpisodeInteractionScriptBaseField));
	for (size_t objectIndex = 0; objectIndex + 1 < _state.roomObjects.size(); objectIndex++) {
		RoomObject &roomObject = _state.roomObjects[objectIndex];

		if (flagIsClear(roomObject.flags, kRoomObjectAutomaticCodeDueMask)) {
			continue;
		}

		if (roomObject.roomId != kInventoryRoomId && roomObject.roomId != _state.roomId) {
			continue;
		}

		_state.automaticInteractionFlags = static_cast<uint8>(
			(_state.automaticInteractionFlags & kAutomaticInteractionDoneMask) |
			kAutomaticInteractionScanMask);
		int interactionRecordOffset =
			interactionRecordTableOffset + static_cast<int>(objectIndex) * kAutomaticInteractionRecordByteCount;
		int scriptHeaderOffset =
			interactionScriptBaseOffset + static_cast<int>(_rom.readUInt32(interactionRecordOffset));
		_state.roomScriptCurrentOffset = scriptHeaderOffset + kInteractionScriptHeaderByteCount;
		_state.roomScriptEndOffset = _state.roomScriptCurrentOffset + _rom.readInt16(scriptHeaderOffset);
		Optional<SessionExit> scanExit = _roomScripts.invokeRoomScriptDispatchCallback(0);
		if (scanExit.hasValue()) {
			return scanExit;
		}

		if (flagIsClear(_state.automaticInteractionFlags, kAutomaticInteractionStopMask)) {
			continue;
		}

		_state.automaticInteractionFlags &= kAutomaticInteractionDoneMask;
		roomObject.flags &= static_cast<uint8>(~kRoomObjectAutomaticCodeDueMask);

		int nestedScriptHeaderOffset = _state.roomScriptCurrentOffset;
		_state.roomScriptEndOffset =
			nestedScriptHeaderOffset + _rom.readInt16(
										   nestedScriptHeaderOffset + static_cast<int>(sizeof(uint16)));
		_state.roomScriptCurrentOffset = nestedScriptHeaderOffset + kNestedInteractionScriptHeaderByteCount;
		Optional<SessionExit> executionExit = _roomScripts.invokeRoomScriptDispatchCallback(1);
		if (executionExit.hasValue()) {
			return executionExit;
		}
	}

	_state.automaticInteractionFlags = automaticInteractionFlags;
	_state.roomScriptCurrentOffset = scriptStartOffset;
	_state.roomScriptEndOffset = scriptEndOffset;
	return Optional<SessionExit>();
}

} // namespace Scooby
