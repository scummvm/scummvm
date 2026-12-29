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

#include "common/events.h"
#include "common/stream.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/castmember/castmember.h"
#include "director/castmember/script.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/lingo-values.h"
#include "director/util.h"

namespace Director {

void EditInfo::read(Common::ReadStreamEndian *stream) {
	rect = Movie::readRect(*stream);
	selStart = stream->readUint32();
	selEnd = stream->readUint32();
	version = stream->readByte();
	rulerFlag = stream->readByte();
	// We're ignoring 2 bytes here
	valid = true;
	debugC(3, kDebugLoading, "  EditInfo: rect: [%s],  selStart: %d,  selEnd: %d,  version: %d,  rulerFlag: %d", rect.toString().c_str(), selStart, selEnd, version, rulerFlag);
}

CastMember::CastMember(Cast *cast, uint16 castId, Common::SeekableReadStreamEndian &stream) : Object<CastMember>("CastMember") {
	_type = kCastTypeNull;
	_cast = cast;
	_castId = castId;
	_hilite = false;
	_purgePriority = 3;
	_size = stream.size();
	_flags1 = 0;

	_loaded = false;
	_modified = true;
	_isChanged = false;
	_needsReload = false;

	_objType = kCastMemberObj;

	_widget = nullptr;
	_erase = false;
	_index = -1;
}

CastMember::CastMember(Cast *cast, uint16 castId) : Object<CastMember>("CastMember") {
	_type = kCastTypeNull;
	_cast = cast;
	_castId = castId;
	_hilite = false;
	_purgePriority = 3;
	_size = 0;
	_flags1 = 0;

	_loaded = false;
	_modified = true;
	_isChanged = false;

	_objType = kCastMemberObj;

	_widget = nullptr;
	_erase = false;
	_index = -1;
}

CastMember *CastMember::duplicate(Cast *cast, uint16 castId) {
	warning("CastMember::duplicate(): unsupported cast type %s", castType2str(_type));
	return nullptr;
}

void CastMember::setEdited() {
	_isEdited = true;
	CastMemberInfo *info = g_director->getVersion() >= 800 && _cast ? getInfo() : nullptr;
	if (info)
		info->modifiedTime = LingoValues::getSystemTime();
}

void CastMember::setModified(bool modified) {
	_modified = modified;
	if (modified)
		_isChanged = true;
}

// Rounded to the nearest pixel
Common::Point CastMember::scaleRegistrationOffset(int16 width, int16 height) {
	const Common::Point offset = getRegistrationOffset();
	if (width == _initialRect.width() && height == _initialRect.height())	// Also without any area
		return offset;

	const int srcW = MAX<int>(1, _initialRect.width()), srcH = MAX<int>(1, _initialRect.height());
	const int x = offset.x * width, y = offset.y * height;

	return Common::Point((x + (x < 0 ? -srcW : srcW) / 2) / srcW, (y + (y < 0 ? -srcH : srcH) / 2) / srcH);
}

Common::Rect CastMember::getBbox() {
	Common::Rect result(_initialRect);
	Common::Point offset = getRegistrationOffset();
	result.moveTo(-offset.x, -offset.y);
	return result;
}

Common::Rect CastMember::getBbox(int16 currentWidth, int16 currentHeight) {
	Common::Rect result(currentWidth, currentHeight);
	Common::Point offset = getRegistrationOffset(currentWidth, currentHeight);
	result.moveTo(-offset.x, -offset.y);
	return result;
}

bool CastMember::isWithoutFile() {
	if (_index != -1 || !_cast || g_director->getVersion() < 700)
		return false;
	CastMemberInfo *info = getInfo();
	return !info || info->fileName.empty();
}

bool CastMember::hasProp(const Common::String &propName) {
	if (g_director->getVersion() >= 700 && (propName.equalsIgnoreCase("linked") || propName.equalsIgnoreCase("regPoint")))
		return true;
	Common::String fieldName = Common::String::format("%d%s", kTheCast, propName.c_str());
	return g_lingo->_theEntityFields.contains(fieldName) && hasField(g_lingo->_theEntityFields[fieldName]->field);
}

Datum CastMember::getProp(const Common::String &propName) {
	if (g_director->getVersion() >= 700 && propName.equalsIgnoreCase("linked")) {
		CastMemberInfo *info = _cast ? getInfo() : nullptr;
		return Datum(info && info->isLinked() ? 1 : 0);
	}

	if (g_director->getVersion() >= 700 && propName.equalsIgnoreCase("regPoint") && !hasField(kTheRegPoint))
		return Datum(getRegistrationOffset());

	Common::String fieldName = Common::String::format("%d%s", kTheCast, propName.c_str());
	if (g_lingo->_theEntityFields.contains(fieldName)) {
		return getField(g_lingo->_theEntityFields[fieldName]->field);
	}

	warning("CastMember::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void CastMember::setProp(const Common::String &propName, const Datum &value, bool force) {
	Common::String fieldName = Common::String::format("%d%s", kTheCast, propName.c_str());
	if (g_lingo->_theEntityFields.contains(fieldName)) {
		setField(g_lingo->_theEntityFields[fieldName]->field, value);
		return;
	}

	warning("CastMember::setProp: unknown property '%s'", propName.c_str());
}

bool CastMember::hasField(int field) {
	switch (field) {
	case kTheAutoHilite:
	case kTheBackColor:
	case kTheCastLibNum:
	case kTheCastType:
	case kTheFileName:
	case kTheComments:
	case kTheCreationDate:
	case kTheForeColor:
	case kTheHeight:
	case kTheHilite:
	case kTheLoaded:
	case kTheMediaReady:
	case kTheModified:
	case kTheModifiedBy:
	case kTheModifiedDate:
	case kTheMemberNum:
	case kTheName:
	case kTheNumber:
	case kTheRect:
	case kThePreLoad:
	case kThePurgePriority:
	case kTheScriptText:
	case kTheSize:
	case kTheThumbnail:
	case kTheType:
	case kTheWidth:
		return true;
	default:
		break;
	}
	return false;
}

Datum CastMember::getField(int field) {
	Datum d;

	CastMemberInfo *castInfo = _cast->getCastMemberInfo(_castId);
	if (!castInfo)
		warning("CastMember::getField(): CastMember info for %d not found", _castId);

	switch (field) {
	case kTheAutoHilite:
		d = _type == kCastButton || (_type == kCastBitmap && castInfo && castInfo->autoHilite) ? 1 : 0;
		break;

	case kTheBackColor:
		d = g_director->getColorIndex(getBackColor());
		break;
	case kTheCastLibNum:
		d = _cast->_castLibID;
		break;

	case kTheThumbnail:
		// Only the authoring program has them, also those which are set
		if (g_director->getVersion() >= 1000) {
			d.type = PICTUREREF;
			d.u.picture = new PictureReference;
		} else {
			d = 0;
		}
		break;

	case kTheCastType:
	case kTheType:
		d = Common::String(castType2str(_type));
		if (g_director->getVersion() >= 500 && _type == kCastText) {
			// D5 changes this from "text" to "field"
			d = Common::String("field");
		}
		d.type = SYMBOL;
		break;
	case kTheFileName:
		d = !castInfo || !castInfo->isLinked() ? Common::String() : castInfo->directory.empty() ? castInfo->fileName : castInfo->directory + g_director->_dirSeparator + castInfo->fileName;
		break;
	case kTheForeColor:
		d = g_director->getColorIndex(getForeColor());
		break;
	case kTheHeight:
		d = _cast->getCastMemberInitialRect(_castId).height();
		break;
	case kTheHilite:
		d = (int)_hilite;
		break;
	case kTheLoaded:
		d = 1; // Not loaded handled in Lingo::getTheCast
		break;
	case kTheMediaReady:
		d = 1;	// Media is always downloaded from internet in ScummVM
		break;
	case kTheModified:
		d = (int)_isChanged;
		break;

	case kTheModifiedBy:
		d = castInfo ? castInfo->modifiedBy : Common::String();
		break;

	case kTheComments:
		d = castInfo ? castInfo->comments : Common::String();
		break;

	case kTheCreationDate:
	case kTheModifiedDate:
		if (castInfo) {
			const uint32 time = field == kTheCreationDate ? castInfo->creationTime : castInfo->modifiedTime;
			if (time)
				d = LingoValues::getDate(time);
		}
		break;

	case kTheName:
		d = castInfo ? castInfo->name : Common::String();
		break;
	case kTheMemberNum:
		d = _castId;
		break;
	case kTheNumber:
		if (g_director->getVersion() >= 500) {
			d = CastMemberID(_castId, _cast->_castLibID).toMultiplex();
		} else {
			d = _castId;
		}
		break;
	case kTheRect:
		// not sure get the initial rect would be fine to castmember
		d = Datum(_cast->getCastMember(_castId)->_initialRect);
		break;
	/*
	ScummVM does not do preloading so we will always return false here.

	simpsonscartoonstudio checks this flag and if set to true does an updateStage
	in a loop which causes performance issues loading cartoons.
	*/
	case kThePreLoad:
		d = 0;
		break;
	case kThePurgePriority:
		d = _purgePriority;
		break;
	case kTheScriptText:
		d = castInfo ? castInfo->script : Common::String();
		break;
	case kTheSize:
		d = (int)_size;
		break;
	case kTheWidth:
		d = _cast->getCastMemberInitialRect(_castId).width();
		break;
	default:
		warning("CastMember::getField(): Unprocessed getting field \"%s\" of cast %d", g_lingo->field2str(field), _castId);
	//TODO find out about String fields
	}

	return d;
}

void CastMember::setField(int field, const Datum &d) {
	CastMemberInfo *castInfo = _cast->getCastMemberInfo(_castId);
	if (!castInfo)
		castInfo = _cast->addCastMemberInfo(_castId);

	// Numbers and symbols are not turned into a string
	if ((field == kTheFileName || field == kTheName || field == kTheScriptText || field == kTheComments) && !d.isText()) {
		g_lingo->lingoError("String expected");
		return;
	}

	switch (field) {
	case kTheAutoHilite:
		g_lingo->lingoError("Cannot set this property");
		return;

	case kTheBackColor:
		_cast->getCastMember(_castId)->setBackColor(g_director->transformColor(d.asInt()));
		return;
	case kTheCastType:
	case kTheType:
		warning("BUILDBOT: CastMember::setField(): Attempt to set read-only field %s of cast %d", g_lingo->entity2str(field), _castId);
		return;
	case kTheFileName:
		{
			Common::String rawPath = d.asString();
			Common::String filename = getFileName(rawPath);
			castInfo->fileName = filename;
			castInfo->isImported = false;
			castInfo->directory = rawPath.substr(0, rawPath.size() > filename.size() ? rawPath.size() - filename.size() - 1 : 0);

			_needsReload = true;
			setModified(true);
		}
		return;
	case kTheForeColor:
		_cast->getCastMember(_castId)->setForeColor(g_director->transformColor(d.asInt()));
		return;
	case kTheHeight:
		warning("BUILDBOT: CastMember::setField(): Attempt to set read-only field \"%s\" of cast %d", g_lingo->field2str(field), _castId);
		return;
	case kTheHilite:
		_hilite = (bool)d.asInt();
		setModified(true);
		return;

	case kTheThumbnail:
		if (d.type != PICTUREREF && !d.isVoid() && !(d.type == INT && d.u.i == 0))
			g_lingo->lingoError("Invalid parameter");
		return;

	case kTheName:
		castInfo->name = d.asString();
		setModified(true);
		_cast->rebuildCastNameCache();
		return;
	case kTheRect:
		warning("CastMember::setField(): Attempt to set read-only field \"%s\" of cast %d", g_lingo->field2str(field), _castId);
		return;
	/*
	ScummVM does not do preloading so we will make this a no-op.
	*/
	case kThePreLoad:
		return;
	case kThePurgePriority:
		_purgePriority = CLIP<int>(d.asInt(), 0, 3);
		return;
	case kTheScriptText:
		{
			ScriptType scriptType = kCastScript;
			if (_type == kCastLingoScript)
				scriptType = static_cast<ScriptCastMember *>(this)->_scriptType;
			_cast->_lingoArchive->replaceCode(d.asString(), scriptType, _castId);
		}
		castInfo->script = d.asString();

		// The compiled one in the file is of the old text
		castInfo->flags |= kCastInfoScriptChanged;
		castInfo->scriptId = 0;
		setModified(true);
		return;

	case kTheComments:
		if (castInfo)
			castInfo->comments = d.asString();
		return;

	case kTheCreationDate:
	case kTheModifiedBy:
	case kTheModifiedDate:
		g_lingo->lingoError("CastMember::setField(): Cannot set the %s", g_lingo->field2str(field));
		return;

	case kTheWidth:
		warning("BUILDBOT: CastMember::setField(): Attempt to set read-only field \"%s\" of cast %d", g_lingo->field2str(field), _castId);
		return;
	default:
		warning("CastMember::setField(): Unprocessed setting field \"%s\" of cast %d", g_lingo->field2str(field), _castId);
	}
}

CastMemberInfo *CastMember::getInfo() {
	return _cast->getCastMemberInfo(_castId);
}

void CastMember::load() {
	if (_loaded)
		return;

	_loaded = true;
}

void CastMember::unload() {
	if (!_loaded)
		return;

	_loaded = false;
}

// Cast members have two types of "information", one is _data_ and the other is _info_
// _data_ is the actual "data" (e.g. the pixel image data of a bitmap, sound data of a sound cast member)
// Whereas _info_ is metadata (size, name, flags, etc.)
// Some cast members have their _data_ as well as _info_ in this very 'CASt' resource, e.g. TextCastMember
// Whereas some other have their _info_ in a 'CASt' resource and _data_ in a dedicated resource (e.g. PaletteCastMember has 'CLUT' resource)
void CastMember::keepCastData(const byte *data, uint32 size) {
	Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
	writeCastData(&stream);
	_fileCastData = Common::Array<byte>(data, size);
	_parsedCastData = Common::Array<byte>(stream.getData(), stream.size());
}

// For duplicates. Those in other files need the file for as long as they are not saved
void CastMember::copyMediaSource(const CastMember &source) {
	if (_cast && source._cast && _cast->_version == source._cast->_version) {
		_fileCastData = source._fileCastData;
		_parsedCastData = source._parsedCastData;
	}

	_isEdited |= source.isEdited();
	_mediaArchive = source._mediaArchive;
	_mediaChildren = source._mediaChildren;
	if (!_mediaArchive && source._cast) {
		_mediaArchive = source._cast->getArchive();
		_mediaChildren = source._children;
	}
}

// The copy belongs to no cast library
CastMember *CastMember::copyMedia() {
	load();
	CastMember *copy = duplicate(nullptr, 0);
	if (copy)
		copy->copyMediaSource(*this);
	return copy;
}

Common::Array<byte> CastMember::getSavedCastData() {
	Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
	writeCastData(&stream);
	Common::Array<byte> data(stream.getData(), stream.size());
	if (data == _parsedCastData && !_fileCastData.empty()) {
		data = _fileCastData;
	} else if (data.size() == _parsedCastData.size()) {
		// Only change what is different
		for (uint i = 0; i < data.size() && i < _fileCastData.size(); i++) {
			if (data[i] == _parsedCastData[i])
				data[i] = _fileCastData[i];
		}

		for (uint i = data.size(); i < _fileCastData.size(); i++)
			data.push_back(_fileCastData[i]);
	}

	return data;
}

// The size, the type, and the flags if there are data
void CastMember::writeVWCREntry(Common::SeekableWriteStream *writeStream) {
	const Common::Array<byte> data = getSavedCastData();
	writeStream->writeByte(data.empty() ? 1 : 2 + data.size());
	writeStream->writeByte(_sourceType != kCastTypeNull ? _sourceType : _type);
	if (data.empty())
		return;
	writeStream->writeByte(_flags1);
	writeStream->write(data.data(), data.size());
}

void CastMember::writeCAStResource(Common::SeekableWriteStream *writeStream) {
	const Common::Array<byte> data = getSavedCastData();
	Common::MemoryWriteStreamDynamic info(DisposeAfterUse::YES);
	_cast->writeCastInfo(&info, _castId);

	const uint32 type = _sourceType != kCastTypeNull ? _sourceType : _type;
	if (_cast->_version < kFileVer500) {
		// The type and the flags belong to the data
		const bool hasFlags = _flags1 != 0xFF || data.size();
		writeStream->writeUint16BE(data.size() + 1 + hasFlags);
		writeStream->writeUint32BE(info.size());
		writeStream->writeByte(type);

		if (hasFlags)
			writeStream->writeByte(_flags1);
		if (!data.empty())
			writeStream->write(data.data(), data.size());

		writeStream->write(info.getData(), info.size());
	} else {
		writeStream->writeUint32BE(type);
		writeStream->writeUint32BE(info.size());
		writeStream->writeUint32BE(data.size());
		writeStream->write(info.getData(), info.size());
		if (!data.empty())
			writeStream->write(data.data(), data.size());
	}
}

void CastMember::writeCastData(Common::SeekableWriteStream *writeStream) {
	warning("CastMember::writeCastData(): no writer for %s cast member %d", castType2str(_type), _castId);
}

} // End of namespace Director
