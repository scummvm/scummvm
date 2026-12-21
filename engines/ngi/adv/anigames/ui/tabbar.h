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


#ifndef NGI_ANIGAMES_UI_TABBAR_H
#define NGI_ANIGAMES_UI_TABBAR_H

#include "common/array.h"

#include "ngi/adv/anigames/ui/control.h"

namespace NGI {

namespace AniGames {

struct Picture;

// What a tab shows (vtable 46D6D4, 46D6EC): its width and the drawing at a place
class TabItem {
public:
	virtual ~TabItem() {}

	virtual int width() = 0;
	// the frame of an image tab is 1 for a tab that is not the current one
	virtual void draw(int x, int y, int frame) = 0;
};

// The text of a tab (TextItem_ctor 40F030)
class TextItem : public TabItem {
public:
	TextItem(FontData *font, const char *text);

	// TextItem_getHeight (40F1B0): the width of the text
	int width() override;
	// TextItem_draw (40F1C0)
	void draw(int x, int y, int frame) override;

private:
	Common::String _text;
	FontData *_font;
};

// The strip of an image of a tab (ImageItem_ctor 40F1F0)
class ImageItem : public TabItem {
public:
	ImageItem(Picture *picture, int frameHeight);

	int width() override;
	// ImageItem_draw (40F260)
	void draw(int x, int y, int frame) override;

private:
	Picture *_picture;
	int _frameHeight;
	int _stripTop = 0;
};

// The tabs over a page (TabBar_ctor 40C380, vtable 46D3F0)
class TabBar : public Widget {
public:
	explicit TabBar(Control *parent);
	// TabBar_deletingDtor (40C5B0): the tabs go
	~TabBar() override;

	// TabBar_paint (40C6A0)
	void paint() override;
	// TabBar_onLButtonDown (40C8D0)
	bool onLeftDown(const MouseEvent &event) override;

	// TabBar_addTextTab (40C930), TabBar_addImageTab (40CA70): the bar grows by the tab
	int addTextTab(const char *textKey);
	int addImageTab(int image, int frameHeight);
	// TabBar_setCurrent (40CBB0)
	bool setCurrent(int index);
	// TabBar_hitTab (40CBE0)
	int hitTab(const MouseEvent &event) const;

	int current() const { return _current; }
	uint tabs() const { return _items.size(); }

private:
	int addItem(TabItem *item);
	int tabWidth(uint index) const;

	int _last = 0;
	int _current = -1;
	Picture *_selectedRight;
	Picture *_selectedLeft;
	Picture *_idleRight;
	Picture *_idleLeft;
	Common::Array<TabItem *> _items;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
