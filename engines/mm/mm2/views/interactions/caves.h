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

#ifndef MM_MM2_VIEWS_INTERACTIONS_CAVES_H
#define MM_MM2_VIEWS_INTERACTIONS_CAVES_H

#include "mm/mm2/game/cave_rules.h"
#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {

class ScriptServices;

namespace Views {

/**
 * Runs the cave services selected by map scripts, including quests and time travel.
 */
class Caves : public ServiceDialog {
public:
	uint32 keymaps() const override;

	/**
	 * Register the view shared by cave script services.
	 */
	Caves() : ServiceDialog("Caves") {}

	/**
	 * Draw the current service prompt or response, including coordinate entry and quest text.
	 */
	void draw() override;

	/**
	 * Start the dialog for the supplied map service identifier.
	 */
	bool visit(byte service);

private:
	byte _service = 0;       ///< Direct script service that opened this dialog.
	uint _notice = 0;        ///< Result message selected by the current service.
	byte _lord = 0;          ///< Quest giver: zero for Hoardall, one for Slayer.
	Game::QuestVisit _quest; ///< Rewards and outstanding assignment for this visit.
	byte _target = 0;        ///< Item or monster ID named in the current quest message.

	/**
	 * Which part of the quest giver's conversation is being presented.
	 */
	enum QuestMessage {
		kVisit,    ///< Show the outcome of the visit or an outstanding task.
		kAssigned, ///< Show the new assignment and farewell.
		kFinal     ///< Present the final quest.
	};
	QuestMessage _questMessage = kVisit; ///< Which part of the quest conversation to draw.
	uint16 _joke = 0;                    ///< Resident offset of the day's list of joke line pointers.
	Common::String _itemMessage;         ///< Text retained for the item rack result.

	/**
	 * Pending cave interaction. Coordinate entry takes two steps so the column survives the
	 * row prompt.
	 */
	enum Phase {
		kSpace,       ///< Wait for acknowledgement of the joke or quest result.
		kNotice,      ///< Show the current service notice.
		kQuestOffer,  ///< Ask whether to accept a quest.
		kQuestChoice, ///< Select an assignment or cancel with Escape.
		kDecline,     ///< Acknowledge a declined quest.
		kCircus,      ///< Present the circus interaction.
		kBooth,       ///< Choose a circus booth.
		kPrize,       ///< Display the booth outcome.
		kEra,         ///< Choose an era for the time machine.
		kX,           ///< Read the teleport column.
		kY,           ///< Read the teleport row after the column.
		kSlide,       ///< Handle the slide destination.
		kItem,        ///< Show the result of taking an item from a rack.
		kTrade        ///< Choose a party member for the trade or donation.
	};
	Phase _phase = kNotice;           ///< Interaction to resume after a reply or timed wait.
	Gfx::TextWindowState _coordinate; ///< Numeric input window for teleport coordinates.
	byte _x = 0;                      ///< Destination column retained while entering the row.
	Common::Array<byte> _monsters;    ///< Monster records used to look up quest targets.
	bool _eligible = false;           ///< Whether the party qualifies for the circus booth.

	/**
	 * Display the assignment, reward, reminder or final task for the active lord.
	 */
	void drawQuestResult();

	/**
	 * Position the service text cursor at the given cell and write the supplied text.
	 */
	void drawTextAt(uint column, uint row, const char *text);

	/**
	 * Apply the slide penalty and restore play on success.
	 */
	bool finishSlide();

	/**
	 * Dispatch the current service step, accepting teleport coordinates only in the range 0 to 15.
	 */
	bool handleInput(uint16 key) override;

	/**
	 * Release quest monster records and close after restoring the affected play regions.
	 */
	bool leave();

	/**
	 * Resolve the chosen booth for eligible members and wait on the prize message.
	 */
	bool playBooth(byte booth);

	/**
	 * Accept or decline the lord's offer, resolving the selected rank and loading a monster target
	 * when needed.
	 */
	bool questChoice(uint16 key);

	/**
	 * Travel to the numbered era at the party's coordinates or close on Escape.
	 */
	bool selectEra(uint16 key);

	/**
	 * Recheck party eligibility before displaying the circus booths.
	 */
	bool showBooths();

	/**
	 * Display the current quest response until the player presses Space.
	 */
	bool showQuestResult();

	/**
	 * Dispatch the stored map service to its cave interaction. Return false for an unsupported service.
	 */
	bool startDialog() override;

	/**
	 * Apply the active exchange to the numbered member. The maximum HP service closes without a message.
	 */
	bool tradeMember(uint16 key);

	/**
	 * Present the indexed trade notice and wait for a key.
	 */
	bool tradeMessage(uint message);

	/**
	 * Write the indexed monster's fourteen-character name with the high bits stripped.
	 */
	void writeMonsterName(byte id);

	/**
	 * Validate party size and display the circus invitation with an indoor or outdoor input wait.
	 */
	bool visitCircus(ScriptServices &services);

	/**
	 * Check the specified rack and show the recovered item's name, leaving immediately for an
	 * empty rack.
	 */
	bool visitItem(ScriptServices &services, byte rack);

	/**
	 * Load the joke bank and select the day's entry in the 22-day cycle.
	 */
	bool visitJoke(ScriptServices &services);

	/**
	 * Load item and monster records and resolve the visit to Hoardall or Slayer before offering
	 * another quest.
	 */
	bool visitQuest(ScriptServices &services, byte lord);

	/**
	 * Attempt slide entry and wait for acknowledgement before applying its penalty.
	 */
	bool visitSlide(ScriptServices &services);

	/**
	 * Begin two-digit coordinate entry with the horizontal destination.
	 */
	bool visitTeleport();

	/**
	 * Exchange party gold immediately or request a member for an individual transaction.
	 */
	bool visitTrade(byte command);

	/**
	 * Check travel permission and present either era selection or the referral to Lord Peabody.
	 */
	bool visitWayback(ScriptServices &services);
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
