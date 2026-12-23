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

#ifndef DIRECTOR_LINGO_XTRAS_CAST_TEXTXTRA_H
#define DIRECTOR_LINGO_XTRAS_CAST_TEXTXTRA_H

#include "common/array.h"
#include "common/rect.h"
#include "common/str.h"
#include "common/ustr.h"

#include "director/castmember/castmember.h"
#include "director/types.h"
#ifdef USE_DIRECTOR_3D
#include "director/w3d/w3d.h"
#endif

namespace Director {

class XtraCastMember;

namespace TextXtra {

// The first character of a style, and what it looks like
struct StyleRun {
	uint start = 0;
	Common::String font;
	int size = 12;
	byte slant = 0;		// MacFont style bits
	uint16 color[3] = { 0, 0, 0 };
};

struct Document {
	Common::String text;
	Common::Array<StyleRun> styles;		// Sorted, at least one
	int alignment = 0;					// Graphics::TextAlign
	int lineHeight = 0;					// 0 if it depends on the font
};

// The characters of a line, and its size
struct Line {
	uint start, end;
	float width;
	int ascent, height;
};

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra);
bool decodeXMED(const Common::Array<byte> &data, Document &document);
bool parseXtraData(const Common::Array<byte> &data, Common::Rect &rect);

} // End of namespace TextXtra

// "Text" Asset Xtra cast member (D7+), display-only in the Projector.
// Successor of the RTE rich text pipeline: both serialize Hermes-Paige
// documents (https://github.com/nmatavka/Hermes-Paige), RTE as binary
// chunks, this one as an ASCII-hex encoded 'XMED' child resource.
class TextXtraCastMember : public CastMember {
public:
	TextXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source);
	TextXtraCastMember(Cast *cast, uint16 castId, TextXtraCastMember &source);

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new TextXtraCastMember(cast, castId, *this)); }

	void load() override;

	Graphics::MacWidget *createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) override;

	Graphics::Surface *getRGBImage() override;
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	bool hasField(int field) override;
#ifdef USE_DIRECTOR_3D
	Symbol getMethod(const Common::String &methodName) override;
#endif
	Datum getField(int field) override;
	void setField(int field, const Datum &value) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;

	Common::String formatInfo() override;

#ifdef USE_DIRECTOR_3D
	// The characters as they are placed in the member, y goes up from the bottom
	Common::Array<W3DGlyph> getGlyphs();
#endif

	Common::U32String _text;

private:
	Common::U32String getFormattedText(bool isBlack = false) const;

	void updateHeight();
	void setTextModified();
	// Also gets the font of each character
	Common::Array<TextXtra::Line> getLines(Common::Array<const Graphics::Font *> &fonts, bool hasOutlines) const;

	Common::Array<TextXtra::StyleRun> _styles;
	int _alignment = 0;
	int _lineHeight = 0;
	int _boxType = 0;			// See boxTypeNames, the height only follows the text with the first one
};

} // End of namespace Director

#endif
