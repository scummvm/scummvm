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

namespace MM {
namespace MM2 {
namespace Views {

class PlayPanels : public Graphics::Views::UIElement {
public:
	PlayPanels(Graphics::Views::UIElement *parent) : Graphics::Views::UIElement("PlayPanels", parent) {}

	void drawPlayScreenFrame();
	void drawPlayBorderJunctions();
	void drawPlayStatusSeparator();
	void drawPlayStatusSeparators();
	void drawPlayPartyList();
	void drawPlayIndoorSidePanel();
	void drawPlayStatusBar();
	void refreshStatus();
	void drawPlayDateAndFacing();
	void drawQuickReference();
	void drawCenteredPlayMessage(const char *text);
	void drawPressSpacePrompt();
	void drawEscToGoBackPrompt();
	void writeConditionName(byte condition);
	void showSpellCastError(byte index);
	void openSpellTextWindow(const byte *record);
	void restoreSpellTextWindow();
	void draw() override {}
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
