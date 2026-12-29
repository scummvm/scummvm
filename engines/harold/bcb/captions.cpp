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

#include "common/algorithm.h"
#include "common/config-manager.h"
#include "common/language.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "common/substream.h"
#include "common/system.h"
#include "graphics/font.h"
#include "graphics/screen.h"
#include "graphics/sjis.h"
#include "graphics/surface.h"
#include "harold/bcb/bcb.h"
#include "harold/bcb/script.h"
#include "harold/bcb/static_data.h"
#include "video/avi_decoder.h"

namespace BCB {

static const StaticRect kTitleCaptionTextRect = {120, 312, 520, 352};
static const StaticRect kTitleCaptionBackingRect = {120, 312, 520, 362};
static const StaticRect kMainSceneCaptionTextRect = {48, 260, 384, 300};
static const StaticRect kMapSubmodeCaptionTextRect = {152, 268, 488, 308};


void BCBEngine::initializeSubtitleSearchPaths() {
	if (!ConfMan.getBool("subtitles") && !ConfMan.getBool("speech_mute"))
		return;

	_subtitleLanguage = ConfMan.get("bcb_text_language");
	_allowNativeCaptions = _subtitleLanguage.empty();
	if (_allowNativeCaptions)
		_subtitleLanguage = Common::getLanguageCode(_gameDescription->desc.language);
	if (_subtitleLanguage == "us")
		_subtitleLanguage = "en";
	if (_subtitleLanguage.empty())
		return;

	if (!_textTranslation.packageArchive)
		addTranslationDirectories(_standaloneSubtitleSources, Common::FSNode(ConfMan.getPath("path")), _subtitleLanguage);
}

bool BCBEngine::loadSrtCaptions(SrtCaptions &captions, int movieId, int discNumber) const {
	if (_subtitleLanguage.empty()) {
		captions.clear();
		return false;
	}

	const Common::SearchSet &sources = _textTranslation.packageArchive ? *_textTranslation.packageArchive : _standaloneSubtitleSources;
	const Common::String movie = Common::String::format("mov%04d.avi.srt", movieId);
	const Common::String names[] = {
		Common::String::format("bcb%d/movie/%s", discNumber, movie.c_str()),
		"movie_" + movie, movie
	};
	const char *const roots[] = {kExtraTranslationDirectory, kGameTranslationDirectory, kTranslationArchive};
	for (const char *root : roots) {
		const Common::Archive *archive = sources.getArchive(root);
		if (!archive)
			continue;
		const Common::String prefix = root == kTranslationArchive ? "subtitles/" + _subtitleLanguage + "/" : Common::String("subtitles/");
		for (const auto &name : names) {
			const Common::Path path(prefix + name, '/');
			Common::ScopedPtr<Common::SeekableReadStream> stream(archive->createReadStreamForMember(path));
			if (stream) {
				debugC(1, kBCBDebugGeneral, "Loading SRT %s from %s", path.toString().c_str(), root);
				return captions.load(*stream, path, _subtitleLanguage == "en" || _subtitleLanguage == "gb");
			}
		}
	}
	captions.clear();
	return false;
}

// SRTParser exposes the selected text but not its timing. Collect boundaries
// during the same read, leaving selection of overlapping cues to the parser.
class SrtTimingStream : public Common::SeekableSubReadStream {
public:
	SrtTimingStream(Common::SeekableReadStream &stream, Common::Array<uint32> &boundaries)
		: Common::SeekableSubReadStream(&stream, 0, stream.size()), _boundaries(boundaries) {}

	using Common::SeekableSubReadStream::readLine;
	Common::String readLine(bool handleCR = true) override {
		Common::String line = Common::SeekableSubReadStream::readLine(handleCR);
		if (line.size() < 27 || line[2] != ':' || line[5] != ':')
			return line;

		const char *arrow = strstr(line.c_str() + 12, "-->");
		if (!arrow)
			return line;
		const char *end = arrow + 3;
		while (*end == ' ')
			++end;
		if (strlen(end) < 12)
			return line;

		addBoundary(line.c_str());
		addBoundary(end);
		if (line.size() < 29)
			return line.substr(0, 12) + " --> " + end;
		return line;
	}

private:
	void addBoundary(const char *time) {
		uint h, m, s, ms;
		if (sscanf(time, "%2u:%2u:%2u,%3u", &h, &m, &s, &ms) == 4)
			_boundaries.push_back(((h * 60 + m) * 60 + s) * 1000 + ms);
	}

	Common::Array<uint32> &_boundaries;
};

void SrtCaptions::clear() {
	_active = nullptr;
	_nextBoundary = 0;
	_boundaries.clear();
	_parser.cleanup();
}

bool SrtCaptions::load(Common::SeekableReadStream &stream, const Common::Path &path, bool english) {
	_english = english;
	_active = nullptr;
	_nextBoundary = 0;
	_boundaries.clear();
	SrtTimingStream indexed(stream, _boundaries);
	if (!_parser.parseStream(indexed, path))
		return false;
	Common::sort(_boundaries.begin(), _boundaries.end());
	return true;
}

bool SrtCaptions::update(uint32 timestamp, Common::U32String &text) {
	if (_nextBoundary && timestamp < _boundaries[_nextBoundary - 1]) {
		_nextBoundary = Common::upperBound(_boundaries.begin(), _boundaries.end(), timestamp) - _boundaries.begin();
	} else {
		if (_nextBoundary == _boundaries.size() || timestamp < _boundaries[_nextBoundary])
			return false;
		while (_nextBoundary < _boundaries.size() && timestamp >= _boundaries[_nextBoundary])
			++_nextBoundary;
	}

	const auto *parts = _parser.getSubtitleParts(timestamp);
	if (parts == _active)
		return false;
	_active = parts;
	text.clear();
	if (!parts || parts->empty())
		return true;

	static const char kNoEnglish[] = "[no-en]";
	const bool tagged = parts->front().text.hasPrefix(kNoEnglish);
	if (tagged && _english)
		return true;

	for (const auto &part : *parts)
		text += Common::U32String(part.text, Common::kUtf8);
	if (tagged) {
		text.erase(0, sizeof(kNoEnglish) - 1);
		if (!text.empty() && (text[0] == ' ' || text[0] == '\n'))
			text.erase(0, 1);
	}
	return true;
}

static uint32 readUint32BE(const byte *data) {
	return ((uint32)data[0] << 24) | ((uint32)data[1] << 16) | ((uint32)data[2] << 8) | data[3];
}

const byte *BCBEngine::findAllBinRecordData(const Common::String &recordName, uint32 &recordSize) const {
	recordSize = 0;
	if (_allBinData.size() < 4)
		return nullptr;

	const uint32 entryCount = readUint32BE(&_allBinData[0]);
	for (uint32 entryIndex = 0; entryIndex < entryCount; ++entryIndex) {
		const uint entryOffset = 4 + entryIndex * 0x28;
		if (entryOffset + 0x28 > _allBinData.size())
			return nullptr;
		if (readUint32BE(&_allBinData[entryOffset]) == 0xffffffff)
			return nullptr;

		uint nameLength = 0;
		while (nameLength < 0x20 && _allBinData[entryOffset + 8 + nameLength] != 0)
			++nameLength;
		const Common::String entryName(reinterpret_cast<const char *>(&_allBinData[entryOffset + 8]), nameLength);
		if (!recordName.equals(entryName))
			continue;

		const uint32 dataOffset = readUint32BE(&_allBinData[entryOffset]);
		const uint32 dataSize = readUint32BE(&_allBinData[entryOffset + 4]);
		if (dataOffset + dataSize > _allBinData.size())
			return nullptr;

		recordSize = dataSize;
		return &_allBinData[dataOffset];
	}

	return nullptr;
}

void BCBEngine::loadTimedCaptionRecord(int movieId) {
	_timedCaptionRecordData.clear();
	_timedCaptionCursorOffset = 0;
	_movieSrtLoaded = loadSrtCaptions(_movieSrt, movieId, _activeMediaDiscNumber);
	if (_movieSrtLoaded)
		return;
	if (!_allowNativeCaptions) {
		loadNextTimedCaptionText();
		return;
	}

	uint32 recordSize = 0;
	const Common::String recordName = Common::String::format("MES%04d.TXT", movieId);
	const byte *recordData = findAllBinRecordData(recordName, recordSize);
	if (recordData && recordSize) {
		_timedCaptionRecordData.resize(recordSize);
		Common::copy(recordData, recordData + recordSize, _timedCaptionRecordData.begin());
	}

	loadNextTimedCaptionText();
}

bool BCBEngine::readTimedCaptionLine(Common::String &line) {
	line.clear();
	if (_timedCaptionCursorOffset >= _timedCaptionRecordData.size())
		return false;

	int copiedCharCount = 0;
	while (_timedCaptionCursorOffset + 1 < _timedCaptionRecordData.size()) {
		if (_timedCaptionRecordData[_timedCaptionCursorOffset] == '\r' && _timedCaptionRecordData[_timedCaptionCursorOffset + 1] == '\n') {
			_timedCaptionCursorOffset += 2;
			return true;
		}

		line += (char)_timedCaptionRecordData[_timedCaptionCursorOffset++];
		++copiedCharCount;
		if (copiedCharCount > 0x27)
			return false;
	}

	return false;
}

static bool isCaptionEdgeSpace(byte c) {
	return c == ' ' || c == '\t';
}

static void trimTimedCaptionLine(Common::String &line) {
	const byte *text = reinterpret_cast<const byte *>(line.c_str());
	uint start = 0;
	uint end = line.size();

	while (start < end) {
		if (isCaptionEdgeSpace(text[start])) {
			++start;
		} else if (start + 1 < end && ((text[start] == 0x81 && text[start + 1] == 0x40) || (text[start] == 0xa1 && text[start + 1] == 0xa1))) {
			start += 2;
		} else {
			break;
		}
	}

	while (end > start) {
		if (isCaptionEdgeSpace(text[end - 1])) {
			--end;
		} else if (end >= start + 2 && ((text[end - 2] == 0x81 && text[end - 1] == 0x40) || (text[end - 2] == 0xa1 && text[end - 1] == 0xa1))) {
			end -= 2;
		} else {
			break;
		}
	}

	if (start != 0 || end != line.size())
		line = Common::String(line.c_str() + start, line.c_str() + end);
}

void BCBEngine::loadNextTimedCaptionText() {
	if (_timedCaptionRecordData.empty() || _timedCaptionCursorOffset >= _timedCaptionRecordData.size()) {
		_timedCaptionText.clear();
		_timedCaptionTextSjis.clear();
		_nextTimedCaptionThreshold = 99999;
		return;
	}

	Common::String thresholdText;
	Common::String firstLine;
	Common::String secondLine;
	if (!readTimedCaptionLine(thresholdText) || !readTimedCaptionLine(firstLine) || !readTimedCaptionLine(secondLine)) {
		_timedCaptionText.clear();
		_timedCaptionTextSjis.clear();
		_nextTimedCaptionThreshold = 99999;
		return;
	}

	trimTimedCaptionLine(firstLine);
	trimTimedCaptionLine(secondLine);

	_nextTimedCaptionThreshold = atoi(thresholdText.c_str());
	_timedCaptionTextSjis = firstLine;
	if (!secondLine.empty()) {
		_timedCaptionTextSjis += '\n';
		_timedCaptionTextSjis += secondLine;
	}
	_timedCaptionText = Common::U32String(firstLine.c_str(), firstLine.size(), _captionEncoding);
	if (!secondLine.empty()) {
		_timedCaptionText += U'\n';
		_timedCaptionText += Common::U32String(secondLine.c_str(), secondLine.size(), _captionEncoding);
	}
}

void BCBEngine::restoreCaptionBackingRect(const Common::Rect &rect) {
	if (_activeMovieOnBlankScreen || stateDword(kStateClearDisplayBeforeMediaCheckFlag) != 0) {
		Graphics::Surface *screen = _screen->surfacePtr();
		if (screen) {
			_screen->fillRect(rect, screen->format.RGBToColor(0, 0, 0));
		}
		return;
	}

	const Graphics::Surface *backing = nullptr;
	if (_currentDisplayState == kDisplayTitle && _titleBitmap) {
		backing = _titleBitmap;
	} else if (_currentDisplayState == kDisplayScene || _currentDisplayState == kDisplaySceneReplay) {
		backing = getUiBitmap(stateDword(kStateMainSceneNightFlag) != 0 ? "16mmainn.bmp" : "16mmain.bmp");
	} else if (_currentDisplayState == kDisplayMapReplay) {
		Common::Rect restoreRect = rect;
		restoreRect.clip(kMapSubmodeMovieBackdropRect);

		const Graphics::Surface *map = getUiBitmap("16mmap.bmp");
		if (map && !restoreRect.isEmpty()) {
			const int sourceX = kMapSubmodeMovieBackdropSourceX + restoreRect.left - kMapSubmodeMovieBackdropRect.left;
			const int sourceY = kMapSubmodeMovieBackdropSourceY + restoreRect.top - kMapSubmodeMovieBackdropRect.top;
			if (sourceX >= 0 && sourceY >= 0 && sourceX + restoreRect.width() <= map->w && sourceY + restoreRect.height() <= map->h)
				_screen->copyRectToSurface(map->getBasePtr(sourceX, sourceY), map->pitch, restoreRect.left, restoreRect.top, restoreRect.width(), restoreRect.height());
		}

		return;
	}

	if (backing)
		_screen->copyRectToSurface(backing->getBasePtr(rect.left, rect.top), backing->pitch, rect.left, rect.top, rect.width(), rect.height());
}

void BCBEngine::drawSjisCaption(Graphics::Surface &surface, const Common::String &sjisText, const Common::Rect &rect, uint32 color) {
	int y = rect.top;
	for (uint lineStart = 0; lineStart <= sjisText.size() && y < rect.bottom;) {
		uint lineEnd = lineStart;
		while (lineEnd < sjisText.size() && sjisText[lineEnd] != '\n')
			++lineEnd;

		Common::Array<uint16> chars;
		int textWidth = 0;
		for (uint charOffset = lineStart; charOffset < lineEnd;) {
			const byte firstByte = (byte)sjisText[charOffset++];
			uint16 sjisChar = firstByte;
			if (((firstByte >= 0x81 && firstByte <= 0x9f) || (firstByte >= 0xe0 && firstByte <= 0xef)) && charOffset < lineEnd)
				sjisChar |= (uint16)((byte)sjisText[charOffset++]) << 8;
			chars.push_back(sjisChar);
			textWidth += _sjisFont->getCharWidth(sjisChar);
		}

		int lineX = rect.left + MAX<int>((rect.width() - textWidth) / 2, 0);
		for (uint i = 0; i < chars.size(); ++i) {
			if (lineX >= rect.right)
				break;
			_sjisFont->drawChar(surface, chars[i], lineX, y, color, 0);
			lineX += _sjisFont->getCharWidth(chars[i]);
		}

		y += MAX<int>(_sjisFont->getFontHeight() - 2, 1);
		lineStart = lineEnd + 1;
	}
}

Common::Rect BCBEngine::drawCaption(Graphics::ManagedSurface &target, const Common::String &sjis, const Common::U32String &text,
                                     Common::Rect rect, bool srt, bool shadow) {
	const bool useSubtitleFont = srt && _useLiberationSansForSrt;
	const Graphics::Font *font = useSubtitleFont ? _subtitleFont : _captionTextFont;
	const Graphics::Font *large = useSubtitleFont ? _subtitleHighResFont : _captionHighResFont;
	if (!font && !_sjisFont)
		return Common::Rect();

	const int kMinSrtWidth = 352;
	if (srt && rect.width() < kMinSrtWidth) {
		rect.left -= (kMinSrtWidth - rect.width()) / 2;
		rect.right = rect.left + kMinSrtWidth;
	}
	Graphics::Surface screen = target.surfacePtr()->getSubArea(rect);
	if (font && large) {
		_captionRenderer.draw(screen, text, *font, *large, shadow, !_cinematicFrame.isEmpty());
	} else {
		const uint32 white = screen.format.RGBToColor(255, 255, 255);
		const uint32 black = screen.format.RGBToColor(0, 0, 0);
		if (font) {
			int y = 0;
			for (uint start = 0; start <= text.size() && y < screen.h;) {
				uint end = start;
				while (end < text.size() && text[end] != '\n')
					++end;
				const Common::U32String line(text.c_str() + start, end - start);
				if (shadow)
					font->drawString(&screen, line, 2, y + 2, screen.w - 2, black, Graphics::kTextAlignCenter);
				font->drawString(&screen, line, 0, y, screen.w, white, Graphics::kTextAlignCenter);
				start = end + 1;
				y += MAX<int>(font->getFontHeight() - 2, 1);
			}
		} else {
			const Common::String bytes = sjis.empty() ? text.encode(Common::kWindows932) : sjis;
			if (shadow)
				drawSjisCaption(screen, bytes, Common::Rect(2, 2, screen.w, screen.h), black);
			drawSjisCaption(screen, bytes, Common::Rect(screen.w, screen.h), white);
		}
	}
	target.addDirtyRect(rect);
	return rect;
}

void BCBEngine::updateMovieScreen() {
	if (_cinematicFrame.isEmpty() || _activeCaptionBackingRect.isEmpty()) {
		_screen->update();
		return;
	}

	Graphics::Surface strip = _screen->surfacePtr()->getSubArea(_activeCaptionBackingRect);
	if (_captionBacking.w != strip.w || _captionBacking.h != strip.h)
		_captionBacking.create(strip.w, strip.h, strip.format);
	_captionBacking.copyRectToSurface(strip, 0, 0, Common::Rect(strip.w, strip.h));
	alphaCompositeRgbaLayer(strip, _cinematicCaption.rawSurface());
	_screen->addDirtyRect(_activeCaptionBackingRect);
	_screen->update();
	strip.copyRectToSurface(_captionBacking.rawSurface(), 0, 0, Common::Rect(strip.w, strip.h));
}

bool BCBEngine::drawTimedVideoTextOverlay() {
	if (!_activeMovieVideo)
		return false;
	if (_movieSrtLoaded) {
		if (!_movieSrt.update(_activeMovieVideo->getTime(), _timedCaptionText))
			return false;
		_timedCaptionTextSjis.clear();
	} else if (_nextTimedCaptionThreshold == 99999 || _activeMovieVideo->getCurFrame() < _nextTimedCaptionThreshold) {
		return false;
	}

	restoreActiveCaptionBackingRect();
	if (!_timedCaptionText.empty()) {
		Common::Rect rect;
		const bool shadow = _currentDisplayState == kDisplayScene || _currentDisplayState == kDisplaySceneReplay;
		if (!_cinematicFrame.isEmpty()) {
			int lines = 1;
			for (uint i = 0; i < _timedCaptionText.size(); ++i)
				if (_timedCaptionText[i] == U'\n')
					++lines;
			_activeCaptionBackingRect = Common::Rect(12, 478 - MIN(lines, 3) * 28, _screen->w - 12, 478);
			const int width = _activeCaptionBackingRect.width();
			const int height = _activeCaptionBackingRect.height();
			if (_cinematicCaption.w != width || _cinematicCaption.h != height)
				_cinematicCaption.create(width, height, Graphics::PixelFormat::createFormatRGBA32());
			_cinematicCaption.clear(0);
			drawCaption(_cinematicCaption, _timedCaptionTextSjis, _timedCaptionText, _cinematicCaption.getBounds(), _movieSrtLoaded, true);
		} else if (_currentDisplayState == kDisplayTitle)
			rect = kTitleCaptionTextRect;
		else if (shadow)
			rect = kMainSceneCaptionTextRect;
		else if (_currentDisplayState == kDisplayMapReplay)
			rect = kMapSubmodeCaptionTextRect;
		if (!rect.isEmpty()) {
			_activeCaptionBackingRect = drawCaption(*_screen, _timedCaptionTextSjis, _timedCaptionText, rect, _movieSrtLoaded, shadow);
			if (_currentDisplayState == kDisplayTitle)
				_activeCaptionBackingRect.extend(kTitleCaptionBackingRect);
		}
	}

	if (!_movieSrtLoaded)
		loadNextTimedCaptionText();
	return true;
}

void BCBEngine::restoreActiveCaptionBackingRect() {
	if (!_cinematicFrame.isEmpty()) {
		if (!_activeCaptionBackingRect.isEmpty())
			_screen->addDirtyRect(_activeCaptionBackingRect);
		_activeCaptionBackingRect = Common::Rect();
		return;
	}
	if (!_activeCaptionBackingRect.isEmpty()) {
		restoreCaptionBackingRect(_activeCaptionBackingRect);
		_activeCaptionBackingRect = Common::Rect();
		return;
	}

	if (_currentDisplayState == kDisplayTitle) {
		restoreCaptionBackingRect(kTitleCaptionBackingRect);
	} else if (_currentDisplayState == kDisplayScene || _currentDisplayState == kDisplaySceneReplay) {
		restoreCaptionBackingRect(kMainSceneCaptionTextRect);
	} else if (_currentDisplayState == kDisplayMapReplay) {
		restoreCaptionBackingRect(kMapSubmodeCaptionTextRect);
	}
}

} // End of namespace BCB
