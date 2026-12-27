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

#ifndef SCOOBY_INTERACTIONS_CONTROLLER_H
#define SCOOBY_INTERACTIONS_CONTROLLER_H

#include "common/scummsys.h"

#include "common/func.h"

#include "scooby/assets/rom.h"
#include "scooby/common/optional.h"
#include "scooby/interactions/action_menu_controller.h"
#include "scooby/interactions/dialogue_controller.h"
#include "scooby/interactions/resolver.h"
#include "scooby/randomness/deterministic_random.h"
#include "scooby/runtime/runtime_state.h"

// Coordinates cursor, automatic, and selected-interaction state

namespace Scooby {

class InteractionActionMenuExecutor;
class RoomScriptController;

class InteractionController {
public:
	InteractionController(const ScoobyDooRom &rom, RuntimeState &state,
						  Common::Functor0<bool> &waitForRoomVerticalBlank,
						  DeterministicRandom &random,
						  ActionMenuController &actionMenu, DialogueController &dialogue,
						  InteractionActionMenuExecutor &interactionActionMenu, RoomScriptController &roomScripts)
		: _rom(rom), _state(state), _resolver(rom, state), _actionMenu(actionMenu), _dialogue(dialogue),
		  _interactionActionMenu(interactionActionMenu), _roomScripts(roomScripts),
		  _waitForRoomVerticalBlank(waitForRoomVerticalBlank), _random(random) {
	}

	// Copies the current interaction fields into their original previous-frame slots.
	void snapshotInteractionState();

	// Updates room interactions driven by actor position when the cursor display is inactive.
	// restartRoomLoop: receives whether the original explicit retrace branches directly to the top of
	//     RunAdventure.
	// Returns a nested exit or host-close handover, otherwise no value.
	Optional<SessionExit> updateAutomaticInteraction(bool &restartRoomLoop);

	// Selects and restarts Shaggy's random interaction animation when transitions permit it.
	void chooseRandomShaggyInteractionAnimation();

	// Updates cursor targeting or the bottom action menu according to the recovered Y split.
	// Returns false when the host requests shutdown during menu processing.
	bool updateCursorInteraction();

	// Runs the current selected interaction through scanning, execution, and fallback dialogue.
	// Returns the managed handover from an original non-returning descendant, otherwise no value.
	Optional<SessionExit> runSelectedInteraction();

	// Redraws the room name or complete interaction prompt when its recovered state snapshot changes.
	void refreshInteractionDisplay();

	// Scans eligible room objects and executes each marked automatic-interaction script.
	// Returns the managed handover from an original non-returning script path, otherwise no value.
	Optional<SessionExit> processAutomaticInteractions();

private:
	static const int kAutomaticInteractionRecordByteCount = 8;
	static const int kEpisodeInteractionRecordTableField = 0x28;
	static const int kEpisodeInteractionScriptBaseField = 0x2C;
	static const int kEpisodeObjectLabelBaseField = 0x20;
	static const int kEpisodeObjectLabelTableField = 0x28;
	static const int kInteractionScriptHeaderByteCount = 6;
	static const int kInteractionActionTextTableOffset = 0x2FE5E;
	static const int kInteractionDescriptionFeminineOffset = 0x2FFE4;
	static const int kInteractionDescriptionMasculineOffset = 0x2FFE0;
	static const int kInteractionDescriptionNeutralOffset = 0x2FFDB;
	static const uint8 kInteractionDescriptionPlaceholder = 0x01;
	static const int kInteractionDialogueTemplateTableOffset = 0x2FEA0;
	static const int kInteractionToConnectorOffset = 0x2FFEF;
	static const int kInteractionWithConnectorOffset = 0x2FFE8;
	static const int kNestedInteractionScriptHeaderByteCount = 4;
	static const int kNestedSelectedInteractionScriptHeaderByteCount = 8;
	static const int kObjectLabelDisplacementField = sizeof(uint32);
	static const int kObjectLabelRecordShift = 3;
	static const int kScoobyInteractionLabelOffset = 0x2FE57;
	static const int kShaggyInteractionLabelOffset = 0x2FE50;
	static const uint8 kAlternateInteractionMask = 0x01;
	static const uint8 kAutomaticInteractionMarkerMask = 0x01;
	static const uint8 kAutomaticInteractionLatchMask = 0x80;
	static const uint8 kAutomaticInteractionScanMask = 0x10;
	static const uint8 kAutomaticRoomObjectMask = 0x04;
	static const uint8 kActorZeroRestartMask = 0x01;
	static const uint8 kAlternateActorModeMask = 0x10;
	static const uint8 kCompleteRefreshMask = 0x02;
	static const uint16 kInteractionDescriptionFeminineMask = 0x0200;
	static const uint16 kInteractionDescriptionPersonMask = 0x0100;
	static const uint8 kInteractionDisplayMask = 0x08;
	static const uint8 kInteractionPendingMask = 0x80;
	static const uint8 kMatchedSelectedInteractionMask = 0x40;
	static const uint8 kRoomBehaviorInteractionMask = 0x01;
	static const uint8 kScriptedInteractionMask = 0x08;
	static const uint8 kSelectedInteractionScanMask = 0x02;
	static const uint8 kSuppressInteractionToggleMask = 0x20;
	static const uint8 kSuppressRandomAnimationMask = 0x80;
	static const uint8 kSuppressRoomNameRefreshMask = 0x20;
	static const uint8 kUseToConnectorMask = 0x01;
	static const int16 kInventoryRoomId = 1;

	void copyNullTerminatedString(int sourceOffset, Common::String &destination);

	// Resolves one interaction identity to its immutable display-label address.
	// interaction: signed interaction word selected by room or cursor state.
	// Returns the cartridge offset of the selected NUL-terminated label.
	int resolveInteractionLabelAddress(int16 interaction);

	const ScoobyDooRom &_rom;
	RuntimeState &_state;
	InteractionResolver _resolver;
	ActionMenuController &_actionMenu;
	DialogueController &_dialogue;
	InteractionActionMenuExecutor &_interactionActionMenu;
	RoomScriptController &_roomScripts;
	Common::Functor0<bool> &_waitForRoomVerticalBlank;
	DeterministicRandom &_random;
};
} // namespace Scooby

#endif // SCOOBY_INTERACTIONS_CONTROLLER_H
