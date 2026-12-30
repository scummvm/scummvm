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

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "engines/nancy/enginedata.h"
#include "engines/nancy/nancy.h"
#include "engines/nancy/util.h"
#include "engines/nancy/graphics.h"

#include "common/serializer.h"

namespace Nancy {

EngineData::EngineData(Common::SeekableReadStream *chunkStream) {
	assert(chunkStream);
	chunkStream->seek(0);
}

BSUM::BSUM(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	Common::Serializer s(chunkStream, nullptr);
	s.setVersion(g_nancy->getGameType());

	// The header is used to verify savegames. Nancy18 dropped the game's title from it
	s.syncBytes(header, 90, kGameTypeVampire, kGameTypeNancy17);
	s.syncBytes(header, 60, kGameTypeNancy18);

	s.skip(0x17, kGameTypeVampire, kGameTypeVampire);
	s.skip(0x49, kGameTypeNancy1, kGameTypeNancy1);
	s.skip(0x43, kGameTypeNancy2, kGameTypeNancy9);
	s.skip(0x41, kGameTypeNancy10, kGameTypeNancy15);
	s.skip(0x55, kGameTypeNancy16, kGameTypeNancy16);
	s.skip(0x51, kGameTypeNancy17, kGameTypeNancy17);

	readFilename(s, conversationTextsFilename, kGameTypeNancy6);
	readFilename(s, autotextFilename, kGameTypeNancy6);
	readFilename(s, fontFilename, kGameTypeNancy12);
	readFilename(s, flagsFilename, kGameTypeNancy12);
	readFilename(s, inventoryFilename, kGameTypeNancy17);

	// Nancy16 went back to the pre-Nancy14 field order, and dropped both vertical
	// offsets and the ad scene
	s.syncAsUint16LE(firstScene.sceneID, kGameTypeNancy16);
	s.syncAsUint16LE(firstScene.frameID, kGameTypeNancy16);
	s.syncAsUint16LE(startTimeHours, kGameTypeNancy16);
	s.syncAsUint16LE(startTimeMinutes, kGameTypeNancy16);
	s.syncAsByte(dayValueIndex, kGameTypeNancy16);
	s.skip(6, kGameTypeNancy16);	// End of day fields, disabled in the game data

	s.syncAsUint16LE(firstScene.sceneID, kGameTypeVampire, kGameTypeNancy15);
	s.skip(0xC, kGameTypeVampire, kGameTypeVampire); // Palette name + unknown 2 bytes
	s.syncAsUint16LE(firstScene.frameID, kGameTypeVampire, kGameTypeNancy15);
	s.syncAsUint16LE(firstScene.verticalOffset, kGameTypeVampire, kGameTypeNancy15);

	s.syncAsUint16LE(startTimeHours, kGameTypeVampire, kGameTypeNancy15);
	s.syncAsUint16LE(startTimeMinutes, kGameTypeVampire, kGameTypeNancy15);

	s.syncAsUint16LE(lateNightHour, kGameTypeNancy11, kGameTypeNancy13);
	s.syncAsSint16LE(lateNightFlag, kGameTypeNancy11, kGameTypeNancy13);

	s.syncAsByte(dayValueIndex, kGameTypeNancy14, kGameTypeNancy15);
	s.syncAsSint16LE(endOfDayFlag, kGameTypeNancy14, kGameTypeNancy15);
	s.syncAsUint16LE(endOfDayHour, kGameTypeNancy14, kGameTypeNancy15);
	s.syncAsUint16LE(wakeUpHour, kGameTypeNancy14, kGameTypeNancy15);

	s.syncAsUint16LE(adScene.sceneID, kGameTypeNancy7, kGameTypeNancy15);
	s.syncAsUint16LE(adScene.frameID, kGameTypeNancy7, kGameTypeNancy15);
	s.syncAsUint16LE(adScene.verticalOffset, kGameTypeNancy7, kGameTypeNancy15);

	s.skip(0xA4, kGameTypeVampire, kGameTypeNancy2);

	// Nancy15 added the studio URL, preceded by a few unknown values
	s.skip(2, kGameTypeNancy15);					// Unknown
	s.skip(256, kGameTypeNancy15);					// Studio URL

	// Nancy16 dropped the image counts together with the OB0/FR0/LG0 chunks they describe
	s.skip(3, kGameTypeVampire, kGameTypeNancy15); // Number of object, frame, and logo images
	if (g_nancy->getEngineData("PLG0")) {
		// Partner logos were introduced with nancy4, but at least one nancy3 release
		// had one as well. For some reason they didn't port over the code from the
		// later games, but implemented it the same way the other BSUM images work.
		// Hence, we skip an extra byte indicating the number of partner logos.
		s.skip(1);
	}


	s.skip(8, kGameTypeVampire, kGameTypeVampire);
	readRect(s, extraButtonHotspot, kGameTypeVampire, kGameTypeVampire);
	readRect(s, extraButtonHotspot, kGameTypeNancy2, kGameTypeNancy14);
	readRect(s, extraButtonHighlightDest, kGameTypeNancy1, kGameTypeNancy15);
	s.skip(0x10, kGameTypeVampire, kGameTypeVampire);
	readRect(s, textboxScreenPosition, kGameTypeVampire, kGameTypeNancy15);
	readRect(s, inventoryBoxScreenPosition, kGameTypeVampire, kGameTypeNancy14);

	readRect(s, menuButtonSrc, kGameTypeVampire, kGameTypeNancy9);
	readRect(s, helpButtonSrc, kGameTypeVampire, kGameTypeNancy9);
	readRect(s, menuButtonDest, kGameTypeVampire, kGameTypeNancy9);
	readRect(s, helpButtonDest, kGameTypeVampire, kGameTypeNancy9);
	readRect(s, menuButtonHighlightSrc, kGameTypeNancy2, kGameTypeNancy9);
	readRect(s, helpButtonHighlightSrc, kGameTypeNancy2, kGameTypeNancy9);

	readRect(s, clockHighlightSrc, kGameTypeNancy2, kGameTypeNancy14);

	s.skip(0x2, kGameTypeVampire, kGameTypeVampire);
	s.syncAsByte(paletteTrans, kGameTypeVampire, kGameTypeVampire);
	s.skip(0x2, kGameTypeVampire, kGameTypeVampire);
	s.syncAsByte(rTrans, kGameTypeVampire, kGameTypeNancy15);
	s.syncAsByte(gTrans, kGameTypeVampire, kGameTypeNancy15);
	s.syncAsByte(bTrans, kGameTypeVampire, kGameTypeNancy15);
	s.skip(6, kGameTypeVampire, kGameTypeNancy15); // Black and white

	s.syncAsUint16LE(horizontalEdgesSize);
	s.syncAsUint16LE(verticalEdgesSize);

	// Nancy16 replaced the bitmap fonts with system fonts, and the font count
	// is now implied by the number of FONT chunks inside the font IFF
	s.syncAsUint16LE(numFonts, kGameTypeVampire, kGameTypeNancy15);

	// Skip data for debug features (diagnostics, version...)
	s.skip(0x18, kGameTypeVampire, kGameTypeVampire);
	s.skip(0x1A, kGameTypeNancy1, kGameTypeNancy15);
	s.skip(0x18, kGameTypeNancy16);

	s.syncAsSint16LE(playerTimeMinuteLength);
	s.syncAsUint16LE(buttonPressTimeDelay);
	s.syncAsUint16LE(dayStartMinutes, kGameTypeNancy6);
	s.syncAsUint16LE(dayEndMinutes, kGameTypeNancy6);
	s.syncAsByte(overrideMovementTimeDeltas);
	s.syncAsSint16LE(slowMovementTimeDelta);
	s.syncAsSint16LE(fastMovementTimeDelta);

	s.skip(4, kGameTypeNancy9, kGameTypeNancy15); // Unknown
	if (s.getVersion() >= kGameTypeNancy9 && s.getVersion() <= kGameTypeNancy15) {
		timerDurations.resize(10);
		for (uint i = 0; i < timerDurations.size(); ++i) {
			s.syncAsUint16LE(timerDurations[i]);
		}
	}
}

VIEW::VIEW(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	// Nancy16's viewport is exactly as large as the video
	if (g_nancy->getGameType() >= kGameTypeNancy16) {
		readExclusiveRect(*chunkStream, screenPosition);
		readExclusiveRect(*chunkStream, bounds);
	} else {
		readRect(*chunkStream, screenPosition);
		readRect(*chunkStream, bounds);
	}
}

PCAL::PCAL(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	uint num = chunkStream->readUint16LE();
	readFilenameArray(*chunkStream, calNames, num);
}

INV::INV(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	if (g_nancy->getGameType() >= kGameTypeNancy15) {
		readNancy15(*chunkStream);
		return;
	}

	Common::Serializer s(chunkStream, nullptr);
	s.setVersion(g_nancy->getGameType());

	if (g_nancy->getGameType() <= kGameTypeNancy9) {
		readRect(*chunkStream, scrollbarSrcBounds);
		s.syncAsUint16LE(scrollbarDefaultPos.x);
		s.syncAsUint16LE(scrollbarDefaultPos.y);
		s.syncAsUint16LE(scrollbarMaxScroll);

		readRectArray(s, ornamentSrcs, 6, 6, kGameTypeVampire, kGameTypeNancy1);
		readRectArray(s, ornamentDests, 6, 6, kGameTypeVampire, kGameTypeNancy1);

		uint numFrames = g_nancy->getGameType() == kGameTypeVampire ? 10 : 7;

		readRectArray(s, curtainAnimationSrcs, numFrames * 2);

		readRect(s, curtainsScreenPosition);
		s.syncAsUint16LE(curtainsFrameTime);
	}

	s.syncAsUint16LE(captionAutoClearTime, kGameTypeNancy3);

	readFilename(s, inventoryBoxIconsImageName);
	// Nancy13 moved the inventory cursors name into the CURS chunk, so it is no
	// longer stored here.
	readFilename(s, inventoryCursorsImageName, kGameTypeVampire, kGameTypeNancy12);

	s.skip(0x4, kGameTypeVampire, kGameTypeNancy1); // inventory box icons surface w/h
	s.skip(0x4, kGameTypeVampire, kGameTypeNancy1); // inventory cursors surface w/h

	s.skip(0x10, kGameTypeVampire, kGameTypeNancy9); // unknown rect, same size as a hotspot

	byte textBuf[61];

	if (s.getVersion() >= kGameTypeNancy2) {
		cantSound.readNormal(*chunkStream);
		s.syncBytes(textBuf, 60);
		textBuf[60] = '\0';
		cantText = (char *)textBuf;
	}

	uint itemNameLength;
	switch (s.getVersion()) {
		case kGameTypeVampire :
			itemNameLength = 15;
			break;
		case kGameTypeNancy1 :
			itemNameLength = 20;
			break;
		case kGameTypeNancy2 :
			// fall through
		default:
			itemNameLength = 48;
			break;
	}

	uint16 numItems = g_nancy->getStaticData().numItems;
	itemDescriptions.resize(numItems);
	for (uint i = 0; i < numItems; ++i) {
		ItemDescription &item = itemDescriptions[i];

		s.syncBytes(textBuf, itemNameLength);
		textBuf[itemNameLength - 1] = '\0';
		item.name = (char *)textBuf;

		s.syncAsUint16LE(item.keepItem);
		s.syncAsUint16LE(item.sceneID, kGameTypeNancy7);
		s.syncAsUint16LE(item.sceneSoundFlag, kGameTypeNancy7);
		readRect(s, item.sourceRect);
		readRect(s, item.highlightedSourceRect, kGameTypeNancy2);

		if (s.getVersion() == kGameTypeNancy2) {
			s.syncBytes(textBuf, 60);
			textBuf[60] = '\0';
			assembleTextLine((char *)textBuf, item.cantText, 60);

			s.syncBytes(textBuf, 60);
			textBuf[60] = '\0';
			assembleTextLine((char *)textBuf, item.cantTextNotHolding, 60);

			item.cantSound.readNormal(*chunkStream);
			item.cantSoundNotHolding.readNormal(*chunkStream);
		} else if (s.getVersion() >= kGameTypeNancy3 && s.getVersion() <= kGameTypeNancy8) {
			s.syncBytes(textBuf, 60);
			textBuf[60] = '\0';
			assembleTextLine((char *)textBuf, item.cantText, 60);

			item.cantSound.readNormal(*chunkStream);
		} else if (s.getVersion() >= kGameTypeNancy9) {
			for (int j = 0; j < 3; ++j) {
				if (s.getVersion() >= kGameTypeNancy10)
					readFilename(s, item.cantSounds[j].name);
				s.syncBytes(textBuf, 60);
				textBuf[60] = '\0';
				assembleTextLine((char *)textBuf, item.cantTexts[j], 60);
				if (s.getVersion() == kGameTypeNancy9)
					readFilename(s, item.cantSounds[j].name);
			}

			item.cantText = item.cantTexts[0]; // Default text is the first one
			item.cantSound.name = item.cantSounds[0].name;
		}
	}
}

// Nancy15 cut the inventory chunk down: the per-item "can't" sounds and captions
// moved into the per-character PUIV bank, the item count is now stored in the
// chunk itself, and the highlighted icon rect is no longer written out - every
// item's highlighted icon sits at the same offset from its normal one.
void INV::readNancy15(Common::SeekableReadStream &stream) {
	captionAutoClearTime = stream.readUint16LE();
	readFilename(stream, inventoryBoxIconsImageName);

	int32 highlightOffsetX = stream.readSint32LE();
	int32 highlightOffsetY = stream.readSint32LE();

	uint16 numItems = stream.readUint16LE();
	itemDescriptions.resize(numItems);

	char textBuf[49];

	for (uint i = 0; i < numItems; ++i) {
		ItemDescription &item = itemDescriptions[i];

		stream.read(textBuf, 48);
		textBuf[48] = '\0';
		item.name = textBuf;

		item.keepItem = (byte)stream.readUint16LE();
		item.sceneID = stream.readUint16LE();
		item.sceneSoundFlag = stream.readUint16LE();

		readRect(stream, item.sourceRect);
		item.highlightedSourceRect = item.sourceRect;
		item.highlightedSourceRect.translate(highlightOffsetX, highlightOffsetY);
	}
}

TBOX::TBOX(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	bool isVampire = g_nancy->getGameType() == kGameTypeVampire;

	readRect(*chunkStream, scrollbarSrcBounds);

	if (g_nancy->getGameType() <= kGameTypeNancy9)
		chunkStream->seek(0x20);

	readRect(*chunkStream, innerBoundingBox);

	scrollbarDefaultPos.x = chunkStream->readUint16LE() - (isVampire ? 1 : 0);
	scrollbarDefaultPos.y = chunkStream->readUint16LE();
	scrollbarMaxScroll = chunkStream->readUint16LE();

	uint16 legacyOffsetAdjust = g_nancy->getGameType() < kGameTypeNancy10 ? 1 : 0;
	upOffset = chunkStream->readUint16LE() + legacyOffsetAdjust;
	downOffset = chunkStream->readUint16LE();
	leftOffset = chunkStream->readUint16LE() - legacyOffsetAdjust;
	rightOffset = chunkStream->readUint16LE();

	if (g_nancy->getGameType() <= kGameTypeNancy9) {
		readRectArray(*chunkStream, ornamentSrcs, 14);
		readRectArray(*chunkStream, ornamentDests, 14);
	}

	if (g_nancy->getGameType() >= kGameTypeNancy10) {
		chunkStream->skip(2);

		maxScrollWidth = chunkStream->readSint32LE();
		firstLineY = chunkStream->readSint32LE();
		unknown1 = chunkStream->readSint32LE();
		unknown2 = chunkStream->readSint32LE();
		contentWidth = chunkStream->readSint32LE();
		contentHeight = chunkStream->readSint32LE();
	}

	defaultFontID = chunkStream->readUint16LE();
	defaultTextColor = chunkStream->readUint16LE();

	if (g_nancy->getGameType() >= kGameTypeNancy10) {
		lineStartXCursor = chunkStream->readUint16LE();	// text left inset
		stripRightMargin = chunkStream->readUint16LE();	// strip text right margin (see FrameTextBox)
		chunkStream->skip(2);	// unused
		chunkStream->skip(2);	// initial color (we use the AR for this)
	}

	if (g_nancy->getGameType() >= kGameTypeNancy2) {
		conversationFontID = chunkStream->readUint16LE();
		highlightConversationFontID = chunkStream->readUint16LE();
	} else {
		conversationFontID = defaultFontID;
		highlightConversationFontID = defaultFontID;
	}

	tabWidth = chunkStream->readUint16LE();
	pageScrollPercent = chunkStream->readUint16LE(); // Not implemented yet

	Graphics::PixelFormat format = g_nancy->_graphics->getInputPixelFormat();
	if (g_nancy->getGameType() >= kGameTypeNancy2) {
		byte r, g, b;
		r = chunkStream->readByte();
		g = chunkStream->readByte();
		b = chunkStream->readByte();

		textBackground =			(r << format.rShift) |
									(g << format.gShift) |
									(b << format.bShift);

		r = chunkStream->readByte();
		g = chunkStream->readByte();
		b = chunkStream->readByte();

		highlightTextBackground =	(r << format.rShift) |
									(g << format.gShift) |
									(b << format.bShift);
	} else {
		textBackground = highlightTextBackground = 0;
	}
}

MAP::MAP(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	Common::Serializer s(chunkStream, nullptr);
	s.setVersion(g_nancy->getGameType());
	uint numLocations = s.getVersion() == kGameTypeVampire ? 7 : 4;
	uint numMaps = s.getVersion() == kGameTypeVampire ? 4 : 2;

	readFilenameArray(s, mapNames, numMaps);
	readFilenameArray(s, mapPaletteNames, numMaps, kGameTypeVampire, kGameTypeVampire);

	s.skip(4);

	sounds.resize(numMaps);
	for (uint i = 0; i < numMaps; ++i) {
		sounds[i].readMenu(*chunkStream);
	}

	s.skip(0x20);

	s.syncAsUint16LE(globeFrameTime, kGameTypeVampire, kGameTypeVampire);
	readRectArray(s, globeSrcs, 8, 8, kGameTypeVampire, kGameTypeVampire);
	readRect(s, globeDest, kGameTypeVampire, kGameTypeVampire);

	s.skip(2, kGameTypeNancy1);
	readRect(s, buttonSrc, kGameTypeNancy1);
	readRect(s, buttonDest, kGameTypeNancy1);

	locations.resize(numLocations);

	for (uint i = 0; i < numLocations; ++i) {
		readRect(*chunkStream, locations[i].labelSrc);
	}

	readRect(s, closedLabelSrc);

	readRect(s, globeGargoyleSrc, kGameTypeVampire, kGameTypeVampire);
	readRect(s, globeGargoyleDest, kGameTypeVampire, kGameTypeVampire);

	char buf[30];

	for (uint i = 0; i < numLocations; ++i) {
		s.syncBytes((byte *)buf, 30);
		buf[29] = '\0';
		locations[i].description = buf;
	}

	for (uint i = 0; i < numLocations; ++i) {
		readRect(*chunkStream, locations[i].hotspot);
	}

	s.skip(numLocations * 2);
	s.skip(0x10);

	s.syncAsUint16LE(cursorPosition.x);
	s.syncAsUint16LE(cursorPosition.y);

	for (uint j = 0; j < 2; ++j) {
		for (uint i = 0; i < numLocations; ++i) {
			SceneChangeDescription &sc = locations[i].scenes[j];
			s.syncAsUint16LE(sc.sceneID);
			s.syncAsUint16LE(sc.frameID);
			s.syncAsUint16LE(sc.verticalOffset);
			s.syncAsUint16LE(sc.paletteID, kGameTypeVampire, kGameTypeVampire);
		}
	}
}

HELP::HELP(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	readFilename(*chunkStream, imageName);
	chunkStream->skip(20);

	if (g_nancy->getGameType() <= kGameTypeNancy1) {
		buttonDest.left = chunkStream->readUint16LE();
		buttonDest.top = chunkStream->readUint16LE();
		buttonDest.right = chunkStream->readUint16LE();
		buttonDest.bottom = chunkStream->readUint16LE();
		buttonSrc.left = chunkStream->readUint16LE();
		buttonSrc.top = chunkStream->readUint16LE();
		buttonSrc.right = chunkStream->readUint16LE();
		buttonSrc.bottom = chunkStream->readUint16LE();
	} else {
		readRect(*chunkStream, buttonDest);
		readRect(*chunkStream, buttonSrc);
		readRect(*chunkStream, buttonHoverSrc);
	}
}

CRED::CRED(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	bool isVampire = g_nancy->getGameType() == kGameTypeVampire;
	readFilename(*chunkStream, imageName);

	if (g_nancy->getGameType() >= kGameTypeNancy14) {
		// The credits text is a key into the AUTOTEXT chunk instead of an image
		readFilename(*chunkStream, textKey);
		chunkStream->skip(0x10);
		readRect(*chunkStream, textScreenPosition);
	} else {
		textNames.resize(isVampire ? 7 : 1);
		for (Common::Path &str : textNames) {
			readFilename(*chunkStream, str);
		}

		chunkStream->skip(0x20);
		readRect(*chunkStream, textScreenPosition);
		chunkStream->skip(0x10);
	}

	updateTime = chunkStream->readUint16LE();
	pixelsToScroll = chunkStream->readUint16LE();
	sound.readMenu(*chunkStream);
}

MENU::MENU(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	Common::Serializer ser(chunkStream, nullptr);
	ser.setVersion(g_nancy->getGameType());
	readFilename(ser, _imageName);

	ser.skip(22);

	uint numOptions = g_nancy->getGameType() <= kGameTypeNancy6 ? 8 : 9;

	readRectArray16(ser, _buttonDests, numOptions, numOptions, kGameTypeVampire, kGameTypeNancy1);
	readRectArray16(ser, _buttonDownSrcs, numOptions, numOptions, kGameTypeVampire, kGameTypeNancy1);

	readRectArray(ser, _buttonDests, numOptions, numOptions, kGameTypeNancy2);
	readRectArray(ser, _buttonDownSrcs, numOptions, numOptions, kGameTypeNancy2);
	readRectArray(ser, _buttonDisabledSrcs, numOptions, numOptions, kGameTypeNancy2);
	readRectArray(ser, _buttonHighlightSrcs, numOptions, numOptions, kGameTypeNancy2);
}

SET::SET(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	readFilename(*chunkStream, _imageName);
	chunkStream->skip(20); // image info
	chunkStream->skip(16); // bounds for all scrollbars

	uint numButtons;
	if (g_nancy->getGameType() == kGameTypeVampire)  {
		numButtons = 5;
	} else if (g_nancy->getGameType() <= kGameTypeNancy5) {
		numButtons = 4;
	} else {
		numButtons = 3;
	}

	readRectArray(*chunkStream, _scrollbarBounds, 3);

	if (g_nancy->getGameType() >= kGameTypeNancy15) {
		// Nancy15 added a button to the setup screen. Nothing in the chunk says
		// how many there are, so take the count from the space left over once
		// everything that follows them is accounted for: the Done button's
		// highlight (16), three scrollbar sources (48), the scrollbars' centre
		// positions (18) and three menu sound descriptions (141).
		static const int32 kBytesAfterButtons = 16 + 48 + 18 + 141;
		static const int32 kBytesPerButton = 2 * 16;	// one dest and one source

		// The extra button brings a second highlight source with it
		const int32 remaining = (int32)chunkStream->size() - (int32)chunkStream->pos() - kBytesAfterButtons - 16;
		if (remaining >= kBytesPerButton) {
			numButtons = remaining / kBytesPerButton;

			if (remaining % kBytesPerButton > 1) {
				warning("SET chunk has %d bytes left over after %u buttons, the setup screen may be misread",
					remaining % kBytesPerButton, numButtons);
			}
		} else {
			warning("Unexpected SET chunk size %d, the setup screen will be misread", (int)chunkStream->size());
		}
	}

	readRectArray(*chunkStream, _buttonDests, numButtons);
	readRectArray(*chunkStream, _buttonDownSrcs, numButtons);

	if (g_nancy->getGameType() >= kGameTypeNancy2) {
		readRect(*chunkStream, _doneButtonHighlightSrc);
	}

	if (g_nancy->getGameType() >= kGameTypeNancy15) {
		readRect(*chunkStream, _extraButtonHighlightSrc);
	}

	readRectArray(*chunkStream, _scrollbarSrcs, 3);

	_scrollbarsCenterYPos.resize(3);
	_scrollbarsCenterXPosL.resize(3);
	_scrollbarsCenterXPosR.resize(3);
	for (uint i = 0; i < 3; ++i) {
		_scrollbarsCenterYPos[i] = chunkStream->readUint16LE();
		_scrollbarsCenterXPosL[i] = chunkStream->readUint16LE();
		_scrollbarsCenterXPosR[i] = chunkStream->readUint16LE();
	}

	_sounds.resize(3);
	for (uint i = 0; i < 3; ++i) {
		_sounds[i].readMenu(*chunkStream);
	}
}

LOAD::LOAD(Common::SeekableReadStream *chunkStream) :
		EngineData(chunkStream),
		_highlightFontID(-1),
		_disabledFontID(-1),
		_blinkingTimeDelay(0) {
	Common::Serializer s(chunkStream, nullptr);
	s.setVersion(g_nancy->getGameType());

	if (s.getVersion() <= kGameTypeNancy7) {
		// v1
		readFilename(s, _image1Name);

		s.skip(0x1F, kGameTypeVampire, kGameTypeVampire);
		s.skip(0x23, kGameTypeNancy1);
		s.skip(4);

		s.syncAsSint16LE(_mainFontID);
		s.syncAsSint16LE(_highlightFontID, kGameTypeNancy2);
		s.syncAsSint16LE(_disabledFontID, kGameTypeNancy2);
		s.syncAsSint16LE(_fontXOffset);
		s.syncAsSint16LE(_fontYOffset);

		s.skip(16);

		if (s.getVersion() <= kGameTypeNancy1) {
			readRectArray16(s, _saveButtonDests, 7);
			readRectArray16(s, _loadButtonDests, 7);
			readRectArray16(s, _textboxBounds, 7);
			readRect16(s, _doneButtonDest);
			readRectArray16(s, _saveButtonDownSrcs, 7);
			readRectArray16(s, _loadButtonDownSrcs, 7);
			s.skip(8 * 7);
			readRect16(s, _doneButtonDownSrc);
			readRect(s, _blinkingCursorSrc);
			s.syncAsUint16LE(_blinkingTimeDelay, kGameTypeNancy1);
			readRectArray(s, _cancelButtonSrcs, 7);
			readRectArray(s, _cancelButtonDests, 7);
			readRect(s, _cancelButtonDownSrc);
		} else {
			readRectArray(s, _saveButtonDests, 7);
			readRectArray(s, _loadButtonDests, 7);
			readRectArray(s, _textboxBounds, 7);
			readRect(s, _doneButtonDest);
			readRectArray(s, _saveButtonDownSrcs, 7);
			readRectArray(s, _loadButtonDownSrcs, 7);
			s.skip(16 * 7);
			readRect(s, _doneButtonDownSrc);
			readRectArray(s, _saveButtonHighlightSrcs, 7);
			readRectArray(s, _loadButtonHighlightSrcs, 7);
			s.skip(16 * 7);
			readRect(s, _doneButtonHighlightSrc);
			readRectArray(s, _saveButtonDisabledSrcs, 7);
			readRectArray(s, _loadButtonDisabledSrcs, 7);
			s.skip(16 * 7);
			readRect(s, _doneButtonDisabledSrc);
			readRect(s, _blinkingCursorSrc);
			s.syncAsUint16LE(_blinkingTimeDelay);
			readRectArray(s, _cancelButtonSrcs, 7);
			readRectArray(s, _cancelButtonDests, 7);
			readRect(s, _cancelButtonDownSrc);
			readRect(s, _cancelButtonHighlightSrc);
			readRect(s, _cancelButtonDisabledSrc);

			readFilename(s, _gameSavedPopup, kGameTypeNancy3);
			readFilename(s, _emptySaveText, kGameTypeNancy7);
			readFilename(s, _defaultSaveNamePrefix, kGameTypeNancy7);
			s.skip(16, kGameTypeNancy3);
		}
	} else {
		// v2
		readFilename(*chunkStream, _image1Name);
		readFilename(*chunkStream, _image2Name);
		readFilename(*chunkStream, _imageButtonsName);

		readRectArray(*chunkStream, _unpressedButtonSrcs, 5);
		readRectArray(*chunkStream, _pressedButtonSrcs, 5);
		readRectArray(*chunkStream, _highlightedButtonSrcs, 5);
		readRectArray(*chunkStream, _disabledButtonSrcs, 5);

		readRectArray(*chunkStream, _buttonDests, 5);
		readRectArray(*chunkStream, _textboxBounds, 9);
		readRect(*chunkStream, _inputTextboxBounds);

		// Prefixes and suffixes for filenames. Nancy15 widened the last one from 5 to 32 bytes
		chunkStream->skip(s.getVersion() <= kGameTypeNancy14 ? 25 : 52);

		_mainFontID = chunkStream->readSint16LE();
		_highlightFontID = chunkStream->readSint16LE();
		_fontXOffset = chunkStream->readSint16LE();
		_fontYOffset = chunkStream->readSint16LE();

		chunkStream->skip(16); // src rect for dash in font
		_blinkingTimeDelay = chunkStream->readUint16LE();

		readFilename(*chunkStream, _gameSavedPopup);
		readFilename(*chunkStream, _emptySaveText);
	}
}

SDLG::SDLG(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	while (chunkStream->pos() < chunkStream->size()) {
		dialogs.push_back(Dialog(chunkStream));
	}
}

SDLG::Dialog::Dialog(Common::SeekableReadStream *chunkStream) {
	readFilename(*chunkStream, imageName);
	chunkStream->skip(16);

	readRect(*chunkStream, yesDest);
	readRect(*chunkStream, noDest);
	readRect(*chunkStream, cancelDest);

	chunkStream->skip(16);

	readRect(*chunkStream, yesHighlightSrc);
	readRect(*chunkStream, noHighlightSrc);
	readRect(*chunkStream, cancelHighlightSrc);

	readRect(*chunkStream, yesDownSrc);
	readRect(*chunkStream, noDownSrc);
	readRect(*chunkStream, cancelDownSrc);
}

HINT::HINT(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	uint size = chunkStream->size();
	numHints.resize(size);
	for (uint i = 0; i < size; ++i) {
		numHints[i] = chunkStream->readByte();
	}
}

SPUZ::SPUZ(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	tileOrder.resize(3);

	for (uint difficulty = 0; difficulty < 3; ++difficulty) {
		tileOrder[difficulty].resize(6);
		for (uint y = 0; y < 6; ++y) {
			tileOrder[difficulty][y].resize(6);
			for (uint x = 0; x < 6; ++x) {
				tileOrder[difficulty][y][x] = chunkStream->readSint16LE();
			}
		}
	}
}

CLOK::CLOK(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	Common::Serializer s(chunkStream, nullptr);
	s.setVersion(g_nancy->getGameType());

	uint numFrames = s.getVersion() == kGameTypeVampire? 8 : 7;

	readRectArray(s, animSrcs, numFrames);
	readRectArray(s, animDests, numFrames, numFrames, kGameTypeNancy2);

	readRect(s, staticImageSrc, kGameTypeNancy2);
	readRect(s, staticImageDest, kGameTypeNancy2);

	readRectArray(s, hoursHandSrcs, 12);
	readRectArray(s, hoursHandDests, 12, 12, kGameTypeNancy2);

	readRectArray(s, minutesHandSrcs, 4);
	readRectArray(s, minutesHandDests, 4, 4, kGameTypeNancy2);

	readRect(s, screenPosition, kGameTypeVampire, kGameTypeVampire);

	readRectArray(s, hoursHandDests, 12, 12, kGameTypeVampire, kGameTypeVampire);
	readRectArray(s, minutesHandDests, 4, 4, kGameTypeVampire, kGameTypeVampire);

	readRect(s, staticImageSrc, kGameTypeVampire, kGameTypeVampire);
	readRect(s, staticImageDest, kGameTypeVampire, kGameTypeVampire);

	s.syncAsUint32LE(timeToKeepOpen);
	s.syncAsUint16LE(frameTime);

	s.syncAsByte(clockIsDisabled, kGameTypeNancy5);
	s.syncAsByte(clockIsDay, kGameTypeNancy5);
	s.syncAsUint32LE(countdownTime, kGameTypeNancy5);
	s.skip(2, kGameTypeNancy5);
	readRectArray(s, daySrcs, 3, 3, kGameTypeNancy5);
	readRectArray(s, countdownSrcs, 13, 13, kGameTypeNancy5);
	readRect(s, disabledSrc, kGameTypeNancy5);
}

SPEC::SPEC(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	fadeToBlackNumFrames = chunkStream->readByte();
	fadeToBlackFrameTime = chunkStream->readUint16LE();
	crossDissolveNumFrames = chunkStream->readUint16LE();
}

RCLB::RCLB(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	lightSwitchID = chunkStream->readUint16LE();
	unk2 = chunkStream->readUint16LE();

	char buf[100];

	while (chunkStream->pos() < chunkStream->size()) {
		themes.push_back(Theme());
		Theme &theme = themes.back();

		chunkStream->read(buf, 100);
		theme.themeName = buf;

		for (uint i = 0; i < 10; ++i) {
			int32 val = chunkStream->readSint32LE();
			if (val != -1) {
				theme.wallIDs.push_back(val);
			}
		}

		for (uint i = 0; i < 10; ++i) {
			int16 val = chunkStream->readUint16LE();
			if (val != -1) {
				theme.floorIDs.push_back(val);
			}
		}

		for (uint i = 0; i < 10; ++i) {
			int16 val = chunkStream->readSint16LE();
			if (val != -1) {
				theme.exitFloorIDs.push_back(val);
			}
		}

		for (uint i = 0; i < 10; ++i) {
			int16 val = chunkStream->readSint16LE();
			if (val != -1) {
				theme.ceilingIDs.push_back(val);
			}
		}

		for (uint i = 0; i < 10; ++i) {
			int32 val = chunkStream->readSint32LE();
			if (val != -1) {
				theme.doorIDs.push_back(val);
			}
		}

		for (uint i = 0; i < 10; ++i) {
			int32 val = chunkStream->readSint32LE();
			if (val != -1) {
				theme.transparentwallIDs.push_back(val);
			}
		}

		for (uint i = 0; i < 10; ++i) {
			int32 val = chunkStream->readSint32LE();
			if (val != -1) {
				theme.objectwallIDs.push_back(val);
			}
		}

		for (uint i = 0; i < 10; ++i) {
			int16 val = chunkStream->readSint16LE();
			if (val != -1) {
				theme.objectWallHeights.push_back(val);
			}
		}

		theme.generalLighting = chunkStream->readUint16LE();
		theme.hasLightSwitch = chunkStream->readUint16LE();
		theme.transparentWallDensity = chunkStream->readSint16LE();
		theme.objectWallDensity = chunkStream->readSint16LE();
		theme.doorDensity = chunkStream->readSint16LE();
	}
}

RCPR::RCPR(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	readRectArray(*chunkStream, screenViewportSizes, 6);
	viewportSizeUsed = chunkStream->readUint16LE();

	wallColor[0] = chunkStream->readByte();
	wallColor[1] = chunkStream->readByte();
	wallColor[2] = chunkStream->readByte();

	playerColor[0] = chunkStream->readByte();
	playerColor[1] = chunkStream->readByte();
	playerColor[2] = chunkStream->readByte();

	doorColor[0] = chunkStream->readByte();
	doorColor[1] = chunkStream->readByte();
	doorColor[2] = chunkStream->readByte();

	lightSwitchColor[0] = chunkStream->readByte();
	lightSwitchColor[1] = chunkStream->readByte();
	lightSwitchColor[2] = chunkStream->readByte();

	exitColor[0] = chunkStream->readByte();
	exitColor[1] = chunkStream->readByte();
	exitColor[2] = chunkStream->readByte();

	uColor6[0] = chunkStream->readByte();
	uColor6[1] = chunkStream->readByte();
	uColor6[2] = chunkStream->readByte();

	uColor7[0] = chunkStream->readByte();
	uColor7[1] = chunkStream->readByte();
	uColor7[2] = chunkStream->readByte();

	uColor8[0] = chunkStream->readByte();
	uColor8[1] = chunkStream->readByte();
	uColor8[2] = chunkStream->readByte();

	transparentWallColor[0] = chunkStream->readByte();
	transparentWallColor[1] = chunkStream->readByte();
	transparentWallColor[2] = chunkStream->readByte();

	uColor10[0] = chunkStream->readByte();
	uColor10[1] = chunkStream->readByte();
	uColor10[2] = chunkStream->readByte();

	Common::Path tmp;
	while (chunkStream->pos() < chunkStream->size()) {
		readFilename(*chunkStream, tmp);
		Common::String baseName(tmp.baseName());
		if (baseName.hasPrefixIgnoreCase("Wall")) {
			wallNames.push_back(tmp);
		} else if (baseName.hasPrefixIgnoreCase("SpW")) {
			specialWallNames.push_back(tmp);
		} else if (baseName.hasPrefixIgnoreCase("Ceil")) {
			ceilingNames.push_back(tmp);
		} else if (baseName.hasPrefixIgnoreCase("Floor")) {
			floorNames.push_back(tmp);
		}
	}
}

ImageChunk::ImageChunk(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	readFilename(*chunkStream, imageName);
	width = chunkStream->readUint16LE();
	height = chunkStream->readUint16LE();
}

LogoScreen::LogoScreen(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	readFilename(*chunkStream, imageName);
	readFilename(*chunkStream, movieName);
	// Nancy17 dropped two of the four values in front of the position
	chunkStream->skip(g_nancy->getGameType() >= kGameTypeNancy17 ? 4 : 8);
	position.x = chunkStream->readSint16LE();
	position.y = chunkStream->readSint16LE();

	// Followed by a sound, which is always "NO SOUND"
}

CVTX::CVTX(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	uint16 numEntries = chunkStream->readUint16LE();

	char *buf = nullptr;
	uint bufSize = 0;
	Common::String keyName;

	for (uint i = 0; i < numEntries; ++i) {
		readFilename(*chunkStream, keyName);
		uint16 stringSize = chunkStream->readUint16LE();

		// Leave room for the terminating zero
		if (stringSize >= bufSize) {
			delete[] buf;
			bufSize = (stringSize + 1) * 2;
			buf = new char[bufSize];
		}

		chunkStream->read(buf, stringSize);
		buf[stringSize] = '\0';

		// Text is stored as null-separated bits that must be concatenated
		Common::String assembled;
		assembleTextLine(buf, assembled, stringSize);
		texts.setVal(keyName, assembled);
	}

	delete[] buf;
}

TABL::TABL(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	uint numEntries = chunkStream->readUint16LE();

	readFilename(*chunkStream, soundBaseName);

	startIDs.resize(numEntries);
	for (uint i = 0; i < numEntries; ++i) {
		startIDs[i] = chunkStream->readUint16LE();
	}
	chunkStream->skip((20 - numEntries) * 2);

	correctIDs.resize(numEntries);
	for (uint i = 0; i < numEntries; ++i) {
		correctIDs[i] = chunkStream->readUint16LE();
	}
	chunkStream->skip((20 - numEntries) * 2);

	readRectArray(*chunkStream, srcRects, numEntries, 20);

	char buf[1000];
	strings.resize(numEntries);
	for (uint i = 0; i < numEntries; ++i) {
		chunkStream->read(buf, 1000);
		assembleTextLine(buf, strings[i], 1000);
	}
	chunkStream->skip((20 - numEntries) * 1000);
}

MARK::MARK(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	readRectArray(*chunkStream, _markSrcs, 5);
}

SCTB::SCTB(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	readUIPopupHeader(*chunkStream, header);
	readRect(*chunkStream, restoreSrcRect);
}

SHUI::SHUI(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	readRectArray(*chunkStream, _closeRects, 4);
	readRectArray(*chunkStream, _sliderRects, 4);
}

TASK::TASK(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	readFilename(*chunkStream, imageName);

	readRect(*chunkStream, srcRect);
	readRect(*chunkStream, dstRect);
	readRect(*chunkStream, unkRect1);
	readRect(*chunkStream, ccTextboxScreenRect);

	// The button count varies by game (Nancy12 adds a 6th slot for the coin
	// purse), so derive it from the chunk size. A slot marked "NO_UI_ITEM" (e.g.
	// the cell phone Nancy12 removed) is read but skipped by the taskbar.
	const uint numButtons = MIN<uint>(kNumButtons,
		(uint)(chunkStream->size() - chunkStream->pos()) / kButtonRecordSize);

	char nameBuf[34];
	for (uint i = 0; i < numButtons; ++i) {
		readUIButton(*chunkStream, buttons[i].button);
		readRect(*chunkStream, buttons[i].notificationSrcRect);
		for (uint s = 0; s < kNumAltSounds; ++s) {
			chunkStream->read(nameBuf, 33);
			nameBuf[33] = '\0';
			buttons[i].clickSoundName[s] = nameBuf;
		}
	}
}

UIBW::UIBW(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	readFilename(*chunkStream, imageName);

	// Read URL records one at a time, stopping when the remaining bytes
	// are no longer enough for a full record or when the record has an
	// empty (zero-byte) name — the game pads the array with empty slots.
	while (chunkStream->size() - chunkStream->pos() >= (int64)kUrlRecordSize) {
		UrlPage page;
		readFilename(*chunkStream, page.imageName);
		if (page.imageName.empty()) {
			// Skip the remainder of the (empty) record: 215 - 33 bytes.
			chunkStream->skip(kUrlRecordSize - 33);
			continue;
		}

		uint16 hotspotCount = chunkStream->readUint16LE();
		for (uint i = 0; i < kMaxHotspotsPerPage; ++i) {
			Hotspot h;
			h.id = chunkStream->readUint16LE();
			readRect(*chunkStream, h.rect);
			if (i < hotspotCount) {
				page.hotspots.push_back(h);
			}
		}

		pages.push_back(page);
	}
}

// Shared by the UICL chunk and ChangeCellPhoneInfo (AR 130).
void readContact(Common::SeekableReadStream &stream, UICL::Contact &c) {
	c.visibility = stream.readUint16LE();
	stream.read(c.dialPattern, sizeof(c.dialPattern));

	char nameBuf[21];
	stream.read(nameBuf, 20);
	nameBuf[20] = 0;
	c.name = nameBuf;

	c.sceneID = stream.readUint16LE();
	c.frameID = stream.readUint16LE();
	c.flag.label = stream.readSint16LE();
	c.flag.flag = (byte)stream.readUint16LE();
}

UICL::UICL(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	readUIPopupHeader(*chunkStream, header);

	readFilename(*chunkStream, overlayImageName);

	// Shared UIButton template (206 bytes); its sub-fields are read
	// separately per button below. The last 49 bytes of the block are
	// the call-sound template (channel / volume / loops for the ring,
	// pickup and invalid-number cues).
	chunkStream->skip(157);
	callSoundTemplate.readNormal(*chunkStream);

	for (uint i = 0; i < kNumDialPadSlots; ++i) {
		readRect(*chunkStream, dialPadSlots[i].srcRect);
		readRect(*chunkStream, dialPadSlots[i].destRect);
		char nameBuf[34];
		chunkStream->read(nameBuf, 33);
		nameBuf[33] = '\0';
		dialPadSlots[i].soundName = nameBuf;
	}

	char labelBuf[21];
	const bool isNancy13 = g_nancy->getGameType() >= kGameTypeNancy13;

	// Version-specific preamble: Nancy 13 replaced the dial-highlight /
	// screen-out / welcome block with a camera sub-UI, and moved the
	// dial/web/dir labels ahead of the status labels.
	if (isNancy13) {
		readRect(*chunkStream, cameraViewSrcRect);
		cameraTextX = chunkStream->readSint32LE();
		cameraTextY = chunkStream->readSint32LE();
		readFilename(*chunkStream, cameraViewImageName);
		readFilename(*chunkStream, cameraClickSound);
		readRect(*chunkStream, pictureDisplayRect);

		// TODO: Camera picture-slot / thumbnail data (int16 rects, ~9 records) —
		// skipped for now. Map these if the picture-view thumbnail grid is ever
		// implemented (the original stores per-slot source rects here).
		chunkStream->skip(114);

		readRect(*chunkStream, noPictureScreenRect);

		// The dialed-number baseline is the camera text position (Nancy 13
		// dropped the separate statusText field). welcomeScreen is read from the
		// screen-graphic block further down.
		statusTextX = cameraTextX;
		statusTextY = cameraTextY;

		// Eight ribbon-label SrcDestRectPairs across three on-screen columns
		// (dest x = 437 / 492 / 551). Atlas order is CAM, DIAL, MENU, DIR, DEL,
		// SEND, YES, NO; each screen shows one label per column.
		readRect(*chunkStream, dialLabel.srcRect);		// CAM (col 437)
		readRect(*chunkStream, dialLabel.destRect);
		readRect(*chunkStream, dialingLabel.srcRect);	// DIAL (col 437)
		readRect(*chunkStream, dialingLabel.destRect);
		readRect(*chunkStream, webLabel.srcRect);		// MENU (col 492)
		readRect(*chunkStream, webLabel.destRect);
		readRect(*chunkStream, dirLabel.srcRect);		// DIR (col 551)
		readRect(*chunkStream, dirLabel.destRect);
		readRect(*chunkStream, delLabel.srcRect);		// DEL (col 492)
		readRect(*chunkStream, delLabel.destRect);
		readRect(*chunkStream, sendLabel.srcRect);		// SEND (col 551)
		readRect(*chunkStream, sendLabel.destRect);
		readRect(*chunkStream, yesLabel.srcRect);		// YES (col 492)
		readRect(*chunkStream, yesLabel.destRect);
		readRect(*chunkStream, noLabel.srcRect);		// NO (col 551)
		readRect(*chunkStream, noLabel.destRect);
	} else {
		readRect(*chunkStream, dialHilite.srcRect);
		readRect(*chunkStream, dialHilite.destRect);
		readRect(*chunkStream, screenOutSrcRect);
		statusTextX = chunkStream->readSint32LE();
		statusTextY = chunkStream->readSint32LE();
		readRect(*chunkStream, welcomeScreen.srcRect);
		readRect(*chunkStream, welcomeScreen.destRect);
	}

	for (uint i = 0; i < kNumStatusLabels; ++i) {
		chunkStream->read(labelBuf, 20);
		labelBuf[20] = '\0';
		statusLabels[i] = labelBuf;
	}

	if (!isNancy13) {
		// Nancy 13 reads the dial/web/dir labels in the camera block above.
		readRect(*chunkStream, dialLabel.srcRect);
		readRect(*chunkStream, dialLabel.destRect);
		readRect(*chunkStream, webLabel.srcRect);
		readRect(*chunkStream, webLabel.destRect);
		readRect(*chunkStream, dirLabel.srcRect);
		readRect(*chunkStream, dirLabel.destRect);
	}

	// Help "?" button (3 rects) + its CVTX text key. Nancy 13 orders the key
	// before the button and adds a second key.
	if (isNancy13) {
		readFilename(*chunkStream, helpTextKey);
		readRect(*chunkStream, helpButton.srcRectIdle);
		readRect(*chunkStream, helpButton.srcRectPressed);
		readRect(*chunkStream, helpButton.destRect);
		readFilename(*chunkStream, helpTextKey2);
	} else {
		readRect(*chunkStream, helpButton.srcRectIdle);
		readRect(*chunkStream, helpButton.srcRectPressed);
		readRect(*chunkStream, helpButton.destRect);
		readFilename(*chunkStream, helpTextKey);
	}

	readRect(*chunkStream, signalSpriteSrc);
	readRect(*chunkStream, signalSpriteSrcAlt);
	readRect(*chunkStream, signalSpriteDest);
	readRect(*chunkStream, batterySpriteSrc);
	readRect(*chunkStream, batterySpriteSrcAlt);
	readRect(*chunkStream, batterySpriteDest);

	if (isNancy13) {
		// Welcome / idle screen graphic: a normal source variant, a no-signal
		// source variant, then the on-screen dest (all 171x164). This is what
		// drawWelcomeScreen blits, and it carries the top-row button
		// backgrounds; its dest rect also bounds the small-LCD directory list.
		// Nancy 13 dropped the separate typeMessage / connectedLabel /
		// connectingSprite fields.
		readRect(*chunkStream, welcomeScreen.srcRect);
		chunkStream->skip(16);	// no-signal source variant
		readRect(*chunkStream, welcomeScreen.destRect);
		chunkStream->skip(8);	// trailing pad
	} else {
		readRect(*chunkStream, typeMessage.srcRect);
		readRect(*chunkStream, typeMessage.destRect);
		readRect(*chunkStream, connectedLabel.srcRect);
		readRect(*chunkStream, connectedLabel.destRect);
		readRect(*chunkStream, connectingSpriteSrc);
		readRect(*chunkStream, connectingSpriteSrcAlt);
		readRect(*chunkStream, connectingSpriteDest);

		if (g_nancy->getGameType() >= kGameTypeNancy11) {
			// TODO: Looks to be a new coordinate - values (548, 50)
			chunkStream->skip(8);
		}

		readRect(*chunkStream, onlineHeading.srcRect);
		readRect(*chunkStream, onlineHeading.destRect);
	}

	readRect(*chunkStream, fullEmptyScreenSrc);
	readRect(*chunkStream, emailListContainer);
	readRect(*chunkStream, dirArrowSrc);
	readRect(*chunkStream, dirCursorSrc);

	if (isNancy13) {
		// Nancy 13 has 11 online sub-buttons (Ghidra widgets 0x10..0x1a). The
		// first (0x10, at what older games use for the directory heading) is the
		// Back button, so the whole array is read contiguously here.
		for (uint i = 0; i < kNumSubButtonsNancy13; ++i) {
			readRect(*chunkStream, subButtons[i].srcRectIdle);
			readRect(*chunkStream, subButtons[i].srcRectPressed);
			readRect(*chunkStream, subButtons[i].destRect);
		}
	} else {
		readRect(*chunkStream, dirHeading.srcRect);
		readRect(*chunkStream, dirHeading.destRect);

		for (uint i = 0; i < kNumSubButtons; ++i) {
			readRect(*chunkStream, subButtons[i].srcRectIdle);
			readRect(*chunkStream, subButtons[i].srcRectPressed);
			readRect(*chunkStream, subButtons[i].destRect);
		}
	}

	readRect(*chunkStream, searchHeading.srcRect);
	readRect(*chunkStream, searchHeading.destRect);
	readRect(*chunkStream, emailIconUnread);
	readRect(*chunkStream, emailIconSelected);
	readRect(*chunkStream, emailHeading.srcRect);
	readRect(*chunkStream, emailHeading.destRect);

	if (!isNancy13) {
		// Nancy 13 has no separate help heading in this block.
		readRect(*chunkStream, helpHeading.srcRect);
		readRect(*chunkStream, helpHeading.destRect);
	}

	readRect(*chunkStream, browserHeading.srcRect);
	readRect(*chunkStream, browserHeading.destRect);

	// Initial email entry (key + value + flag + event flag), then initial
	// web-search entry (key + extra + flag + event flag). Both are optional;
	// an empty key marks an absent entry. CellPhonePopup seeds these on init.
	readFilename(*chunkStream, initialEmail.key);
	readFilename(*chunkStream, initialEmail.value);
	initialEmail.flag = chunkStream->readSint16LE();
	initialEmail.eventFlag = chunkStream->readSint16LE();
	readFilename(*chunkStream, initialSearch.key);
	initialSearch.extra = chunkStream->readSint16LE();
	initialSearch.flag = chunkStream->readSint16LE();
	initialSearch.eventFlag = chunkStream->readSint16LE();

	if (isNancy13) {
		// Three RGB colors for the phone screen, added in Nancy 13.
		chunkStream->read(screenColors, sizeof(screenColors));
	}

	fontId1 = chunkStream->readUint16LE();
	fontId2 = chunkStream->readUint16LE();

	readFilename(*chunkStream, outgoingRingSound);
	readFilename(*chunkStream, pickupSound);
	readFilename(*chunkStream, invalidNumberSound);

	contactCount = chunkStream->readUint16LE();

	const int64 maxEntries = (chunkStream->size() - chunkStream->pos()) / 41;
	const uint16 entries = MIN<uint16>(contactCount, (uint16)maxEntries);
	contacts.resize(entries);
	for (uint i = 0; i < entries; ++i) {
		readContact(*chunkStream, contacts[i]);
	}

	if (isNancy13) {
		// Trailing table of photographable subjects, added in Nancy 13.
		const uint16 subjectCount = chunkStream->readUint16LE();
		cameraSubjects.resize(subjectCount);
		for (uint i = 0; i < subjectCount; ++i) {
			CameraSubject &s = cameraSubjects[i];
			s.sceneID = chunkStream->readSint16LE();
			readRect(*chunkStream, s.coords);
			s.captureFlag = chunkStream->readSint16LE();
			s.sendFlag = chunkStream->readSint16LE();
			s.recipientIndex = chunkStream->readSint16LE();
		}
	}
}

UICM::UICM(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	readFilename(*chunkStream, overlayImageName);

	readRect(*chunkStream, viewRect);
	maxPictures = chunkStream->readUint16LE();
	pictureCount = chunkStream->readByte();
	chunkStream->skip(2);

	shutterSound.readData(*chunkStream);

	const uint16 count = chunkStream->readUint16LE();
	subjects.resize(count);
	for (uint i = 0; i < count; ++i) {
		CameraSubject &s = subjects[i];
		s.hotspot.readData(*chunkStream);
		s.subjectID = chunkStream->readSint16LE();
		s.flag.label = chunkStream->readSint16LE();
		s.flag.flag = chunkStream->readByte();
		chunkStream->skip(1);
	}
}

UICO::UICO(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	readUIPopupHeader(*chunkStream, header);
	readRect(*chunkStream, textRect);
}

UIIV::UIIV(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	readUIPopupHeader(*chunkStream, header);

	readRectArray(*chunkStream, slotSrcRects, 16);
	readRectArray(*chunkStream, slotDestRects, 16);

	// Nancy13 inserted a Rect here (the clickable region of the item slots)
	// before the original 2-byte field.
	if (g_nancy->getGameType() >= kGameTypeNancy13)
		readRect(*chunkStream, slotsHotspot);

	// Two byte flags: where items added while the popup is open land in the
	// inventory order (see appendItemsWhileOpen), and whether picking up an item
	// closes the popup.
	appendItemsWhileOpen = chunkStream->readByte();
	closeOnPickup = chunkStream->readByte();

	for (uint i = 0; i < kNumFilters; ++i) {
		readUIButtonSlot(*chunkStream, filters[i]);
	}

	readRectArray(*chunkStream, tabCaptionSrcRects, kNumFilters);

	readRect(*chunkStream, tabCaptionDestRect);
}

UINB::UINB(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	readUIPopupHeader(*chunkStream, header);

	for (uint i = 0; i < kNumTabs; ++i) {
		readUIButtonSlot(*chunkStream, tabs[i]);
	}

	readRect(*chunkStream, textRect);

	if (g_nancy->getGameType() >= kGameTypeNancy13) {
		// Two RGB text colors, added in Nancy 13
		for (uint i = 0; i < 3; ++i) {
			primaryTextColor[i] = chunkStream->readByte();
		}
		for (uint i = 0; i < 3; ++i) {
			secondaryTextColor[i] = chunkStream->readByte();
		}
	}

	primaryFontID = chunkStream->readUint16LE();
	secondaryFontAttr = chunkStream->readUint16LE();
	useFilenameTextFlag = chunkStream->readUint16LE();
	readFilename(*chunkStream, conditionalTextFilename);

	// 3 sound names played at random when an item is marked complete
	// (glyph attr -> 8)
	for (uint i = 0; i < kNumPageSoundsPerSet; ++i) {
		readFilename(*chunkStream, actionableClickSounds[i]);
	}

	// 3 sound names for no-action clicks
	for (uint i = 0; i < kNumPageSoundsPerSet; ++i) {
		readFilename(*chunkStream, noActionClickSounds[i]);
	}

	readRectArray(*chunkStream, tabCaptionSrcRects, kNumTabs);
	readRect(*chunkStream, tabCaptionDestRect);
}

EVNT::EVNT(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	numRecords = (uint16)(chunkStream->size() / (int64)kEventRecordSize);

	Common::Array<Common::String> names(numRecords);
	Common::Array<uint16> ids(numRecords);
	uint numFlags = 0;
	uint numItems = 0;

	for (uint16 i = 0; i < numRecords; ++i) {
		readFilename(*chunkStream, names[i]);
		ids[i] = chunkStream->readUint16LE();

		if (ids[i] >= kFirstEventFlag) {
			numFlags = MAX<uint>(numFlags, ids[i] - kFirstEventFlag + 1);
		} else {
			numItems = MAX<uint>(numItems, ids[i] + 1);
		}
	}

	eventFlagNames.resize(numFlags);
	itemNames.resize(numItems);

	for (uint16 i = 0; i < numRecords; ++i) {
		if (ids[i] >= kFirstEventFlag) {
			eventFlagNames[ids[i] - kFirstEventFlag] = names[i];
		} else {
			itemNames[ids[i]] = names[i];
		}
	}
}

UIRC::UIRC(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	// Nancy 14 added the maximum value field, growing each record by 2 bytes
	const bool hasMaxValue = g_nancy->getGameType() >= kGameTypeNancy14;
	const uint recordSize = hasMaxValue ? 259 : 257;

	while (chunkStream->size() - chunkStream->pos() >= (int64)recordSize) {
		ItemRecord rec;
		rec.startingValue = chunkStream->readUint16LE();
		if (hasMaxValue) {
			rec.maxValue = chunkStream->readUint16LE();
		}
		readFilename(*chunkStream, rec.overlayName);
		readRect(*chunkStream, rec.rect);
		rec.fontID = chunkStream->readSint16LE();
		rec.numDecimals = chunkStream->readSint16LE();
		rec.soundChannel = chunkStream->readSint16LE();
		rec.soundVolume = chunkStream->readSint16LE();
		for (uint i = 0; i < kNumSounds; ++i) {
			readFilename(*chunkStream, rec.soundNames[i]);
		}
		items.push_back(rec);
	}
}

Common::String formatUIResourceValue(const UIRC::ItemRecord &item, int32 value) {
	// Nancy 12 counts cents and shows a dollar amount, Nancy 14 counts whole
	// euros, and Nancy 15 is back to dollars. 0x80 is the euro sign in the
	// games' extended ASCII character set.
	const char currencySymbol = g_nancy->getGameType() == kGameTypeNancy14 ? '\x80' : '$';

	// The value is simply printed, then split so that its last numDecimals
	// digits become the fraction; an amount below one unit is zero-padded to
	// that many digits and printed without a leading zero (".05", not "0.05").
	const uint numDecimals = MAX<int16>(item.numDecimals, 0);
	Common::String digits = Common::String::format("%d", value);
	while (digits.size() < numDecimals) {
		digits = "0" + digits;
	}

	const uint split = digits.size() - numDecimals;
	Common::String ret(currencySymbol);
	ret += Common::String(digits.c_str(), split);

	if (numDecimals > 0) {
		ret += "." + Common::String(digits.c_str() + split);
	}

	return ret;
}

bool hasMoneyResource() {
	const GameType gameType = g_nancy->getGameType();
	return gameType == kGameTypeNancy12 || gameType == kGameTypeNancy14 || gameType == kGameTypeNancy15;
}

MMIX::MMIX(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	const uint16 count = chunkStream->readUint16LE();
	records.resize(count);

	for (uint16 i = 0; i < count; ++i) {
		Record &rec = records[i];
		readFilename(*chunkStream, rec.name);
		const uint16 numTracks = chunkStream->readUint16LE();
		rec.musicNames.resize(numTracks);
		for (uint16 j = 0; j < numTracks; ++j) {
			readFilename(*chunkStream, rec.musicNames[j]);
		}
	}
}

ENVS::ENVS(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	const uint16 count = chunkStream->readUint16LE();
	environments.resize(count);

	for (uint16 i = 0; i < count; ++i) {
		Environment &env = environments[i];
		readFilename(*chunkStream, env.code);
		readFilename(*chunkStream, env.name);
		readFilename(*chunkStream, env.ambientScriptName);
		readFilename(*chunkStream, env.leaveScriptName);

		const uint16 numTracks = chunkStream->readUint16LE();
		readFilenameArray(*chunkStream, env.musicNames, numTracks);
	}
}

INVD::INVD(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	const uint16 count = chunkStream->readUint16LE();
	items.resize(count);

	for (uint16 i = 0; i < count; ++i) {
		Item &item = items[i];
		item.id = chunkStream->readSint16LE();
		readFilename(*chunkStream, item.name);
		item.kind = chunkStream->readSint32LE();
		readFilename(*chunkStream, item.sceneName);
		item.valueIndex = chunkStream->readSint16LE();
		readExclusiveRect(*chunkStream, item.sourceRect);
	}
}

LVLN::LVLN(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	// The count is the total number of strings, which always comes in
	// (code, name) pairs - hence it must be even.
	const uint16 count = chunkStream->readUint16LE();
	const uint16 numPairs = count / 2;
	levelCodes.resize(numPairs);
	levelNames.resize(numPairs);

	for (uint16 i = 0; i < numPairs; ++i) {
		readFilename(*chunkStream, levelCodes[i]);
		readFilename(*chunkStream, levelNames[i]);
	}
}

PCUI::PCUI(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	// Nancy17 replaced the leading byte and the per-entry slot bytes with
	// character names ("Tutor", "Nancy", "Bess"), listed in slot order
	const bool hasNames = g_nancy->getGameType() >= kGameTypeNancy17;

	if (hasNames) {
		readFilename(*chunkStream, startCharacterName);
	} else {
		flag = chunkStream->readByte();
	}

	if (g_nancy->getGameType() >= kGameTypeNancy16) {
		readFilename(*chunkStream, uiName);
	}

	const uint16 count = chunkStream->readUint16LE();
	characters.resize(count);

	for (uint16 i = 0; i < count; ++i) {
		// Each entry begins with the slot index it populates.
		const byte slot = hasNames ? i : chunkStream->readByte();
		Character &chr = (slot < characters.size()) ? characters[slot] : characters[i];

		if (hasNames) {
			readFilename(*chunkStream, chr.name);
		}

		readFilename(*chunkStream, chr.imageName);
		readFilename(*chunkStream, chr.defaultImageName);
		chr.id = chunkStream->readUint16LE();
	}
}

LDSN::LDSN(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	readFilename(*chunkStream, backgroundImageName);
	readFilename(*chunkStream, overlayImageName);

	readRectArray(*chunkStream, buttonDownSrcs, kNumButtons);
	readRectArray(*chunkStream, buttonHighlightSrcs, kNumButtons);
	readRectArray(*chunkStream, buttonDests, kNumButtons);
	readRectArray(*chunkStream, designRowDests, kNumDesignRows);

	fontID = chunkStream->readSint16LE();
	highlightFontID = chunkStream->readSint16LE();
}

PUIH::PUIH(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	// Nancy17 dropped the leading byte
	if (g_nancy->getGameType() <= kGameTypeNancy16) {
		flag = chunkStream->readByte();
	}

	readFilename(*chunkStream, themeName);
	readFilename(*chunkStream, swatchImageName);

	if (g_nancy->getGameType() == kGameTypeNancy16) {
		readFilename(*chunkStream, journalPrepName);
		readFilename(*chunkStream, tasklistPrepName);

		// The Russian version adds the UI texts, which the English one has inline
		if (chunkStream->pos() < chunkStream->size()) {
			readFilename(*chunkStream, textsName);
		}
	} else if (g_nancy->getGameType() >= kGameTypeNancy17) {
		readFilename(*chunkStream, becomeScriptName);
		readFilename(*chunkStream, leaveScriptName);
		readFilename(*chunkStream, textsName);
	}
}

TSKL::TSKL(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	// The chunk holds a fixed pair of banks, with no count in front of them
	for (uint i = 0; i < 2; ++i) {
		SoundBank &bank = soundBanks[i];
		const uint16 numSounds = chunkStream->readUint16LE();
		bank.soundNames.resize(numSounds);
		for (uint16 j = 0; j < numSounds; ++j) {
			readFilename(*chunkStream, bank.soundNames[j]);
		}

		bank.channelID = chunkStream->readUint16LE();
		bank.numLoops = chunkStream->readUint32LE();
		bank.volume = chunkStream->readUint16LE();
	}
}

PUIV::PUIV(Common::SeekableReadStream *chunkStream) : EngineData(chunkStream) {
	readFilename(*chunkStream, name);
	channelID = chunkStream->readUint16LE();
	unknown   = chunkStream->readUint32LE();
	volume    = chunkStream->readUint16LE();

	const uint16 count = chunkStream->readUint16LE();
	soundGroups.resize(count);
	for (uint16 i = 0; i < count; ++i) {
		SoundGroup &group = soundGroups[i];
		group.tag = chunkStream->readByte();
		const uint16 numVariants = chunkStream->readUint16LE();
		group.variants.resize(numVariants);
		for (uint16 j = 0; j < numVariants; ++j) {
			readFilename(*chunkStream, group.variants[j]);
		}
	}
}

} // End of namespace Nancy
