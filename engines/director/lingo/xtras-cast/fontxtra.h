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

#ifndef DIRECTOR_LINGO_XTRAS_CAST_FONTXTRA_H
#define DIRECTOR_LINGO_XTRAS_CAST_FONTXTRA_H

#include "common/array.h"
#include "common/ptr.h"

#include "director/castmember/castmember.h"

namespace Director {

class XtraCastMember;

namespace FontXtra {

struct Info {
	uint32 style = 0;		// 1: bold, 2: italic
	Common::Array<uint16> bitmapSizes;
	Common::String name;
	Common::String originalName;
	Common::String characterSet;	// Empty for all characters
};

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra);
bool parseXtraData(const Common::Array<byte> &data, Info &info);
void b_recordFont(int nargs);

} // End of namespace FontXtra

// "Font" Asset Xtra cast member (D7+): a font for the texts of the movie
class FontXtraCastMember : public CastMember {
public:
	FontXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source);
	FontXtraCastMember(Cast *cast, uint16 castId, FontXtraCastMember &source);
	~FontXtraCastMember() override;

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new FontXtraCastMember(cast, castId, *this)); }

	// Makes it from a font of the system. Returns false if there is none of this name
	bool record(const FontXtra::Info &info);

	void load() override;
	void unload() override {}	// The texts still need it

	bool canWriteCastData() override;

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	bool hasField(int field) override;
	Datum getField(int field) override;
	void setField(int field, const Datum &value) override;

	Common::String formatInfo() override;

private:
	static bool isFontProp(const Common::String &propName);
	int getSlant() const;
	void removeFont();

	FontXtra::Info _info;
	Common::SharedPtr<Common::Array<byte>> _data;	// The font, also for the copies of the member
	bool _isRecorded = false;
	int _fontNumber = -1;	// Of the font manager
};

} // End of namespace Director

#endif
