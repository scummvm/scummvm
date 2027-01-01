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

#include "common/hash-str.h"
#include "common/hashmap.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/window.h"
#include "director/castmember/xtra.h"
#include "director/castmember/digitalvideo.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/xtras-cast/assetxtra.h"
#include "director/lingo/xtras-cast/buttonxtra.h"
#include "director/lingo/xtras-cast/cursorxtra.h"
#include "director/lingo/xtras-cast/fontxtra.h"
#include "director/lingo/xtras-cast/mixerxtra.h"
#include "director/lingo/xtras-cast/popmenuxtra.h"
#ifdef USE_DIRECTOR_3D
#include "director/lingo/xtras-cast/havokxtra.h"
#include "director/lingo/xtras-cast/physicsxtra.h"
#include "director/lingo/xtras-cast/shockwave3dxtra.h"
#endif
#include "director/lingo/xtras-cast/textxtra.h"

namespace Director {

struct XtraCastMemberProto {
	const char *symbol;
	int version;	// Of the first Director in which new() knows it
	CastMember *(*promote)(Cast *cast, uint16 castId, XtraCastMember *xtra);
};

static const XtraCastMemberProto xtraCastMemberProtos[] = {
	{ "ActiveX", 600, nullptr },	// See lingo/xtras/a/activex.cpp
	{ "animGif", 700, AssetXtra::createCastMember },
	{ "btned", 600, ButtonXtra::createCastMember },
	{ "cursor", 700, CursorXtra::createCastMember },
	{ "DMStars", 500, nullptr },	// See lingo/xtras/d/dmstars.cpp
	{ "DMWaves", 500, nullptr },	// See lingo/xtras/d/dmwaves.cpp
	{ "DVD", 1000, AssetXtra::createCastMember },
	{ "flash", 700, AssetXtra::createCastMember },
	{ "flashComponent", 900, AssetXtra::createCastMember },
	{ "f4v", 1150, AssetXtra::createCastMember },
	{ "flv", 1150, AssetXtra::createCastMember },
#ifdef USE_DIRECTOR_3D
	{ "havok", 850, HavokXtra::createCastMember },
	{ "Physics", 1100, PhysicsXtra::createCastMember },
#else
	{ "havok", 850, nullptr },
	{ "Physics", 1100, nullptr },
#endif
	{ "Mixer", 1150, MixerXtra::createCastMember },
	{ "mp4", 1150, AssetXtra::createCastMember },
	{ "PopMenu", 500, PopMenuXtra::createCastMember },
	{ "quickTimeMedia", 700, DigitalVideoCastMember::createFromXtra },
	{ "realMedia", 850, AssetXtra::createCastMember },
#ifdef USE_DIRECTOR_3D
	{ "shockwave3d", 850, Shockwave3DXtra::createCastMember },
#endif
	{ "swa", 600, AssetXtra::createCastMember },
	{ "text", 700, TextXtra::createCastMember },
	{ "vectorShape", 700, AssetXtra::createCastMember },
	{ "font", 700, FontXtra::createCastMember },
	{ "windowsMedia", 1000, AssetXtra::createCastMember },
	{ nullptr, 0, nullptr },
};

static const XtraCastMemberProto *findXtraCastMemberProto(const Common::String &symbol) {
	static Common::HashMap<Common::String, const XtraCastMemberProto *, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> map;

	if (map.empty()) {
		for (const XtraCastMemberProto *p = xtraCastMemberProtos; p->symbol; p++)
			map.setVal(p->symbol, p);
	}

	if (map.contains(symbol))
		return map.getVal(symbol);
	return nullptr;
}

XtraWidget::XtraWidget(const Common::Rect &bbox)
		: Graphics::MacWidget(g_director->getCurrentWindow()->getMacWindow(), bbox.left, bbox.top, bbox.width(), bbox.height(), g_director->_wm, false) {
}

XtraWidget::~XtraWidget() {
	delete _mask;
}

void XtraWidget::createMask() {
	_mask = new Graphics::ManagedSurface(_dims.width(), _dims.height(), Graphics::PixelFormat::createFormatCLUT8());
}

XtraCastMember::XtraCastMember(Cast *cast, uint16 castId, Common::SeekableReadStreamEndian &stream, uint16 version)
		: CastMember(cast, castId, stream) {
	_type = kCastXtra;

	if (debugChannelSet(5, kDebugLoading)) {
		stream.hexdump(stream.size());
	}

	CastMemberInfo *ci = getInfo();

	if (ci && ci->isExternal) {
		warning("STUB: XtraCastMember::XtraCastMember(): External Xtra cast member %d ('%s', display name '%s') not yet supported for version v%d (%d)",
				castId, ci->name.c_str(), ci->xtraDisplayName.c_str(), humanVersion(_cast->_version), _cast->_version);
		return;
	}

	uint32 symbolLen = stream.readUint32BE();
	_xtraSymbol = stream.readString(0, symbolLen);
	uint32 xtraDataLen = stream.readUint32BE();
	xtraDataLen = MIN<int>(xtraDataLen, (int)(stream.size() - stream.pos()));
	_xtraData = Common::Array<byte>(xtraDataLen);
	stream.read(_xtraData.data(), xtraDataLen);

	debugC(3, kDebugLoading, "  XtraCastMember: xtraSymbol: '%s', xtraDataLen: %d", _xtraSymbol.c_str(), xtraDataLen);

	if (debugChannelSet(5, kDebugLoading)) {
		Common::hexdump(_xtraData.data(), xtraDataLen);
	}

#ifndef USE_DIRECTOR_3D
	if (_xtraSymbol.equalsIgnoreCase("shockwave3d")) {
		warning("XtraCastMember::XtraCastMember(): 3D cast member %d is not shown, this build has neither TinyGL nor OpenGL", castId);
		return;
	}
#endif

	const XtraCastMemberProto *p = findXtraCastMemberProto(_xtraSymbol);
	if (!p || !p->promote)
		warning("STUB: XtraCastMember::XtraCastMember(): Xtra '%s' cast member %d not yet supported for version v%d (%d)",
				_xtraSymbol.c_str(), castId, humanVersion(_cast->_version), _cast->_version);
}

XtraCastMember::XtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source)
		: CastMember(cast, castId), _xtraSymbol(source._xtraSymbol), _xtraData(source._xtraData) {
	_type = kCastXtra;
	if (cast == source._cast)
		_children = source._children;
}

XtraCastMember::XtraCastMember(Cast *cast, uint16 castId, const Common::String &symbol)
		: CastMember(cast, castId), _xtraSymbol(symbol) {
	_type = kCastXtra;
}

CastMember *XtraCastMember::create(Cast *cast, uint16 castId, const Common::String &symbol) {
	const XtraCastMemberProto *p = findXtraCastMemberProto(symbol);
	if (!p || g_director->getVersion() < p->version)
		return nullptr;

	// Director 10 does not have it anymore, but games can bring it
	if (g_director->getVersion() >= 1000 && symbol.equalsIgnoreCase("havok") && !g_lingo->_openXLibs.contains("Havok"))
		return nullptr;
	if (!p->promote)
		warning("STUB: XtraCastMember::create(): A %s member has no properties of its own yet", p->symbol);
	return promote(cast, castId, new XtraCastMember(cast, castId, p->symbol));
}

CastMember *XtraCastMember::promote(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	// Lookup the Xtra and instantiate it if registered
	const XtraCastMemberProto *p = findXtraCastMemberProto(xtra->_xtraSymbol);
	if (!p || !p->promote)
		return xtra;
	CastMember *promoted = p->promote(cast, castId, xtra);
	delete xtra;
	return promoted;
}

bool XtraCastMember::hasField(int field) {
	switch (field) {
	case kTheCuePointNames:		// D6
	case kTheCuePointTimes:		// D6
	case kTheCurrentTime:		// D6
	case kTheMediaBusy:			// D6, undocumented
		return true;
	default:
		break;
	}
	return CastMember::hasField(field);
}

Datum XtraCastMember::getField(int field) {
	Datum d;

	switch (field) {
	case kTheCuePointNames:
	case kTheCuePointTimes:
		// Shockwave Audio streams have them
		warning("STUB: XtraCastMember::getField(): The cue points of cast member %d", _castId);
		d.type = ARRAY;
		d.u.farr = new FArray;
		break;

	case kTheCastType:
	case kTheType:
		d = _xtraSymbol.empty() ? Common::String(castType2str(_type)) : _xtraSymbol;
		d.type = SYMBOL;
		break;

	default:
		d = CastMember::getField(field);
		break;
	}

	return d;
}

void XtraCastMember::setField(int field, const Datum &d) {
	switch (field) {
	default:
		break;
	}

	CastMember::setField(field, d);
}

Common::String XtraCastMember::formatInfo() {
	return Common::String::format("Xtra");
}

bool XtraCastMember::canWriteCastData() {
	// External members never parse their envelope (see the constructor)
	return _cast->_version >= kFileVer500 && !_xtraSymbol.empty();
}

void XtraCastMember::writeCastData(Common::SeekableWriteStream *writeStream) {
	updateXtraData();
	writeStream->writeUint32BE(_xtraSymbol.size());
	writeStream->write(_xtraSymbol.c_str(), _xtraSymbol.size());
	writeStream->writeUint32BE(_xtraData.size());
	writeStream->write(_xtraData.data(), _xtraData.size());
}

} // End of namespace Director
