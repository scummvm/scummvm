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

#ifndef DIRECTOR_LINGO_XTRAS_CAST_BUTTONXTRA_H
#define DIRECTOR_LINGO_XTRAS_CAST_BUTTONXTRA_H

#include "common/ptr.h"

#include "director/picture.h"
#include "director/castmember/xtra.h"

namespace Director {

class RTE2;

namespace ButtonXtra {

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra);

// Of a sprite. The first three start with the values of the member.
struct ButtonState : public XtraSpriteState {
	bool behavesLikeToggle = false;
	bool isEnabled = true;
	bool isToggled = false;
	bool isTracking = false;	// Since the mouse was pressed on it
	int image = 1;
};

} // End of namespace ButtonXtra

// "Custom Button" cast member (D6 and D6.5): pictures for each state of a button, and a label
class ButtonXtraCastMember : public XtraCastMember {
public:
	ButtonXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source);
	ButtonXtraCastMember(Cast *cast, uint16 castId, ButtonXtraCastMember &source);

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new ButtonXtraCastMember(cast, castId, *this)); }

	void load() override;

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	bool hasField(int field) override;
	Datum getField(int field) override;
	void setField(int field, const Datum &value) override;
	bool hasSpriteProp(const Common::String &propName) override;
	Datum getSpriteProp(int spriteId, const Common::String &propName) override;
	void setSpriteProp(int spriteId, const Common::String &propName, const Datum &value) override;
	Symbol getMethod(const Common::String &methodName) override;

	Common::Point getRegistrationOffset() override;
	Common::Point getRegistrationOffset(int16 currentWidth, int16 currentHeight) override { return scaleRegistrationOffset(currentWidth, currentHeight); }
	Graphics::MacWidget *createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) override;
	bool handleMouse(Channel *channel, const Common::Point &pos, bool isDown) override;
	void runEvents() override;

	Common::String formatInfo() override;

	bool setImage(const Common::String &name, const CastMemberID &source);
	bool getImage(const Common::String &name, const CastMemberID &target);

protected:
	void updateXtraData() override;

private:
	static const uint kImageCount = 8;

	void readData();
	Picture *findImage(int number);
	Common::Rect getImageRect(int number, const Common::Rect &bbox);
	ButtonXtra::ButtonState &getState(Channel *channel);
	void show(Channel *channel, int firstImage);

	Common::String _label;
	bool _behavesLikeToggle = false;
	bool _isEnabled = true;
	bool _initialToggleState = false;
	bool _preRenderLabel = false;

	Common::SharedPtr<Picture> _images[kImageCount];
	Common::SharedPtr<RTE2> _labelPicture;
	byte _labelColor[3] = {};
};

} // End of namespace Director

#endif
