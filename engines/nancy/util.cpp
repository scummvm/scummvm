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
 */

#include "engines/nancy/enginedata.h"
#include "engines/nancy/graphics.h"
#include "engines/nancy/nancy.h"
#include "engines/nancy/puzzledata.h"
#include "engines/nancy/util.h"

#include "engines/nancy/state/scene.h"
#include "engines/nancy/ui/textbox.h"

#include "common/config-manager.h"
#include "common/system.h"

namespace Nancy {

bool isCyrillicGame() {
	return g_nancy->getGameLanguage() == Common::RU_RUS &&
		g_nancy->getGameType() >= kGameTypeNancy5 && g_nancy->getGameType() != kGameTypeNancy6;
}

bool isCyrillicLetter(uint16 c) {
	// А-Я are 0xC0-0xDF and а-я are 0xE0-0xFF in Windows-1251
	return c >= 0xC0 && c <= 0xFF && isCyrillicGame();
}

Common::String toGameLowercase(const Common::String &str) {
	// Common::String::toLowercase() only knows ASCII letters
	const bool cyrillic = isCyrillicGame();
	Common::String ret = str;
	for (uint i = 0; i < ret.size(); ++i) {
		byte c = (byte)ret[i];
		if ((c >= 'A' && c <= 'Z') || (cyrillic && c >= 0xC0 && c <= 0xDF)) {
			ret.setChar((char)(c + 0x20), i);
		}
	}

	return ret;
}

bool equalsIgnoreCaseGameText(const Common::String &a, const Common::String &b) {
	return toGameLowercase(a) == toGameLowercase(b);
}

void readRect(Common::SeekableReadStream &stream, Common::Rect &inRect) {
	inRect.left = stream.readSint32LE();
	inRect.top = stream.readSint32LE();
	inRect.right = stream.readSint32LE();
	inRect.bottom = stream.readSint32LE();

	// TVD's rects are non-inclusive
	if (g_nancy->getGameType() > kGameTypeVampire && !inRect.isEmpty()) {
		++inRect.right;
		++inRect.bottom;
	}
}

void readExclusiveRect(Common::SeekableReadStream &stream, Common::Rect &inRect) {
	inRect.left = stream.readSint32LE();
	inRect.top = stream.readSint32LE();
	inRect.right = stream.readSint32LE();
	inRect.bottom = stream.readSint32LE();
}

void readRect(Common::Serializer &stream, Common::Rect &inRect, Common::Serializer::Version minVersion, Common::Serializer::Version maxVersion) {
	Common::Serializer::Version version = stream.getVersion();
	if (version >= minVersion && version <= maxVersion) {
		stream.syncAsSint32LE(inRect.left);
		stream.syncAsSint32LE(inRect.top);
		stream.syncAsSint32LE(inRect.right);
		stream.syncAsSint32LE(inRect.bottom);

		// TVD's rects are non-inclusive
		if (version > kGameTypeVampire && !inRect.isEmpty()) {
			++inRect.right;
			++inRect.bottom;
		}
	}
}

void readRectArray(Common::SeekableReadStream &stream, Common::Array<Common::Rect> &inArray, uint num, uint totalNum) {
	uint startSize = inArray.size();
	inArray.resize(num + startSize);

	for (Common::Rect *rect = &inArray[startSize]; rect != inArray.end(); ++rect) {
		readRect(stream, *rect);
	}

	if (totalNum == 0) {
		totalNum = num;
	}

	stream.skip(totalNum > num ? (totalNum - num) * 16 : 0);
}

void readRectArray(Common::Serializer &stream, Common::Array<Common::Rect> &inArray, uint num, uint totalNum, Common::Serializer::Version minVersion, Common::Serializer::Version maxVersion) {
	Common::Serializer::Version version = stream.getVersion();
	if (version >= minVersion && version <= maxVersion) {
		uint startSize = inArray.size();
		inArray.resize(num + startSize);

		for (Common::Rect *rect = &inArray[startSize]; rect != inArray.end(); ++rect) {
			stream.syncAsSint32LE(rect->left);
			stream.syncAsSint32LE(rect->top);
			stream.syncAsSint32LE(rect->right);
			stream.syncAsSint32LE(rect->bottom);

			// TVD's rects are non-inclusive
			if (version > kGameTypeVampire && !rect->isEmpty()) {
				++rect->right;
				++rect->bottom;
			}
		}

		if (totalNum == 0) {
			totalNum = num;
		}

		stream.skip(totalNum > num ? (totalNum - num) * 16 : 0);
	}
}

void readRect16(Common::SeekableReadStream &stream, Common::Rect &inRect) {
	inRect.left = stream.readSint16LE();
	inRect.top = stream.readSint16LE();
	inRect.right = stream.readSint16LE();
	inRect.bottom = stream.readSint16LE();

	// TVD's rects are non-inclusive
	if (g_nancy->getGameType() > kGameTypeVampire && !inRect.isEmpty()) {
		++inRect.right;
		++inRect.bottom;
	}
}

void readRect16(Common::Serializer &stream, Common::Rect &inRect, Common::Serializer::Version minVersion, Common::Serializer::Version maxVersion) {
	Common::Serializer::Version version = stream.getVersion();
	if (version >= minVersion && version <= maxVersion) {
		stream.syncAsSint16LE(inRect.left);
		stream.syncAsSint16LE(inRect.top);
		stream.syncAsSint16LE(inRect.right);
		stream.syncAsSint16LE(inRect.bottom);

		// TVD's rects are non-inclusive
		if (version > kGameTypeVampire && !inRect.isEmpty()) {
			++inRect.right;
			++inRect.bottom;
		}
	}
}

void readRectArray16(Common::SeekableReadStream &stream, Common::Array<Common::Rect> &inArray, uint num, uint totalNum) {
	uint startSize = inArray.size();
	inArray.resize(num + startSize);

	for (Common::Rect *rect = &inArray[startSize]; rect != inArray.end(); ++rect) {
		readRect16(stream, *rect);
	}

	if (totalNum == 0) {
		totalNum = num;
	}

	stream.skip(totalNum > num ? (totalNum - num) * 8 : 0);
}

void readRectArray16(Common::Serializer &stream, Common::Array<Common::Rect> &inArray, uint num, uint totalNum, Common::Serializer::Version minVersion, Common::Serializer::Version maxVersion) {
	Common::Serializer::Version version = stream.getVersion();
	if (version >= minVersion && version <= maxVersion) {
		uint startSize = inArray.size();
		inArray.resize(num + startSize);

		for (Common::Rect *rect = &inArray[startSize]; rect != inArray.end(); ++rect) {
			stream.syncAsSint16LE(rect->left);
			stream.syncAsSint16LE(rect->top);
			stream.syncAsSint16LE(rect->right);
			stream.syncAsSint16LE(rect->bottom);

			// TVD's rects are non-inclusive
			if (version > kGameTypeVampire && !rect->isEmpty()) {
				++rect->right;
				++rect->bottom;
			}
		}

		if (totalNum == 0) {
			totalNum = num;
		}

		stream.skip(totalNum > num ? (totalNum - num) * 8 : 0);
	}
}

void readFilename(Common::SeekableReadStream &stream, Common::String &inString) {
	char buf[33] = "";

	if (g_nancy->getGameType() <= kGameTypeNancy2) {
		// Older games only support 8-character filenames, and stored them in a 10 char buffer
		stream.read(buf, 10);
		buf[9] = '\0';
	} else {
		// Later games support 32-character filenames
		stream.read(buf, 33);
		buf[32] = '\0';
	}

	inString = buf;
}

void readFilename(Common::Serializer &stream, Common::String &inString, Common::Serializer::Version minVersion, Common::Serializer::Version maxVersion) {
	Common::Serializer::Version version = stream.getVersion();
	if (version >= minVersion && version <= maxVersion) {
		char buf[33] = "";

		if (version <= kGameTypeNancy2) {
			// Older games only support 8-character filenames, and stored them in a 10 char buffer
			stream.syncBytes((byte *)buf, 10);
			buf[9] = '\0';
		} else {
			// Later games support 32-character filenames
			stream.syncBytes((byte *)buf, 33);
			buf[32] = '\0';
		}

		inString = buf;
	}
}

void readFilenameArray(Common::SeekableReadStream &stream, Common::Array<Common::String> &inArray, uint num) {
	inArray.resize(num);
	for (Common::String &str : inArray) {
		readFilename(stream, str);
	}
}

void readFilenameArray(Common::Serializer &stream, Common::Array<Common::String> &inArray, uint num, Common::Serializer::Version minVersion, Common::Serializer::Version maxVersion) {
	Common::Serializer::Version version = stream.getVersion();
	if (version >= minVersion && version <= maxVersion) {
		inArray.resize(num);
		char buf[33] = "";

		for (Common::String &str : inArray) {
			if (version <= kGameTypeNancy2) {
				// Older games only support 8-character filenames, and stored them in a 10 char buffer
				stream.syncBytes((byte *)buf, 10);
				buf[9] = '\0';
			} else {
				// Later games support 32-character filenames
				stream.syncBytes((byte *)buf, 33);
				buf[32] = '\0';
			}

			str = buf;
		}
	}
}

void readFilenameArray(Common::SeekableReadStream &stream, Common::Array<Common::Path> &inArray, uint num) {
	inArray.resize(num);
	for (Common::Path &str : inArray) {
		readFilename(stream, str);
	}
}

void readFilenameArray(Common::Serializer &stream, Common::Array<Common::Path> &inArray, uint num, Common::Serializer::Version minVersion, Common::Serializer::Version maxVersion) {
	Common::Serializer::Version version = stream.getVersion();
	if (version >= minVersion && version <= maxVersion) {
		inArray.resize(num);
		for (Common::Path &str : inArray) {
			readFilename(stream, str, minVersion, maxVersion);
		}
	}
}

Common::Rect viewportScreenToBackground(const Common::Rect &screenRegion) {
	const UI::Viewport &viewport = NancySceneState.getViewport();
	const Graphics::ManagedSurface &background = viewport.getBackground();
	const Common::Rect vpScreen = viewport.getScreenPosition();
	const int scrollY = (int)viewport.getCurVerticalScroll();

	Common::Rect grab;
	if (screenRegion.isEmpty()) {
		grab = Common::Rect(vpScreen.width(), vpScreen.height());
		grab.translate(0, scrollY);
	} else {
		grab = screenRegion;
		grab.translate(-vpScreen.left, -vpScreen.top + scrollY);
	}

	grab.clip(Common::Rect(background.w, background.h));
	return grab;
}

bool captureViewportPicture(const Common::Rect &backgroundRegion, CapturedPicture &picture) {
	const Graphics::ManagedSurface &background = NancySceneState.getViewport().getBackground();
	if (background.w == 0 || background.h == 0 || backgroundRegion.isEmpty()) {
		return false;
	}

	Graphics::Surface sub = background.rawSurface().getSubArea(backgroundRegion);
	Graphics::Surface *converted = sub.convertTo(g_nancy->_graphics->getScreenPixelFormat());
	if (!converted) {
		return false;
	}

	picture.width = (uint16)converted->w;
	picture.height = (uint16)converted->h;
	picture.pixels.resize((uint)picture.width * (uint)picture.height * 4);
	for (int y = 0; y < converted->h; ++y) {
		memcpy(picture.pixels.data() + (uint)y * (uint)picture.width * 4,
				converted->getBasePtr(0, y), (uint)picture.width * 4);
	}

	converted->free();
	delete converted;
	return true;
}

void readUIButton(Common::SeekableReadStream &stream, UIButtonRecord &dst) {
	// Read common fields for both buttons and sliders
	readFilename(stream, dst.primaryImageName);
	readFilename(stream, dst.secondaryImageName);
	dst.id = stream.readUint32LE();
	for (int i = 0; i < 4; ++i) {
		readRect(stream, dst.sourceRects[i]);
	}
	readRect(stream, dst.srcBackgroundRestore);
	readRect(stream, dst.destRect);
	dst.destUsesGameFrameOffset = stream.readUint32LE();

	dst.hoverEnableFlag = stream.readUint32LE();
	dst.hoverCursorFlag = stream.readUint32LE();
	dst.secondaryStateField = stream.readUint32LE();
	dst.initialState = stream.readUint32LE();
	dst.pressedDuration = stream.readUint32LE();

	dst.clickSound.readNormal(stream);
}

void readUIButtonSlot(Common::SeekableReadStream &stream, UIButtonSlot &dst) {
	dst.enabled = stream.readUint32LE();
	dst.id = stream.readUint32LE();
	readUIButton(stream, dst.button);
}

void readUISlider(Common::SeekableReadStream &stream, UISliderRecord &dst) {
	// Read common fields for both buttons and sliders
	readFilename(stream, dst.primaryImageName);
	readFilename(stream, dst.secondaryImageName);
	dst.id = stream.readUint32LE();
	for (int i = 0; i < 4; ++i) {
		readRect(stream, dst.sourceRects[i]);
	}
	readRect(stream, dst.srcBackgroundRestore);
	readRect(stream, dst.destRect);
	dst.destUsesGameFrameOffset = stream.readUint32LE();

	dst.unknownA = stream.readUint32LE();
	dst.isDraggable = stream.readUint32LE();
	dst.unknownC = stream.readUint32LE();
	dst.orientation = stream.readUint32LE();
	dst.positionHint = stream.readUint32LE();
	dst.secondaryStateField = stream.readUint32LE();
	dst.initialState = stream.readUint32LE();
}

// Reads the base header that precedes every Nancy 10 popup-UI
// chunk (UIIV, UICO, UICL, UINB).
void readUIPopupHeader(Common::SeekableReadStream &stream, UIPopupHeader &dst) {
	readFilename(stream, dst.imageName);
	dst.unknownHeaderField = stream.readUint32LE();
	dst.linkbackScene = stream.readSint16LE();
	readRect(stream, dst.normalSrcRect);
	readRect(stream, dst.maximizedSrcRect);
	readRect(stream, dst.normalDestRect);
	readRect(stream, dst.maximizedDestRect);
	dst.overlayInGameFrame = stream.readUint32LE();

	stream.skip(4);

	for (int i = 0; i < 4; ++i) {
		dst.sounds[i].readNormal(stream);
	}

	dst.secondaryButtonEnabled = stream.readUint32LE();
	readUIButton(stream, dst.secondaryButton);

	dst.sliderEnabled = stream.readUint32LE();
	readUISlider(stream, dst.slider);
}

// A text line will often be broken up into chunks separated by nulls, use
// this function to put it back together as a Common::String
bool parseSceneName(const Common::String &sceneName, uint16 &sceneID) {
	if (sceneName.size() < 2 || tolower(sceneName[0]) != 's') {
		return false;
	}

	for (uint i = 1; i < sceneName.size(); ++i) {
		if (!Common::isDigit(sceneName[i])) {
			return false;
		}
	}

	if (sceneName[1] == '0' && sceneName.size() > 2) {
		return false;
	}

	sceneID = (uint16)atoi(sceneName.c_str() + 1);
	return true;
}

void assembleTextLine(char *rawCaption, Common::String &output, uint size) {
	for (uint i = 0; i < size; ++i) {
		// A single line can be broken up into bits, look for them and
		// concatenate them when we're done
		if (rawCaption[i] != 0) {
			Common::String newBit(rawCaption + i);
			output += newBit;
			i += newBit.size();
		}
	}

	// Fix spaces at the end of the string in nancy1
	output.trim();

	// Scan the text line for doubly-closed tokens; happens in some strings in The Vampire Diaries
	uint pos = Common::String::npos;
	while (pos = output.find(">>"), pos != Common::String::npos) {
		output.replace(pos, 2, ">");
	}
}

Common::String resolveSubtitleText(const Common::String &keyOrText, const Common::String &fallback, const char *tableID) {
	if (!keyOrText.empty()) {
		const CVTX *table = (const CVTX *)g_nancy->getEngineData(tableID);
		if (table && table->texts.contains(keyOrText)) {
			return table->texts[keyOrText];
		}
	}

	return fallback;
}

void readExitHotspots(Common::SeekableReadStream &stream, Common::Array<ExitHotspot> &hotspots) {
	int16 numZones = stream.readSint16LE();
	hotspots.resize(numZones);

	for (int16 i = 0; i < numZones; ++i) {
		ExitHotspot &zone = hotspots[i];
		readRect(stream, zone.hotspot);
		zone.cursorType = stream.readUint16LE();
		zone.scene.sceneID = stream.readUint16LE();
		zone.scene.frameID = 0;
		zone.flag.label = stream.readSint16LE();
		zone.flag.flag = stream.readByte();
	}
}

void readExitHotspot(Common::SeekableReadStream &stream, Common::Rect &hotspot, uint16 &cursorType,
					SceneChangeDescription &scene, FlagDescription &flag) {
	Common::Array<ExitHotspot> hotspots;
	readExitHotspots(stream, hotspots);

	if (!hotspots.empty()) {
		hotspot = hotspots[0].hotspot;
		cursorType = hotspots[0].cursorType;
		scene = hotspots[0].scene;
		flag = hotspots[0].flag;
	}
}

Common::String readSubtitleText(Common::SeekableReadStream &stream) {
	char buf[30];
	stream.read(buf, sizeof(buf));
	buf[sizeof(buf) - 1] = '\0';
	Common::String text(buf);

	return resolveSubtitleText(text, text);
}

void showSubtitle(const Common::String &text, bool forceRedraw, int overrideFontID) {
	if (text.empty() || !ConfMan.getBool("subtitles")) {
		return;
	}

	UI::Textbox &textbox = NancySceneState.getTextbox();
	textbox.clear();
	if (overrideFontID >= 0) {
		textbox.setOverrideFont(overrideFontID);
	}
	textbox.addTextLine(text);
	if (forceRedraw) {
		textbox.drawTextbox();
	}
}

bool DeferredLoader::load(uint32 endTime) {
	uint32 loopStartTime = g_system->getMillis();
	uint32 loopTime = 0; // Stores the loop that took the longest time to complete

	do {
		if (loadInner()) {
			return true;
		}

		uint32 loopEndTime = g_system->getMillis();
		loopTime = MAX<uint32>(loopEndTime - loopStartTime, loopTime);
		loopStartTime = loopEndTime;

		// We do this after at least one execution to avoid the case where the game runs below
		// the target fps, and thus has no spare milliseconds until the next frame. This way
		// we ensure loading actually gets done, at the expense of some lag
		if (g_system->getMillis() < endTime) {
			break;
		}
	} while (loopTime + loopStartTime < endTime);

	return false;
}

} // End of namespace Nancy
