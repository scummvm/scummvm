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

#ifndef MM_MM2_VIEWS_PLAY_PANELS_H
#define MM_MM2_VIEWS_PLAY_PANELS_H

#include "graphics/views/view.h"
#include "mm/mm2/data/resident.h"

namespace MM {
namespace MM2 {
namespace Views {

/**
 * Redraws the portions of the play screen marked dirty by game commands.
 */
class DirtyRegionServices {
public:
	/**
	 * Allow a region renderer to be destroyed through the redraw interface.
	 */
	virtual ~DirtyRegionServices() {}

	/**
	 * Copy the first-person viewport from the drawing page to the display.
	 */
	virtual void copyPlayView() = 0;

	/**
	 * Repaint the party roster after a service changes its members or statistics.
	 */
	virtual void drawPartyList() = 0;

	/**
	 * Rebuild the map scene before copying the viewport.
	 */
	virtual void drawPlayView() = 0;

	/**
	 * Restore the normal status information in place of a message.
	 */
	virtual void drawStatusBar() = 0;

	/**
	 * Draw the divider shared by the party and status regions in the current text color.
	 */
	virtual void drawStatusSeparator() = 0;

	/**
	 * Release the displayed monster, reload map graphics and repaint the flagged regions. Clear
	 * the dirty mask on success and reject a short resident buffer.
	 */
	bool redrawRegions(byte *resident, uint residentSize);

	/**
	 * Reacquire scene graphics released by a service before redrawing play.
	 */
	virtual void reloadMapResources() = 0;

	/**
	 * Drop the active monster picture before returning the viewport to the map.
	 */
	virtual void resetViewport() = 0;

	/**
	 * Select the script drawing color for the shared divider and subsequent text.
	 */
	virtual void setTextColor(byte color) = 0;
};

/**
 * Draws the status, party and command panels around the map view.
 */
class PlayPanelsView : public Graphics::Views::UIElement {
public:
	/**
	 * How much of the surrounding play frame needs rebuilding.
	 */
	enum class Frame {
		initial, ///< Build the frame at the start of play.
		full,    ///< Rebuild the complete frame.
		partial  ///< Keep the existing border while updating panels.
	};

	/**
	 * Register the play frame and panels as one child of the supplied view.
	 */
	PlayPanelsView(Graphics::Views::UIElement *parent) : Graphics::Views::UIElement("PlayPanels", parent) {}

	/**
	 * Consume one queued frame, side panel, status or date paint request. Do nothing when no paint
	 * is pending.
	 */
	void draw() override;

	/**
	 * Replace the status row with centered wrapped text, repairing border gaps when no previous
	 * message was visible.
	 */
	void drawCenteredPlayMessage(const char *text);

	/**
	 * Write the Escape hint at column 11 of the bottom prompt row.
	 */
	void drawEscToGoBackPrompt();

	/**
	 * Repair the intersections where the status and side panel borders meet.
	 */
	void drawPlayBorderJunctions();

	/**
	 * Draw the party in roster order with current hit points, clearing unused entries.
	 */
	void drawPlayPartyList();

	/**
	 * Draw the outer frame, side panel divider and status grid, then return to the normal
	 * foreground color.
	 */
	void drawPlayScreenFrame();

	/**
	 * Redraw the horizontal stroke across the bottom prompt row in the frame color.
	 */
	void drawPlayStatusSeparator();

	/**
	 * Divide the status row into command, day, year and facing fields with three vertical borders.
	 */
	void drawPlayStatusSeparators();

	/**
	 * Write the Space acknowledgement hint at column nine of the prompt row.
	 */
	void drawPressSpacePrompt();

	/**
	 * Replace the screen with two party tables showing health and magic above attributes, supplies
	 * and conditions.
	 */
	void drawQuickReference();

	/**
	 * Present the indexed casting error in the combat or exploration message area according to the
	 * active panel.
	 */
	void drawSpellCastError(byte index);

	/**
	 * Schedule a frame paint and clear the message indicator unless preserving a partial frame.
	 */
	void prepareFrame(Frame frame);

	/**
	 * Dismiss the message indicator and redraw the date and direction without rebuilding the frame.
	 */
	void redrawDate();

	/**
	 * Immediately paint the currently selected protection or options panel.
	 */
	void redrawSidePanel();

	/**
	 * Clear the message indicator and repaint the complete status bar.
	 */
	void redrawStatus();

	/**
	 * Restore and present the front-page status bar only when a transient message is visible.
	 */
	void refreshStatus();

	/**
	 * Store the new panel mode and redraw it. Refresh the status bar on a mode change or an
	 * explicit refresh request.
	 */
	void selectPanel(Data::PlayPanelMode mode, bool refreshStatus = false);

	/**
	 * Print one condition name, using the highest set ordinary ailment bit or the matching
	 * terminal state.
	 */
	void writeConditionName(byte condition);

private:
	/**
	 * Panel requested for the next draw, independent of the current turn.
	 */
	enum class Paint {
		none,   ///< No panel needs drawing.
		frame,  ///< Draw the requested frame.
		side,   ///< Update the side panel.
		status, ///< Refresh the status area.
		date    ///< Refresh the calendar display.
	};
	Frame _frame = Frame::initial; ///< Extent of the frame rebuild requested by play.
	Paint _paint = Paint::none;    ///< Panel operation to perform on the next draw.

	/**
	 * Display the opposite panel shortcut, the active century's day and year and the current facing.
	 */
	void drawDateAndFacing();

	/**
	 * Clear the right panel and print the available exploration commands.
	 */
	void drawOptionsPanel();

	/**
	 * Draw the light, resistance and movement effects in the side panel along with the automap.
	 */
	void drawProtectionPanel();

	/**
	 * Restore the status dividers in frame color and write the date and facing in normal text.
	 */
	void drawStatusBar();
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
