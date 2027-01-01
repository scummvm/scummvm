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

#include "common/endian.h"
#include "common/memstream.h"
#include "common/system.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/castmember/xtra.h"
#include "director/lingo/lingo.h"
#include "director/lingo/xtras-cast/cursorxtra.h"

namespace Director {

namespace CursorXtra {

static const char *const props[] = { "autoMask", "castMemberList", "cursorSize", "hotSpot", "interval", nullptr };	// regPoint is read-only

static const uint kGuidSize = 16;
static const uint kHeaderSize = 40;

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	return new CursorXtraCastMember(cast, castId, *xtra);
}

} // End of namespace CursorXtra

using namespace CursorXtra;

CursorXtraCastMember::CursorXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source)
		: XtraCastMember(cast, castId, source) {
	_initialRect = Common::Rect(32, 32);
	if (_xtraData.empty())
		_isXtraDataOld = true;
	else if (!readData())
		warning("CursorXtraCastMember: failed to parse %d-byte cursor payload for cast member %d", _xtraData.size(), castId);
}

CursorXtraCastMember::CursorXtraCastMember(Cast *cast, uint16 castId, CursorXtraCastMember &source)
		: XtraCastMember(cast, castId, source) {
	_initialRect = source._initialRect;
	_size = source._size;
	_interval = source._interval;
	_autoMask = source._autoMask;
	_hotspot = source._hotspot;
	_members = source._members;
	_memberGuids = source._memberGuids;
	_isXtraDataOld = source._isXtraDataOld;
}

// Big endian numbers: the size of the data, 3 for the version, the size, the
// interval, the auto mask, the hotspot, the number of bitmaps and their GUIDs
bool CursorXtraCastMember::readData() {
	Common::MemoryReadStream stream(_xtraData.data(), _xtraData.size());
	if (_xtraData.size() < kHeaderSize || stream.readUint32BE() != _xtraData.size())
		return false;

	stream.skip(12);
	_size = stream.readSint32BE();
	_interval = stream.readSint32BE();
	_autoMask = stream.readSint32BE() != 0;
	_hotspot.x = stream.readSint32BE();
	_hotspot.y = stream.readSint32BE();

	const uint count = stream.readUint32BE();
	if (count > (_xtraData.size() - kHeaderSize) / kGuidSize)
		return false;
	for (uint i = 0; i < count; i++)
		_memberGuids.push_back(Common::Array<byte>(&_xtraData[kHeaderSize + i * kGuidSize], kGuidSize));
	debugC(3, kDebugLoading, "CursorXtraCastMember: %s", formatInfo().c_str());

	return true;
}

const Common::Array<CastMemberID> &CursorXtraCastMember::getMembers() {
	Movie *movie = g_director->getCurrentMovie();
	for (const auto &guid : _memberGuids) {
		CastMemberID id;
		for (auto &it : *movie->getCasts())
			for (auto &member : *it._value->_loadedCast)
				if (member._value->getInfo() && !memcmp(member._value->getInfo()->guid, guid.data(), kGuidSize))
					id = CastMemberID(member._key, it._value->_castLibID);
		if (id.isNull())
			warning("CursorXtraCastMember: A bitmap of the cursor cast member %d is missing", _castId);
		else
			_members.push_back(id);
	}

	_memberGuids.clear();

	return _members;
}

// A new member has no GUID yet
static void createGuid(const CastMemberID &id) {
	CastMember *member = g_director->getCurrentMovie()->getCastMember(id);
	CastMemberInfo *info = member ? member->getInfo() : nullptr;
	if (!info)
		return;
	for (uint i = 0; i < kGuidSize; i++)
		if (info->guid[i])
			return;

	WRITE_BE_UINT32(&info->guid[0], MKTAG('S', 'V', 'M', ' '));
	WRITE_BE_UINT32(&info->guid[4], g_system->getMillis());
	WRITE_BE_UINT32(&info->guid[8], id.castLib);
	WRITE_BE_UINT32(&info->guid[12], id.member);
	info->count = MAX<int>(info->count, 16);
	member->setModified(true);
}

void CursorXtraCastMember::updateXtraData() {
	if (!_isXtraDataOld)
		return;
	_isXtraDataOld = false;

	Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
	getMembers();
	stream.writeUint32BE(kHeaderSize + _members.size() * kGuidSize);
	stream.writeUint32BE(1);
	stream.writeUint32BE(0);
	stream.writeUint32BE(0);
	stream.writeSint32BE(_size);
	stream.writeSint32BE(_interval);
	stream.writeSint32BE(_autoMask);
	stream.writeSint32BE(_hotspot.x);
	stream.writeSint32BE(_hotspot.y);
	stream.writeUint32BE(_members.size());

	for (const auto &id : _members) {
		byte guid[kGuidSize] = {};
		CastMember *member = g_director->getCurrentMovie()->getCastMember(id);
		CastMemberInfo *info = member ? member->getInfo() : nullptr;
		if (info)
			memcpy(guid, info->guid, kGuidSize);
		stream.write(guid, kGuidSize);
	}

	_xtraData = Common::Array<byte>(stream.getData(), stream.size());
}

static bool isProp(const Common::String &propName) {
	for (const char *const *prop = props; *prop; prop++)
		if (propName.equalsIgnoreCase(*prop))
			return true;
	return false;
}

bool CursorXtraCastMember::hasProp(const Common::String &propName) {
	return isProp(propName) || propName.equalsIgnoreCase("regPoint") || XtraCastMember::hasProp(propName);
}

Datum CursorXtraCastMember::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("regPoint"))
		return Datum(getRegistrationOffset());
	if (propName.equalsIgnoreCase("autoMask"))
		return Datum((int)_autoMask);
	if (propName.equalsIgnoreCase("cursorSize"))
		return Datum(_size);
	if (propName.equalsIgnoreCase("hotSpot"))
		return Datum(_hotspot);
	if (propName.equalsIgnoreCase("interval"))
		return Datum(_interval);

	if (propName.equalsIgnoreCase("castMemberList")) {
		Datum list;
		list.type = ARRAY;
		list.u.farr = new FArray;
		for (const auto &id : getMembers())
			list.u.farr->arr.push_back(Datum(id));
		return list;
	}

	return XtraCastMember::getProp(propName);
}

void CursorXtraCastMember::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (!isProp(propName)) {
		XtraCastMember::setProp(propName, value, force);
		return;
	}

	bool isValid = true;
	const bool isHotspot = propName.equalsIgnoreCase("hotSpot"), isList = propName.equalsIgnoreCase("castMemberList");
	if (isHotspot || isList ? value.type != (isHotspot ? POINT : ARRAY) : value.type != INT) {
		g_lingo->lingoError("%s expected: %s", isHotspot ? "Point" : isList ? "List" : "Integer", propName.c_str());
		return;
	}

	if (isHotspot) {
		const Common::Point point = value.asPoint();
		isValid = point.x >= 0 && point.y >= 0 && point.x < _size && point.y < _size;
		if (isValid)
			_hotspot = point;
	} else if (isList) {
		Common::Array<CastMemberID> members;
		for (const auto &it : value.u.farr->arr) {
			if (it.type == CASTREF)
				members.push_back(*it.u.cast);
			else
				isValid = false;
		}

		if (isValid) {
			_members = members;
			_memberGuids.clear();
			for (const auto &id : _members)
				createGuid(id);
		}
	} else if (propName.equalsIgnoreCase("autoMask")) {
		isValid = value.u.i == 0 || value.u.i == 1;
		if (isValid)
			_autoMask = value.u.i != 0;
	} else if (propName.equalsIgnoreCase("cursorSize")) {
		isValid = value.u.i == 16 || value.u.i == 32;
		if (isValid)
			_size = value.u.i;
	} else {
		isValid = value.u.i > 0 || value.u.i == -1;
		if (isValid)
			_interval = value.u.i;
	}

	if (!isValid) {
		g_lingo->lingoError("Value out of range: %s", propName.c_str());
		return;
	}
	_isXtraDataOld = true;
	setModified(true);
}

Graphics::MacWidget *CursorXtraCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	return nullptr;	// Not visible on the stage
}

Common::String CursorXtraCastMember::formatInfo() {
	return Common::String::format("cursor Xtra: hotspot: %d,%d, size: %dpx, interval: %dms, autoMask: %d, frames: %d",
		_hotspot.x, _hotspot.y, _size, _interval, _autoMask, _members.size() + _memberGuids.size());
}

} // End of namespace Director
