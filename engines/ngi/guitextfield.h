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

#ifndef NGI_GUITEXTFIELD_H
#define NGI_GUITEXTFIELD_H

#include "ngi/guimanager.h"

namespace NGI {

/** CGuiTextField (0x98 bytes): a line the player edits; the XML constructor is D14 step 11 */
class GuiTextField : public GuiText {
	friend struct XmlCheck;

public:
	/** The defaults of the attributes of CGuiTextField::CGuiTextField (103840) */
	explicit GuiTextField(Scene &scene);

	void render(Graphics::ManagedSurface &target, const Vector2 &scroll) const override;
	bool update(uint32 elapsed) override;
	void onKeyDown(uint32 key) override;
	void onChar(uint16 ch) override;
	bool hit(Common::Point pos) const override;
	bool onMouseMove(Common::Point pos) override;
	bool onMouseLKeyDown(Common::Point pos) override;
	bool onMouseRKeyDown(Common::Point pos) override;
	bool onMouseLKeyUp(Common::Point pos) override;
	bool onMouseRKeyUp(Common::Point pos) override;
	void setText(const Common::String &id) override;
	void addText(const Common::String &text) override;
	void setFont(const BitmapFont *font) override;

private:
	/** CGuiTextField::SetActiveChar (100CA4): the cursor goes before this character */
	void setActiveChar(int index);

	bool _numeric = false; // +89: only digits and the dot
	bool _editing = false; // +90
	bool _cursorVisible = true; // +91
	XmlColor _cursorColor; // +92, the original keeps it as a r g b
	int _activeChar = -1; // +108
	int _limit = 10; // +112
	float _cursorOffsetX = 0; // +116
	float _cursorOffsetY = 0; // +120
	float _cursorWidth = 0; // +124
	float _cursorHeight = 0; // +128
	float _cursorX = 0; // +132
	float _cursorY = 0; // +136
	int _blinkTime = 0; // +140
	int _blinkPeriod = 500; // +144
	int _spacing = 2; // +148
};

} // End of namespace NGI

#endif // NGI_GUITEXTFIELD_H
