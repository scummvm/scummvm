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

#ifndef DIRECTOR_VIDEOWORKS_WINDOW_H
#define DIRECTOR_VIDEOWORKS_WINDOW_H

#include "graphics/managed_surface.h"
#include "graphics/macgui/macwindow.h"

namespace Director {

class BitmapCastMember;

/**
 * A scroll bar of System 7 with a width of 16.
 * @param thumb			Its distance from the start of the bar
 * @param pressedArrow	-1 for the first one, 1 for the last one
 * @param pattern		The place of the bar in the pattern of its gray area
 */
void drawMacScrollBar(Graphics::ManagedSurface *surface, const Common::Rect &rect, bool vertical, int thumb, bool isEnabled, bool isActive, int pressedArrow = 0, const Common::Point &pattern = Common::Point());

/*
 * The window of the Touring Engine (VideoWorks II) in which users practice how to move, resize, scroll and
 * close a window. It looks like one of the Finder and shows a cast member. WINDOWSTYLE makes a new one,
 * a sprite with the action 9 shows it at its place, the action 10 of a frame hides it. There is only one,
 * and it stays when the movie changes. The movie does not learn what happens in it.
 */
class WindowVW : public Graphics::MacWindow {
public:
	WindowVW(Graphics::MacWindowManager *wm);

	/** A new window, hidden and empty. The numbers are for the line below the title. */
	void reset(int style, bool hasCloseBox, bool hasInfo, int items, int used, int available);
	void show(const Common::Rect &rect);
	void hide();
	void setMember(BitmapCastMember *member);

	bool draw(bool forceRedraw = false) override;
	bool draw(Graphics::ManagedSurface *g, bool forceRedraw = false) override { return MacWindow::draw(g, forceRedraw); }
	void resize(int w, int h) override;
	bool processEvent(Common::Event &event) override;
	bool hasAllFocus() override { return MacWindow::hasAllFocus() || _part != kPartNone; }

private:
	enum Part {
		kPartNone,
		kPartLineBack,
		kPartLineForward,
		kPartPageBack,
		kPartPageForward,
		kPartThumb
	};

	struct ScrollBar {
		int value = 0, max = 0;
		int page = 0;
		bool active = false;
	};

	Common::Rect getContentRect() const;
	Common::Rect getBarRect(bool vertical) const;
	int getThumbPos(bool vertical) const;
	Part getPart(bool vertical, int pos) const;
	void updatePages();
	void updateRanges();
	void scrollStep();
	void drawInfo();
	void drawScrollBar(bool vertical);
	void drawSizeBox();

	Graphics::ManagedSurface _picture;	// Of the member
	Common::Rect _pictureRect;			// Its place in the scrolled area
	Common::Point _areaSize;

	bool _hasScrollBars = false;
	bool _hasCloseBox = false;
	bool _hasInfo = false;
	int _info[3] = { 0, 0, 0 };

	ScrollBar _bars[2];					// Horizontal and vertical
	Part _part = kPartNone;				// Under the pressed button
	bool _partVertical = false;
	int _thumbOffset = 0;
	uint32 _nextStep = 0;
	bool _closing = false;
};

} // End of namespace Director

#endif
