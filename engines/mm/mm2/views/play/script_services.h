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

#ifndef MM_MM2_VIEWS_PLAY_SCRIPT_SERVICES_H
#define MM_MM2_VIEWS_PLAY_SCRIPT_SERVICES_H

#include "mm/mm2/game/advancement.h"
#include "mm/mm2/game/cave_rules.h"
#include "mm/mm2/game/party_rest.h"
#include "mm/mm2/gfx/text_window.h"
#include "mm/mm2/maps/event_script.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/text_entry.h"

namespace MM {
namespace MM2 {

class MM2Engine;

/**
 * Supplies the running event interpreter with map, display and town services.
 */
class ScriptServices : public Maps::EventScriptServices, public Views::DirtyRegionServices,
		public Game::CaveArrivalServices, public Game::TrainingServices, public Game::RestServices {
public:
	MM2Engine &engine;                   ///< Session whose resident data the script modifies.
	const char *missing = nullptr;       ///< Diagnostic for an unavailable script operation, or null if none was recorded.
	byte textColor;                      ///< Palette index for script text.
	Gfx::TextWindowState centeredWindow; ///< Bounds and cursor for centered messages and replies.
	byte trainingColumn = 0;             ///< Column of the next character in the service panel.
	byte trainingRow = 0;                ///< Row of the next character in the service panel.
	bool trainingHighlight = false;      ///< Draw subsequent service text with the highlight color.

	/**
	 * Borrow the engine and initialize script text to the brightest CGA or EGA color.
	 */
	explicit ScriptServices(MM2Engine &owner);

	/**
	 * Repaint the regions marked dirty in the session after arriving at a cave destination.
	 */
	bool redrawCaveArrival() override;

	/**
	 * Refresh the play view's map boundary after a scripted move.
	 */
	void refreshBoundary() override;

	/**
	 * Resume the party death sequence after the Control Room and propagate any service failure.
	 */
	bool resumeControlDeath();

	/**
	 * Synchronize the inn roster with resident state in the direction selected by the storage flag.
	 */
	bool syncControlRoster();

	/**
	 * Erase the indexed script region in text cells. Reject an unknown region with a fatal error.
	 */
	void clearScreenRegion(byte region) override;

	/**
	 * Copy the 208 by 120 viewport from back to front and present the display.
	 */
	void copyPlayView() override;

	/**
	 * Center the message, restore normal text color and capture the resulting cursor for script replies.
	 */
	void drawCenteredMessage(const char *message) override;

	/**
	 * Draw the framed sign and its stem, then wrap the supplied message inside the sign.
	 */
	void drawFramedMessage(const char *message) override;

	/**
	 * Erase the lower message area starting at row and draw the message at column one.
	 */
	void drawMessageAtRow(byte row, const char *message) override;

	/**
	 * Center wrapped text in the message box, using lineCount to choose the starting row.
	 */
	void drawMessageBox(const char *message, byte lineCount) override;

	/**
	 * Draw the location label over the scene at row three and present it if drawing on the front page.
	 */
	void drawOverlayMessage(const char *message) override;

	/**
	 * Redraw the roster and hit points through the session's play panels.
	 */
	void drawPartyList() override;

	/**
	 * Paint the bottom separator and restore the script foreground to normal text.
	 */
	void drawPlayStatusSeparator() override;

	/**
	 * Rebuild the scene on the back page without copying it to the visible page.
	 */
	void drawPlayView() override;

	/**
	 * Paint the Space prompt using the script color, presenting only when the front page is selected.
	 */
	void drawPressSpacePrompt() override;

	/**
	 * Restore service border junctions and reset the script color for regular text.
	 */
	void drawServiceJunctions() override;

	/**
	 * Replace a temporary message with the play status bar and clear its visibility flag.
	 */
	void drawStatusBar() override;

	/**
	 * Draw the full-width divider on row 18 in the current script color.
	 */
	void drawStatusSeparator() override;

	/**
	 * Mix DOS-style clock fields into the resident seed and synchronize the engine's seed with it.
	 */
	bool mixDosClock();

	/**
	 * Repaint the status, party and map regions selected by the supplied resident dirty mask.
	 */
	bool redrawScriptRegions(byte *resident, uint size) override;

	/**
	 * Reload scene graphics only if marked released. Clear the marker on success and report a
	 * fatal load failure.
	 */
	void reloadMapResources() override;

	/**
	 * Release monster animation frames and zero both words of the resident monster resource pointer.
	 */
	void resetViewport() override;

	/**
	 * Direct subsequent script drawing to the front page without copying pixels.
	 */
	void setDisplayPageZero() override;

	/**
	 * Set the palette index for subsequent script text without changing the resident color table.
	 */
	void setTextColor(byte color) override;

	/**
	 * Borrows a script text window for drawing the cursor and editing an answer.
	 */
	class WindowInput : public Views::AnimatedKeyServices, public Gfx::TextWindowServices {
	public:
		ScriptServices &owner;        ///< Script services supplying the display and input operations.
		uint16 &flags;                ///< Caller-owned cursor advance setting.
		Gfx::TextWindowState &window; ///< Borrowed window whose cursor moves as text is entered.
		byte foreground;              ///< Color index of the input glyphs.
		byte background;              ///< Color index used to clear input cells.

		/**
		 * Borrow the script service, output flags and cursor state while retaining the two glyph colors.
		 */
		WindowInput(ScriptServices &service, uint16 &outputFlags, Gfx::TextWindowState &state, byte fg, byte bg);

		/**
		 * Translate the relative text cell by the window origin and present the glyph if the front
		 * page is selected.
		 */
		bool drawCharacter(byte column, byte row, byte character) override;

		/**
		 * Read the cursor glyph at the specified frame index from the resident prompt table.
		 */
		bool readFrame(uint16 index, byte &frame) override;

		/**
		 * Scroll the borrowed text window up one row using the input background color.
		 */
		bool scrollWindow() override;

		/**
		 * Apply the current output flags to cursor advance before writing a glyph through the window state.
		 */
		bool writeCharacter(byte character) override;

		/**
		 * Mix the current clock into the session's resident random seed when Escape ends input.
		 */
		bool mixEscapeTime();
	};

	/**
	 * Write one blank at the centered message cursor using the resident cursor advance setting.
	 */
	bool writeScriptTextSpace() override;

	/**
	 * Display a script picture and frame using the map view's monster animation resources.
	 */
	bool drawScriptTerrainImage(byte image, byte frame) override;

	/**
	 * Process one key, update the answer length and echo or erase the changed cells. Set ended on
	 * Enter or Escape and return whether output succeeded.
	 */
	bool editScriptText(uint16 key, byte *buffer, uint maxLength, uint &length, bool &ended);

	/**
	 * Borrow the session's active and alternate event block provider.
	 */
	Maps::EventBlockServices &eventBlocks() override;

	/**
	 * Open the service view selected by a direct script operand. Prepare cave encounters before
	 * opening combat. Return false for an unknown service or startup failure.
	 */
	bool runScriptOverlay(byte command) override;

	/**
	 * Open the registered encounter dialog for the monsters prepared by the event script.
	 */
	bool startPlayEncounter() override;

	/**
	 * Return true so the interpreter yields to the encounter view instead of running combat inline.
	 */
	bool yieldsEncounters() const override { return true; }

	/**
	 * Clear the specified inclusive training cells on the selected display page.
	 */
	void clearTrainingCells(byte left, byte top, byte right, byte bottom) override;

	/**
	 * Use the low byte of the region ID to look up and clear the service's text rectangle.
	 */
	void clearTrainingRegion(uint16 region) override;

	/**
	 * Position the independent training output cursor in character cells.
	 */
	void setTrainingCursor(byte x, byte y) override;

	/**
	 * Print the resident name at the start of the indexed item record.
	 */
	void writeItemName(byte item) override;

	/**
	 * Check for a terminator within resident memory before printing the string at the supplied offset.
	 */
	void writeResidentText(uint16 offset);

	/**
	 * Wrap text across the screen in the current training colors and retain the final cursor position.
	 */
	void writeText(const char *text) override;

	/**
	 * Draw one training glyph with the selected highlight and increment the column without wrapping.
	 */
	void writeTrainingCharacter(byte value) override;

	/**
	 * Format a 32-bit value with the native decimal rules and print it as training text.
	 */
	void writeTrainingDecimal(uint32 value);

	/**
	 * Write a full-width gold amount without narrowing it to the ordinary number field.
	 */
	void writeTrainingGold(uint32 value) override;

	/**
	 * Format a 16-bit training value through the shared decimal writer.
	 */
	void writeTrainingNumber(uint16 value) override;

	/**
	 * Swap foreground and background for subsequent training output while enabled.
	 */
	void setTrainingHighlight(bool enabled) override;

	/**
	 * Print the Escape hint in normal text and move the training cursor to its end.
	 */
	void drawEscapePrompt() override;

	/**
	 * Show the Escape hint and a centered member selection prompt bounded by the current party size.
	 */
	void drawMemberPrompt();

	/**
	 * Repair the play frame intersections before drawing training text.
	 */
	void drawTrainingJunctions() override;

	/**
	 * Draw the prompt row divider and restore the normal training text color.
	 */
	void drawTrainingSeparator() override;

	/**
	 * Transfer the regular adventurers' pooled gold to the selected party position. A hireling
	 * selection leaves all balances alone.
	 */
	bool gatherTrainingGold(uint16 selected) override;

	/**
	 * Restore the status bar after a trap has affected the party.
	 */
	void redrawTrapStatus();

	/**
	 * Advance the game clock through the play view's rest command and report success.
	 */
	bool advanceRestTime(int16 ticks) override;

	/**
	 * Draw a prepared trap animation frame at the supplied screen pixel position.
	 */
	bool drawTrapFrame(uint16 frame, uint16 x, uint16 y);

	/**
	 * Repaint changes marked by the training hall and raise an error if the resident state is incomplete.
	 */
	void finishTrainingRegions() override;

	/**
	 * Refresh the party list with updated hit points after resting.
	 */
	void redrawRestParty() override;

	/**
	 * Transition to the requested map and cell using the active play session's resident data.
	 */
	bool restMapTransition(byte map, byte x, byte y) override;

	/**
	 * Open the encounter dialog with the surprise attack prepared during rest.
	 */
	bool startRestEncounter() override;

	/**
	 * Execute one map transition operation on the current session. Use the argument for the scene
	 * type or region and return the terrain handle through result when loading outdoors.
	 */
	bool performMapTransition(Maps::MapTransitionAction action, uint16 argument, uint32 &result) override;
};

} // namespace MM2
} // namespace MM

#endif
