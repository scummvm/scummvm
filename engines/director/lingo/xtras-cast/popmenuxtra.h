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

#ifndef DIRECTOR_LINGO_XTRAS_CAST_POPMENUXTRA_H
#define DIRECTOR_LINGO_XTRAS_CAST_POPMENUXTRA_H

#include "director/castmember/xtra.h"

namespace Graphics {
struct MacMenuSubMenu;
class MacPopUp;
}

namespace Director {

namespace PopMenuXtra {

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra);

struct MenuItem {
	Common::String text;		// "-" is a line
	bool isEnabled = true;
	int markType = 0;
	int style = 0;
	char shortcut = 0;
	Common::Array<MenuItem> items;	// Of its submenu
};

typedef Common::Array<MenuItem> MenuItems;

} // End of namespace PopMenuXtra

// PopMenu Xtra 3.0, later named Popup Xtra 3.1: a menu which opens when its sprite is pressed
class PopMenuXtraCastMember : public XtraCastMember {
public:
	PopMenuXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source);

	CastMember *duplicate(Cast *cast, uint16 castId) override;

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	bool hasField(int field) override;
	Datum getField(int field) override;
	void setField(int field, const Datum &value) override;
	Symbol getMethod(const Common::String &methodName) override;

	Common::Point getRegistrationOffset() override;
	Common::Point getRegistrationOffset(int16 currentWidth, int16 currentHeight) override { return scaleRegistrationOffset(currentWidth, currentHeight); }
	Graphics::MacWidget *createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) override;
	bool handleMouse(Channel *channel, const Common::Point &pos, bool isDown) override;

	Common::String formatInfo() override;

	Datum callMethod(const Common::Array<Datum> &args);

protected:
	void updateXtraData() override;

private:
	void readData();
	void setMenu(const Common::String &menu) { _items = parseMenu(menu); }
	Common::String getMenu() const;
	PopMenuXtra::MenuItems parseMenu(const Common::String &menu) const;
	bool refreshMenu();
	PopMenuXtra::MenuItem *findItem(const Common::String &spec, PopMenuXtra::MenuItems *&menu, uint &index);
	void addToMenu(Graphics::MacPopUp &popUp, Graphics::MacMenuSubMenu *menu, const PopMenuXtra::MenuItems &items) const;
	bool open(const Common::Point &pos);
	bool selectItem(const Common::String &spec);
	void sendSelection(int spriteId);
	uint16 getFontSize(uint16 fontId) const;
	void fitToText();
	Common::String &getFontName();
	uint32 &getFontHeight();

	Common::String _method;
	bool _isVersion31 = false;
	PopMenuXtra::MenuItems _items;
	CastMemberID _menuField;
	Common::String _displayText;
	Common::String _selectedSpec;
	Common::String _selectedText;
	bool _isAutoMark = true;
	bool _isAutoText = true;
	bool _isAutoAlign = false;
	bool _trapsEvents = true;
	bool _isAutoRedraw = true;
	uint32 _indicator = 0;
	uint32 _look = 2;
	uint32 _location = 2;
	uint32 _markType = 1;
	uint32 _foreColor = 0;			// Like in the file: red in the lowest byte
	uint32 _backColor = 0xffffff;
	Common::String _windowsFont = "System";
	Common::String _macFont = "Chicago";
	uint32 _windowsFontHeight = 16;
	uint32 _macFontSize = 12;
};

} // End of namespace Director

#endif
