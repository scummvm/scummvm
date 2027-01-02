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

#include "twine/resources/resources.h"
#include "common/endian.h"
#include "common/file.h"
#include "common/tokenizer.h"
#include "common/util.h"
#include "graphics/palette.h"
#include "twine/audio/sound.h"
#include "twine/parser/anim3ds.h"
#include "twine/renderer/renderer.h"
#include "twine/renderer/screens.h"
#include "twine/resources/hqr.h"
#include "twine/scene/animations.h"
#include "twine/scene/scene.h"
#include "twine/shared.h"
#include "twine/text.h"
#include "twine/twine.h"

namespace TwinE {

Resources::~Resources() {
	for (size_t i = 0; i < ARRAYSIZE(_spriteTable); ++i) {
		free(_spriteTable[i]);
	}
	for (size_t i = 0; i < ARRAYSIZE(_samplesTable); ++i) {
		free(_samplesTable[i]);
	}
	free(_fontPtr);
	free(_sjisFontPtr);
	free(_bodyTextureAtlas);
	free(_flowPtr);
	free(_pofPtr);
	free(_impactPtr);
}

void Resources::animateBodyTexture() {
	_bodyTextureAnimation.update(_bodyTextureAtlas, _engine->_system->getMillis());
}

void Resources::initPalettes() {
	if (_engine->isLBA2Demo1996()) {
		_engine->_screens->choicePalette();
		_engine->setPalette(_engine->_screens->_ptrPal);
		return;
	}
	int32 palIndex = RESSHQR_MAINPAL;
	if (_engine->isLBA2() && HQR::entrySize(Resources::HQR_RESS_FILE, RESSHQR_MAINPAL) != NUMOFCOLORS * 3) {
		palIndex = 2;
	}
	if (!HQR::getPaletteEntry(_engine->_screens->_ptrPal, Resources::HQR_RESS_FILE, palIndex)) {
		error("Failed to load main palette");
	}
	_engine->setPalette(_engine->_screens->_ptrPal);
}

void Resources::preloadAnim3DS() {
	if (!Common::File::exists(Resources::HQR_ANIM3DS_FILE)) {
		return;
	}
	const int index = HQR::numEntries(Resources::HQR_ANIM3DS_FILE) - 1;
	if (index >= 0) {
		_anim3DSData.loadFromHQR(Resources::HQR_ANIM3DS_FILE, index, _engine->isLBA1());
	}
}

void Resources::loadEntityData(EntityData &entityData, int32 &index) {
	entityData.setEarlyLBA2(_engine->isLBA2Demo1996());
	if (_engine->isLBA1() || Common::File::exists(Resources::HQR_FILE3D_FILE)) {
		TwineResource modelRes(Resources::HQR_FILE3D_FILE, index);
		if (!entityData.loadFromHQR(modelRes, _engine->isLBA1())) {
			error("Failed to load actor 3d data for index: %i", index);
		}
	} else {
		// TODO: don't allocate each time
		TwineResource modelRes(Resources::HQR_RESS_FILE, 44);
		uint8 *file3dBuf = nullptr;
		const int32 file3dSize = HQR::getAllocEntry(&file3dBuf, modelRes);
		const uint32 offset = READ_LE_UINT32(file3dBuf + index * 4);
		if (!entityData.loadFromBuffer(file3dBuf + offset, file3dSize - offset, _engine->isLBA1())) {
			free(file3dBuf);
			error("Failed to load actor 3d data for index: %i", index);
		}
		free(file3dBuf);
	}
}

const T_ANIM_3DS *Resources::getAnim(int index) const {
	if (index < 0 || index >= (int)_anim3DSData.getAnims().size()) {
		return nullptr;
	}
	return &_anim3DSData.getAnims()[index];
}

void Resources::preloadSprites() {
	const int32 numEntries = HQR::numEntries(Resources::HQR_SPRITES_FILE);
	const int32 numRawEntries = _engine->isLBA2() ? MIN<int32>(100, HQR::numEntries(Resources::HQR_SPRIRAW_FILE)) : 0;
	const int32 maxSprites = _engine->isLBA1() ? 200 : NUM_SPRITES;
	if (numEntries > maxSprites) {
		error("Max allowed sprites exceeded: %i/%i", numEntries, maxSprites);
	}
	debugC(1, TwinE::kDebugResources, "preload %i sprites", numEntries);
	for (int32 i = 0; i < MAX(numEntries, numRawEntries); i++) {
		if (isRawSprite(i)) {
			if (i < numRawEntries && HQR::entrySize(Resources::HQR_SPRIRAW_FILE, i) > 0) {
				_spriteSizeTable[i] = HQR::getAllocEntry(&_spriteTable[i], Resources::HQR_SPRIRAW_FILE, i);
				if (!_spriteData[i].loadRawFromBuffer(_spriteTable[i], _spriteSizeTable[i])) {
					warning("Failed to load raw sprite %i", i);
				}
			}
			continue;
		}
		_spriteSizeTable[i] = HQR::getAllocEntry(&_spriteTable[i], Resources::HQR_SPRITES_FILE, i);
		if (!_spriteData[i].loadFromBuffer(_spriteTable[i], _spriteSizeTable[i], _engine->isLBA1())) {
			warning("Failed to load sprite %i", i);
		}
	}
	// AffFleche / DrawAngles use HQRPtrSprite (SPRITES.HQR) indices 4–7, not SPRIRAW
	if (_engine->isLBA2()) {
		for (int32 i = 0; i < 4; ++i) {
			uint8 *buf = nullptr;
			const int32 size = HQR::getAllocEntry(&buf, Resources::HQR_SPRITES_FILE, SPRITEHQR_LBA2_FLECHE_SG + i);
			if (size <= 0 || !buf || !_lba2Fleche[i].loadFromBuffer(buf, size, false)) {
				warning("Failed to load LBA2 fleche sprite %i", SPRITEHQR_LBA2_FLECHE_SG + i);
			}
			free(buf);
		}
	}
}

bool Resources::isRawSprite(int32 index) const {
	return _engine->isLBA2() && index >= 0 && index < 100;
}

const SpriteBoundingBoxData &Resources::getSpriteBounds(int32 index) const {
	return isRawSprite(index) ? _rawSpriteBoundingBox : _spriteBoundingBox;
}

void Resources::preloadAnimations() {
	const int32 numEntries = HQR::numEntries(Resources::HQR_ANIM_FILE);
	const int32 maxAnims = _engine->isLBA1() ? 600 : NUM_ANIMS;
	if (numEntries > maxAnims) {
		error("Max allowed animations exceeded: %i/%i", numEntries, maxAnims);
	}
	debugC(1, TwinE::kDebugResources, "preload %i animations", numEntries);
	for (int32 i = 0; i < numEntries; i++) {
		_animData[i].loadFromHQR(Resources::HQR_ANIM_FILE, i, _engine->isLBA1());
	}
}

static bool isLba1BlankSampleEntry(int32 index) {
	// these indices contain blank hqr entries
	const int32 blankIndices[] = {80, 81, 82, 83, 115, 118, 120, 124, 125, 139, 140, 154, 155};
	for (int j = 0; j < ARRAYSIZE(blankIndices); ++j) {
		if (index == blankIndices[j]) {
			return true;
		}
	}
	return false;
}

void Resources::preloadSamples() {
	const int32 numEntries = HQR::numEntries(Resources::HQR_SAMPLES_FILE);
	const int32 maxSamples = _engine->isLBA1() ? 243 : NUM_SAMPLES;
	if (numEntries > maxSamples) {
		error("Max allowed samples exceeded: %i/%i", numEntries, maxSamples);
	}
	debugC(1, TwinE::kDebugResources, "preload %i samples", numEntries);
	for (int32 i = 0; i < numEntries; i++) {
		if (_engine->isLBA1() && isLba1BlankSampleEntry(i)) {
			_samplesSizeTable[i] = 0;
			_samplesTable[i] = nullptr;
			continue;
		}
		if (_engine->isLBA2() && HQR::entrySize(Resources::HQR_SAMPLES_FILE, i) == 0) {
			continue;
		}
		_samplesSizeTable[i] = HQR::getAllocEntry(&_samplesTable[i], Resources::HQR_SAMPLES_FILE, i);
		if (_samplesSizeTable[i] == 0) {
			warning("Failed to load sample %i", i);
			continue;
		}
		// Fix incorrect sample files first byte (VOC only; LBA2 uses RIFF/WAV)
		const bool isWav = _samplesSizeTable[i] >= 4 && READ_BE_UINT32(_samplesTable[i]) == MKTAG('R', 'I', 'F', 'F');
		if (!isWav && *_samplesTable[i] != 'C') {
			debugC(1, TwinE::kDebugResources, "Sample %i has incorrect magic id (size: %u)", i, _samplesSizeTable[i]);
			*_samplesTable[i] = 'C';
		}
	}
}

void Resources::preloadInventoryItems() {
	if (!_engine->isLBA1()) {
		const int32 numEntries = HQR::numEntries(Resources::HQR_OBJFIX_FILE);
		if (numEntries <= 0) {
			warning("Failed to find entries in %s", Resources::HQR_OBJFIX_FILE);
			return;
		}
		_objFixTable.resize(numEntries);
		int32 loaded = 0;
		for (int32 i = 0; i < numEntries; ++i) {
			if (HQR::entrySize(Resources::HQR_OBJFIX_FILE, i) > 0 && _objFixTable[i].loadFromHQR(Resources::HQR_OBJFIX_FILE, i, false)) {
				++loaded;
			}
		}
		if (loaded == 0) {
			warning("No supported LBA2 body entries in %s", Resources::HQR_OBJFIX_FILE);
		}
		debugC(1, TwinE::kDebugResources, "preload %i LBA2 objfix models", loaded);
		return;
	}
	int32 numEntries = HQR::numEntries(Resources::HQR_INVOBJ_FILE);
	if (_engine->isPreview()) {
		if (numEntries != 32) {
			error("Unexpected inventory items for lba1 preview version: %i/32", numEntries);
		}
		// TODO: this is obviously a hack
		numEntries = NUM_INVENTORY_ITEMS;
	} else {
		if (numEntries > NUM_INVENTORY_ITEMS) {
			error("Max allowed inventory items exceeded: %i/%i", numEntries, NUM_INVENTORY_ITEMS);
		}
	}
	debugC(1, TwinE::kDebugResources, "preload %i inventory items", numEntries);
	for (int32 i = 0; i < numEntries; i++) {
		_inventoryTable[i].loadFromHQR(Resources::HQR_INVOBJ_FILE, i, _engine->isLBA1());
	}
}

void Resources::initResources() {
	initPalettes();

	_fontBufSize = HQR::getAllocEntry(&_fontPtr, Resources::HQR_RESS_FILE, RESSHQR_LBAFONT);
	if (_fontBufSize == 0) {
		error("Failed to load font");
	}

	const int kMinSjisSize = 11072 * 24 * 3;
	Common::File f24;
	if (f24.open("FNT24.DAT") && f24.size() >= kMinSjisSize) {
		// Rest is garbage
		_sjisFontPtr = (byte *)malloc(kMinSjisSize);
		assert(_sjisFontPtr);
		f24.read(_sjisFontPtr, kMinSjisSize);
	}

	_engine->_text->setFont(INTER_LEAVE, INTER_SPACE);
	_engine->_text->setFontColor(COLOR_14);
	_engine->_text->setTextCrossColor(136, 143, 2);

	if (_engine->isLBA1()) {
		if (!_spriteShadowPtr.loadFromHQR(TwineResource(Resources::HQR_RESS_FILE, RESSHQR_SPRITESHADOW), _engine->isLBA1())) {
			error("Failed to load shadow sprites");
		}

		if (!_spriteBoundingBox.loadFromHQR(TwineResource(Resources::HQR_RESS_FILE, RESSHQR_SPRITEBOXDATA), _engine->isLBA1())) {
			error("Failed to load sprite bounding box data");
		}

		if (!_holomapTwinsenModelPtr.loadFromHQR(TwineResource(Resources::HQR_RESS_FILE, RESSHQR_HOLOTWINMDL), _engine->isLBA1())) {
			error("Failed to load holomap twinsen model");
		}

		if (!_holomapPointModelPtr.loadFromHQR(TwineResource(Resources::HQR_RESS_FILE, RESSHQR_HOLOPOINTMDL), _engine->isLBA1())) {
			if (!_engine->isPreview()) {
				error("Failed to load holomap point model");
			}
		}

		if (!_holomapArrowPtr.loadFromHQR(TwineResource(Resources::HQR_RESS_FILE, RESSHQR_HOLOARROWMDL), _engine->isLBA1())) {
			error("Failed to load holomap arrow model");
		}

		if (!_holomapTwinsenArrowPtr.loadFromHQR(TwineResource(Resources::HQR_RESS_FILE, RESSHQR_HOLOTWINARROWMDL), _engine->isLBA1())) {
			error("Failed to load holomap twinsen arrow model");
		}

		if (!_trajectories.loadFromHQR(TwineResource(Resources::HQR_RESS_FILE, RESSHQR_HOLOPOINTANIM), _engine->isLBA1())) {
			if (!_engine->isPreview()) {
				error("Failed to parse trajectory data");
			}
		}
		debugC(1, TwinE::kDebugResources, "preload %i trajectories", (int)_trajectories.getTrajectories().size());
	} else if (_engine->isLBA2()) {
		preloadAnim3DS();

		if (!_spriteBoundingBox.loadFromHQR(TwineResource(Resources::HQR_RESS_FILE, RESSHQR_LBA2_SPRITEBOXDATA), false)) {
			warning("Failed to load LBA2 sprite bounding box data");
		}
		if (!_rawSpriteBoundingBox.loadFromHQR(TwineResource(Resources::HQR_RESS_FILE, RESSHQR_LBA2_RAWSPRITEBOXDATA), false)) {
			warning("Failed to load LBA2 raw sprite bounding box data");
		}
		_bodyTextureAtlasSize = HQR::getAllocEntry(&_bodyTextureAtlas, Resources::HQR_RESS_FILE, RESSHQR_LBA2_TEXTURES);
		if (_bodyTextureAtlasSize < 65536) {
			warning("Failed to load LBA2 body texture atlas (size %u)", _bodyTextureAtlasSize);
		} else {
			_bodyTextureAnimation.init(_bodyTextureAtlas, *_engine, _engine->_system->getMillis());
		}
		if (_engine->isLBA2Demo1996()) {
			// The early demo has one flow definition per HQR entry.
			const char *archive = "flow.hqr";
			const int entries = HQR::numEntries(archive);
			if (entries > 0 && entries <= 256) {
				_flowPtr = (byte *)calloc(entries, kLba2FlowRecordSize);
				if (_flowPtr) {
					_flowSize = entries * kLba2FlowRecordSize;
					for (int i = 0; i < entries; ++i) {
						byte *record = _flowPtr + i * kLba2FlowRecordSize;
						if (HQR::entrySize(archive, i) == kLba2FlowRecordSize &&
						    HQR::getEntry(record, archive, i) != kLba2FlowRecordSize) {
							memset(record, 0, kLba2FlowRecordSize);
						}
					}
				}
			}
		} else {
			_flowSize = HQR::getAllocEntry(&_flowPtr, Resources::HQR_RESS_FILE, RESSHQR_LBA2_FLOW);
			_pofSize = HQR::getAllocEntry(&_pofPtr, Resources::HQR_RESS_FILE, RESSHQR_LBA2_POF);
			if (_pofSize == 0) {
				warning("Failed to load LBA2 pof data");
			}
			_impactSize = HQR::getAllocEntry(&_impactPtr, Resources::HQR_RESS_FILE, RESSHQR_LBA2_IMPACT);
			if (_impactSize == 0) {
				warning("Failed to load LBA2 impact data");
			}
		}
		if (_flowSize == 0) {
			warning("Failed to load LBA2 flow data");
		}
	}

	preloadSprites();
	preloadAnimations();
	preloadSamples();
	preloadInventoryItems();

	loadMovieInfo();

	if (!_engine->isPreview()) {
		// TODO: where is the text in the preview version?
		const int32 totalTextEntries = HQR::numEntries(Resources::HQR_TEXT_FILE);
		int32 textEntryCount = _engine->isLBA1() ? 28 : 30;
		int32 langId = _engine->_cfgfile._languageId;
		if (_engine->isLBA2() && totalTextEntries > 0 && totalTextEntries < textEntryCount) {
			textEntryCount = totalTextEntries;
			langId = 0;
		}
		for (int32 i = 0; i < textEntryCount / 2; ++i) {
			const int32 entryIdx = i * 2 + (textEntryCount * langId);
			if (HQR::entrySize(Resources::HQR_TEXT_FILE, entryIdx) == 0 || HQR::entrySize(Resources::HQR_TEXT_FILE, entryIdx + 1) == 0) {
				continue;
			}
			if (!_textData.loadFromHQR(Resources::HQR_TEXT_FILE, (TextBankId)i, langId, _engine->isLBA1(), textEntryCount)) {
				error("HQR ERROR: Parsing textbank %i failed for language %i (%i entries)", i, langId, textEntryCount);
			}
		}
		debugC(1, TwinE::kDebugResources, "Loaded %i text banks", textEntryCount / 2);
	}
}

const TextEntry *Resources::getText(TextBankId textBankId, TextId index) const {
	return _textData.getText(textBankId, index);
}

const BodyData *Resources::getInventoryModel(int32 item) const {
	if (_engine->isLBA1()) {
		if (item >= 0 && item < NUM_INVENTORY_ITEMS) {
			return &_inventoryTable[item];
		}
		return nullptr;
	}
	return getObjectModel(_engine->_gameState->getInventoryObj3D(item));
}

const BodyData *Resources::getObjectModel(int32 index) const {
	if (index >= 0 && index < (int32)_objFixTable.size()) {
		return &_objFixTable[index];
	}
	return nullptr;
}

const Trajectory *Resources::giveTrajPtr(int index) const {
	return _trajectories.getTrajectory(index);
}

int Resources::findSmkMovieIndex(const char *name) const {
	Common::String smkName = name;
	smkName.toLowercase();
	if (!_movieInfo.contains(smkName)) {
		warning("Movie '%s' not found in movie info", smkName.c_str());
		return -1;
	}
	const Common::Array<int32> &info = getMovieInfo(smkName);
	return info[0];
}

void Resources::loadMovieInfo() {
	uint8 *content = nullptr;
	int32 size;
	if (_engine->isLBA1()) {
		if (_engine->isPreview()) {
			size = 0;
		} else {
			size = HQR::getAllocEntry(&content, Resources::HQR_RESS_FILE, RESSHQR_FLAINFO);
		}
	} else {
		if (HQR::numEntries(Resources::HQR_RESS_FILE) <= 48) {
			return;
		}
		size = HQR::getAllocEntry(&content, Resources::HQR_RESS_FILE, 48);
	}
	if (size == 0) {
		return;
	}
	const Common::String str((const char *)content, size);
	free(content);
	debugC(2, TwinE::kDebugResources, "movie info:\n%s", str.c_str());
	Common::StringTokenizer tok(str, "\r\n");
	int videoIndex = 0;
	while (!tok.empty()) {
		Common::String line = tok.nextToken();
		if (_engine->isLBA1()) {
			Common::StringTokenizer lineTok(line);
			if (lineTok.empty()) {
				continue;
			}
			const Common::String &name = lineTok.nextToken();
			Common::Array<int32> frames;
			while (!lineTok.empty()) {
				const Common::String &frame = lineTok.nextToken();
				const int32 frameIdx = atoi(frame.c_str());
				frames.push_back(frameIdx);
			}
			_movieInfo.setVal(name, frames);
		} else {
			Common::Array<int32> info(1);
			info[0] = videoIndex;
			line.toLowercase();
			if (line.hasSuffix(".smk")) {
				line = line.substr(0, line.size() - 4);
			}
			_movieInfo.setVal(line, info);
			debugC(1, TwinE::kDebugResources, "movie name %s mapped to hqr index %i", line.c_str(), videoIndex);
			++videoIndex;
		}
	}
}

const Common::Array<int32> &Resources::getMovieInfo(const Common::String &name) const {
	return _movieInfo.getVal(name);
}

Common::String Resources::getMovieName(int32 index) const {
	for (const auto &entry : _movieInfo) {
		if (!entry._value.empty() && entry._value[0] == index) {
			return entry._key;
		}
	}
	return Common::String();
}

} // namespace TwinE
