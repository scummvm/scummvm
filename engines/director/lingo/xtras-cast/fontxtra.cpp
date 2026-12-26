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

#include "common/memstream.h"
#include "common/ptr.h"

#include "graphics/fonts/pfr.h"
#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/cast.h"
#include "director/castmember/xtra.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/xtras-cast/fontxtra.h"

namespace Director {

namespace FontXtra {

bool parseXtraData(const Common::Array<byte> &data, Info &info) {
	Common::MemoryReadStream stream(data.data(), data.size());
	if (data.size() < 16 || stream.readUint32BE() != 1)	// Version
		return false;

	stream.skip(4);	// Size
	info.style = stream.readUint32BE() & 3;	// The highest bit is for fonts which were embedded in Windows
	uint32 count = stream.readUint32BE();
	if (count > (data.size() - 16) / 2)
		return false;
	while (count--)
		info.bitmapSizes.push_back(stream.readUint16BE());

	// New members have no names
	info.name = stream.readString();
	info.originalName = stream.readString();
	info.characterSet = stream.readString();
	return true;
}

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	return new FontXtraCastMember(cast, castId, *xtra);
}

} // End of namespace FontXtra

FontXtraCastMember::FontXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source)
		: CastMember(cast, castId) {
	_type = kCastXtra;

	// A new member has no data
	if (!source.getXtraData().empty() && !FontXtra::parseXtraData(source.getXtraData(), _info))
		warning("FontXtraCastMember: failed to parse %d-byte font payload for cast member %d", source.getXtraData().size(), castId);
	debugC(3, kDebugLoading, "FontXtraCastMember: '%s', made from '%s', style: %d, bitmap sizes: %d",
			_info.name.c_str(), _info.originalName.c_str(), _info.style, _info.bitmapSizes.size());
}

FontXtraCastMember::FontXtraCastMember(Cast *cast, uint16 castId, FontXtraCastMember &source)
		: CastMember(cast, castId), _info(source._info), _data(source._data) {
	_type = kCastXtra;
	if (cast == source._cast)
		_children = source._children;
	load();
}

FontXtraCastMember::~FontXtraCastMember() {
	removeFont();
}

// The font has to be there for all texts, also if nothing asks for its member
void FontXtraCastMember::load() {
	if (_loaded)
		return;
	_loaded = true;

	for (auto &it : _children) {
		if (_data || it.tag != MKTAG('X', 'M', 'E', 'D') || !_cast->getArchive()->hasResource(it.tag, it.index))
			continue;
		Common::ScopedPtr<Common::SeekableReadStreamEndian> stream(_cast->getArchive()->getResource(it.tag, it.index));
		_data.reset(new Common::Array<byte>(stream->size()));
		stream->read(_data->data(), _data->size());
	}
	if (!_data)
		return;

	Common::MemoryReadStream stream(_data->data(), _data->size());
	Common::SeekableReadStream *ttf = Graphics::convertPFRToTTF(stream);
	if (ttf)
		_fontNumber = g_director->_wm->_fontMan->addEmbeddedFont(_info.name, _info.originalName, getSlant(), _info.bitmapSizes, ttf);
	else
		warning("FontXtraCastMember::load(): The font '%s' of member %d is broken", _info.name.c_str(), _castId);
}

void FontXtraCastMember::removeFont() {
	if (_fontNumber != -1)
		g_director->_wm->_fontMan->removeEmbeddedFont(_fontNumber);
	_fontNumber = -1;
}

int FontXtraCastMember::getSlant() const {
	return (_info.style & 1 ? Graphics::kMacFontBold : 0) | (_info.style & 2 ? Graphics::kMacFontItalic : 0);
}

bool FontXtraCastMember::isFontProp(const Common::String &propName) {
	static const char *const names[] = { "bitmapSizes", "characterSet", "font", "fontStyle", "originalFont" };
	for (const char *name : names)
		if (propName.equalsIgnoreCase(name))
			return true;
	return false;
}

bool FontXtraCastMember::hasProp(const Common::String &propName) {
	return isFontProp(propName) || CastMember::hasProp(propName);
}

Datum FontXtraCastMember::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("characterSet"))
		return _info.characterSet;
	if (propName.equalsIgnoreCase("font"))
		return _info.name;
	if (propName.equalsIgnoreCase("originalFont"))
		return _info.originalName;

	if (propName.equalsIgnoreCase("bitmapSizes")) {
		if (_info.bitmapSizes.empty())
			return Datum();
		Datum sizes;
		sizes.type = ARRAY;
		sizes.u.farr = new FArray;
		for (uint i = _info.bitmapSizes.size(); i > 0; i--)
			sizes.u.farr->arr.push_back(Datum((int)_info.bitmapSizes[i - 1]));
		return sizes;
	}

	if (propName.equalsIgnoreCase("fontStyle")) {
		static const char *const names[] = { "bold", "italic" };
		Datum styles;
		styles.type = ARRAY;
		styles.u.farr = new FArray;
		for (int i = 0; i < 2; i++) {
			if (_info.style & (1 << i)) {
				Datum name(names[i]);
				name.type = SYMBOL;
				styles.u.farr->arr.push_back(name);
			}
		}
		if (styles.u.farr->arr.empty()) {
			Datum name("plain");
			name.type = SYMBOL;
			styles.u.farr->arr.push_back(name);
		}
		return styles;
	}

	return CastMember::getProp(propName);
}

void FontXtraCastMember::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (!isFontProp(propName)) {
		CastMember::setProp(propName, value, force);
		return;
	}

	if (!propName.equalsIgnoreCase("font")) {
		g_lingo->lingoError("Cannot set this property");
		return;
	}
	if (value.type != STRING) {
		g_lingo->lingoError("Wrong type");
		return;
	}
	removeFont();
	_info.name = value.asString();
	_loaded = false;
	load();
}

bool FontXtraCastMember::hasField(int field) {
	return field == kTheTextFont || CastMember::hasField(field);
}

Datum FontXtraCastMember::getField(int field) {
	switch (field) {
	case kTheCastType:
	case kTheType: {
		Datum type("font");
		type.type = SYMBOL;
		return type;
	}
	case kTheTextFont:
		return getProp("font");
	default:
		return CastMember::getField(field);
	}
}

void FontXtraCastMember::setField(int field, const Datum &value) {
	if (field == kTheTextFont)
		setProp("font", value);
	else
		CastMember::setField(field, value);
}

Common::String FontXtraCastMember::formatInfo() {
	return Common::String::format("font Xtra: '%s', made from '%s', style: %d", _info.name.c_str(), _info.originalName.c_str(), _info.style);
}

} // End of namespace Director
