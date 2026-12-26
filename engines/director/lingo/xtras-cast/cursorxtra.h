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

#ifndef DIRECTOR_LINGO_XTRAS_CAST_CURSORXTRA_H
#define DIRECTOR_LINGO_XTRAS_CAST_CURSORXTRA_H

#include "common/array.h"
#include "common/rect.h"

#include "director/castmember/xtra.h"

namespace Director {

namespace CursorXtra {

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra);

} // End of namespace CursorXtra

// "Cursor" Asset Xtra cast member (D6+): a custom (possibly animated)
// cursor built from bitmap cast members.
class CursorXtraCastMember : public XtraCastMember {
public:
	CursorXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source);
	CursorXtraCastMember(Cast *cast, uint16 castId, CursorXtraCastMember &source);

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new CursorXtraCastMember(cast, castId, *this)); }

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;

	Common::Point getRegistrationOffset() override { return Common::Point(16, 16); }
	Common::Point getRegistrationOffset(int16 currentWidth, int16 currentHeight) override { return scaleRegistrationOffset(currentWidth, currentHeight); }
	Graphics::MacWidget *createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) override;

	Common::String formatInfo() override;

	// The bitmaps, one for each frame
	const Common::Array<CastMemberID> &getMembers();

	int _size = 16;
	int _interval = 100;	// Of the frames in milliseconds, or -1
	bool _autoMask = true;	// White is transparent
	Common::Point _hotspot;

protected:
	void updateXtraData() override;

private:
	bool readData();

	Common::Array<CastMemberID> _members;
	// How the file names them. Empty as soon as they are found.
	Common::Array<Common::Array<byte> > _memberGuids;
	bool _isXtraDataOld = false;
};

} // End of namespace Director

#endif
