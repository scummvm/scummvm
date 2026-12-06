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
#include "common/formats/ini-file.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "topgun/games/barney/toy7th.h"
#include "topgun/libraries/resource/resource_v1_2_4.h"
#include "topgun/topgun_v2_0.h"

namespace Topgun {

int32 Toy7thPlugin::toy7thSaveGift(int32 title, int32 module, int32 child, int32 bitmap) {
	return giftFromBitmap(true, title, module, child, bitmap);
}

int32 Toy7thPlugin::toy7thPrintGift(int32 title, int32 module, int32 child, int32 bitmap) {
	return giftFromBitmap(false, title, module, child, bitmap);
}

int32 Toy7thPlugin::giftFromBitmap(bool save, int32 title, int32 module, int32 child, int32 bitmap) {
	const char *titleText = _host->getString(title);
	const char *moduleText = _host->getString(module);
	const char *childText = nullptr;

	if (child != 0)
		childText = _host->getString(child);

	if (!_host->loadResource(bitmap))
		return kToy7thGiftErrorBitmap;

	ResourceRecord *record = _host->getResource(bitmap);
	if (!record || !record->data)
		return kToy7thGiftErrorBitmap;

	record->refCount++;

	byte *data = record->data;
	byte *expanded = nullptr;

	if ((data[TG_HOST_V2_0_6_BITMAP_FLAGS] & TG_RES_V1_2_3_1_BITMAP_COMPRESSED_MASK) != 0) {
		expanded = _host->expandBitmap(data);
		data = expanded;
	}

	int32 result = kToy7thGiftErrorBitmap;
	byte info[kToy7thDibInfoSize] = {};

	if (data && bitmapDibCreateInfo(data, info)) {
		uint32 width = READ_LE_UINT32(info + 4);
		uint32 height = READ_LE_UINT32(info + 8);
		uint32 bitCount = READ_LE_UINT16(info + 14);

		WRITE_LE_UINT32(info + 20, 4 * height * ((width * bitCount + 31) / 32));
		WRITE_LE_UINT32(info + 32, kToy7thColorCount);
		WRITE_LE_UINT32(info + 36, kToy7thColorCount);

		if (save)
			result = giftsSave(titleText, moduleText, childText, info, data + TG_HOST_V2_0_6_BITMAP_HEADER_SIZE);
		else
			result = giftsPrint();
	}

	if (expanded)
		_host->tgFree(expanded);

	record->refCount--;

	if (record->refCount == 0)
		_host->unloadResource(bitmap);

	return result;
}

bool Toy7thPlugin::bitmapDibCreateInfo(const byte *bitmap, byte *info) {
	if (READ_LE_UINT32(bitmap) != TG_HOST_V2_0_6_BITMAP_HEADER_SIZE) {
		warning("Toy7thPlugin::bitmapDibCreateInfo(): the resource is not a bitmap");
		return false;
	}

	int32 width = READ_LE_INT32(bitmap + TG_HOST_V2_0_6_BITMAP_PITCH);
	int32 height = READ_LE_INT32(bitmap + TG_HOST_V2_0_6_BITMAP_HEIGHT);

	if (width <= 0 || width > kToy7thMaxDibSize || height <= 0 || height > kToy7thMaxDibSize) {
		warning("Toy7thPlugin::bitmapDibCreateInfo(): the bitmap size %dx%d is not valid", width, height);
		return false;
	}

	WRITE_LE_UINT32(info, kToy7thBitmapInfoHeaderSize);
	WRITE_LE_UINT32(info + 4, width);
	WRITE_LE_UINT32(info + 8, height);
	WRITE_LE_UINT16(info + 12, 1);
	WRITE_LE_UINT16(info + 14, 8);

	byte entries[kToy7thColorCount * 4] = {};
	_host->getPalette(entries, 0, kToy7thColorCount);

	byte *colors = info + kToy7thBitmapInfoHeaderSize;
	memset(colors, 0xFF, 3);

	for (int i = 1; i < kToy7thColorCount; i++) {
		colors[4 * i] = entries[4 * i + 2];
		colors[4 * i + 1] = entries[4 * i + 1];
		colors[4 * i + 2] = entries[4 * i];
	}

	return true;
}

int32 Toy7thPlugin::giftsSave(const char *title, const char *module, const char *child, const byte *info, const byte *pixels) {
	if (!title || !module || !info || !pixels)
		return kToy7thGiftErrorArgument;

	if (child && *child) {
		if (strlen(child) > kToy7thMaxChildNameLength)
			return kToy7thGiftErrorChildName;
	} else {
		child = "Barney's Friend";
	}

	uint32 number = 0;
	while (number < kToy7thMaxGifts && _host->saveFileExists(Common::String::format("Gift%04u.bmp", number)))
		number++;

	if (number >= kToy7thMaxGifts)
		return kToy7thGiftErrorTooMany;

	int32 result = giftsWriteBitmapFile(Common::String::format("Gift%04u.bmp", number), info, pixels);
	if (result != 0)
		return result;

	return giftsWriteListEntry("Gifts.lst", Common::String::format("Gift%04u", number), title, module, child);
}

int32 Toy7thPlugin::giftsWriteBitmapFile(const Common::String &fileName, const byte *info, const byte *pixels) {
	uint32 colorBytes = 0;
	if (READ_LE_UINT16(info + 14) == 8)
		colorBytes = 4 * READ_LE_UINT32(info + 32);

	uint32 imageSize = READ_LE_UINT32(info + 20);

	Common::OutSaveFile *file = _host->openSaveFile(fileName);
	if (!file)
		return kToy7thGiftErrorCreate;

	byte header[kToy7thBitmapFileHeaderSize] = {};
	header[0] = 'B';
	header[1] = 'M';
	WRITE_LE_UINT32(header + 2, colorBytes + imageSize + kToy7thBitmapFileHeaderSize + kToy7thBitmapInfoHeaderSize);
	WRITE_LE_UINT32(header + 10, colorBytes + kToy7thBitmapFileHeaderSize + kToy7thBitmapInfoHeaderSize);

	file->write(header, sizeof(header));
	file->write(info, colorBytes + kToy7thBitmapInfoHeaderSize);

	uint32 available = READ_LE_UINT32(info + 4) * READ_LE_UINT32(info + 8);
	file->write(pixels, MIN(imageSize, available));

	if (available < imageSize) {
		warning("Toy7thPlugin::giftsWriteBitmapFile(): the rows of the bitmap are not padded to 4 bytes");

		for (uint32 i = available; i < imageSize; i++)
			file->writeByte(0);
	}

	file->finalize();
	bool failed = file->err();
	delete file;

	return failed ? kToy7thGiftErrorWrite : 0;
}

int32 Toy7thPlugin::giftsWriteListEntry(const Common::String &fileName, const Common::String &section, const char *title,
		const char *module, const char *child) {
	Common::INIFile list;
	_host->loadSaveProfile(fileName, list);

	TimeDate date;
	g_system->getTimeAndDate(date);

	list.setKey("Title", section, title);
	list.setKey("Module", section, module);
	list.setKey("Child", section, child);
	list.setKey("Date", section, Common::String::format("%d-%d-%d", date.tm_mon + 1, date.tm_mday, date.tm_year + 1900));
	list.setKey("Info", section, module);
	list.setKey("State", section, "closed");

	Common::String value;
	int total = 0;
	if (list.getKey("Total", "Gifts", value))
		total = atoi(value.c_str());

	list.setKey(Common::String::format("%d", total), "Gifts", section);
	list.setKey("Total", "Gifts", Common::String::format("%d", total + 1));

	Common::OutSaveFile *file = _host->openSaveFile(fileName);
	if (!file || !list.saveToStream(*file))
		warning("Toy7thPlugin::giftsWriteListEntry(): cannot write '%s'", fileName.c_str());

	delete file;

	return 0;
}

int32 Toy7thPlugin::giftsPrint() const {
	return 0;
}

} // End of namespace Topgun
