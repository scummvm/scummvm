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
#include "common/printman.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "graphics/managed_surface.h"
#include "graphics/palette.h"

#include "gui/gui-manager.h"

#include "topgun/display.h"
#include "topgun/libraries/resource/resource_v1_2_4.h"
#include "topgun/libraries/sprite/sprite_v1_2.h"
#include "topgun/libraries/utils/utils.h"
#include "topgun/printing.h"
#include "topgun/topgun_v2_0.h"

namespace Topgun {

Graphics::ManagedSurface *createPrintSurface(const byte *bitmap, const byte *palette, bool wideHeader) {
	uint32 width;
	uint32 pitch;
	uint32 height;

	if (wideHeader) {
		width = READ_LE_UINT32(bitmap + TG_HOST_V2_0_6_BITMAP_WIDTH);
		pitch = READ_LE_UINT32(bitmap + TG_HOST_V2_0_6_BITMAP_PITCH);
		height = READ_LE_UINT32(bitmap + TG_HOST_V2_0_6_BITMAP_HEIGHT);
	} else {
		width = READ_LE_UINT16(bitmap + TG_SPR_BITMAP_WIDTH_OFFSET);
		pitch = READ_LE_UINT16(bitmap + TG_SPR_V1_2_BITMAP_PITCH_OFFSET);
		height = READ_LE_UINT16(bitmap + TG_SPR_BITMAP_HEIGHT_OFFSET);
	}

	if (width == 0 || height == 0 || width > pitch) {
		warning("createPrintSurface(): invalid bitmap size %dx%d", width, height);
		return nullptr;
	}

	Graphics::ManagedSurface *surface = new Graphics::ManagedSurface(width, height, Graphics::PixelFormat::createFormatCLUT8());
	const byte *pixels = bitmap + READ_LE_UINT16(bitmap);

	for (uint32 y = 0; y < height; y++)
		memcpy(surface->getBasePtr(0, y), pixels + (height - 1 - y) * pitch, width);

	byte colors[Graphics::PALETTE_SIZE];

	for (uint16 i = 0; i < Graphics::PALETTE_COUNT; i++)
		memcpy(colors + i * 3, palette + i * TG_DISPLAY_PALETTE_ENTRY_SIZE, 3);

	surface->setPalette(colors, 0, Graphics::PALETTE_COUNT);

	return surface;
}

void createPrintPage(Graphics::ManagedSurface &page, bool landscape) {
	int16 width = landscape ? TG_PRINT_PAGE_LONG_SIDE : TG_PRINT_PAGE_SHORT_SIDE;
	int16 height = landscape ? TG_PRINT_PAGE_SHORT_SIDE : TG_PRINT_PAGE_LONG_SIDE;

	page.create(width, height, Graphics::PixelFormat(4, 8, 8, 8, 8, 16, 8, 0, 24));
	page.fillRect(page.getBounds(), page.format.RGBToColor(0xFF, 0xFF, 0xFF));
}

int16 stretchBitmapToPage(const Graphics::ManagedSurface &bitmap, Graphics::ManagedSurface &page, int16 offset) {
	int16 width = (int16)(page.w - 2 * offset);
	int16 height = (int16)(page.h - 2 * offset);
	int32 scaledByWidth = (int32)width * bitmap.h;
	int32 scaledByHeight = (int32)height * bitmap.w;

	int16 destWidth = width;
	if (scaledByWidth > scaledByHeight)
		destWidth = (int16)(scaledByHeight / bitmap.h);

	int16 destHeight = height;
	if (scaledByWidth < scaledByHeight)
		destHeight = (int16)(scaledByWidth / bitmap.w);

	page.blitFrom(bitmap, Common::Rect(bitmap.w, bitmap.h), Common::Rect(offset, offset, offset + destWidth, offset + destHeight));

	return destHeight;
}

TopgunPrintingDialog::TopgunPrintingDialog(const Graphics::ManagedSurface &surface, bool defaultFitToPage, bool defaultCenter, PageOrientation defaultOrientation)
		: GUI::PrintingDialog(surface, defaultFitToPage, defaultCenter, defaultOrientation) {
}

void TopgunPrintingDialog::handleCommand(GUI::CommandSender *sender, uint32 command, uint32 data) {
	if (command == kCmdPrint)
		_printRequested = true;

	GUI::PrintingDialog::handleCommand(sender, command, data);
}

bool TopgunEngine_v1_2::showPrintDialog(const Graphics::ManagedSurface &page, const Common::String &jobName, bool landscape) {
	PauseToken token = pauseEngine();

	g_system->getPrintingManager()->setJobName(jobName);

	TopgunPrintingDialog dialog(page, true, true, landscape ? kPageOrientationLandscape : kPageOrientationPortrait);
	dialog.runModal();

	return dialog.isPrintRequested();
}

uint16 TopgunEngine_v1_2_4::builtinPrintBitmapResource(int32 id, int32 orientation) {
	bool holdMessages = (_version >= kVersionV2_0_4);
	if (holdMessages && _printInProgress)
		return 0;

	uint16 sendMessage = 0;
	if (holdMessages)
		sendMessage = spriteLib()->spriteSetSendMsg(0);

	uint16 result = 0;
	if (resourceLib()->resGetType(_file, id) == kResV1_2_4Bitmap)
		result = printBitmapResource(id, orientation != 0);

	if (holdMessages)
		spriteLib()->spriteSetSendMsg(sendMessage);

	return result;
}

uint16 TopgunEngine_v1_2_4::printBitmapResource(int32 id, bool landscape) {
	uint16 literalBias = TG_HOST_V1_2_4_LITERAL_BIAS;
	if (_version >= kVersionV2_0)
		literalBias = 0;

	int32 index = wrapValue(id - literalBias);
	if (!validateAndGetResourceByType(index, kResV1_2_4Bitmap) || !isRecordIndexValid(index, "printBitmapResource"))
		return 0;

	_records[index].refCount++;

	byte *bitmap = _records[index].data;
	byte *expanded = nullptr;

	uint16 flagsOffset = TG_RES_V1_2_3_1_BITMAP_FLAGS_BYTE_OFFSET;
	if (_version >= kVersionV1_2_6)
		flagsOffset = TG_RES_V1_2_6_BITMAP_FLAGS_BYTE_OFFSET;
	if (is32Bit())
		flagsOffset = TG_HOST_V2_0_6_BITMAP_FLAGS;

	if (bitmap && (bitmap[flagsOffset] & TG_RES_V1_2_3_1_BITMAP_COMPRESSED_MASK) != 0) {
		expanded = resourceLib()->resExpandBitmap(_file, bitmap);
		bitmap = expanded;
	}

	uint16 result = 0;

	if (bitmap)
		result = printDibToDevice(bitmap, landscape);

	if (expanded)
		utilsLibrary()->tgFree(expanded);

	_records[index].refCount--;

	bool destroy = (_records[index].refCount != 0);
	if (_version >= kVersionV2_0)
		destroy = (_records[index].refCount == 0);

	if (destroy)
		destroyResourceObjectByType(index, kResV1_2_4Bitmap);

	return result;
}

uint16 TopgunEngine_v1_2_4::printDibToDevice(const byte *bitmap, bool landscape) {
	byte palette[TG_HOST_V1_2_4_PALETTE_SIZE];

	memcpy(palette, _palette, sizeof(palette));

	if (_version >= kVersionV2_0_1)
		memset(palette, 0xFF, 3);

	Graphics::ManagedSurface *page = createPrintSurface(bitmap, palette, is32Bit());
	if (!page)
		return 0;

	Common::String jobName = _appTitle;
	if (_version >= kVersionV2_0_2 && !_containerTitle.empty())
		jobName = _containerTitle;

	_printInProgress = true;
	showPrintDialog(*page, jobName, landscape);
	_printInProgress = false;
	delete page;

	return 1;
}

} // End of namespace Topgun
