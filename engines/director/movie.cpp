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
#include "common/memstream.h"
#include "common/substream.h"

#include "director/types.h"
#include "engines/util.h"

#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/accelerator.h"
#include "director/archive.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/window.h"
#include "director/castmember/castmember.h"
#include "director/lingo/lingo-values.h"

namespace Director {

#include "director/blank-score.h"

Movie::Movie(Window *window) {
	_window = window;
	_vm = _window->getVM();
	_lingo = _vm->getLingo();

	_flags = 0;
	_stageColor = _vm->_wm->_colorWhite;

	_lastClickedSpriteId = 0;
	_controlBarChannel = -1;
	_controlBarDragged = false;
	_currentSpriteNum = 0;
	_currentEditableTextChannel = 0;
	_lastEventTime = _vm->getMacTicks();
	_lastKeyTime = _lastEventTime;
	_lastClickTime = _lastEventTime;
	_lastClickTime2 = 0;
	_lastClickReset = _lastEventTime;

	_lastMousePos = Common::Point(0, 0);
	_lastRollTime = _lastEventTime;
	_lastTimerReset = _lastEventTime;
	_nextEventId = 0;

	_videoPlayback = false;

	_currentDraggedChannel = nullptr;
	_currentHiliteChannelId = 0;
	_currentMouseDownChannelId = 0;
	_mouseDownWasInButton = false;
	_lastEnteredChannelId = 0;
	_currentHoveredSpriteId = 0;

	_version = 0;
	_platform = Common::kPlatformMacintosh;
	_allowOutdatedLingo = false;
	_remapPalettesWhenNeeded = false;
	_updateMovieEnabled = false;
	_executionStyle10 = false;
	_preLoadEventAbort = false;

	_movieArchive = nullptr;

	_cast = new Cast(this, DEFAULT_CAST_LIB);
	_casts.setVal(_cast->_castLibID, _cast);
	_sharedCast = nullptr;
	_score = new Score(this, true);

	_selEnd = -1;
	_selStart = -1;

	_lastTimeOut = _lastEventTime;

	_isBeepOn = false; // Beep is off by default in the original
}

Movie::~Movie() {
	if (_sharedCast && _sharedCast->getArchive()) {
		debug(0, "@@   Clearing shared cast '%s'", _sharedCast->getArchive()->getPathName().toString().c_str());

		g_director->_allOpenResFiles.remove(_sharedCast->getArchive()->getPathName());
	}

	if (_cast && _cast->getArchive()) {
		debug(0, "@@   Clearing movie cast '%s'", _cast->getArchive()->getPathName().toString().c_str());
		g_director->_allOpenResFiles.remove(_cast->getArchive()->getPathName());
	}

	delete _score;

	for (auto &it : _casts) {
		delete it._value;
	}
	delete _sharedCast;
}

void Movie::setArchive(Common::SharedPtr<Archive> archive) {
	_movieArchive = archive;

	if (archive->hasResource(MKTAG('M', 'C', 'N', 'M'), 0)) {
		_macName = archive->getName(MKTAG('M', 'C', 'N', 'M'), 0).c_str();
	} else {
		_macName = archive->getFileName();
	}

	Common::SeekableReadStreamEndian *r = nullptr;
	if ((r = archive->getMovieResourceIfPresent(MKTAG('M', 'C', 's', 'L'))) != nullptr) {
		// D5 archive, can contain multiple internal/external casts
		loadCastLibMapping(*r);
		delete r;
	} else {
		// D4 or lower, only 1 cast
		_cast->setArchive(archive);
	}

	// The cast-lib mapping (MCsL) may be empty or may not list the default
	// internal library
	if (!_cast->getArchive())
		_cast->setArchive(archive);

	// Frame Labels
	if ((r = archive->getMovieResourceIfPresent(MKTAG('V', 'W', 'L', 'B')))) {
		_score->loadLabels(*r);
		delete r;
	}

	if ((r = archive->getMovieResourceIfPresent(MKTAG('C', 'h', 'a', 'n')))) {
		_score->loadChannelNames(*r);
		delete r;
	}
}

void Movie::loadCastLibMapping(Common::SeekableReadStreamEndian &stream) {
	debugC(5, kDebugLoading, "Movie::loadCastLibMapping: loading cast libraries");
	if (debugChannelSet(8, kDebugLoading)) {
		stream.hexdump(stream.size());
	}
	// MCsL is a "list chunk": header gives per-cast-library field count and
	// stride; the actual field bytes are found via an offset table located
	// at dataOffset. libResourceId is 32-bit in all Director versions;
	// D5/D6 movies simply store 0 in the high word.
	uint32 dataOffset = stream.readUint32();
	stream.readUint16(); // unknown
	uint32 count = stream.readUint16();
	uint32 itemsPerCast = stream.readUint16();

	stream.seek(dataOffset);
	uint16 offsetTableLen = stream.readUint16();
	Common::Array<uint32> offsets(offsetTableLen);
	for (uint16 i = 0; i < offsetTableLen; i++)
		offsets[i] = stream.readUint32();
	uint32 itemsLen = stream.readUint32();
	uint32 itemsBase = stream.pos();

	auto itemSpan = [&](uint32 idx, uint32 &start, uint32 &end) {
		start = idx < offsetTableLen ? offsets[idx] : itemsLen;
		end = (idx + 1) < offsetTableLen ? offsets[idx + 1] : itemsLen;
		start = MIN<uint32>(start, itemsLen);
		end = MIN<uint32>(end, itemsLen);
		if (end < start)
			end = start;
	};

	for (uint32 i = 0; i < count; i++) {
		uint32 base = i * itemsPerCast;
		uint32 start, end;

		Common::String name;
		itemSpan(base + 1, start, end);
		if (end - start >= 1) {
			stream.seek(itemsBase + start);
			int nameSize = stream.readByte();
			name = stream.readString('\0', MIN<uint32>(nameSize, end - start - 1));
		}

		Common::String path;
		if (itemsPerCast >= 2) {
			itemSpan(base + 2, start, end);
			if (end - start >= 1) {
				stream.seek(itemsBase + start);
				int pathSize = stream.readByte();
				path = stream.readString('\0', MIN<uint32>(pathSize, end - start - 1));
			}
		}

		int preLoadMode = 0;
		if (itemsPerCast >= 3) {
			itemSpan(base + 3, start, end);
			if (end - start >= 2) {
				stream.seek(itemsBase + start);
				preLoadMode = stream.readUint16();
			}
		}

		uint16 minMember = 0, maxMember = 0;
		uint32 libResourceId = 1024;
		if (itemsPerCast >= 4) {
			itemSpan(base + 4, start, end);
			uint32 span = end - start;
			stream.seek(itemsBase + start);
			minMember = span >= 2 ? stream.readUint16() : 0;
			maxMember = span >= 4 ? stream.readUint16() : 0;
			libResourceId = span >= 8 ? stream.readUint32() : (span >= 6 ? stream.readUint16() : 1024);
		}
		uint16 libId = i + 1;
		debugC(5, kDebugLoading, "Movie::loadCastLibMapping: name: %s, path: %s, minMember: %d, maxMember: %d, libResourceId: %d, libId: %d", utf8ToPrintable(name).c_str(), utf8ToPrintable(path).c_str(), minMember, maxMember, libResourceId, libId);
		Common::SharedPtr<Archive> castArchive = _movieArchive;
		bool isExternal = !path.empty();
		if (isExternal) {
			Common::Path archivePath = findMoviePath(path);
			castArchive = loadExternalCastFrom(archivePath);	// Without its file, the library is empty
		}

		Cast *cast = nullptr;
		if (_casts.contains(libId)) {
			cast = _casts.getVal(libId);
			// The default internal cast is created before the MCsL is parsed;
			// adopt the authored resource id and name
			if (!isExternal) {
				cast->_libResourceId = libResourceId;
				cast->setCastName(name);
			}
		} else {
			cast = new Cast(this, libId, false, isExternal, libResourceId);
			cast->setCastName(name);
			_casts.setVal(libId, cast);
		}
		_castNames[name] = libId;
		cast->_preLoadMode = preLoadMode;

		if (castArchive)
			cast->setArchive(castArchive);
		else if (_vm->getVersion() < 700)
			cast->_fileName = path;

		// For multiple internal casts, inject the cast array start and end indexes,
		// as the single pair in the config chunk won't be correct.
		if (!isExternal) {
			cast->_castArrayStart = minMember;
			cast->_castArrayEnd = maxMember;
		}
	}
	return;
}

// The Xtras which the movie needs. A projector contains them, there are no files of them then
void Movie::loadXtraList(Common::SeekableReadStreamEndian &stream) {
	enum {
		kInProjector = 0x10,
		kFileNameTag = 6,
		kMacPPC = 2,
		kWindows32 = 5
	};

	stream.readUint32BE();	// Version and flags
	const uint32 count = stream.readUint32BE();
	for (uint32 i = 0; i < count && !stream.eos(); i++) {
		const uint32 size = stream.readUint32BE();
		const int64 start = stream.pos(), end = start + size;
		if (end > stream.size())
			break;

		const uint32 listOffset = stream.readUint32BE();
		const uint32 flags = stream.readUint32BE();

		// Strings for each platform, their offsets are first
		stream.seek(start + listOffset);
		const uint16 numStrings = stream.readUint16BE();
		Common::Array<uint32> offsets;
		for (uint j = 0; j <= numStrings && stream.pos() < end; j++)
			offsets.push_back(stream.readUint32BE());

		const int64 data = stream.pos();
		for (uint j = 0; j < numStrings && j < offsets.size() && (flags & kInProjector); j++) {
			if (data + offsets[j] + 3 > end)
				break;

			stream.seek(data + offsets[j]);
			const byte tag = stream.readByte();
			const byte platform = stream.readByte();
			const Common::String fileName = stream.readPascalString();
			if (tag == kFileNameTag && platform == (g_director->getPlatform() == Common::kPlatformWindows ? kWindows32 : kMacPPC))
				_xtraNames.push_back(fileName);

			const Common::String name = g_lingo->normalizeXLibName(fileName);
			if (tag == kFileNameTag && (g_lingo->_xlibTypes.getValOrDefault(name, 0) & kXtraObj))
				g_lingo->openXLib(name, kXtraObj, Common::Path());
		}
		stream.seek(end);
	}
}

bool Movie::loadArchive() {
	Common::SeekableReadStreamEndian *r = nullptr;

	// Config
	if (!_cast->loadConfig())
		return false;

	if (_cast->_version >= kFileVer800) {
		_imageCompression = _cast->_field17;
		_imageQuality = _cast->_field26;
	}

	if ((r = _movieArchive->getMovieResourceIfPresent(MKTAG('X', 'T', 'R', 'l'))) != nullptr) {
		loadXtraList(*r);
		delete r;
	}

	_version = _cast->_version;
	_platform = _cast->_platform;
	_movieRect = _cast->_movieRect;
	_score->_currentFrameRate = _cast->_frameRate;
	_score->_frameTicks = _cast->_frameTicks;
	_stageColor = _cast->getStageColor();

	// Wait to handle _stageColor until palette is loaded in loadCast...

	// File Info
	if ((r = _movieArchive->getMovieResourceIfPresent(MKTAG('V', 'W', 'F', 'I'))) != nullptr) {
		loadFileInfo(*r);
		delete r;
	}

	// In high color, the color numbers in the cast and in the score are converted
	// while loading, which needs the palette. It can also be a member of the cast.
	const bool needsPalette = !_isEmbedded && _window == _vm->getStage() && _vm->_pixelformat.bytesPerPixel != 1;
	if (needsPalette && _vm->hasPalette(_cast->_defaultPalette))
		_vm->setPalette(_cast->_defaultPalette);

	// Cast
	for (auto &it : _casts) {
		if (it._value != _cast && it._value->getArchive())
			it._value->loadConfig();
		it._value->loadCast();
	}
	// Need to check if the default palette is valid; if not, assume it's the Mac one.
	if (g_director->hasPalette(_cast->_defaultPalette)) {
		_defaultPalette = _cast->_defaultPalette;
	} else {
		_defaultPalette = CastMemberID(kClutSystemMac, -1);
	}

	if (needsPalette)
		_vm->setPalette(_defaultPalette);
	_stageColor = _cast->getStageColor();
	if (!_isEmbedded)
		g_director->_lastPalette = CastMemberID();

	bool recenter = false;
	// For the stage, always resize to the movie rect.
	// For MIAWs, only resize if the window hasn't been explicitly sized by Lingo
	// (i.e. still at the 1x1 default from createWindow).
	// An embedded movie borrows the host's window and must never resize it.
	bool windowSizeIsDefault = (_window->getSurface()->w <= 1 && _window->getSurface()->h <= 1);
	if (!_isEmbedded && (_window == _vm->getStage() || windowSizeIsDefault)) {
		if (_window->getSurface()->w != _movieRect.width() || _window->getSurface()->h != _movieRect.height()) {
			_window->resizeInner(_movieRect.width(), _movieRect.height());

			if (_window == _vm->getStage()) {
				recenter = true;
			} else {
				// The movie file has the position on the screen. Without a desktop our screen is only the stage
				Common::Point pos(_movieRect.left, _movieRect.top);
				Movie *stageMovie = _vm->getStage()->getCurrentMovie();
				if (!g_director->desktopEnabled() && stageMovie)
					pos -= Common::Point(stageMovie->_movieRect.left, stageMovie->_movieRect.top);
				_window->moveInner(pos);
			}
		}
	}

	// TODO: Add more options for desktop dimensions
	if (!_isEmbedded && _window == _vm->getStage()) {
		uint16 windowWidth = g_director->desktopEnabled() ? g_director->_wmWidth : _movieRect.width();
		uint16 windowHeight = g_director->desktopEnabled() ? g_director->_wmHeight : _movieRect.height();
		if (_vm->_wm->_screenDims.width() != windowWidth || _vm->_wm->_screenDims.height() != windowHeight) {
			_vm->_wm->resizeScreen(windowWidth, windowHeight);
			recenter = true;

			initGraphics(windowWidth, windowHeight, &_vm->_pixelformat);
		}
	}

	if (recenter && g_director->desktopEnabled())
		_window->center(g_director->_centerStage);

	if (!_isEmbedded)
		_window->setStageColor(_stageColor, true);
	if (!_isEmbedded && _cast->_D7stageColorIsRGB)
		_window->setBgColor(ColorObject(_cast->_D7stageColorR, _cast->_D7stageColorG, _cast->_D7stageColorB));

	// Score
	r = _movieArchive->getMovieResourceIfPresent(MKTAG('V', 'W', 'S', 'C'));
	if (!r && _cast->_accelerator)
		r = _cast->_accelerator->getScore();
	else if (!r && _version < kFileVer100)
		r = _cast->getScoreVW();

	if (!r) {
		warning("Movie::loadArchive(): No VWSC resource, injecting a blank score with 1 frame");
		if (_version < kFileVer400) {
			r = new Common::MemoryReadStreamEndian(kBlankScoreD2, sizeof(kBlankScoreD2), true);
		} else if (_version < kFileVer600) {
			r = new Common::MemoryReadStreamEndian(kBlankScoreD4, sizeof(kBlankScoreD4), true);
		} else {
			error("Movie::loadArchive(): score format not yet supported for version v%d (%d)", humanVersion(_version), _version);
		}
	}

	_score->loadFrames(*r, _version);
	delete r;

	if (_version == kFileVer020) {
		if ((r = _movieArchive->getMovieResourceIfPresent(MKTAG('M', 'A', 'R', 'K'))) != nullptr) {
			_score->loadLabelsVW(*r);
			delete r;
		}

		_score->loadActionsVW();
	}

	// Recorded times of the frames, Director 4 ignores them
	if (_vm->getVersion() < 400 && (r = _movieArchive->getMovieResourceIfPresent(MKTAG('V', 'W', 't', 'c'))) != nullptr) {
		_score->loadFrameTimes(*r);
		delete r;
	}

	// Action list
	if ((r = _movieArchive->getMovieResourceIfPresent(MKTAG('V', 'W', 'A', 'C'))) != nullptr) {
		_score->loadActions(*r);
		delete r;
	}

	return true;
}

Common::Rect Movie::readRect(Common::ReadStreamEndian &stream) {
	Common::Rect rect;
	rect.top = stream.readSint16();
	rect.left = stream.readSint16();
	rect.bottom = stream.readSint16();
	rect.right = stream.readSint16();

	return rect;
}

void Movie::writeRect(Common::WriteStream *writeStream, Common::Rect rect) {
	writeStream->writeSint16BE(rect.top);
	writeStream->writeSint16BE(rect.left);
	writeStream->writeSint16BE(rect.bottom);
	writeStream->writeSint16BE(rect.right);
}

InfoEntries Movie::loadInfoEntries(Common::SeekableReadStreamEndian &stream, uint16 version) {
	uint32 offset = stream.pos();
	offset += stream.readUint32();

	InfoEntries res;
	res.unk1 = stream.readUint32();
	res.unk2 = stream.readUint32();
	res.flags = stream.readUint32();

	if (version >= kFileVer400)
		res.scriptId = stream.readUint32();
	while (version >= kFileVer400 && stream.pos() < offset && !stream.eos())
		res.unknown.push_back(stream.readByte());

	stream.seek(offset);
	uint16 count = stream.readUint16();

	debugC(3, kDebugLoading, "Movie::loadInfoEntries(): InfoEntry: %d entries, unk1: 0x%08x, unk2: 0x%08x flags: 0x%08x", count, res.unk1, res.unk2, res.flags);

	if (count == 0)
		return res;

	uint32 *entries = (uint32 *)calloc(count + 1, sizeof(uint32));

	for (int i = 0; i < count + 1; i++)
		entries[i] = stream.readUint32();

	res.strings.resize(count);

	for (uint16 i = 0; i < count; i++) {
		res.strings[i].len = entries[i + 1] - entries[i];
		res.strings[i].data = (byte *)malloc(res.strings[i].len);
		stream.read(res.strings[i].data, res.strings[i].len);

		debugC(6, kDebugLoading, "    InfoEntry %d: %d bytes", i, res.strings[i].len);
	}

	free(entries);

	return res;
}

void Movie::loadFileInfo(Common::SeekableReadStreamEndian &stream) {
	debugC(2, kDebugLoading, "****** Loading FileInfo VWFI");

	InfoEntries fileInfo = Movie::loadInfoEntries(stream, _version);

	_allowOutdatedLingo = (fileInfo.flags & kMovieFlagAllowOutdatedLingo) != 0;
	_remapPalettesWhenNeeded = (fileInfo.flags & kMovieFlagRemapPalettesWhenNeeded) != 0;
	_executionStyle10 = _version >= kFileVer1000 && (fileInfo.flags & kMovieFlagExecutionStyle10) != 0;
	_hasChangedScripts = _version >= kFileVer700 || (fileInfo.flags & kMovieFlagScriptsChanged) != 0;

	// Later versions always begin with both of them off
	if (_version < kFileVer700) {
		_updateMovieEnabled = (fileInfo.flags & kMovieFlagUpdateMovieEnabled) != 0;
		_preLoadEventAbort = (fileInfo.flags & kMovieFlagPreLoadEventAbort) != 0;
	}

	if (fileInfo.strings.size() >= 1)
		_script = fileInfo.strings[0].readString(false);

	if (!_script.empty() && ConfMan.getBool("dump_scripts"))
		_cast->dumpScript(_script.c_str(), kMovieScript, 0);

	if (!_script.empty())
		_cast->_lingoArchive->addCode(_script, kMovieScript, 0, nullptr, kLPPTrimGarbage);

	if (fileInfo.strings.size() >= 2)
		_changedBy = fileInfo.strings[1].readString();
	if (fileInfo.strings.size() >= 3)
		_createdBy = fileInfo.strings[2].readString();
	if (fileInfo.strings.size() >= 4)
		_origDirectory = fileInfo.strings[3].readString();

	_hasCopyrightInfo = fileInfo.strings.size() >= 8 && fileInfo.strings[7].len;
	if (_hasCopyrightInfo)
		_copyrightInfo = fileInfo.strings[7].readString();

	_hasAboutInfo = fileInfo.strings.size() >= 9 && fileInfo.strings[8].len;
	if (_hasAboutInfo)
		_aboutInfo = fileInfo.strings[8].readString();
	if (fileInfo.strings.size() >= 10 && _version >= kFileVer1000)
		_windowTitle = fileInfo.strings[9].readString();
	if (fileInfo.strings.size() >= 11 && _version >= kFileVer1000)
		_windowTrayTooltip = fileInfo.strings[10].readString();

	uint16 preload = 0;
	if ((fileInfo.strings.size() >= 5) && fileInfo.strings[4].len) {
		if (stream.isBE())
			preload = READ_BE_INT16(fileInfo.strings[4].data);
		else
			preload = READ_LE_INT16(fileInfo.strings[4].data);

		// Here 1 is before the first frame, which Lingo calls 2
		_cast->_preLoadMode = preload ? 2 : 0;
	}

	if (debugChannelSet(3, kDebugLoading)) {
		debug("VWFI: flags: %d", fileInfo.flags);
		debug("VWFI: allow outdated lingo: %d", _allowOutdatedLingo);
		debug("VWFI: script: '%s'", _script.c_str());
		debug("VWFI: changed by: '%s'", _changedBy.c_str());
		debug("VWFI: created by: '%s'", _createdBy.c_str());
		debug("VWFI: original directory: '%s'", _origDirectory.c_str());
		debug("VWFI: preload: %d (0x%x)", preload, preload);

		for (uint i = 5; i < fileInfo.strings.size(); i++) {
			debug("VWFI: entry %d (%d bytes)", i, fileInfo.strings[i].len);
			Common::hexdump(fileInfo.strings[i].data, fileInfo.strings[i].len);
		}
	}
}

void Movie::clearSharedCast() {
	if (!_sharedCast)
		return;

	debug(0, "@@   Clearing shared cast '%s'", _sharedCast->getArchive()->getPathName().toString().c_str());

	g_director->_allOpenResFiles.remove(_sharedCast->getArchive()->getPathName());

	delete _sharedCast;
	_sharedCast = nullptr;
}

void Movie::loadSharedCastsFrom(Common::Path &filename) {
	clearSharedCast();

	Common::SharedPtr<Archive> sharedCast = _vm->openArchive(filename);

	if (!sharedCast) {
		warning("loadSharedCastsFrom(): No shared cast %s", filename.toString().c_str());

		return;
	}
	sharedCast->setPathName(filename);

	debug(0, "\n@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@");
	debug(0, "@@@@   Loading shared cast '%s' in '%s'", sharedCast->getFileName().c_str(), filename.getParent().toString().c_str());
	debug(0, "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@\n");

	_sharedCast = new Cast(this, DEFAULT_CAST_LIB, true, false);
	_sharedCast->setArchive(sharedCast);
	_sharedCast->loadArchive();
}

// Returns the number of the new library, 0 without the file
int Movie::addExternalCast(const Common::String &name, const Common::String &path) {
	Common::Path filename = findMoviePath(path);
	int libId = DEFAULT_CAST_LIB;
	while (_casts.contains(libId))
		libId++;
	if (filename.empty() || !loadCastLibFrom(libId, filename)) {
		warning("Movie::addExternalCast(): Cast file %s not found", path.c_str());
		return 0;
	}

	_casts[libId]->setCastName(name);
	_castNames[name] = libId;

	return libId;
}

Common::SharedPtr<Archive> Movie::loadExternalCastFrom(Common::Path &filename) {
	Common::SharedPtr<Archive> externalCast = nullptr;
	externalCast = _vm->openArchive(filename);

	if (!externalCast) {
		warning("Movie::loadExternalCastFrom(): Cast file %s not found", filename.toString().c_str());

		return nullptr;
	}

	debug(0, "\n@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@");
	debug(0, "@@@@   Loading external cast '%s'", externalCast->getFileName().c_str());
	debug(0, "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@\n");

	return externalCast;
}

bool Movie::loadCastLibFrom(uint16 libId, Common::Path &filename) {
	if (_casts.contains(libId)) {
		Cast *cast = _casts[libId];
		// The cast may not have an archive attached yet, e.g. when Lingo
		// changes the fileName of a castLib before the movie finished loading.
		if (cast->getArchive() && cast->getArchive()->getPathName() == filename) {
			// CastLib is already loaded, change nothing
			return false;
		}
	}

	Common::SharedPtr<Archive> castArchive = loadExternalCastFrom(filename);
	if (!castArchive) {
		return false;
	}

	uint32 libResourceId = 1024;
	Common::String name;
	bool replacingDefault = false;
	if (_casts.contains(libId)) {
		Cast *oldCast = _casts[libId];
		libResourceId = oldCast->_libResourceId;
		name = oldCast->getCastName();
		replacingDefault = (oldCast == _cast);
		delete oldCast;
		_casts.erase(libId);
	}

	Cast *cast = new Cast(this, libId, false, true, libResourceId);
	cast->setCastName(name);
	cast->setArchive(castArchive);
	cast->loadConfig();
	cast->loadCast();

	_casts.setVal(libId, cast);
	// Keep the default-cast shortcut from dangling when lib 1 is swapped.
	if (replacingDefault)
		_cast = cast;
	_score->refreshPointersForCastLib(libId);
	return true;
}

CastMember *Movie::getCastMember(CastMemberID memberID) {
	CastMember *result = nullptr;
	if (memberID.castLib == SHARED_CAST_LIB) {
		if (_sharedCast)
			result = _sharedCast->getCastMember(memberID.member);
		return result;
	}
	if (_casts.contains(memberID.castLib)) {
		if (memberID.member == 0)
			return nullptr;
		result = _casts.getVal(memberID.castLib)->getCastMember(memberID.member);
		if (result == nullptr && _sharedCast) {
			result = _sharedCast->getCastMember(memberID.member);
		}
	} else if (memberID.castLib != 0 && memberID.castLib != -1) {	// -1: the cast of a film loop, which it fills in after loading
		warning("Movie::getCastMember: Unknown castLib %d", memberID.castLib);
	}
	return result;
}

Cast *Movie::getCast(CastMemberID memberID) {
	if (memberID.castLib == SHARED_CAST_LIB)
		return _sharedCast;

	if (_casts.contains(memberID.castLib)) {
		return _casts.getVal(memberID.castLib);
	} else if (memberID.castLib != 0) {
		warning("Movie::getCast: Unknown castLib %d", memberID.castLib);
		return nullptr;
	}
	return nullptr;
}

Cast *Movie::getCastByLibResourceID(uint32 libresourceID) {
	for (auto it : _casts) {
		if (it._value->_libResourceId == libresourceID) {
			debugC(3, kDebugSaving, "Movie::getCastByLibResourceID: Found cast with libresourceID: %d", libresourceID);
			return it._value;
		}
	}

	warning("Movie::getCastByLibResourceID: No cast with libresourceID: %d", libresourceID);
	return nullptr;
}

CastMember* Movie::createOrReplaceCastMember(CastMemberID memberID, CastMember* cast) {
	warning("Movie::createOrReplaceCastMember: stubbed: functions only handles create");
	CastMember *result = nullptr;

	if (_casts.contains(memberID.castLib)) {
		// Delete existing cast member
		_casts.getVal(memberID.castLib)->eraseCastMember(memberID.member);

		_casts.getVal(memberID.castLib)->setCastMember(memberID.member, cast);
	}

	return result;
}

bool Movie::hasInkLimitations() const {
	const Cast *cast = getCast();
	return !cast || cast->_version < kFileVer700 || (cast->_readRate & 1);
}

void Movie::setInkLimitations(bool isEnabled) {
	Cast *cast = getCast();
	// Older movies have the frame rate there
	if (cast && cast->_version >= kFileVer700)
		cast->_readRate = (cast->_readRate & ~1) | (isEnabled ? 1 : 0);
}

bool Movie::eraseCastMember(CastMemberID memberID) {
	if (_casts.contains(memberID.castLib)) {
		_casts.getVal(memberID.castLib)->removeMemberScript(memberID.member);
		bool result = _casts.getVal(memberID.castLib)->eraseCastMember(memberID.member);
		_score->refreshPointersForCastMemberID(memberID);
		return result;
	}

	return false;
}

static bool hasMember(Cast *cast, int id) {
	const CastMember *member = cast ? cast->getCastMember(id) : nullptr;
	return member && !member->_erase;
}

bool Movie::duplicateCastMember(CastMemberID source, CastMemberID target) {
	Cast *sourceCast = nullptr;
	Cast *targetCast = nullptr;
	if (_casts.contains(source.castLib)) {
		if (hasMember(_casts[source.castLib], source.member)) {
			sourceCast = _casts[source.castLib];
		} else if (hasMember(_sharedCast, source.member)) {
			sourceCast = _sharedCast;
		}
	}
	// for shared + movie casts, duplications from the shared cast should be
	// in the shared cast namespace
	if (source.castLib == target.castLib) {
		targetCast = sourceCast;
	} else if (_casts.contains(target.castLib)) {
		targetCast = _casts.getVal(target.castLib);
	}
	if (!sourceCast) {
		warning("Movie::duplicateCastMember(): couldn't find source cast member %s", source.asString().c_str());

		// An empty place empties the target as well. After the last member, only D7 does this.
		const bool isD7 = g_director->getVersion() >= 700 && g_director->getVersion() < 800;
		if (_casts.contains(source.castLib) && source.member > 0 && (isD7 || source.member <= _casts[source.castLib]->getCastMaxID()))
			return eraseCastMember(target);
	} else if (!targetCast) {
		warning("Movie::duplicateCastMember(): couldn't find destination castLib %d", target.castLib);
	} else if (source == target) {
		warning("Movie::duplicateCastMember(): trying to duplicate cast member %s over itself", source.asString().c_str());
		return false;
	} else {
		CastMember *sourceMember = sourceCast->getCastMember(source.member);
		CastMemberInfo *sourceInfo = sourceCast->getCastMemberInfo(source.member);
		debugC(3, kDebugLoading, "Movie::DuplicateCastMember(): copying cast data from %s to %s (%s)", source.asString().c_str(), target.asString().c_str(), castType2str(sourceMember->_type));
		bool result = targetCast->duplicateCastMember(sourceMember, sourceInfo, target.member);
		_score->refreshPointersForCastMemberID(target);
		return result;
	}
	return false;
}

CastMemberID Movie::getCastMemberIDByMember(int memberID) {
	CastMemberID result(-1, 0);
	// Search all cast libraries for a match
	for (auto &cast : _casts) {
		CastMember *member = cast._value->getCastMember(memberID);
		if (member) {
			result = CastMemberID(member->getID(), cast._key);
			break;
		}
	}
	if (result.member == -1 && _sharedCast) {
		CastMember *member = _sharedCast->getCastMember(memberID);
		if (member)
			result = CastMemberID(member->getID(), DEFAULT_CAST_LIB);
	}
	if (result.member == -1) {
		warning("Movie::getCastMemberIDByMemberID: No match found for member ID %d", memberID);
	}
	return result;
}

int Movie::getCastLibIDByName(const Common::String &name) {
	for (auto &it : _castNames) {
		if (it._key.equalsIgnoreCase(name)) {
			return it._value;
		}
	}
	return -1;
}

void Movie::setCastLibName(const Common::String &name, int castLib) {
	if (!_casts.contains(castLib)) {
		warning("Movie::setCastLibName: castLib %d not found", castLib);
		return;
	}
	for (auto &it : _castNames) {
		if (it._value == castLib) {
			_castNames.erase(it._key);
		}
	}

	_castNames[name] = castLib;
	_casts[castLib]->setCastName(name);
}

CastMemberID Movie::getCastMemberIDByName(const Common::String &name) {
	return getCastMemberIDByNameAndType(name, 0, kCastTypeAny);
}

CastMemberID Movie::getCastMemberIDByNameAndType(const Common::String &name, int castLib, CastType type) {
	CastMemberID result(-1, 0);
	if (_casts.contains(castLib)) {
		CastMember *member = _casts.getVal(castLib)->getCastMemberByNameAndType(name, type);
		if (member) {
			result = CastMemberID(member->getID(), castLib);
		}
		if (result.member == -1 && _sharedCast) {
			member = _sharedCast->getCastMemberByNameAndType(name, type);
			if (member) {
				result = CastMemberID(member->getID(), castLib);
			}
		}
	} else if (castLib == 0) {
		// Search all cast libraries for a match
		for (auto &cast : _casts) {
			CastMember *member = cast._value->getCastMemberByNameAndType(name, type);
			if (member) {
				result = CastMemberID(member->getID(), cast._key);
				break;
			}
		}
		if (result.member == -1 && _sharedCast) {
			CastMember *member = _sharedCast->getCastMemberByNameAndType(name, type);
			if (member)
				result = CastMemberID(member->getID(), DEFAULT_CAST_LIB);
		}
	} else {
		warning("Movie::getCastMemberIDByNameAndType: Unknown castLib %d", castLib);
	}
	// An embedded movie shares its host's cast, so a member it lacks may
	// live in the host movie.
	if (result.member == -1 && _parentMovie)
		return _parentMovie->getCastMemberIDByNameAndType(name, castLib, type);

	if (result.member == -1) {
		warning("Movie::getCastMemberIDByNameAndType: No match found for member name %s and lib %d", name.c_str(), castLib);
	}
	return result;
}

CastMemberInfo *Movie::getCastMemberInfo(CastMemberID memberID) {
	CastMemberInfo *result = nullptr;
	if (_casts.contains(memberID.castLib)) {
		result = _casts.getVal(memberID.castLib)->getCastMemberInfo(memberID.member);
		if (result == nullptr && _sharedCast) {
			result = _sharedCast->getCastMemberInfo(memberID.member);
		}
	} else {
		warning("Movie::getCastMemberInfo: Unknown castLib %d", memberID.castLib);
	}
	return result;
}

bool Movie::isValidCastMember(CastMemberID memberID, CastType type) {
	CastMember *test = getCastMember(memberID);
	return test && ((test->_type == type) || (type == kCastTypeAny));
}

const Stxt *Movie::getStxt(CastMemberID memberID) {
	const Stxt *result = nullptr;
	if (_casts.contains(memberID.castLib)) {
		result = _casts.getVal(memberID.castLib)->getStxt(memberID.member);
		if (result == nullptr && _sharedCast) {
			result = _sharedCast->getStxt(memberID.member);
		}
	} else {
		warning("Movie::getStxt: Unknown castLib %d", memberID.castLib);
	}
	return result;
}

int Movie::getMaxCastID() {
	int max = 0;
	for (auto &it : _casts) {
		max = MAX(max, it._value->getCastMaxID());
	}
	if (_sharedCast) {
		max = MAX(max, _sharedCast->getCastMaxID());
	}
	return max;
}

LingoArchive *Movie::getMainLingoArch() {
	return _casts.getVal(DEFAULT_CAST_LIB)->_lingoArchive;
}

LingoArchive *Movie::getSharedLingoArch() {
	return _sharedCast ? _sharedCast->_lingoArchive : nullptr;
}

ScriptContext *Movie::getScriptContext(ScriptType type, CastMemberID id) {
	ScriptContext *result = nullptr;
	if (_casts.contains(id.castLib)) {
		result = _casts.getVal(id.castLib)->_lingoArchive->getScriptContext(type, id.member);
		if (result == nullptr && _sharedCast) {
			result = _sharedCast->_lingoArchive->getScriptContext(type, id.member);
		}
	} else if (!id.isNull()) {
		warning("Movie::getScriptContext: Unknown castLib in %s", id.asString().c_str());
	}
	return result;
}

Symbol Movie::getHandler(const Common::String &name, uint16 castLibHint) {
	// Always check the current cast library for a match first
	if (castLibHint && _casts.contains(castLibHint)) {
		Cast *cast = _casts.getVal(castLibHint);
		if (cast->_lingoArchive->functionHandlers.contains(name))
			return cast->_lingoArchive->functionHandlers[name];
	}
	for (auto &it : _casts) {
		if (it._value->_lingoArchive->functionHandlers.contains(name))
			return it._value->_lingoArchive->functionHandlers[name];
	}

	if (_sharedCast && _sharedCast->_lingoArchive->functionHandlers.contains(name))
		return _sharedCast->_lingoArchive->functionHandlers[name];

	// An embedded movie shares its host's handler scope, so a handler it
	// lacks may live in the host movie.
	if (_parentMovie)
		return _parentMovie->getHandler(name, castLibHint);

	return Symbol();
}

static bool findMovieScriptHandler(LingoArchive *archive, const Common::String &name, Symbol &result) {
	int32 found = 0;
	for (auto &it : archive->scriptContexts[kMovieScript]) {
		if (it._value && (result.type == VOIDSYM || it._key < found) && it._value->_functionHandlers.contains(name)) {
			found = it._key;
			result = it._value->_functionHandlers[name];
		}
	}

	return result.type != VOIDSYM;
}

// Unlike getHandler(), this does not find the handlers of behaviors
Symbol Movie::getMovieScriptHandler(const Common::String &name) {
	Symbol result;
	for (auto &it : _casts) {
		if (findMovieScriptHandler(it._value->_lingoArchive, name, result))
			return result;
	}

	if (_sharedCast && findMovieScriptHandler(_sharedCast->_lingoArchive, name, result))
		return result;

	return _parentMovie ? _parentMovie->getMovieScriptHandler(name) : result;
}

Common::String Movie::formatMovieInfo() {
	Common::String res = Common::String::format("name: '%s' archive: '%s' shared cast: '%s'",
		getMacName().c_str(), getArchive()->getPathName().toString(Common::Path::kNativeSeparator).c_str(),
		_sharedCast ? _sharedCast->getArchive()->getPathName().toString(Common::Path::kNativeSeparator).c_str() : "<none>");
	for (auto &it : _casts) {
		res += Common::String::format("\n  castLib %d: '%s' archive: '%s'", it._key, it._value->getCastName().c_str(), it._value->getArchive() ? it._value->getArchive()->getPathName().toString(Common::Path::kNativeSeparator).c_str() : "<none>");
	}
	return res;
}

Common::String InfoEntry::readString(bool pascal) {
	Common::String res;

	if (len == 0)
		return res;

	uint start = pascal ? 1 : 0; // skip length for Pascal string

	Common::String encodedStr;
	for (uint i = start; i < len; i++) {
		if (!Common::isCntrl(data[i]) || Common::isSpace(data[i]))
			encodedStr += data[i];
	}

	// FIXME: Use the cast which contains this string, not the main cast.
	Movie *movie = g_director->getCurrentMovie();
	if (!movie || !movie->getCast())
		return encodedStr; // no cast to decode against yet
	return movie->getCast()->decodeString(encodedStr).encode(Common::kUtf8);
}

} // End of namespace Director
