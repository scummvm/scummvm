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

class DirtyRegionServices {
public:
	virtual ~DirtyRegionServices() {}

	virtual void copyPlayView() = 0;

	virtual void drawPartyList() = 0;

	virtual void drawPlayView() = 0;

	virtual void drawStatusBar() = 0;

	virtual void drawStatusSeparator() = 0;

	bool redrawRegions(byte *resident, uint residentSize);

	virtual void reloadMapResources() = 0;

	virtual void resetViewport() = 0;

	virtual void setTextColor(byte color) = 0;
};

class PlayPanelsView : public Graphics::Views::UIElement {
public:
	enum class Frame { initial, full, partial };

	PlayPanelsView(Graphics::Views::UIElement *parent) : Graphics::Views::UIElement("PlayPanels", parent) {}

	void draw() override;

	void drawCenteredPlayMessage(const char *text);

	void drawEscToGoBackPrompt();

	void drawPlayBorderJunctions();

	void drawPlayPartyList();

	void drawPlayScreenFrame();

	void drawPlayStatusSeparator();

	void drawPlayStatusSeparators();

	void drawPressSpacePrompt();

	void drawQuickReference();

	void drawSpellCastError(byte index);

	void prepareFrame(Frame frame);

	void redrawDate();

	void redrawSidePanel();

	void redrawStatus();

	void refreshStatus();

	void selectPanel(Data::PlayPanelMode mode, bool refreshStatus = false);

	void writeConditionName(byte condition);

private:
	enum class Paint { none, frame, side, status, date };
	Frame _frame = Frame::initial;
	Paint _paint = Paint::none;

	void drawDateAndFacing();

	void drawOptionsPanel();

	void drawProtectionPanel();

	void drawStatusBar();
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
