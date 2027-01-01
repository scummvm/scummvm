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

#ifndef MM_MM2_VIEWS_SEARCH_H
#define MM_MM2_VIEWS_SEARCH_H

#include "common/array.h"
#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {

class ScriptServices;

namespace Views {

/**
 * Handles search results and the choices for opening a chest or dealing with a trap.
 */
class Search : public ServiceDialog {
public:
	uint32 keymaps() const override {
		return _phase == kMember || _phase == kLockpick ? KBMODE_PARTY : KBMODE_NONE;
	}

	/**
	 * Draw a member prompt or the current chest and action list.
	 */
	void draw() override;

	/**
	 * Register the shared search, lock and trap dialog.
	 */
	Search() : ServiceDialog("Search") {}

	/**
	 * Start a door trap without first asking for a lock picker.
	 */
	bool doorTrap();

	/**
	 * Request a party member to attempt the door lock.
	 */
	bool pickLock();

	/**
	 * Start a search for unclaimed rewards or a chest.
	 */
	bool run();

private:
	/**
	 * Reason for opening the search view. A door trap does not require a chest.
	 */
	enum Action {
		kSearch,   ///< Look for a chest or treasure.
		kDoorTrap, ///< Resolve a trap on the door.
		kPickLock  ///< Attempt to open a locked door.
	};
	Action _action = kSearch; ///< Distinguishes a search from lock picking or a door trap.
	byte _quality = 0;        ///< One-based chest quality used to select its description.

	/**
	 * Step to resume after a chest choice, trap frame or treasure message.
	 */
	enum Phase {
		kStarting,   ///< Begin the selected search or door action.
		kReward,     ///< Handle the reward found on the tile.
		kChest,      ///< Wait for a chest command.
		kMember,     ///< Choose a member to handle the trap.
		kTrapFrame,  ///< Advance the trap animation.
		kTrapDamage, ///< Resolve trap damage before collecting treasure.
		kTreasure,   ///< Present the collected treasure.
		kLockpick,   ///< Resolve the lock picking attempt.
		kDoorDamage  ///< Apply the door trap's damage.
	};
	Phase _phase = kChest;            ///< Chest choice, trap animation or treasure step to resume.
	byte _trap = 0;                   ///< Trap value rolled for this chest; zero indicates no trap.
	uint16 _member = 0;               ///< Zero-based party position chosen to handle the chest.
	uint16 _variant = 0;              ///< Trap type used for messages, animation and damage.
	uint _frame = 0;                  ///< Step of the trap animation.
	Common::Array<byte> _savedPixels; ///< Background beneath the chest, restored when it closes.

	/**
	 * Restore the saved pixels and viewport, then redraw status, party and map before closing.
	 */
	bool closeChest();

	/**
	 * Open the chest for an active party or close it without distributing rewards if nobody can act.
	 */
	bool collectTreasure();

	/**
	 * Paint the chest image, quality-dependent name and commands. Return false on drawing failure.
	 */
	bool drawChest();

	/**
	 * Show the next trap frame and schedule its hold time.
	 */
	bool drawTrapFrame();

	/**
	 * Dispatch chest commands, member choices, trap damage and reward acknowledgement. Escape
	 * leaves the chest menu.
	 */
	bool handleInput(uint16 key) override;

	/**
	 * Report whether pending items have attributes or charges and whether the trap flag is set.
	 */
	bool inspectChest();

	/**
	 * Process up to three reward slots in sound callbacks, stopping on an ungiven item. Loose
	 * rewards require Space.
	 */
	bool rewardItem(uint slot, bool loose);

	/**
	 * Validate the resident buffer and roll the trap variant used for damage.
	 */
	bool showRandomTrap();

	/**
	 * Dispatch door actions or resolve a search, saving the covered screen area before showing a chest.
	 */
	bool startDialog() override;

	/**
	 * Roll the door trap and start the sound sequence preceding damage.
	 */
	bool startDoorTrap();

	/**
	 * Share the money and start item distribution after the reward sound, retaining the loose or
	 * chest context.
	 */
	bool startRewards(bool loose);

	/**
	 * Play the remaining trap effects in sequence and resume at the requested animation or damage phase.
	 */
	bool trapSounds(uint remaining, Phase next);

	/**
	 * Attempt the lock with the selected party index and start a door trap if triggered.
	 */
	bool tryLock(uint16 selected);
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
