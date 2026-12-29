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

#include "common/config-manager.h"
#include "common/file.h"
#include "common/macresman.h"
#include "common/memstream.h"
#include "common/substream.h"

#include "director/types.h"
#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macwindowmanager.h"

#include "image/image_decoder.h"
#include "image/pict.h"
#include "video/qt_decoder.h"

#include "director/director.h"
#include "director/accelerator.h"
#include "director/archive.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/rte.h"
#include "director/score.h"
#include "director/sound.h"
#include "director/sprite.h"
#include "director/stxt.h"
#include "director/castmember/castmember.h"
#include "director/castmember/bitmap.h"
#include "director/castmember/digitalvideo.h"
#include "director/castmember/filmloop.h"
#include "director/castmember/movie.h"
#include "director/castmember/palette.h"
#include "director/castmember/picture.h"
#include "director/castmember/richtext.h"
#include "director/castmember/script.h"
#include "director/castmember/shape.h"
#include "director/castmember/sound.h"
#include "director/castmember/text.h"
#include "director/castmember/transition.h"
#include "director/castmember/xtra.h"
#include "director/lingo/lingo-codegen.h"
#include "director/lingo/xtras-cast/fontxtra.h"
#include "director/lingo/xtras-cast/textxtra.h"

#include "director/lingo/lingodec/context.h"
#include "director/lingo/lingodec/names.h"
#include "director/lingo/lingodec/resolver.h"
#include "director/lingo/lingodec/script.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/lingo-values.h"

namespace Director {

Cast::Cast(Movie *movie, uint16 castLibID, bool isShared, bool isExternal, uint32 libResourceId) {
	_movie = movie;
	_vm = _movie->getVM();
	_lingo = _vm->getLingo();

	_castLibID = castLibID;
	_libResourceId = libResourceId;
	_preLoadMode = 0;
	_isShared = isShared;
	_isExternal = isExternal;
	_loadMutex = true;

	_lingoArchive = new LingoArchive(this);

	_castArrayStart = _castArrayEnd = 0;
	_castArrayStartForChecksum = _castArrayEndForChecksum = 0;

	_castIDoffset = 0;

	_castArchive = nullptr;
	_version = 0;
	_fileVersion = 0;
	_platform = Common::kPlatformMacintosh;

	_isProtected = false;

	_stageColor = 0;

	_loadedCast = nullptr;

	_defaultPalette = CastMemberID(-1, -1);
	_frameRate = 0;
	_frameTicks = 0;
}

// A shared cast can stay for the next movie
void Cast::setMovie(Movie *movie) {
	_movie = movie;
	if (!movie || !_loadedCast)
		return;
	for (auto &it : *_loadedCast) {
		if (it._value && it._value->_type == kCastFilmLoop && ((FilmLoopCastMember *)it._value)->_score)
			((FilmLoopCastMember *)it._value)->_score->setMovie(movie);
	}
}

Cast::~Cast() {
	for (auto &it : _liveScriptContexts) {
		it._key->_cast = nullptr;
	}
	_liveScriptContexts.clear();

	for (auto &it : _loadedStxts)
		delete it._value;

	if (_loadedCast)
		for (auto &it : *_loadedCast)
			if (it._value) {
				it._value->decRefCount();
				it._value = nullptr;
			}

	delete _accelerator;

	for (auto &it : _castsInfo)
		delete it._value;

	for (auto &it : _fontMap)
		delete it._value;

	for (auto &it : _loadedRTE0s)
		delete it._value;

	for (auto &it : _loadedRTE1s)
		delete it._value;

	for (auto &it : _loadedRTE2s)
		delete it._value;

	delete _loadedCast;
	delete _lingoArchive;

	delete _chunkResolver;
	delete _lingodec;
}

CastMember *Cast::getCastMember(int castId, bool load) {
	CastMember *result = nullptr;

	if (_loadedCast && _loadedCast->contains(castId)) {
		result = _loadedCast->getVal(castId);
	}
	if (result && load && _loadMutex) {
		// Archives only support having one stream open at a time,
		// prevent recursive calls to CastMember::load()
		_loadMutex = false;
		result->load();
		while (!_loadQueue.empty()) {
			_loadQueue.back()->load();
			_loadQueue.pop_back();
		}
		_loadMutex = true;
	} else if (result) {
		_loadQueue.push_back(result);
	}

	if (result) {
		debugC(4, kDebugSaving, "Returned castmember with castId: %d, type: %s", castId, castType2str(result->_type));
	} else {
		debugC(4, kDebugSaving, "No castmember with castId: %d, found for cast with libResourceID: %d", castId, _libResourceId);
	}
	return result;
}

void Cast::releaseCastMemberWidget() {
	if (_loadedCast)
		for (auto &it : *_loadedCast)
			it._value->releaseWidget();
}

CastMember *Cast::getCastMemberByNameAndType(const Common::String &name, CastType type) {
	Common::String key = foldMemberName(name);
	if (!_castsNames.contains(key))
		key = foldMemberName(name, true);

	if (type == kCastTypeAny) {
		if (_castsNames.contains(key)) {
			return getCastMember(_castsNames[key]);
		}
	} else {
		Common::String cname = Common::String::format("%s:%d", key.c_str(), type);

		CastMember *member = _castsNames.contains(cname) ? getCastMember(_castsNames[cname]) : nullptr;

		// Buttons are fields as well before D6
		if (type == kCastText && g_director->getVersion() < 600) {
			CastMember *button = getCastMemberByNameAndType(name, kCastButton);
			if (button && (!member || button->getID() < member->getID()))
				return button;
		}

		return member;
	}
	return nullptr;
}

CastMember *Cast::getCastMemberByScriptId(int scriptId) {
	if (_castsScriptIds.contains(scriptId))
		return getCastMember(_castsScriptIds[scriptId]);
	return nullptr;
}

int Cast::getCastIdByScriptId(uint32 scriptId) const {
	if (_castsScriptIds.contains(scriptId)) {
		return _castsScriptIds.getVal(scriptId);
	}
	return -1;
}

CastMemberInfo *Cast::getCastMemberInfo(int castId) {
	CastMemberInfo *result = nullptr;

	if (_castsInfo.contains(castId)) {
		result = _castsInfo[castId];
	}
	return result;
}

CastMemberInfo *Cast::addCastMemberInfo(int castId) {
	CastMemberInfo *&info = _castsInfo[castId];
	if (!info)
		info = new CastMemberInfo();
	return info;
}

const Stxt *Cast::getStxt(int castId) {
	const Stxt *result = nullptr;

	if (_loadedStxts.contains(castId)) {
		result = _loadedStxts.getVal(castId);
	}
	return result;
}

int Cast::getCastSize() {
	return _loadedCast->size();
}

int Cast::getCastMaxID() {
	int result = 0;
	for (auto &it : *_loadedCast) {
		if (!it._value->_erase)
			result = MAX(result, it._key);
	}
	return result;
}

int Cast::getNextUnusedID() {
	int result = 1;
	while (_loadedCast->contains(result) && !_loadedCast->getVal(result)->_erase) {
		result += 1;
	}
	return result;
}

Common::Rect Cast::getCastMemberInitialRect(int castId) {
	CastMember *cast = _loadedCast->getVal(castId);

	if (!cast) {
		warning("Cast::getCastMemberInitialRect(%d): empty cast", castId);
		return Common::Rect(0, 0);
	}

	return cast->_initialRect;
}

void Cast::setCastMemberModified(int castId) {
	CastMember *cast = _loadedCast->getVal(castId);

	if (!cast) {
		warning("Cast::setCastMemberModified(%d): empty cast", castId);
		return;
	}

	cast->setModified(true);
}

CastMember *Cast::setCastMember(int castId, CastMember *cast) {
	eraseCastMember(castId);
	cast->incRefCount();
	_loadedCast->setVal(castId, cast);
	return cast;
}

CastMember *Cast::createCastMember(int castId, const Common::String &type) {
	CastMember *member;
	const bool isButton = type.equalsIgnoreCase("button");
	if (isButton || type.equalsIgnoreCase("field")) {
		const bool isOld = g_director->getVersion() < 700;	// Of the player, not of the file

		// White. Before D7 centered, and without a height until there is some text
		byte data[30] = {};
		WRITE_BE_UINT16(&data[4], isOld ? 1 : 0);
		memset(&data[6], 0xff, 6);
		WRITE_BE_UINT16(&data[18], isOld ? 0 : 16);
		WRITE_BE_UINT16(&data[20], isOld && g_director->getPlatform() == Common::kPlatformMacintosh ? 328 : 200);

		Common::MemoryReadStreamEndian stream(data, sizeof(data), true);
		data[29] = 1;	// Only read for buttons, a push button
		TextCastMember *text = new TextCastMember(this, castId, stream, _version, 0, isButton);
		if (g_director->getPlatform() == Common::kPlatformWindows)
			text->setTextFont("Arial");
		if (isOld)
			text->_initialRect.setHeight(0);

		member = text;
	} else if (type.equalsIgnoreCase("bitmap")) {
		member = new BitmapCastMember(this, castId);
	} else if (type.equalsIgnoreCase("picture")) {
		member = new PictureCastMember(this, castId);
	} else if (type.equalsIgnoreCase("ole")) {
		member = new BitmapCastMember(this, castId);
		member->_sourceType = kCastOLE;
	} else if (type.equalsIgnoreCase("richText")) {
		member = new RichTextCastMember(this, castId);
	} else if (type.equalsIgnoreCase("palette")) {
		member = new PaletteCastMember(this, castId);
	} else if (type.equalsIgnoreCase("filmLoop")) {
		member = new FilmLoopCastMember(this, castId);
	} else if (type.equalsIgnoreCase("transition")) {
		member = new TransitionCastMember(this, castId);
	} else if (type.equalsIgnoreCase("script")) {
		member = new ScriptCastMember(this, castId);
	} else if (type.equalsIgnoreCase("sound")) {
		SoundCastMember *sound = new SoundCastMember(this, castId);
		sound->_looping = _version < kFileVer700;
		member = sound;
	} else if (type.equalsIgnoreCase("digitalVideo")) {
		DigitalVideoCastMember *video = new DigitalVideoCastMember(this, castId);
		video->_initialRect = Common::Rect(160, 120);
		video->_crop = _version >= kFileVer700;
		video->_enableSound = _version < kFileVer700;
		video->_directToStage = _version < kFileVer700;
		member = video;
	} else if (type.equalsIgnoreCase("shape")) {
		// A rectangle without size and lines
		byte data[17] = {};
		data[1] = kShapeRectangle;
		data[12] = 0xff;	// Black
		Common::MemoryReadStreamEndian stream(data, sizeof(data), true);
		member = new ShapeCastMember(this, castId, stream, _version);
	} else if (type.equalsIgnoreCase("movie")) {
		byte data[14] = {};
		if (_version >= kFileVer700) {
			WRITE_BE_UINT16(&data[4], 480);
			WRITE_BE_UINT16(&data[6], 640);
			data[11] = 8 | 2;	// Sound, no crop
		}

		Common::MemoryReadStreamEndian stream(data, sizeof(data), true);
		member = new MovieCastMember(this, castId, stream, _version);
	} else {
		member = TransitionCastMember::createFromXtra(this, castId, type);
		if (!member)
			member = XtraCastMember::create(this, castId, type);
	}

	if (!member)
		return nullptr;

	setCastMember(castId, member);
	CastMemberInfo *info = new CastMemberInfo();
	info->count = _version >= kFileVer600 ? 16 : 5;	// Saved with its name and GUID
	if (member->_type == kCastLingoScript)
		info->script = " ";
	if (g_director->getVersion() >= 800)
		info->creationTime = info->modifiedTime = LingoValues::getSystemTime();
	_castsInfo[castId] = info;

	return member;
}

static ScriptType getMemberScriptType(CastMember *member) {
	return member->_type == kCastLingoScript ? ((ScriptCastMember *)member)->_scriptType : kCastScript;
}

bool Cast::duplicateCastMember(CastMember *source, CastMemberInfo *info, int targetId) {
	if (_loadedCast->contains(targetId)) {
		// If only the media are assigned, the member keeps its script
		if (!source || source->getCast())
			removeMemberScript(targetId);
		eraseCastMember(targetId);
	}
	// duplicating a cast member with a non-existent source
	// is the same as deleting the target
	if (!source)
		return true;
	CastMember *target = source->duplicate(this, targetId);
	if (!target) {
		warning("Cast::duplicateCastMember(): could not duplicate %s cast member %d",
				castType2str(source->_type), source->getID());
		return false;
	}
	// The duplicate reads from the same on-disk resource as the source
	target->_sourceType = source->_sourceType;
	// Some duplicate() implementations don't carry the child resource
	// references; they only make sense within the same archive
	if (target->_children.empty() && source->getCast() == this)
		target->_children = source->_children;
	target->copyMediaSource(*source);

	if (info) {
		CastMemberInfo *newInfo = new CastMemberInfo(*info);
		_castsInfo[targetId] = newInfo;
	}
	target->setModified(true);
	setCastMember(targetId, target);

	// The copy gets its own compiled script
	Cast *sourceCast = source->getCast();
	if (_lingoArchive && sourceCast && sourceCast->_lingoArchive) {
		_lingoArchive->copyCode(getMemberScriptType(source), targetId, *sourceCast->_lingoArchive, source->getID());
	}

	debugCN(7, kDebugSaving, "loaded cast: [");
	for (auto it: (*_loadedCast)) {
		debugCN(7, kDebugSaving, ((it._key == _castArrayStart) ? "%d:%d" : ", %d:%d"), it._key, it._value->getID());
	}
	debugC(7, kDebugSaving, "]");

	if (info) {
		rebuildCastNameCache();
	}
	return true;
}

// The name, the comments, the script and the loop of the member stay, but it is no longer linked
void Cast::setCastMemberMedia(CastMember *media, int castId) {
	const CastMemberInfo *oldInfo = getCastMemberInfo(castId);
	CastMemberInfo info;
	if (oldInfo)
		info = *oldInfo;
	info.flags &= ~kCastInfoLinked;

	CastMember *member = getCastMember(castId);
	const bool isSound = member && member->_type == kCastSound;
	const bool isLooping = isSound && ((SoundCastMember *)member)->_looping;
	if (!duplicateCastMember(media, &info, castId))
		return;

	member = getCastMember(castId);
	if (isSound && member->_type == kCastSound)
		((SoundCastMember *)member)->_looping = isLooping;
	// The text of a script is its media
	if (member->_type == kCastLingoScript)
		member->setField(kTheScriptText, Datum(((ScriptCastMember *)media)->_mediaText));
}

void Cast::removeMemberScript(int castId) {
	CastMember *member = getCastMember(castId);
	if (member && _lingoArchive)
		_lingoArchive->removeCode(getMemberScriptType(member), castId);
}

bool Cast::eraseCastMember(int castId) {
	if (_loadedCast->contains(castId)) {
		CastMember *member = _loadedCast->getVal(castId);
		member->decRefCount();
		_loadedCast->erase(castId);
		_erasedMembers[castId] = true;

		if (_castsInfo.contains(castId)) {
			CastMemberInfo *info = _castsInfo.getVal(castId);
			const bool hadName = !info->name.empty();
			delete info;
			_castsInfo.erase(castId);

			// Another member can have the same name
			if (hadName)
				rebuildCastNameCache();
		}
		return true;
	}
	return false;
}

void Cast::setArchive(Common::SharedPtr<Archive> archive) {
	_castArchive = archive;

	if (archive->hasResource(MKTAG('M', 'C', 'N', 'M'), 0)) {
		_macName = archive->getName(MKTAG('M', 'C', 'N', 'M'), 0).c_str();
	} else {
		_macName = archive->getFileName();
	}
}

void Cast::loadArchive() {
	if (!loadConfig())
		return;
	loadCast();
}

void configLenSanityCheck(uint16 len, uint16 fileVersion) {
	int tlen = -1;

	if (fileVersion < kFileVer200) {
		tlen = 28;							// D1
	} else if (fileVersion < kFileVer300) {
		tlen = 30;							// D2
	} else if (fileVersion < kFileVer400) {
		tlen = 48;							// D3
	} else if (fileVersion < kFileVer600) {
		tlen = 80;							// D4, D5
	} else if (fileVersion < kFileVer1000) {
		tlen = 84;							// D6, D7, D8, D9
	} else {
		tlen = 100;							// D10 and later
	}

	if (len != tlen) {
		warning("BUILDBOT: Cast::loadConfig(): Unexpected config length for file version v%d (%d): %d, expected %d", humanVersion(fileVersion), fileVersion, len, tlen);
	}
}

// D3 and below use this, override for D4 and over
// actual framerates are, on average: { 3.75, 4, 4.35, 4.65, 5, 5.5, 6, 6.6, 7.5, 8.5, 10, 12, 20, 30, 60 }
int getFrameRateD2(byte rate) {
	static const byte frameRates[] = { 3, 4, 4, 4, 5, 5, 6, 6, 7, 8, 10, 12, 15, 20, 30, 60 };
	return frameRates[rate];
}

uint32 Cast::getStageColor() const {
	if (_D7stageColorIsRGB)
		return g_director->_wm->findBestColor(_D7stageColorR, _D7stageColorG, _D7stageColorB);
	return g_director->transformColor(humanVersion(_version) < 700 ? _stageColor : _D7stageColorR);
}

bool Cast::loadConfig() {
	if (!_castArchive) {
		warning("Cast::loadConfig(): No archive specified");
		return false;
	}
	Common::SeekableReadStreamEndian *stream = nullptr;
	const char *chunkTag = "DRCF";
	stream = _castArchive->getMovieResourceIfPresent(MKTAG('D', 'R', 'C', 'F'));
	if (!stream) {
		chunkTag = "VWCF";
		stream = _castArchive->getMovieResourceIfPresent(MKTAG('V', 'W', 'C', 'F'));
	}
	if (!stream) {
		if (loadConfigAccelerator())
			return true;

		Common::MacFinderInfo info;
		const bool hasInfo = Common::MacResManager::getFileFinderInfo(_castArchive->getPathName(), info);
		if (g_director->getVersion() < 100 || (hasInfo && (info.type == MKTAG('V', 'W', 'O', 'V') || info.type == MKTAG('V', 'W', 'S', 'C') || info.type == MKTAG('V', 'W', 'Z', 'P')))) {
			// VideoWorks did not have a config chunk, Director 1 also plays its movies
			return loadConfigVW();
		}

		warning("Cast::loadConfig(): Wrong format. VWCF resource missing");
		return false;
	}

	debugC(1, kDebugLoading, "****** Loading Config %s (%d bytes) for cast libID %d (%s)", chunkTag, (uint)stream->size(), _castLibID, _castName.c_str());

	if (debugChannelSet(5, kDebugLoading))
		stream->hexdump(stream->size());

	// Post D3 Check. The version field was added in D3 and later versions.
	// This is used to check some fields which differed pre-d7 and post-d7
	if (stream->size() > 36) {
		stream->seek(36);					// Seek to version
		_version = stream->readSint16();	// Read version for post-D3
		stream->seek(0);					// Seek to start of stream
	}

	_len = stream->readUint16();
	_fileVersion = stream->readUint16(); // TODO: very high fileVersion means protected

	if (stream->size() <= 36)
		_version = _fileVersion;				// Checking if we have already read the version
	if (_version < kFileVer100)					// Early movies of Director 1, VideoWorks has no config
		_version = kFileVer100;

	configLenSanityCheck(_len, _version);

	uint humanVer = humanVersion(_version);

	_checkRect = Movie::readRect(*stream);
	if (!g_director->_fixStageSize)
		_movieRect = _checkRect;
	else
		_movieRect = g_director->_fixStageRect;

	if (_isExternal || (g_director->getVersion() < 500)) {
		// For D4 and below, and for external castlibs,
		// the config chunk is the source of truth about
		// where the members start and end.
		_castArrayStart = _castArrayStartForChecksum = stream->readUint16();
		_castArrayEnd = _castArrayEndForChecksum = stream->readUint16();
	} else {
		// castArrayStart and castArrayEnd are defined
		// in the MCsL chunk read by Movie::loadCastLibMapping,
		// the one in the config chunk is likely to be incorrect
		// (e.g. multiple internal casts)
		_castArrayStartForChecksum = stream->readUint16();
		_castArrayEndForChecksum = stream->readUint16();
	}

	_readRate = stream->readByte();
	if (_readRate <= 0xF) {
		_frameRate = getFrameRateD2(_readRate);
		_frameTicks = 16 - _readRate;
	} else {
		switch (_readRate) {
			// rate when set via the tempo channel
			// these rates are the actual framerates
			case 0x10:
				// defaults to 15 fps on D2 and D3. On D4 it shows as 120 fps
				_frameRate = 15;
				break;
			case 212:
				_frameRate = 1;
				break;
			case 242:
				_frameRate = 2;
				break;
			case 252:
				_frameRate = 3;
				break;
			default:
				warning("BUILDBOT: Cast::loadConfig: unhandled framerate: %i", _readRate);
				_frameRate = _readRate;
		}
	}


	_lightswitch = stream->readByte();

	_unk1 = stream->readSint16();

	// D7+: stageColorG is file byte 18, stageColorB is byte 19 (fixed
	// offsets, so the split depends on the stream endianness); the raw
	// 16-bit value is kept for checksum/save
	if (humanVer >= 700) {
		if (stream->isBE()) {
			_D7stageColorG = (_unk1 >> 8) & 0xFF;
			_D7stageColorB = _unk1 & 0xFF;
		} else {
			_D7stageColorG = _unk1 & 0xFF;
			_D7stageColorB = (_unk1 >> 8) & 0xFF;
		}
	}

	_commentFont = stream->readUint16();
	_commentSize = stream->readUint16();
	_commentStyle = stream->readUint16();
	_stageColor = stream->readUint16();

	// D7+: stageColorIsRGB is file byte 26, stageColorR is byte 27
	if (humanVer >= 700) {
		if (stream->isBE()) {
			_D7stageColorIsRGB = (_stageColor >> 8) & 0xFF;
			_D7stageColorR = _stageColor & 0xFF;
		} else {
			_D7stageColorIsRGB = _stageColor & 0xFF;
			_D7stageColorR = (_stageColor >> 8) & 0xFF;
		}
		debugC(1, kDebugLoading, "Cast::loadConfig(): D7 stage color: isRGB %d, R %d, G %d, B %d",
			_D7stageColorIsRGB, _D7stageColorR, _D7stageColorG, _D7stageColorB);
	}

	_bitdepth = stream->readUint16();

	// byte color = stream.readByte();	// boolean, color = 1, B/W = 0
	// uint16 stageColorR = stream.readUint16();
	// uint16 stageColorG = stream.readUint16();
	// uint16 stageColorB = stream.readUint16();

	debugC(1, kDebugLoading, "Cast::loadConfig(): len: %d, fileVersion: %d (v%d), light: %d, unk: %d, font: %d, size: %d"
			", style: %d", _len, _fileVersion, humanVersion(_fileVersion), _lightswitch, _unk1, _commentFont, _commentSize, _commentStyle);
	debugC(1, kDebugLoading, "Cast::loadConfig(): stagecolor: %d, depth: %d",
			_stageColor, _bitdepth);
	if (debugChannelSet(1, kDebugLoading))
		_movieRect.debugPrint(1, "Cast::loadConfig(): Movie rect: ");
	debugC(1, kDebugLoading, "Cast::loadConfig(): directorVersion: %d", humanVer);

	// Fields required for checksum calculation
	// D3 fields - Macromedia did not increment the fileVersion from D2 to D3
	// so we just have to check if there are more bytes to read.
	if (stream->pos() < stream->size()) {

		//reading these fields for the sake of checksum calculation
		_field17 = stream->readByte();
		_field18 = stream->readByte();
		_field19 = stream->readSint32();

		/* version = */ stream->readUint16();	// We've already read it, this is offset 36

		_movieDepth = stream->readSint16();
		_field22 = stream->readSint32();
		_windowTemplateType = stream->readSint32();

		debugC(1, kDebugLoading, "Cast::loadConfig(): field17: %d, field18: %d, field19: %d, movieDepth: %d, field22: %d, windowTemplateType: %d",
			_field17, _field18, _field19, _movieDepth, _field22, _windowTemplateType);
	} else {
		// D2 and below

		_field17 = 0;
		_field18 = 0;
		_field19 = 0;

		_movieDepth = _bitdepth;
		_field22 = 0;
		_windowTemplateType = 0;
	}

	if (_version >= kFileVer400) {
		_windowTemplateBorder = stream->readSint32();
		_field25 = stream->readSByte();
		_field26 = stream->readSByte();

		_frameRate = stream->readSint16();
		_platformID = stream->readUint16();
		_platform = platformFromID(_platformID);

		_protection = stream->readSint16();
		_isProtected = (_protection % 23) == 0;
		_field29 = stream->readSint32();
		_checksum = stream->readUint32();

		debugC(1, kDebugLoading, "Cast::loadConfig(): windowTemplateBorder: %d, field25: %d, field26: %d, frameRate: %d, platformID: %d",
				_windowTemplateBorder, _field25, _field26, _frameRate, _platformID);
		debugC(1, kDebugLoading, "Cast::loadConfig(): protection: %d, field29: %d, checksum: 0x%08x",
			_protection, _field29, _checksum);

		//Calculation and verification of checksum
		uint32 check = computeChecksum();

		if (check != _checksum)
			warning("BUILDBOT: The checksum for this VWCF resource is incorrect. Got %08x, but expected %08x", check, _checksum);

		if (_version >= kFileVer400 && _version < kFileVer500) {
			_field30 = stream->readSint16();

			_defaultPalette.member = stream->readSint16();
			// In this header value, the first builtin palette starts at 0 and
			// continues down into negative numbers.
			// For frames, 0 is used to represent an absence of a palette change,
			// with the builtin palettes starting from -1.
			if (_defaultPalette.member <= 0)
				_defaultPalette.member -= 1;
			else
				_defaultPalette.castLib = DEFAULT_CAST_LIB;
			for (int i = 0; i < 0x08; i++) {
				stream->readByte();
			}

			debugC(1, kDebugLoading, "Cast::loadConfig(): field30: %d, defaultPalette: %s", _field30, _defaultPalette.asString().c_str());
		} else if (_version >= kFileVer500) {
			_field30 = stream->readSint16();
			_defPaletteNum = stream->readSint16();
			_chunkBaseNum = stream->readSint32();
			_defaultPalette.castLib = stream->readSint16();
			_defaultPalette.member = stream->readSint16();
			if (_defaultPalette.member <= 0)
				_defaultPalette.member -= 1;

			debugC(1, kDebugLoading, "Cast::loadConfig(): field30: %d, defPaletteNum: %d, chunkBaseNum: %d, defaultPalette: %s",
				_field30, _defPaletteNum, _chunkBaseNum, _defaultPalette.asString().c_str());
		}

		// 80 bytes

		if (_version >= kFileVer600) {
			_netUnk1 = stream->readSByte();
			_netUnk2 = stream->readSByte();
			_netPreloadNumFrames = stream->readSint16();
			debugC(1, kDebugLoading, "Cast::loadConfig(): netUnk1: %d, netUnk2: %d, netPreloadNumFrames: %d",
				_netUnk1, _netUnk2, _netPreloadNumFrames);
		}

		// 84 bytes

		if (_version >= kFileVer1000 && stream->size() >= 100) {
			_windowFlags = stream->readUint32();
			_windowIconId.castLib = stream->readSint16();
			_windowIconId.member = stream->readSint16();
			_windowMaskId.castLib = stream->readSint16();
			_windowMaskId.member = stream->readSint16();
			_windowDragRegionMaskId.castLib = stream->readSint16();
			_windowDragRegionMaskId.member = stream->readSint16();

			debugC(1, kDebugLoading, "Cast::loadConfig(): windowFlags: %d, windowIconId: %s, windowMaskId: %s, windowDragRegionMaskId: %s",
				_windowFlags, _windowIconId.asString().c_str(), _windowMaskId.asString().c_str(), _windowDragRegionMaskId.asString().c_str());

			// 100 bytes
		}
		debugC(1, kDebugLoading, "Cast::loadConfig(): platform: %s, defaultPalette: %s, frameRate: %d", getPlatformAbbrev(_platform), _defaultPalette.asString().c_str(), _frameRate);
	}

	if (humanVer > _vm->getVersion()) {
		if (_vm->getVersion() > 0)
			warning("Movie is from later version v%d", humanVer);
		_vm->setVersion(humanVer);
	}

	if (_movieDepth != _vm->_colorDepth) {
		// TODO: switch Director and WindowManager to the requested color depth
		warning("STUB: loadConfig(): Movie bit depth is %d, but set to %d", _movieDepth, _vm->_colorDepth);
	}

	delete stream;
	return true;
}

// Sets the numbers of the first and the last member
void Cast::updateConfig(Common::Array<byte> &config, uint16 first, uint16 last) {
	if (config.size() < 16)
		return;

	WRITE_BE_UINT16(&config[12], first);
	WRITE_BE_UINT16(&config[14], last);
	if (config.size() < 68)	// No checksum before Director 4
		return;

	_castArrayStartForChecksum = first;
	_castArrayEndForChecksum = last;
	WRITE_BE_UINT32(&config[64], computeChecksum());
}

void Cast::updateSettings(Common::Array<byte> &config) {
	if (config.size() < 68)
		return;

	config[30] = _field17;
	config[53] = _field26;
	WRITE_BE_UINT32(&config[64], computeChecksum());

	if (config.size() < 100) {
		if (_vm->getVersion() >= 1000)
			warning("Cast::updateSettings(): The movie is too old to keep the display template");
		return;
	}

	WRITE_BE_UINT32(&config[44], _windowTemplateType);
	WRITE_BE_UINT32(&config[48], _windowTemplateBorder);
	WRITE_BE_UINT32(&config[84], _windowFlags);
	const CastMemberID *ids[] = { &_windowIconId, &_windowMaskId, &_windowDragRegionMaskId };
	for (int i = 0; i < ARRAYSIZE(ids); i++) {
		WRITE_BE_UINT16(&config[88 + i * 4], ids[i]->castLib);
		WRITE_BE_UINT16(&config[90 + i * 4], ids[i]->member);
	}

	WRITE_BE_UINT32(&config[64], computeChecksum());
}

uint32 Cast::getFileLibResourceId() const {
	if (!_isExternal)
		return _libResourceId;

	// External casts have a single library. Its resource id lives in the
	// cast file's own KEY* table (1024 in D5/D6, e.g. 0x00010400 in D7+),
	// so resolve it from the archive's CAS* resource instead of assuming 1024.
	Common::Array<uint32> casStar = _castArchive->getResourceIDList(MKTAG('C', 'A', 'S', '*'));
	if (casStar.empty())
		return 1024;

	return _castArchive->getResourceDetail(MKTAG('C', 'A', 'S', '*'), casStar[0]).libResourceId;
}

// Members name the cast of a palette or of a film loop's sprite by its position in this list.
// Internal casts are there with their number in the movie, external ones with their path
void Cast::loadCastReferences(Common::SeekableReadStreamEndian &stream) {
	stream.seek(stream.readUint32BE());
	const uint16 count = stream.readUint16BE();
	Common::Array<uint32> offsets;
	for (uint i = 0; i <= count && !stream.eos(); i++)	// The last one is the size of the data
		offsets.push_back(stream.readUint32BE());
	const int64 data = stream.pos();

	for (uint i = 0; i < count; i++) {
		int castLib = 0;
		if (i + 1 < offsets.size() && offsets[i + 1] >= offsets[i] + 2 && data + offsets[i + 1] <= stream.size()) {
			stream.seek(data + offsets[i]);
			castLib = stream.readSint16BE();

			const Cast *cast = _movie->getCasts()->getValOrDefault(castLib, nullptr);
			if (castLib > 0 && (!cast || cast->_isExternal)) {
				warning("Cast::loadCastReferences(): There is no internal cast %d", castLib);
				castLib = 0;
			} else if (castLib <= 0 && offsets[i + 1] > offsets[i] + 2) {
				castLib = 0;

				const Common::String name = stream.readPascalString();
				const Common::Path path = findMoviePath(name);
				for (auto &it : *_movie->getCasts()) {
					if (it._value->_isExternal && it._value->getArchive() && it._value->getArchive()->getPathName() == path
							&& (!castLib || it._key < castLib))
						castLib = it._key;
				}

				if (!castLib)
					warning("STUB: Cast::loadCastReferences(): '%s' isn't a cast of the movie, it should be loaded for %s",
						utf8ToPrintable(name).c_str(), _castName.c_str());
			}
		}

		debugC(4, kDebugLoading, "Cast::loadCastReferences(): %d is castLib %d", i, castLib);
		_castReferences.push_back(castLib);
	}
}

// Returns 0 for an unknown cast
int Cast::castLibFromReference(int reference) const {
	if (reference == -1)
		return _castLibID;
	return reference >= 0 && reference < (int)_castReferences.size() ? _castReferences[reference] : 0;
}

int Cast::castLibToReference(int castLib) const {
	if (castLib == _castLibID)
		return -1;

	for (uint i = 0; i < _castReferences.size(); i++) {
		if (_castReferences[i] == castLib)
			return i;
	}

	warning("STUB: Cast::castLibToReference(): castLib %d isn't in the list of %s", castLib, _castName.c_str());
	return -1;
}

void Cast::loadCast() {
	Common::SeekableReadStreamEndian *r = nullptr;

	if (!_castArchive) {	// The file of the cast library is missing
		_version = _movie->getCast()->_version;
		_loadedCast = new Common::HashMap<int, CastMember *>();
		return;
	}

	// Font Directory
	_vm->_wm->_fontMan->loadFonts(_castArchive->getPathName());

	debugC(1, kDebugLoading, "****** Loading cast member data for cast libID %d (%s)", _castLibID, _castName.c_str());

	// CastMember Information Array
	if (_castArchive->hasResource(MKTAG('V', 'W', 'C', 'R'), -1)) {
		_castIDoffset = _castArchive->getResourceIDList(MKTAG('V', 'W', 'C', 'R'))[0];
		loadCastDataVWCR(*(r = _castArchive->getResource(MKTAG('V', 'W', 'C', 'R'), _castIDoffset)));
		delete r;
	} else if (_accelerator) {
		loadCastDataAccelerator();
	} else if (_version < kFileVer100) {
		loadCastDataVW();
	}

	// Font Mapping
	if ((r = _castArchive->getMovieResourceIfPresent(MKTAG('V', 'W', 'F', 'M'))) != nullptr) {
		loadFontMap(*r);
		delete r;
	}

	// Cross-Platform Font Mapping
	loadFXmp();

	// Font Mapping D4
	// Every cast library in a file has a table of its own
	if (_vm->getVersion() >= 400 && _castArchive->hasResource(MKTAG('F', 'm', 'a', 'p'), -1)
			&& (r = _castArchive->getFirstResource(MKTAG('F', 'm', 'a', 'p'), getFileLibResourceId())) != nullptr) {
		loadFontMapV4(*r);
		delete r;
	}

	addFixedFonts();

	// Other casts, the members need them
	_castReferences.clear();
	if (_version >= kFileVer500 && _castArchive->hasResource(MKTAG('c', 'c', 'l', ' '), -1)
			&& (r = _castArchive->getFirstResource(MKTAG('c', 'c', 'l', ' '), getFileLibResourceId())) != nullptr) {
		loadCastReferences(*r);
		delete r;
	}

	// Pattern Tiles
	if ((r = _castArchive->getMovieResourceIfPresent(MKTAG('V', 'W', 'T', 'L'))) != nullptr) {
		loadVWTL(*r);
		delete r;
	}

	// External sound files
	if ((r = _castArchive->getMovieResourceIfPresent(MKTAG('S', 'T', 'R', ' '))) != nullptr) {
		loadExternalSound(*r);
		delete r;
	}


	if (_castArchive->hasResource(MKTAG('X', 'C', 'O', 'D'), -1)) {
		Common::Array<uint32> xcod = _castArchive->getResourceIDList(MKTAG('X', 'C', 'O', 'D'));
		for (auto &iterator : xcod) {
			Resource res = _castArchive->getResourceDetail(MKTAG('X', 'C', 'O', 'D'), iterator);
			debug(0, "Detected XObject '%s'", res.name.c_str());
			g_lingo->openXLib(res.name, kXObj, _castArchive->getPathName());
		}
	}

	Common::Array<uint32> cinf = _castArchive->getResourceIDList(MKTAG('C', 'i', 'n', 'f'));
	if (cinf.size() > 0) {
		debugC(2, kDebugLoading, "****** Loading %d CastLibInfos Cinf", cinf.size());

		for (auto &iterator : cinf) {
			loadCastLibInfo(*(r = _castArchive->getResource(MKTAG('C', 'i', 'n', 'f'), iterator)), iterator);
			delete r;
		}
	}

	Common::Array<uint32> vwci = _castArchive->getResourceIDList(MKTAG('V', 'W', 'C', 'I'));
	if (vwci.size() > 0) {
		debugC(2, kDebugLoading, "****** Loading %d CastInfos VWCI", vwci.size());

		for (auto &iterator : vwci) {
			loadCastInfo(*(r = _castArchive->getResource(MKTAG('V', 'W', 'C', 'I'), iterator)), iterator - _castIDoffset);
			delete r;
		}
	}

	if (!_loadedCast)
		_loadedCast = new Common::HashMap<int, CastMember *>();

	const uint32 libResourceId = getFileLibResourceId();
	const Common::Array<uint32> cast = _castArchive->getCastList(libResourceId);

	if (cast.size() > 0) {
		debugC(2, kDebugLoading, "****** Loading CASt resources for libId %d (%s), resourceId %d", _castLibID, _castName.c_str(), libResourceId);

		int idx = 0;

		for (uint castId = 0; castId < cast.size(); castId++) {
			if (!cast[castId] || !_castArchive->hasResource(MKTAG('C', 'A', 'S', 't'), cast[castId]))
				continue;

			Resource res = _castArchive->getResourceDetail(MKTAG('C', 'A', 'S', 't'), cast[castId]);
			debugC(2, kDebugLoading, "CASt: resource %d, castId %d, libResourceId %d", cast[castId], castId, libResourceId);
			Common::SeekableReadStreamEndian *stream = _castArchive->getResource(MKTAG('C', 'A', 'S', 't'), cast[castId]);
			loadCastData(*stream, castId, &res);
			delete stream;

			if (debugChannelSet(-1, kDebugFewFramesOnly) && idx++ > 0 && !(idx % 200))
				debug("Loaded %d cast resources", idx);
		}
	}

	// The CastMemberInfo data should be loaded by now,
	// set up the cache used for cast member name lookups.
	rebuildCastNameCache();

	// Score Order List resources
	if ((r = _castArchive->getMovieResourceIfPresent(MKTAG('S', 'o', 'r', 'd'))) != nullptr) {
		loadSord(*r);
		delete r;
	}

	// Now process STXTs
	Common::Array<uint32> stxt = _castArchive->getResourceIDList(MKTAG('S','T','X','T'));
	debugC(2, kDebugLoading, "****** Loading %d STXT resources", stxt.size());

	for (auto &iterator : stxt) {
		_loadedStxts.setVal(iterator - _castIDoffset, new Stxt(this, *(r = _castArchive->getResource(MKTAG('S','T','X','T'), iterator))));
		debugC(3, kDebugText, "STXT: id %d", iterator - _castIDoffset);
		delete r;

		// Try to load movie script, it starts with a comment
		if (_version < kFileVer400) {
			if (debugChannelSet(-1, kDebugFewFramesOnly))
				warning("Compiling STXT %d", iterator);

			loadScriptV2(*(r = _castArchive->getResource(MKTAG('S','T','X','T'), iterator)), iterator - _castIDoffset);
			delete r;
		}
	}

	Common::Array<uint32> rte0 = _castArchive->getResourceIDList(MKTAG('R','T','E','0'));
	debugC(2, kDebugLoading, "****** Loading %d RTE0 resources", rte0.size());

	for (auto &iterator : rte0) {
		r = _castArchive->getResource(MKTAG('R','T','E','0'), iterator);
		debugC(3, kDebugText, "RTE0: id %d", iterator - _castIDoffset);
		_loadedRTE0s.setVal(iterator, new RTE0(this, *r));
		delete r;
	}

	Common::Array<uint32> rte1 = _castArchive->getResourceIDList(MKTAG('R','T','E','1'));
	debugC(2, kDebugLoading, "****** Loading %d RTE1 resources", rte1.size());

	for (auto &iterator : rte1) {
		r = _castArchive->getResource(MKTAG('R','T','E','1'), iterator);
		debugC(3, kDebugText, "RTE1: id %d", iterator - _castIDoffset);
		_loadedRTE1s.setVal(iterator, new RTE1(this, *r));
		delete r;
	}

	Common::Array<uint32> rte2 = _castArchive->getResourceIDList(MKTAG('R','T','E','2'));
	debugC(2, kDebugLoading, "****** Loading %d RTE2 resources", rte2.size());

	for (auto &iterator : rte2) {
		r = _castArchive->getResource(MKTAG('R','T','E','2'), iterator);
		debugC(3, kDebugText, "RTE2: id %d", iterator - _castIDoffset);
		_loadedRTE2s.setVal(iterator, new RTE2(this, *r, iterator));
		delete r;
	}

	// For D4+ we may request to force Lingo scripts and skip precompiled bytecode
	if (_version >= kFileVer400 && !debugChannelSet(-1, kDebugNoBytecode)) {
		// Try to load script context
		// Even for multiple casts, ID is 1024
		uint32 contextTag = _version >= kFileVer850 ? MKTAG('L', 'c', 't', 'X') : MKTAG('L', 'c', 't', 'x');
		if ((r = _castArchive->getFirstResource(contextTag, libResourceId)) != nullptr) {
			loadLingoContext(*r);
			delete r;
		}

		// Changed by Lingo before the movie was saved
		for (const auto &it : _castsInfo) {
			const CastMemberInfo *info = it._value;
			if (!info->isUncompiled() || (!_isExternal && !_movie->_hasChangedScripts))
				continue;

			const CastMember *member = getCastMember(it._key, false);
			const ScriptType type = member && member->_type == kCastLingoScript ? ((const ScriptCastMember *)member)->_scriptType : kCastScript;
			_lingoArchive->replaceCode(info->script.decode(Common::kUtf8), type, it._key, info->name.c_str());
		}
	}

	// External Cast Reference resources
	// Used only by authoring tools for referring to the external casts
	if (_castArchive->hasResource(MKTAG('S', 'C', 'R', 'F'), -1)) {
		debugC(4, kDebugLoading, "'SCRF' resource skipped");
	}
}

bool Cast::isEdited() const {
	if (!_erasedMembers.empty())
		return true;
	for (const auto &it : *_loadedCast)
		if (it._value->_index == -1 || it._value->isEdited())
			return true;
	return false;
}

bool Cast::hasUncompiledScripts() {
	for (const auto &it : _castsInfo) {
		if (it._value->isUncompiled())
			return true;
	}
	return false;
}

bool Cast::hasUnsavableChanges() {
	if (!_loadedCast)
		return false;

	for (auto &it : *_loadedCast) {
		CastMember *member = it._value;
		if ((member->_index == -1 || member->isEdited()) && !member->canWriteCastData()) {
			warning("STUB: Cast::hasUnsavableChanges(): %s cast member %d was %s but has no writer for version v%d",
					castType2str(member->_type), it._key,
					member->_index == -1 ? "created at runtime" : "modified", humanVersion(_version));
			return true;
		}
	}

	return false;
}

// The reverse of getMappedFont(). Fonts which are not in the file get a new number
typedef Common::Array<byte> InfoItem;

static void setInfoItem(Common::Array<InfoItem> &items, uint index, const InfoItem &item) {
	if (index >= items.size()) {
		if (item.empty())
			return;
		items.resize(index + 1);
	}
	items[index] = item;
}

static void setInfoTime(Common::Array<InfoItem> &items, uint index, uint32 time) {
	byte data[4];
	WRITE_BE_UINT32(data, time);
	if (time)
		setInfoItem(items, index, InfoItem(data, 4));
}

void Cast::setInfoString(Common::Array<InfoItem> &items, uint index, const Common::String &value, bool pascal) {
	// The original may have characters which are not kept
	if (index < items.size()) {
		InfoEntry entry;
		entry.len = items[index].size();
		if (entry.len) {
			entry.data = (byte *)malloc(entry.len);
			memcpy(entry.data, items[index].data(), entry.len);
		}

		if (entry.readString(pascal) == value)
			return;
	}

	Common::String text = encodeString(value);
	InfoItem item;
	if (!text.empty()) {
		if (pascal) {
			if (text.size() > 255) {
				warning("Cast::setInfoString(): Shortened '%s'", text.c_str());
				text = text.substr(0, 255);
			}

			item.push_back(text.size());
		}

		for (uint i = 0; i < text.size(); i++)
			item.push_back(text[i]);
		if (pascal && _version >= kFileVer400 && _version < kFileVer700)
			item.push_back(0);
	}

	setInfoItem(items, index, item);
}

static bool isEmptyGuid(const byte *guid) {
	for (int i = 0; i < 16; i++)
		if (guid[i])
			return false;
	return true;
}

void Cast::writeCastInfo(Common::SeekableWriteStream *writeStream, uint32 castId) {
	// A header, the ends of the items, which contain the properties, then the items
	CastMemberInfo *ci = getCastMemberInfo(castId);
	if (!ci)
		return;

	uint32 flags = ci->flags;
	const CastMember *member = getCastMember(castId, false);
	if (member && member->_purgePriority != 3) {	// Normal
		static const byte purgeFlags[] = { kCastInfoPurgeNever, kCastInfoPurgeLast, kCastInfoPurgeNext };
		flags = (flags & ~kCastInfoPurgeNext) | purgeFlags[member->_purgePriority];
	}

	if (member && member->_type == kCastSound && _version >= kFileVer400)
		flags = (flags & ~kCastInfoNotLooped) | (((const SoundCastMember *)member)->_looping ? 0 : kCastInfoNotLooped);

	Common::Array<InfoItem> items = ci->entries;
	setInfoString(items, 0, ci->script, false);
	setInfoString(items, 1, ci->name);
	setInfoString(items, 2, ci->directory);
	setInfoString(items, 3, ci->fileName);
	setInfoString(items, 4, _version < kFileVer500 ? ci->fileType : ci->propInit);
	if (!isEmptyGuid(ci->xtraGuid))
		setInfoItem(items, 9, InfoItem(ci->xtraGuid, 16));

	setInfoString(items, 10, ci->xtraDisplayName, false);
	if (!isEmptyGuid(ci->guid))
		setInfoItem(items, 15, InfoItem(ci->guid, 16));
	setInfoString(items, 16, ci->mediaFormatName, _version < kFileVer700);
	if (_version >= kFileVer800) {
		setInfoTime(items, 17, ci->creationTime);
		setInfoTime(items, 18, ci->modifiedTime);
	}

	if (ci->imageQuality != CastMemberInfo::kDefaultImageQuality || items.size() > 21) {
		InfoItem quality(4);
		WRITE_BE_UINT32(quality.data(), ci->imageQuality);
		setInfoItem(items, 21, quality);
	}

	setInfoString(items, 20, ci->comments, false);
	if (items.size() > 20 && !items[20].empty() && items[20].back())
		items[20].push_back(0);

	const bool hasScriptId = _version >= kFileVer400;
	if (!hasScriptId && items.size() < 5)
		items.resize(5);

	writeStream->writeUint32BE((hasScriptId ? 20 : 16) + ci->header.size());		// Size of the header
	writeStream->writeUint32BE(ci->unk1);
	writeStream->writeUint32BE(ci->unk2);
	writeStream->writeUint32BE(flags);

	if (hasScriptId)
		writeStream->writeUint32BE(ci->scriptId);
	if (!ci->header.empty())
		writeStream->write(ci->header.data(), ci->header.size());
	writeStream->writeUint16BE(items.size());

	uint32 end = 0;
	writeStream->writeUint32BE(end);
	for (const auto &item : items) {
		end += item.size();
		writeStream->writeUint32BE(end);
	}

	for (const auto &item : items)
		if (!item.empty())
			writeStream->write(item.data(), item.size());
}

uint32 Cast::computeChecksum() {
	uint humanVer = humanVersion(_version);

	//Calculation and verification of checksum
	uint32 check = _len + 1;
	check *= _fileVersion + 2;
	check /= _checkRect.top + 3;
	check *= _checkRect.left + 4;
	check /= _checkRect.bottom + 5;
	check *= _checkRect.right + 6;
	check -= _castArrayStartForChecksum + 7;
	check *= _castArrayEndForChecksum + 8;
	check -= (int8)_readRate + 9;
	check -= _lightswitch + 10;

	int32 operand11;
	if (humanVer < 700) {
		operand11 = _unk1;
	} else {
		// Reconstructs the int16 Director summed here pre-D7 (ProjectorRays)
		operand11 = _castArchive->_isBigEndian
			? (int16)((_D7stageColorG << 8) | _D7stageColorB)
			: (int16)((_D7stageColorB << 8) | _D7stageColorG);
	}
	check += operand11 + 11;

	check *= _commentFont + 12;
	check += _commentSize + 13;

	if (humanVer < 800)
		check *= (uint8)((_commentStyle >> 8) & 0xFF) + 14;
	else
		check *= _commentStyle + 14;

	int32 operand15 = (humanVer < 700) ? _stageColor : _D7stageColorR;
	check += operand15 + 15;


	check += _bitdepth + 16;
	check += _field17 + 17;
	check *= _field18 + 18;
	check += _field19 + 19;
	check *= _version + 20;
	check += _movieDepth + 21;
	check += _field22 + 22;
	check += _windowTemplateType + 23;
	check += _windowTemplateBorder + 24;
	check *= _field25 + 25;
	check += _frameRate + 26;
	check *= _platformID + 27;
	check *= (_protection * 0xE06) + 0xFF450000u;
	check ^= MKTAG('r', 'a', 'l', 'f');

	return check;
}

Common::String Cast::getLinkedPath(int castId) {
	if (!_castsInfo.contains(castId))
		return Common::String();
	Common::String filename = _castsInfo[castId]->fileName;
	if (filename.empty())
		return Common::String();
	Common::String directory = _castsInfo[castId]->directory;
	if (!directory.empty() && directory.lastChar() != g_director->_dirSeparator)
		directory += g_director->_dirSeparator;
	return directory + filename;
}

Common::String Cast::getVideoPath(int castId) {
	Common::String res;
	CastMember *cast = _loadedCast->getVal(castId);

	if (cast->_type != kCastDigitalVideo)
		return res;

	DigitalVideoCastMember *digitalVideoCast = (DigitalVideoCastMember *)cast;
	uint32 tag = MKTAG('M', 'o', 'o', 'V');
	uint16 videoId = (uint16)(castId + _castIDoffset);

	if (_version >= kFileVer400 && digitalVideoCast->_children.size() > 0) {
		for (auto &it : digitalVideoCast->_children) {
			if (it.tag == MKTAG('M', 'o', 'o', 'V')) {
				videoId = it.index;
				tag = it.tag;
				break;
			}
		}
	}

	Common::SeekableReadStreamEndian *videoData = nullptr;

	switch (tag) {
	case MKTAG('M', 'o', 'o', 'V'):
		if (_castArchive->hasResource(MKTAG('M', 'o', 'o', 'V'), videoId)) {
			debugC(2, kDebugLoading, "****** Loading 'MooV' id: %d", videoId);
			videoData = _castArchive->getResource(MKTAG('M', 'o', 'o', 'V'), videoId);
		}
		break;
	}

	if (videoData == nullptr || videoData->size() == 0) {
		// video file is linked, load from the filesystem
		res = getLinkedPath(castId);
	} else {
		Video::QuickTimeDecoder qt;
		qt.loadStream(videoData);
		videoData = nullptr;
		res = decodeString(qt.getAliasPath());
		if (res.empty()) {
			warning("STUB: Cast::getVideoPath(%d): unsupported non-alias MooV block found", castId);
		}
	}
	if (videoData)
		delete videoData;

	return res;
}

Common::SeekableReadStreamEndian *Cast::getResource(uint32 tag, uint32 id) {
	if (!_castArchive || !_castArchive->hasResource(tag, id))
		return nullptr;

	return _castArchive->getResource(tag, id);
}

PaletteV4 Cast::loadPalette(Common::SeekableReadStreamEndian &stream, int id) {
	int size = stream.size();
	debugC(3, kDebugLoading, "Cast::loadPalette(): %d bytes", size);
	if (debugChannelSet(5, kDebugLoading))
		stream.hexdump(stream.size());

	int steps = size / 6;
	debugC(3, kDebugLoading, "Cast::loadPalette(): %d steps", steps);

	byte *palette = new byte[steps * 3];

	int colorIndex = 0;
	for (int i = 0; i < steps; i++) {
		if (colorIndex >= steps) {
			warning("Cast::loadPalette(): attempted to set invalid color index %d, aborting", colorIndex);
			break;
		}

		// Ignoring the lower 8 bits of a 16-bit data
		palette[3 * colorIndex] = stream.readByte();
		stream.readByte();

		palette[3 * colorIndex + 1] = stream.readByte();
		stream.readByte();

		palette[3 * colorIndex + 2] = stream.readByte();
		stream.readByte();
		colorIndex += 1;
	}
	PaletteV4 pal(CastMemberID(), palette, steps);
	return pal;
}

void Cast::loadCastDataVWCR(Common::SeekableReadStreamEndian &stream) {
	debugC(1, kDebugLoading, "****** Loading CastMember rects VWCR. start: %d, end: %d", _castArrayStart, _castArrayEnd);

	_loadedCast = new Common::HashMap<int, CastMember *>();

	for (uint16 id = _castArrayStart; id <= _castArrayEnd; id++) {
		byte size = stream.readByte();
		uint32 tag;
		if (size == 0)
			continue;

		if (debugChannelSet(5, kDebugLoading))
			stream.hexdump(size);

		// these bytes are common but included in cast size
		uint8 castType = stream.readByte();
		size -= 1;
		uint8 flags1 = 0;
		if (size) {
			flags1 = stream.readByte();
			size -= 1;
		}

		int returnPos = stream.pos() + size;
		Common::Array<byte> data(size);
		if (size)
			stream.read(data.data(), size);

		stream.seek(returnPos - size);
		CastMember *target = nullptr;
		switch (castType) {
		case kCastBitmap:
			debugC(3, kDebugLoading, "Cast::loadCastDataVWCR(): CastTypes id: %d(%s) BitmapCastMember", id, numToCastNum(id));
			if (_castArchive->hasResource(MKTAG('B', 'I', 'T', 'D'), id + _castIDoffset))
				tag = MKTAG('B', 'I', 'T', 'D');
			else if (_castArchive->hasResource(MKTAG('D', 'I', 'B', ' '), id + _castIDoffset))
				tag = MKTAG('D', 'I', 'B', ' ');
			else {
				warning("Cast::loadCastDataVWCR(): non-existent reference to BitmapCastMember");
				break;
			}

			target = new BitmapCastMember(this, id, stream, tag, _version, flags1);
			break;
		case kCastText:
			debugC(3, kDebugLoading, "Cast::loadCastDataVWCR(): CastTypes id: %d(%s) TextCastMember", id, numToCastNum(id));
			target = new TextCastMember(this, id, stream, _version, flags1);
			break;
		case kCastShape:
			debugC(3, kDebugLoading, "Cast::loadCastDataVWCR(): CastTypes id: %d(%s) ShapeCastMember", id, numToCastNum(id));
			target = new ShapeCastMember(this, id, stream, _version);
			break;
		case kCastButton:
			debugC(3, kDebugLoading, "Cast::loadCastDataVWCR(): CastTypes id: %d(%s) ButtonCast", id, numToCastNum(id));
			target =new TextCastMember(this, id, stream, _version, flags1, true);
			break;
		case kCastSound:
			debugC(3, kDebugLoading, "Cast::loadCastDataVWCR(): CastTypes id: %d(%s) SoundCastMember", id, numToCastNum(id));
			target = new SoundCastMember(this, id, stream, _version);
			break;
		case kCastDigitalVideo:
			debugC(3, kDebugLoading, "Cast::loadCastDataVWCR(): CastTypes id: %d(%s) DigitalVideoCastMember", id, numToCastNum(id));
			target = new DigitalVideoCastMember(this, id, stream, _version);
			break;
		case kCastPalette:
			debugC(3, kDebugLoading, "Cast::loadCastDataVWCR(): CastTypes id: %d(%s) PaletteCastMember", id, numToCastNum(id));
			target = new PaletteCastMember(this, id, stream, _version);
			// load the palette now, as there are no CastInfo structs
			target->load();
			break;
		case kCastFilmLoop:
			debugC(3, kDebugLoading, "Cast::loadCastDataVWCR(): CastTypes id: %d(%s) FilmLoopCastMember", id, numToCastNum(id));
			target = new FilmLoopCastMember(this, id, stream, _version);
			break;

		case kCastPicture:
			debugC(3, kDebugLoading, "Cast::loadCastDataVWCR(): CastTypes id: %d(%s) PictureCastMember", id, numToCastNum(id));
			target = new PictureCastMember(this, id);
			break;

		default:
			warning("Cast::loadCastDataVWCR(): Unhandled cast id: %d(%s), type: %d, %d bytes", id, numToCastNum(id), castType, size);
			break;
		}

		if (target) {
			// The resources of a member have its number
			const uint32 resourceId = id + _castIDoffset;
			target->_index = resourceId;
			target->_flags1 = flags1;

			for (uint32 type : _castArchive->getResourceTypeList()) {
				if (_castArchive->hasResource(type, resourceId))
					target->_children.push_back(_castArchive->getResourceDetail(type, resourceId));
			}

			if (castType == kCastPicture)
				((PictureCastMember *)target)->readFrame();
			if (target->canWriteCastData())
				target->keepCastData(data.data(), data.size());
			setCastMember(id, target);
		}

		stream.seek(returnPos);
	}
}

void Cast::loadExternalSound(Common::SeekableReadStreamEndian &stream) {
	Common::String str = stream.readString();
	str.trim();
	debugC(1, kDebugLoading, "****** Loading External Sound File %s", str.c_str());
	str = g_director->getCurrentPath() + str;

	Common::Path resPath = findPath(str, true, true, false);

	if (resPath.empty()) {
		warning("Cast::loadExternalSound: could not find external sound file %s", str.c_str());
		return;
	}

	g_director->openArchive(resPath);
}

void Cast::loadCastData(Common::SeekableReadStreamEndian &stream, uint16 id, Resource *res) {
	// IDs are stored as relative to the start of the cast array.
	id += _castArrayStart;

	// D4+ variant
	if (stream.size() == 0)
		return;

	// A sound without a name has only the header in Director 4
	if (stream.size() < (_version < kFileVer500 ? 7 : 10)) {
		warning("Cast::loadCastData(): CASt data id %d is too small", id);
		return;
	}

	debugC(3, kDebugLoading, "Cast::loadCastData(): CASt: id: %d", id);

	if (debugChannelSet(5, kDebugLoading) && stream.size() < 2048)
		stream.hexdump(stream.size());

	uint32 castDataSize, castInfoSize,  castType, castDataSizeToRead, castDataOffset, castInfoOffset;
	uint8 flags1 = 0xFF;

	// D2-3 cast members should be loaded in loadCastDataVWCR
	if (_version >= kFileVer400 && _version < kFileVer500) {
		castDataSize = stream.readUint16();
		castDataSizeToRead = castDataSize;
		castInfoSize = stream.readUint32();

		// these bytes are common but included in cast size
		castType = stream.readByte();
		castDataSizeToRead -= 1;
		if (castDataSizeToRead) {
			flags1 = stream.readByte();
			castDataSizeToRead -= 1;
		}
		castDataOffset = stream.pos();
		castInfoOffset = stream.pos() + castDataSizeToRead;
	} else if (_version >= kFileVer500) { // After D5 there are no changes, TODO: Check D12
		castType = stream.readUint32();
		castInfoSize = stream.readUint32();
		castDataSize = stream.readUint32();
		castDataSizeToRead = castDataSize;
		castInfoOffset = stream.pos();
		castDataOffset = stream.pos() + castInfoSize;
	} else {
		error("Cast::loadCastData: unsupported Director version v%d (%d)", humanVersion(_version), _version);
	}

	debugC(3, kDebugLoading, "Cast::loadCastData(): CASt: id: %d type: %s (%x) castDataSize: %d castInfoSize: %d (%x)",
		id, castType2str((CastType)castType), castType, castDataSize, castInfoSize, castInfoSize);

	// read the cast member itself
	byte *data = (byte *)calloc(castDataSizeToRead, 1);
	stream.seek(castDataOffset);
	stream.read(data, castDataSizeToRead);
	Common::MemoryReadStreamEndian castStream(data, castDataSizeToRead, stream.isBE());

	if (_loadedCast->contains(id)) {
		warning("Cast::loadCastData(): Multiple cast members with ID %d, overwriting", id);
		eraseCastMember(id);
	}

	CastMember *target = nullptr;
	switch (castType) {
	case kCastBitmap:
	case kCastOLE:	// Has a picture like a bitmap
		debugC(3, kDebugLoading, "Cast::loadCastData(): loading kCastBitmap (%d children)", res->children.size());
		target = new BitmapCastMember(this, id, castStream, res->tag, _version, flags1);
		break;
	case kCastSound:
		debugC(3, kDebugLoading, "Cast::loadCastData(): loading kCastSound (%d children)", res->children.size());
		target = new SoundCastMember(this, id, castStream, _version);
		break;
	case kCastText:
		debugC(3, kDebugLoading, "Cast::loadCastData(): loading kCastText (%d children)", res->children.size());
		target = new TextCastMember(this, id, castStream, _version, flags1);
		break;
	case kCastShape:
		debugC(3, kDebugLoading, "Cast::loadCastData(): loading kCastShape (%d children)", res->children.size());
		target = new ShapeCastMember(this, id, castStream, _version);
		break;
	case kCastButton:
		debugC(3, kDebugLoading, "Cast::loadCastData(): loading kCastButton (%d children)", res->children.size());
		target = new TextCastMember(this, id, castStream, _version, flags1, true);
		break;
	case kCastLingoScript:
		debugC(3, kDebugLoading, "Cast::loadCastData(): loading kCastLingoScript");
		target = new ScriptCastMember(this, id, castStream, _version);
		break;
	case kCastRichText:
		debugC(3, kDebugLoading, "Cast::loadCastData(): loading kCastRichText (%d children)", res->children.size());
		target = new RichTextCastMember(this, id, castStream, _version);
		break;
	case kCastDigitalVideo:
		debugC(3, kDebugLoading, "Cast::loadCastData(): loading kCastDigitalVideo (%d children)", res->children.size());
		target = new DigitalVideoCastMember(this, id, castStream, _version);
		break;
	case kCastFilmLoop:
		debugC(3, kDebugLoading, "Cast::loadCastData(): loading kCastFilmLoop (%d children)", res->children.size());
		target = new FilmLoopCastMember(this, id, castStream, _version);
		break;
	case kCastPalette:
		debugC(3, kDebugLoading, "Cast::loadCastData(): loading kCastPalette (%d children)", res->children.size());
		target = new PaletteCastMember(this, id, castStream, _version);
		break;
	case kCastPicture:
		debugC(3, kDebugLoading, "Cast::loadCastData(): loading kCastPicture (id=%d, %d children)", id, res->children.size());
		target = new PictureCastMember(this, id);
		break;
	case kCastMovie:
		debugC(3, kDebugLoading, "Cast::loadCastData(): loading kCastMovie (id=%d, %d children)",  id, res->children.size());
		target = new MovieCastMember(this, id, castStream, _version);
		break;
	case kCastTransition:
		debugC(3, kDebugLoading, "Cast::loadCastData(): loading kCastTransition (id=%d, %d children)",  id, res->children.size());
		target = new TransitionCastMember(this, id, castStream, _version);
		break;
	case kCastXtra: {
		debugC(3, kDebugLoading, "Cast::loadCastData(): loading kCastXtra (id=%d, %d children)",  id, res->children.size());
		XtraCastMember *xtra = new XtraCastMember(this, id, castStream, _version);
		target = XtraCastMember::promote(this, id, xtra);
		break;
	}
	default:
		warning("BUILDBOT: STUB: Cast::loadCastData(): Unhandled cast type: %d [%s] (id=%d, %d children)! This will be missing from the movie and may cause problems", castType, tag2str(castType), id, res->children.size());
		// also don't try and read the strings... we don't know what this item is.
		castInfoSize = 0;
		break;
	}
	if (target) {
		target->_castDataSize = castDataSize;
		target->_flags1 = flags1;
		target->_index = res->index;
		target->_sourceType = (CastType)castType;
		if (castType != kCastXtra && target->canWriteCastData())
			target->keepCastData(data, castDataSizeToRead);

		setCastMember(id, target);
	}
	if (castStream.eos()) {
		warning("BUILDBOT: Read past dataStream for id: %d type: %s", id, castType2str((CastType) castType));
	}

	int leftOver = castStream.size() - castStream.pos();
	if (leftOver > 0)
		warning("BUILDBOT: Left over bytes: %d in dataStream for id: %d type: %s", leftOver, id, castType2str((CastType) castType));

	if (target) { // Skip unhandled casts
		debugCN(3, kDebugLoading, "  Children: ");
		for (uint child = 0; child < res->children.size(); child++) {
			debugCN(3, kDebugLoading, "%d ", res->children[child].index);
			target->_children.push_back(res->children[child]);
		}
		debugCN(3, kDebugLoading, "\n");

		if (castType == kCastPicture)
			((PictureCastMember *)target)->readFrame();

		// The texts of the movie need its fonts, but do not know the members
		if (dynamic_cast<FontXtraCastMember *>(target))
			target->load();
	}

	free(data);

	// read the cast member info
	if (castInfoSize) {
		data = (byte *)calloc(castInfoSize, 1);
		stream.seek(castInfoOffset);
		stream.read(data, castInfoSize);
		Common::MemoryReadStreamEndian castInfoStream(data, castInfoSize, stream.isBE());
		loadCastInfo(castInfoStream, id);
		free(data);
	}
}

struct LingoContextEntry {
	int32 index;
	int16 nextUnused;
	bool unused;

	LingoContextEntry(int32 i, int16 n);
};

LingoContextEntry::LingoContextEntry(int32 i, int16 n)
	: index(i), nextUnused(n), unused(false) {}

class ChunkResolver : public LingoDec::ChunkResolver {
public:
	ChunkResolver(Cast *cast) : _cast(cast) {}
	~ChunkResolver() {
		for (auto &it : _scripts)
			delete it._value;

		for (auto &it : _scriptnames)
			delete it._value;
	}

	virtual LingoDec::Script *getScript(int32 id) {
		if (_scripts.contains(id))
			return _scripts[id];

		Common::SeekableReadStreamEndian *r;

		r = _cast->_castArchive->getResource(MKTAG('L', 's', 'c', 'r'), id);
		_scripts[id] = new LingoDec::Script(g_director->getVersion());
		_scripts[id]->read(*r);
		delete r;

		return _scripts[id];
	}

	virtual LingoDec::ScriptNames *getScriptNames(int32 id) {
		if (_scriptnames.contains(id))
			return _scriptnames[id];

		Common::SeekableReadStreamEndian *r;

		r = _cast->_castArchive->getResource(MKTAG('L', 'n', 'a', 'm'), id);
		_scriptnames[id] = new LingoDec::ScriptNames(_cast->_version);
		_scriptnames[id]->read(*r);
		delete r;

		return _scriptnames[id];
	}

private:
	Cast *_cast;
	Common::HashMap<int32, LingoDec::Script *> _scripts;
	Common::HashMap<int32, LingoDec::ScriptNames *> _scriptnames;
};

void Cast::loadLingoContext(Common::SeekableReadStreamEndian &stream) {
	if (_version >= kFileVer400) {
		debugC(1, kDebugCompile, "Add D4 script context");

		if (debugChannelSet(5, kDebugLoading)) {
			debugC(5, kDebugLoading, "Lctx header:");
			stream.hexdump(0x2a);
		}

		stream.readUint16();
		stream.readUint16();
		stream.readUint16();
		stream.readUint16();
		int32 itemCount = stream.readSint32();
		/* int32 itemCount2 = */ stream.readSint32();
		uint16 itemsOffset = stream.readUint16();
		/* uint16 entrySize = */ stream.readUint16();
		/* uint32 unk1 = */ stream.readUint32();
		/* uint32 fileType = */ stream.readUint32();
		/* uint32 unk2 = */ stream.readUint32();
		int32 nameTableId = stream.readSint32();
		/* int16 validCount = */ stream.readSint16();
		/* uint16 flags = */ stream.readUint16();
		int16 firstUnused = stream.readSint16();

		Common::SeekableReadStreamEndian *r;
		debugC(2, kDebugLoading, "****** Loading Lnam resource (%d)", nameTableId);
		_lingoArchive->addNamesV4(*(r = _castArchive->getResource(MKTAG('L','n','a','m'), nameTableId)));
		delete r;

		Common::Array<LingoContextEntry> entries;
		stream.seek(itemsOffset);
		for (int16 i = 1; i <= itemCount; i++) {
			if (debugChannelSet(5, kDebugLoading)) {
				debugC(5, kDebugLoading, "Context entry %d:", i);
				stream.hexdump(0xc);
			}

			stream.readUint32();
			int32 index = stream.readSint32();
			/* uint16 entryFlags = */ stream.readUint16();
			int16 nextUnused = stream.readSint16();
			entries.push_back(LingoContextEntry(index, nextUnused));
		}

		// mark unused entries
		int16 nextUnused = firstUnused;
		while (0 <= nextUnused && nextUnused < (int16)entries.size()) {
			LingoContextEntry &entry = entries[nextUnused];
			entry.unused = true;
			nextUnused = entry.nextUnused;
		}

		// compile scripts
		for (int16 i = 1; i <= (int16)entries.size(); i++) {
			LingoContextEntry &entry = entries[i - 1];
			if (entry.unused && entry.index < 0) {
				debugC(1, kDebugCompile, "Cast::loadLingoContext: Script %d is unused and empty", i);
				continue;
			}
			if (entry.unused) {
				debugC(1, kDebugCompile, "Cast::loadLingoContext: Script %d is unused but not empty", i);
				continue;
			}
			if (entry.index < 0) {
				debugC(1, kDebugCompile, "Cast::loadLingoContext: Script %d is used but empty", i);
				continue;
			}
			_lingoArchive->addCodeV4(*(r = _castArchive->getResource(MKTAG('L', 's', 'c', 'r'), entry.index)), i,
					getArchive()->getPathName().toString(g_director->_dirSeparator), _version);
			delete r;
		}

		// actually define scripts
		for (auto &it : _lingoArchive->lctxContexts) {
			ScriptContext *script = it._value;

			// Members can have a script without a type, nothing calls that
			if (script->_id >= 0 && !script->isFactory() && script->_scriptType != kNoneScript) {
				if (_lingoArchive->getScriptContext(script->_scriptType, script->_id)) {
					error("Cast::loadLingoContext: Script already defined for type %s, id %d", scriptType2str(script->_scriptType), script->_id);
				}
				_lingoArchive->scriptContexts[script->_scriptType][script->_id] = script;
				_lingoArchive->patchScriptHandler(script->_scriptType, CastMemberID(script->_id, _castLibID));
			} else {
				// Keep track of scripts that are not in scriptContexts
				// Those scripts need to be cleaned up on ~LingoArchive
				script->setOnlyInLctxContexts();
			}
			script->setCast(this);
		}
	} else {
		error("Cast::loadLingoContext: unsupported Director version v%d (%d)", humanVersion(_version), _version);
	}

	if (debugChannelSet(-1, kDebugImGui) || ConfMan.getBool("dump_scripts")) {
		// Rewind stream
		stream.seek(0);
		_chunkResolver = new ChunkResolver(this);
		_lingodec = new LingoDec::ScriptContext(_version, _chunkResolver);
		_lingodec->read(stream);

		_lingodec->parseScripts();

		for (auto it = _lingodec->scripts.begin(); it != _lingodec->scripts.end(); ++it) {
			debugC(9, kDebugCompile, "[%d/%d] %s", _castsScriptIds[it->first], it->first, it->second->scriptText("\n", false).c_str());
		}

		if (ConfMan.getBool("dump_scripts")) {
			for (auto it = _lingodec->scripts.begin(); it != _lingodec->scripts.end(); ++it) {
				Common::DumpFile out;
				ScriptType scriptType = kNoneScript;

				CastMember *member = getCastMemberByScriptId(it->first);
				if (member && member->_type == kCastLingoScript) {
					scriptType = ((ScriptCastMember *)member)->_scriptType;
				} else if (member) {
					scriptType = kCastScript;
				}

				Common::String filename = encodePathForDump(getArchive()->getPathName().toString(g_director->_dirSeparator));
				Common::Path lingoPath(dumpScriptName(filename.c_str(), scriptType, _castsScriptIds[it->first], "lingo"));

				if (out.open(lingoPath, true)) {
					Common::String decompiled = it->second->scriptText("\n", false);
					out.writeString(decompiled);
					out.flush();
					out.close();
				}
			}
		}
	}
}

void Cast::loadScriptV2(Common::SeekableReadStreamEndian &stream, uint16 id) {
	// In Director 2 (and Director 3 with compatibility mode), any text cast
	// member which begins with a comment "--" gets parsed as a movie script.
	// In this mode, fewer top-level keywords are recognised; this is indicated
	// by passing kLPPForceD2 to the Lingo preprocessor.

	/*uint32 unk1 = */ stream.readUint32();
	uint32 strLen = stream.readUint32();
	/*uin32 dataLen = */ stream.readUint32();
	Common::String script = stream.readString(0, strLen);

	// Check if this is a script. It must start with a comment.
	// See D2 Interactivity Manual pp.46-47 (Ch.2.11. Using a macro)
	if (script.empty() || !script.hasPrefix("--"))
		return;

	if (ConfMan.getBool("dump_scripts"))
		dumpScript(script.c_str(), kMovieScript, id);

	_lingoArchive->addCode(script.decode(Common::kMacRoman), kMovieScript, id, nullptr, kLPPForceD2|kLPPTrimGarbage);
	_lingoArchive->patchScriptHandler(kMovieScript, CastMemberID(id, _castLibID));
}

void Cast::dumpScript(const char *script, ScriptType type, uint16 id) {
	Common::DumpFile out;
	Common::Path buf(dumpScriptName(encodePathForDump(_macName).c_str(), type, id, "txt"));

	if (!out.open(buf, true)) {
		warning("Cast::dumpScript(): Can not open dump file %s", buf.toString(Common::Path::kNativeSeparator).c_str());
		return;
	}

	uint len = strlen(script);
	char *scriptCopy = (char *)malloc(len + 1);
	Common::strlcpy(scriptCopy, script, len + 1);

	for (uint i = 0; i < len; i++)
		if (scriptCopy[i] == '\r' && scriptCopy[i + 1] != '\n') // It is safe to check [i + 1], as '\0' != '\n'
			scriptCopy[i] = '\n';

	out.write(scriptCopy, len);

	out.flush();
	out.close();

	free(scriptCopy);

}

void Cast::loadCastInfo(Common::SeekableReadStreamEndian &stream, uint16 id) {
	if (!_loadedCast->contains(id))
		return;

	if (debugChannelSet(7, kDebugLoading)) {
		debug("Cast::loadingCastInfo: Loading cast info for castId: %d", id);
		stream.hexdump(stream.size());
	}
	InfoEntries castInfo = Movie::loadInfoEntries(stream, _version);

	CastMemberInfo *ci = new CastMemberInfo();
	Common::MemoryReadStreamEndian *entryStream;
	CastMember *member = _loadedCast->getVal(id);

	// We need this data while saving the cast information back
	// Is it possible that the count changes?
	ci->unk1 = castInfo.unk1;
	ci->unk2 = castInfo.unk2;
	ci->count = castInfo.strings.size();

	ci->flags = castInfo.flags;
	ci->header = castInfo.unknown;
	for (const auto &it : castInfo.strings)
		ci->entries.push_back(Common::Array<byte>(it.data, it.len));

	Common::String dumpS;

	// We have here variable number of strings. Thus, instead of
	// adding tons of ifs, we use this switch()
	switch ((int)castInfo.strings.size() - 1) {
	default:
		warning("Cast::loadCastInfo(): BUILDBOT: extra %d strings for castid %d", castInfo.strings.size() - 15, id);
		// fallthrough
	case 21:
		if (!castInfo.strings[21].len) {
			// Not set, the default stays
		} else if (castInfo.strings[21].len != 4) {
			warning("Cast::loadCastInfo(): BUILDBOT: INCORRECT imageQuality for castid %d", id);
			Common::hexdump(castInfo.strings[21].data, castInfo.strings[21].len);
		} else {
			ci->imageQuality = READ_BE_INT32(castInfo.strings[21].data);

			dumpS = Common::String::format("imageQuality: %d (0x%08X), ", ci->imageQuality, ci->imageQuality) + dumpS;
		}
		// fallthrough
	case 20:
		ci->comments = castInfo.strings[20].readString(false);
		dumpS = Common::String::format("comments: '%s', ", ci->comments.c_str()) + dumpS;
		// fallthrough
	case 19:
		ci->modifiedBy = castInfo.strings[19].readString(false);
		dumpS = Common::String::format("modifiedBy: '%s', ", ci->modifiedBy.c_str()) + dumpS;
		// fallthrough
	case 18:
		if (!castInfo.strings[18].len) {
			// Not set
		} else if (castInfo.strings[18].len != 4) {
			warning("Cast::loadCastInfo(): BUILDBOT: INCORRECT modifiedTime for castid %d", id);
			Common::hexdump(castInfo.strings[18].data, castInfo.strings[18].len);
		} else {
			ci->modifiedTime = READ_BE_INT32(castInfo.strings[18].data);
			dumpS = Common::String::format("modifiedTime: %d (0x%08X), ", ci->modifiedTime, ci->modifiedTime) + dumpS;
		}
		// fallthrough
	case 17:
		if (!castInfo.strings[17].len) {
			// Not set
		} else if (castInfo.strings[17].len != 4) {
			warning("Cast::loadCastInfo(): BUILDBOT: INCORRECT creationTime for castid %d", id);
			Common::hexdump(castInfo.strings[17].data, castInfo.strings[17].len);
		} else {
			ci->creationTime = READ_BE_INT32(castInfo.strings[17].data);
			dumpS = Common::String::format("creationTime: %d (0x%08X), ", ci->creationTime, ci->creationTime) + dumpS;
		}
		// fallthrough
	case 16:
		// Since D7 without a length
		ci->mediaFormatName = castInfo.strings[16].readString(_version < kFileVer700);
		dumpS = Common::String::format("mediaFormatName: '%s', ", ci->mediaFormatName.c_str()) + dumpS;
		// fallthrough
	case 15:
		if (castInfo.strings[15].len) {
			if (castInfo.strings[15].len != 16) {
				warning("Cast::loadCastInfo(): BUILDBOT: INCORRECT GUID for castid %d", id);
				Common::hexdump(castInfo.strings[15].data, castInfo.strings[15].len);
			} else {
				memcpy(ci->guid, castInfo.strings[15].data, 16);
				dumpS = "guid: <data>, " + dumpS;
			}
		}
		// fallthrough
	case 14:
		if (castInfo.strings[14].len) {
			warning("Cast::loadCastInfo(): BUILDBOT: dvWindowInfo for castid %d", id);
			Common::hexdump(castInfo.strings[14].data, castInfo.strings[14].len);
			ci->dvWindowInfo = Common::Array<byte>(castInfo.strings[14].data, castInfo.strings[14].len);

			dumpS = "dvWindowInfo: <data>, " + dumpS;
		}
		// fallthrough
	case 13:
		if (castInfo.strings[13].len) {
			entryStream = new Common::MemoryReadStreamEndian(castInfo.strings[13].data, castInfo.strings[13].len, stream.isBE());
			ci->scriptRect = Movie::readRect(*entryStream);
			delete entryStream;

			dumpS = Common::String::format("scriptRect: [%d,%d,%d,%d], ", ci->scriptRect.left, ci->scriptRect.top, ci->scriptRect.right, ci->scriptRect.bottom) + dumpS;
		}
		// fallthrough
	case 12:
		if (castInfo.strings[12].len) {
			Common::hexdump(castInfo.strings[12].data, castInfo.strings[12].len);
			ci->xtraRect.top = READ_BE_INT32(castInfo.strings[12].data);
			ci->xtraRect.left = READ_BE_INT32(castInfo.strings[12].data + 4);
			ci->xtraRect.bottom = READ_BE_INT32(castInfo.strings[12].data + 8);
			ci->xtraRect.right = READ_BE_INT32(castInfo.strings[12].data + 12);

			dumpS = Common::String::format("xtraRect: [%d,%d,%d,%d], ", ci->xtraRect.left, ci->xtraRect.top, ci->xtraRect.right, ci->xtraRect.bottom) + dumpS;
		}
		// fallthrough
	case 11:
		if (castInfo.strings[11].len) {
			// Breakpoints table, used only by the Authoring
			ci->bpTable = Common::Array<byte>(castInfo.strings[11].data, castInfo.strings[11].len);
			dumpS = Common::String::format("bpTable: <data %d bytes>, ", ci->bpTable.size()) + dumpS;
		}
		// fallthrough
	case 10:
		if (castInfo.strings[10].len) {
			Common::hexdump(castInfo.strings[10].data, castInfo.strings[10].len);
			ci->xtraDisplayName = castInfo.strings[10].readString(false); // C string
			dumpS = Common::String::format("xtraDisplayName: '%s', ", ci->xtraDisplayName.c_str()) + dumpS;
		}
		// fallthrough
	case 9:
		if (castInfo.strings[9].len) {
			if (castInfo.strings[9].len != 16) {
				warning("Cast::loadCastInfo(): BUILDBOT: INCORRECT xtraGUID for castid %d", id);
				Common::hexdump(castInfo.strings[9].data, castInfo.strings[9].len);
			} else {
				memcpy(ci->xtraGuid, castInfo.strings[9].data, 16);
				dumpS = "xtraGUID: <data>, " + dumpS;
			}
		}
		// fallthrough
	case 8:
		if (castInfo.strings[8].len) {
			entryStream = new Common::MemoryReadStreamEndian(castInfo.strings[8].data, castInfo.strings[8].len, stream.isBE());
			ci->rteEditInfo.read(entryStream);
			delete entryStream;
			dumpS = Common::String::format("rteEditInfo: { %s }, ", ci->rteEditInfo.toString().c_str()) + dumpS;
		}
		// fallthrough
	case 7:
		if (castInfo.strings[7].len) {
			entryStream = new Common::MemoryReadStreamEndian(castInfo.strings[7].data, castInfo.strings[7].len, stream.isBE());
			ci->textEditInfo.read(entryStream);
			delete entryStream;
			dumpS = Common::String::format("textEditInfo: { %s }, ", ci->textEditInfo.toString().c_str()) + dumpS;
		}
		// fallthrough
	case 6:
		if (castInfo.strings[6].len) {
			entryStream = new Common::MemoryReadStreamEndian(castInfo.strings[6].data, castInfo.strings[6].len, stream.isBE());

			int16 count = entryStream->readUint16();

			for (int16 i = 0; i < count; i++)
				ci->scriptStyle.read(*entryStream, this);
			delete entryStream;

			dumpS = "scriptStyle: <data>, " + dumpS;
		}
		// fallthrough
	case 5:
		if (castInfo.strings[5].len) {
			entryStream = new Common::MemoryReadStreamEndian(castInfo.strings[5].data, castInfo.strings[5].len, stream.isBE());
			ci->scriptEditInfo.read(entryStream);
			delete entryStream;
			dumpS = Common::String::format("scriptEditInfo: { %s }, ", ci->scriptEditInfo.toString().c_str()) + dumpS;
		}
		// fallthrough
	case 4:
		// The field changed its meaning in D5
		if (_version < kFileVer500) {
			ci->fileType = castInfo.strings[4].readString();

			dumpS = Common::String::format("fileType: '%s', ", ci->fileType.c_str()) + dumpS;

		} else {
			ci->propInit = castInfo.strings[4].readString();

			dumpS = Common::String::format("propInit: '%s', ", ci->propInit.c_str()) + dumpS;
		}
		// fallthrough
	case 3:
		ci->fileName = castInfo.strings[3].readString();
		dumpS = Common::String::format("fileName: '%s', ", ci->fileName.c_str()) + dumpS;
		// fallthrough
	case 2:
		ci->directory = castInfo.strings[2].readString();
		dumpS = Common::String::format("directory: '%s', ", ci->directory.c_str()) + dumpS;
		// fallthrough
	case 1:
		ci->name = castInfo.strings[1].readString();
		dumpS = Common::String::format("name: '%s', ", ci->name.c_str()) + dumpS;
		// fallthrough
	case 0:
		ci->script = castInfo.strings[0].readString(false);
		if (!ci->script.empty()) {
			dumpS = Common::String::format("script: %d bytes, ", ci->script.size()) + dumpS;
		}
		// fallthrough
	case -1:
		break;
	}

	if (castInfo.strings.size() > 0)
		debugC(4, kDebugLoading, "Cast::loadCastInfo(): castId: %d, size: %d, %s", id, castInfo.strings.size(), dumpS.c_str());
	else
		debugC(4, kDebugLoading, "Cast::loadCastInfo(): castId: %d, no castinfo", id);

	// For D4+ we may force Lingo scripts
	if (_version < kFileVer400 || debugChannelSet(-1, kDebugNoBytecode)) {
		if (!ci->script.empty()) {
			ScriptType scriptType = kCastScript;
			// the script type here could be wrong!
			if (member->_type == kCastLingoScript) {
				scriptType = ((ScriptCastMember *)member)->_scriptType;
			}

			if (ConfMan.getBool("dump_scripts"))
				dumpScript(ci->script.c_str(), scriptType, id);

			_lingoArchive->addCode(ci->script, scriptType, id, ci->name.c_str());
		}
	}

	// Looping = play-once bit (flags & 16) cleared
	if (_version >= kFileVer400 && member->_type == kCastSound) {
		((SoundCastMember *)member)->_looping = castInfo.flags & 16 ? 0 : 1;
	}

	// For PaletteCastMember, run load() as we need it right now
	if (member->_type == kCastPalette)
		member->load();

	ci->isExternal = castInfo.flags & 1;
	ci->autoHilite = castInfo.flags & 2;
	ci->scriptId = castInfo.scriptId;
	if (ci->scriptId != 0)
		_castsScriptIds[ci->scriptId] = id;

	_castsInfo[id] = ci;
}

void Cast::loadCastLibInfo(Common::SeekableReadStreamEndian &stream, uint16 id) {
	if (debugChannelSet(8, kDebugLoading)) {
		stream.hexdump(stream.size());
	}
	debugC(5, kDebugLoading, "Cast::loadCastLibInfo(): %d", id);
}

// Score order, 'Sord' resource
//
// Enlists all cast members as they're used in the movie
// It is used for more effective preloading
//
// And as such, not currently used by the ScummVM
void Cast::loadSord(Common::SeekableReadStreamEndian &stream) {
	stream.readUint32();
	stream.readUint32();
	stream.readUint32();
	stream.readUint32();
	stream.readUint16();
	stream.readUint16();

	uint numEntries = 0;
	uint16 castLibId = DEFAULT_CAST_LIB; // default for pre-D5
	uint16 memberId;
	while (!stream.eos()) {

		if (_version >= kFileVer500)
			castLibId = stream.readUint16LE();

		memberId = stream.readUint16LE();

		debugC(2, kDebugLoading, "Cast::loadSord(): entry %d - %u:%u", numEntries, castLibId, memberId);

		numEntries++;
	}

	debugC(1, kDebugLoading, "Cast::loadSord(): number of entries: %d", numEntries);
}

// Plain text, RTF and HTML. Director 4 does not import them.
static bool isTextFile(const Common::Path &path) {
	static const char *const endings[] = { ".txt", ".rtf", ".htm", ".html", ".cgi" };

	if (g_director->getVersion() < 500)
		return false;

	const Common::String name = path.baseName();
	for (auto &ending : endings)
		if (name.hasSuffixIgnoreCase(ending))
			return true;

	Common::MacFinderInfo info;

	return g_director->getPlatform() == Common::kPlatformMacintosh && Common::MacResManager::getFileFinderInfo(path, info) &&
		(info.type == MKTAG('T', 'E', 'X', 'T') || info.type == MKTAG('R', 'T', 'F', ' '));
}

void Cast::createTextMember(int castId, Common::SeekableReadStream &file) {
	Common::Array<byte> data(file.size());
	if (!data.empty())
		file.read(data.data(), data.size());

	CastMember *member = createCastMember(castId, g_director->getVersion() < 700 ? "richText" : "text");
	if (member->_type == kCastRichText) {
		TextXtra::Document document;
		TextXtra::readFile(data, document);
		((RichTextCastMember *)member)->_plainText = document.text;
	} else {
		((TextXtraCastMember *)member)->importFile(data);
	}
}

void Cast::setLinkedFile(int castId, const Common::String &file) {
	const CastMemberInfo *info = getCastMemberInfo(castId);
	if (!info || info->fileName.empty())	// Texts are never linked
		return;
	const Common::String folder = file.contains(g_director->_dirSeparator) ? Common::String() : g_director->getCurrentAbsolutePath();
	getCastMember(castId)->setField(kTheFileName, folder + file);
}

// It becomes a part of the movie. Videos are always linked.
// shortcut: it still uses its file and is saved as linked. Matters when the file is removed.
void Cast::unlinkMember(int castId) {
	CastMember *member = getCastMember(castId);
	CastMemberInfo *info = getCastMemberInfo(castId);
	if (member && info && (member->_type == kCastSound || member->_type == kCastBitmap))
		info->isImported = true;
}

// Empty if the member does not get the name of its file
static Common::String getNameOfFile(const CastMember &member, const Common::Path &path) {
	const int version = g_director->getVersion();
	const Common::String fileName = path.baseName();
	if (version >= 700 || (version >= 600 && member._type != kCastBitmap))
		return fileName.substr(0, fileName.findLastOf('.'));
	return version >= 500 && member._type == kCastDigitalVideo ? fileName : Common::String();
}

static bool isMediaType(CastType type) {
	return type == kCastBitmap || type == kCastSound || type == kCastDigitalVideo;
}

// With another file a member which is not linked turns into what is in this file.
// False if the member has to load the file by itself.
bool Cast::setMemberFile(int castId, const Common::String &file) {
	CastMember *member = getCastMember(castId);
	const CastMemberInfo *info = getCastMemberInfo(castId);
	if (!member || (info && info->isLinked()))
		return false;
	if (g_director->getVersion() < 500)	// Members inside of the movie stay there
		return isMediaType(member->_type) && member->_type != kCastDigitalVideo;

	// shortcut: the other Xtras, film loops and movies always keep their type
	if (member->_type == kCastMovie || member->_type == kCastFilmLoop ||
		(member->_type == kCastXtra && !member->hasProp("html")))
		return false;

	const Common::Path path = findPath(file);
	const Common::String name = info ? info->name : Common::String(), script = info ? info->script : Common::String();
	const uint32 scriptId = info ? info->scriptId : 0;
	const bool isMedia = isMediaType(member->_type);
	if (path.empty())
		return true;

	if (!importFileInto(castId, path, true, true, member)) {
		CastMemberInfo *oldInfo = getCastMemberInfo(castId);
		if (isMedia && name.empty() && oldInfo) {
			oldInfo->name = getNameOfFile(*member, path);
			rebuildCastNameCache();
		}

		return !isMedia;
	}

	CastMemberInfo *newInfo = getCastMemberInfo(castId);
	if (!name.empty())
		newInfo->name = name;
	newInfo->script = script;
	newInfo->scriptId = scriptId;
	rebuildCastNameCache();
	setLinkedFile(castId, file);

	return true;
}

// WAV, AIFF and since Director 7 MP3 and SWA. The stream is left at its start
static bool isSoundFile(Common::SeekableReadStream &file) {
	const uint32 magic = file.readUint32BE(), version = file.readUint32BE(), type = file.readUint32BE();
	uint32 swaTag = 0;
	if (file.size() >= 40) {
		file.seek(36);
		swaTag = file.readUint32BE();
	}

	file.seek(0);
	if (magic == MKTAG('R', 'I', 'F', 'F'))
		return type == MKTAG('W', 'A', 'V', 'E');
	if (magic == MKTAG('F', 'O', 'R', 'M'))
		return type == MKTAG('A', 'I', 'F', 'F') || type == MKTAG('A', 'I', 'F', 'C');
	if (g_director->getVersion() < 700)
		return false;
	if ((magic >> 8) == MKTAG('\0', 'I', 'D', '3') || (magic >> 21) == 0x7ff)
		return true;

	// SWA begins with the length of the header, QuickTime files with a length too
	return version <= 2 ? magic == 36 : swaTag == MKTAG('M', 'A', 'C', 'R');
}

bool Cast::importFileInto(int castId, const Common::Path &path, bool isTrimmed, bool isLinked, const CastMember *kept, bool isDithered) {
	// hold off on overwriting the target until we're sure it is loaded
	Common::SeekableReadStream *file = Common::MacResManager::openFileOrDataFork(path);
	if (!file) {
		warning("Cast::importFileInto: file not found");
		return false;
	}

	const bool isImported = importStream(castId, *file, path, isTrimmed, isLinked, kept, isDithered);
	delete file;
	return isImported;
}

bool Cast::importData(int castId, const Common::Array<byte> &data, const Common::String &type) {
	Common::String ending = type.contains('.') ? type.substr(type.findLastOf('.') + 1) : type;
	ending.toLowercase();
	const Common::Path path("data." + ending);
	const bool isPicture = Common::String(" gif jfif jpe jpeg jpg pct pic pict png tga ").contains(" " + ending + " ");
	const bool isBitmap = (ending == "bmp" || ending == "dib") && data.size() > 2 && READ_BE_UINT16(data.data()) == MKTAG16('B', 'M');
	const bool isSound = Common::String(" aif aifc aiff mp3 swa wav wave ").contains(" " + ending + " ");
	if (!isPicture && !isBitmap && !isSound && !isTextFile(path)) {
		warning("Cast::importData(): Cannot import data of the type '%s'", type.c_str());
		return false;
	}

	Common::MemoryReadStream stream(data.data(), data.size());
	if ((isPicture || isSound) && isSound != isSoundFile(stream))
		return false;
	if (!importStream(castId, stream, path, true, false, nullptr))
		return false;

	CastMemberInfo *info = getCastMemberInfo(castId);
	info->name.clear();
	info->fileName.clear();
	info->flags &= ~kCastInfoLinked;
	info->isImported = false;
	rebuildCastNameCache();

	CastMember *member = getCastMember(castId);
	if (member->_type == kCastSound)
		((SoundCastMember *)member)->setFileData(data);

	return true;
}

bool Cast::importStream(int castId, Common::SeekableReadStream &file, const Common::Path &path, bool isTrimmed, bool isLinked, const CastMember *kept, bool isDithered) {
	CastMember *member = nullptr;
	uint32 magic1 = file.readUint32BE();
	uint32 magic2 = file.readUint32BE();
	uint32 magic3 = file.readUint32BE();
	file.seek(522, SEEK_SET);

	uint16 pictOpcode = file.readUint16BE();	// Behind the 512 byte header, the size and the frame
	file.seek(528, SEEK_SET);
	uint32 magic4 = file.readUint16BE();
	file.seek(0, SEEK_SET);

	Common::ScopedPtr<Image::ImageDecoder> picture(BitmapCastMember::createWebDecoder(magic1, path));
	if (!picture && (magic1 >> 16) == MKTAG16('B', 'M'))
		picture.reset(new Image::BitmapDecoder());

	const bool isText = isTextFile(path);
	if (isText) {
		if (!kept)
			removeMemberScript(castId);
		createTextMember(castId, file);
		member = getCastMember(castId);
		isLinked = false;
	} else if (picture) {
		if (picture->loadStream(file) && picture->getSurface())
			member = new BitmapCastMember(this, castId, picture.get());
		else
			warning("Cast::importFileInto(): Cannot read the picture '%s'", path.toString().c_str());
	} else if (isSoundFile(file)) {
		member = new SoundCastMember(this, castId);
	} else if (magic2 == MKTAG('m', 'o', 'o', 'v') ||
		magic2 == MKTAG('m', 'd', 'a', 't')) {
		// QuickTime file. Members which only get another file keep their type
		if (g_director->getVersion() >= 700)
			member = XtraCastMember::create(this, castId, "quickTimeMedia");
		else
			member = new DigitalVideoCastMember(this, castId);

		((DigitalVideoCastMember *)member)->_qtmovie = true;
	} else if (magic1 == MKTAG('R', 'I', 'F', 'F') && (magic3 == MKTAG('A', 'V', 'I', ' '))) {
		// AVI file
		member = new DigitalVideoCastMember(this, castId);
		((DigitalVideoCastMember *)member)->_avimovie = true;
	} else if (magic4 == 0xffff || magic4 == 0xfffe || pictOpcode == 0x1101) {
		// Apple PICT file
		Image::PICTDecoder *pict = new Image::PICTDecoder();
		picture.reset(pict);
		setupPictDecoder(*pict);

		if (pict->loadStream(file) && pict->getSurface())
			member = new BitmapCastMember(this, castId, pict);
		else
			warning("Cast::importFile(): Cannot read PICT '%s'", path.toString().c_str());
	}

	// Sounds and videos can load the file by themselves
	if (member && !isText && kept && isMediaType(kept->_type) && member->_type != kCastBitmap && member->_type == kept->_type) {
		delete member;
		return false;
	}

	if (member) {
		if (member->_type == kCastBitmap) {
			BitmapCastMember *bitmap = (BitmapCastMember *)member;
			if (_vm->getVersion() < 700 || !picture) {
				if (isTrimmed)
					bitmap->trimPicture();
			} else {
				const Graphics::Surface &surface = *picture->getSurface();
				if (isTrimmed && !BitmapCastMember::keepsBorder(surface, magic1))
					bitmap->trimPicture(BitmapCastMember::getNonWhiteRect(surface));

				bitmap->convertToStage(isDithered);
				bitmap->setProp("centerRegPoint", Datum(1));
				bitmap->setProp("trimWhiteSpace", Datum((int)isTrimmed));
				bitmap->setProp("alphaThreshold", Datum(1));

				if (surface.format.aBits())
					bitmap->setProp("useAlpha", Datum(1));
			}

			bitmap->fitToPicture();
		}

		if (!isText) {
			if (!kept)
				removeMemberScript(castId);
			setCastMember(castId, member);
		}

		delete getCastMemberInfo(castId);
		CastMemberInfo *info = new CastMemberInfo();
		const Common::String fileName = path.baseName();
		info->name = isText ? fileName.substr(0, fileName.findLastOf('.')) : getNameOfFile(*member, path);
		if (!isText && (_vm->getVersion() < 700 || member->_type != kCastBitmap || isLinked))
			info->fileName = path.toString(g_director->_dirSeparator);
		info->count = _version >= kFileVer600 ? 16 : 5;

		// shortcut: in Director it is a copy of the file, sounds and videos are saved as linked instead
		if (isLinked || member->_type == kCastSound || member->_type == kCastDigitalVideo)
			info->flags |= kCastInfoLinked;

		info->isImported = !isLinked && member->_type == kCastSound;
		_castsInfo[castId] = info;
		if (!info->name.empty())
			rebuildCastNameCache();
		if (member->_type == kCastDigitalVideo)
			((DigitalVideoCastMember *)member)->loadVideoFromCast();	// For its size
		return true;
	}

	return false;
}

// Pattern tiles
//
// Basically, a reference to Bitmap cast accompanied with rectrangle
void Cast::loadVWTL(Common::SeekableReadStreamEndian &stream) {
	debugC(1, kDebugLoading, "****** Loading CastMember petterns VWTL");

	Common::Rect r;
	uint16 castLibId = DEFAULT_CAST_LIB; // default for pre-D5
	uint16 memberId;

	for (int i = 0; i < kNumBuiltinTiles; i++) {
		stream.readUint32(); // unused

		if (_version >= kFileVer500)
			castLibId = stream.readUint16();

		memberId = stream.readUint16();

		r = Movie::readRect(stream);

		_tiles[i].bitmapId.castLib = castLibId;
		_tiles[i].bitmapId.member = memberId;
		_tiles[i].rect = r;

		debugC(2, kDebugLoading, "Cast::loadCastDataVWCR(): entry %d - %u:%u [%d, %d, %d, %d]", i, castLibId, memberId,
				r.left, r.top, r.right, r.bottom);
	}

}

Common::String Cast::formatCastSummary(int castId = -1) {
	Common::String result;
	Common::Array<int> castIds;
	for (auto it = _loadedCast->begin(); it != _loadedCast->end(); ++it) {
		castIds.push_back(it->_key);
	}
	Common::sort(castIds.begin(), castIds.end());
	for (auto it = castIds.begin(); it != castIds.end(); ++it) {
		if (castId > -1 &&  *it != castId)
			continue;
		CastMember *castMember = getCastMember(*it, false);
		CastMemberInfo *castMemberInfo = getCastMemberInfo(*it);
		Common::String info = castMember->formatInfo();
		result += Common::String::format("%5d", *it);
		if (_version < kFileVer400) {
			result += Common::String::format(" (%s)", numToCastNum(*it));
		}
		result += Common::String::format(": type=%s, name=\"%s\"",
			castType2str(castMember->_type),
			castMemberInfo ? castMemberInfo->name.c_str() : ""
		);

		if (castMemberInfo) {
			if (!castMemberInfo->fileName.empty())
				result += ", filename=\"" + castMemberInfo->directory + g_director->_dirSeparator + castMemberInfo->fileName + "\"";
			if (!castMemberInfo->script.empty())
				result += ", script=\"" + formatStringForDump(castMemberInfo->script) + "\"";
		}

		if (!info.empty()) {
			result += ", ";
			result += info;
		}
		result += "\n";
	}
	return result;
}

void Cast::rebuildCastNameCache() {
	_castsNames.clear();
	for (auto &it : _castsInfo) {
		const Common::String keys[] = { foldMemberName(it._value->name), foldMemberName(it._value->name, true) };
		for (int i = 0; i < (keys[0] == keys[1] ? 1 : 2) && !it._value->name.empty(); i++) {
			// Multiple casts can have the same name. In director only the earliest one is used for lookups.
			const Common::String &key = keys[i];
			if (!_castsNames.contains(key) || (_castsNames.getVal(key) > it._key)) {
				_castsNames[key] = it._key;
			}

			// Store name with type
			CastMember *member = _loadedCast->getValOrDefault(it._key, nullptr);
			if (!member)
				continue;

			Common::String cname = Common::String::format("%s:%d", key.c_str(), member->_type);
			if (!_castsNames.contains(cname) || (_castsNames.getVal(cname) > it._key)) {
				_castsNames[cname] = it._key;
			} else {
				debugC(4, kDebugLoading, "Cast::rebuildCastNameCache(): duplicate cast name: %s for castIDs: %d %d ", cname.c_str(), it._key, _castsNames[key]);
			}
		}
	}
}

} // End of namespace Director
