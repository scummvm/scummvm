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

#include "director/director.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/lingo/xtras-cast/transitionxtra.h"
#include "director/castmember/transition.h"
#include "director/lingo/lingo-the.h"

namespace Director {

TransitionCastMember::TransitionCastMember(Cast *cast, uint16 castId, Common::SeekableReadStreamEndian &stream, uint16 version)
		: CastMember(cast, castId, stream) {
	_type = kCastTransition;

	_transType = kTransNone;
	_transTime = 0;
	_durationMillis = 0;
	_chunkSize = 0;
	_area = false;

	if (debugChannelSet(5, kDebugLoading)) {
		stream.hexdump(stream.size());
	}
	_transTime = stream.readByte();
	_chunkSize = stream.readByte();
	_transType = static_cast<TransitionType>(stream.readByte());
	_flags = stream.readByte();
	_area = !(_flags & kTransitionEntireStage);
	_durationMillis = stream.readUint16BE();

	if (version >= kFileVer500 && !(_flags & kTransitionBuiltIn) && stream.size() - stream.pos() >= 8) {
		uint32 len = stream.readUint32BE();
		_xtra.symbol = stream.readString(0, MIN<int64>(len, stream.size() - stream.pos()));
		len = stream.readUint32BE();
		_xtra.data.resize(MIN<int64>(len, stream.size() - stream.pos()));
		stream.read(_xtra.data.data(), _xtra.data.size());

		if (!findTransitionXtra(_xtra.symbol))
			warning("STUB: TransitionCastMember::TransitionCastMember(): Transition Xtra '%s' of cast member %d is not supported", _xtra.symbol.c_str(), castId);
	}

	debugC(3, kDebugLoading, "  TransitionCastMember: transTime: %d, transType: %d, durationMillis: %d, flags: %d, chunkSize: %d, area: %d", _transTime, _transType, _durationMillis, _flags, _chunkSize, _area);
}

TransitionCastMember::TransitionCastMember(Cast *cast, uint16 castId)
		: CastMember(cast, castId) {
	_type = kCastTransition;
	_loaded = true;

	_transType = kTransWipeRight;
	_transTime = 0;
	_durationMillis = 0;
	_chunkSize = 0;
	_flags = kTransitionEntireStage | kTransitionBuiltIn;
	_area = false;
}

TransitionCastMember::TransitionCastMember(Cast *cast, uint16 castId, TransitionCastMember &source)
		: CastMember(cast, castId) {
	_type = kCastTransition;
	_transType = source._transType;
	_loaded = source._loaded;

	_transTime = source._transTime;
	_durationMillis = source._durationMillis;
	_flags = source._flags;
	_chunkSize = source._chunkSize;
	_area = source._area;
	_xtra = source._xtra;
}

CastMember *TransitionCastMember::createFromXtra(Cast *cast, uint16 castId, const Common::String &symbol) {
	const TransitionXtraProto *proto = findTransitionXtra(symbol);
	if (!proto)
		return nullptr;

	TransitionCastMember *member = new TransitionCastMember(cast, castId);
	member->_xtra.symbol = proto->symbol;
	member->_transType = kTransNone;
	member->_area = true;
	member->_flags = 0;
	return member;
}

bool TransitionCastMember::hasField(int field) {
	switch (field) {
	case kTheChangeArea:
	case kTheChunkSize:
	case kTheDuration:
	case kTheTransitionType:
		return true;
	default:
		break;
	}
	return CastMember::hasField(field);
}

Datum TransitionCastMember::getField(int field) {
	Datum d;

	switch (field) {
	case kTheCastType:
	case kTheType:
		if (_xtra.symbol.empty())
			return CastMember::getField(field);

		d = _xtra.symbol;
		d.type = SYMBOL;
		break;

	case kTheChangeArea:
		d = Datum((int)_area);
		break;
	case kTheChunkSize:
		d = Datum(_chunkSize);
		break;
	case kTheDuration:
		d = Datum(_durationMillis);
		break;
	case kTheTransitionType:
		d = Datum((int)_transType);
		break;
	default:
		d = CastMember::getField(field);
		break;
	}

	return d;
}

void TransitionCastMember::setField(int field, const Datum &d) {
	const bool isOwnField = field == kTheChangeArea || field == kTheChunkSize || field == kTheDuration || field == kTheTransitionType;
	if (isOwnField && !d.isNumeric()) {
		g_lingo->lingoError("Integer expected");
		return;
	}

	// Larger numbers lose their high bits before the check since Director 7
	const bool isCut = g_director->getVersion() >= 700;
	switch (field) {
	case kTheChangeArea:
		_area = (bool)d.asInt();

		if (_area)
			_flags &= ~kTransitionEntireStage;
		else
			_flags |= kTransitionEntireStage;

		setModified(true);
		return;
	case kTheChunkSize:
		_chunkSize = CLIP<int>(isCut ? (byte)d.asInt() : d.asInt(), 1, 128);
		setModified(true);
		return;
	case kTheDuration:
		_durationMillis = CLIP<int>(isCut ? (int16)d.asInt() : d.asInt(), 0, 32000);
		setModified(true);
		return;
	case kTheTransitionType:
		_transType = (TransitionType)(int8)d.asInt();
		setModified(true);
		return;
	default:
		break;
	}

	CastMember::setField(field, d);
}

Common::String TransitionCastMember::formatInfo() {
	return Common::String::format("xtra: '%s', transType: %d, transTime: %d, durationMillis: %d, flags: %d, chunkSize: %d, area: %d", _xtra.symbol.c_str(), _transType, _transTime, _durationMillis, _flags, _chunkSize, _area);
}

bool TransitionCastMember::canWriteCastData() {
	return _cast->_version >= kFileVer500;
}

void TransitionCastMember::writeCastData(Common::SeekableWriteStream *writeStream) {
	if (_cast->_version >= kFileVer400) {
		writeStream->writeByte(_transTime);
		writeStream->writeByte(_chunkSize);
		writeStream->writeByte((uint8)_transType);
		writeStream->writeByte(_flags);
		writeStream->writeUint16BE(_durationMillis);

		if (!_xtra.symbol.empty()) {
			writeStream->writeUint32BE(_xtra.symbol.size());
			writeStream->writeString(_xtra.symbol);
			writeStream->writeUint32BE(_xtra.data.size());
			writeStream->write(_xtra.data.data(), _xtra.data.size());
		}
	} else {
		warning("TransitionCastMember()::writeCastData(): CastMember version invalid or not handled");
	}
}

} // End of namespace Director
