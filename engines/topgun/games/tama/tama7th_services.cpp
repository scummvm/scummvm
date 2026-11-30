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

#include "common/stream.h"
#include "common/textconsole.h"
#include "common/translation.h"
#include "common/ustr.h"

#include "graphics/font.h"
#include "graphics/fontman.h"
#include "graphics/managed_surface.h"
#include "graphics/palette.h"

#include "topgun/games/tama/tama7th.h"
#include "topgun/games/tama/tama7th_dialogs.h"
#include "topgun/libraries/resource/resource_v1_2_4.h"
#include "topgun/printing.h"
#include "topgun/topgun_v2_0.h"

namespace Topgun {

int32 Tama7thPlugin::printDib(int32 bitmap, int32 orientation) {
	if (_context->printBusy || bitmap == 0)
		return showGenericErrorMessage();

	Common::SeekableReadStream *stream = _resources.getResource(Common::kWinRCData, kTama7thResourcePrintCaption);
	if (!stream)
		return kTama7thPrintCaptionMissing;

	Common::String caption = stream->readString();
	delete stream;

	uint16 sendMessage = _host->spriteSetSendMsg(0);

	Common::String jobName = _resources.loadString(kTama7thStringTitle);
	if (jobName.size() >= kTama7thPrintJobNameSize)
		jobName = jobName.substr(0, kTama7thPrintJobNameSize - 1);

	_context->printBusy = true;

	bool landscape = (orientation != 0);

	Graphics::ManagedSurface page;
	createPrintPage(page, landscape);

	drawResourceBitmapToDc(page, bitmap);

	int16 fontHeight = (int16)-((kTama7thPrintFontPoints * TG_PRINT_PAGE_DPI + TG_PRINT_POINTS_PER_INCH / 2) / TG_PRINT_POINTS_PER_INCH);
	uint16 font = _host->createFont(fontHeight, "Times New Roman");

	const Graphics::Font *face = _host->getFont(font);
	if (!face)
		face = FontMan.getFontByUsage(Graphics::FontManager::kBigGUIFont);

	int width = page.w - 2 * TG_PRINT_PAGE_OFFSET;

	Common::Array<Common::U32String> lines;
	face->wordWrapText(Common::U32String(caption, Common::kWindows1252), width, lines);

	int lineHeight = face->getFontHeight();
	int top = page.h - TG_PRINT_PAGE_OFFSET - (int)lines.size() * lineHeight;

	for (uint32 i = 0; i < lines.size(); i++)
		face->drawString(&page, lines[i], TG_PRINT_PAGE_OFFSET, top + (int)i * lineHeight, width, page.format.RGBToColor(0, 0, 0));

	_host->deleteFont(font);

	bool printed = _host->showPrintDialog(page, jobName, landscape);

	_context->printBusy = false;
	_host->spriteSetSendMsg(sendMessage);

	if (!printed)
		return 0;

	messageBoxScriptStringArg(kTama7thStringTitle, kTama7thStringPostcardPrinted, 0, kTama7thBoxOk, false);

	return 1;
}

int32 Tama7thPlugin::drawResourceBitmapToDc(Graphics::ManagedSurface &page, int32 bitmap) {
	if (!_host->loadResource(bitmap))
		return 0;

	ResourceRecord *record = _host->getResource(bitmap);
	if (!record || !record->data)
		return 0;

	if (record->size < TG_HOST_V2_0_6_BITMAP_HEADER_SIZE) {
		warning("Tama7thPlugin::drawResourceBitmapToDc(): the resource %d is too small for a bitmap", bitmap);
		return 0;
	}

	record->refCount++;

	byte *data = record->data;
	byte *expanded = nullptr;

	if ((data[TG_HOST_V2_0_6_BITMAP_FLAGS] & TG_RES_V1_2_3_1_BITMAP_COMPRESSED_MASK) != 0) {
		expanded = _host->expandBitmap(data);
		data = expanded;
	}

	int32 result = 0;

	if (data)
		result = stretchBlitBitmapPreserveAspect(page, data);

	if (expanded)
		_host->tgFree(expanded);

	record->refCount--;

	if (record->refCount == 0)
		_host->unloadResource(bitmap);

	return result;
}

int32 Tama7thPlugin::stretchBlitBitmapPreserveAspect(Graphics::ManagedSurface &page, const byte *bitmap) {
	byte palette[Graphics::PALETTE_COUNT * 4] = {};
	_host->getPalette(palette, 0, Graphics::PALETTE_COUNT);
	memset(palette, 0xFF, 3);

	Graphics::ManagedSurface *surface = createPrintSurface(bitmap, palette, true);
	if (!surface)
		return 0;

	stretchBitmapToPage(*surface, page, TG_PRINT_PAGE_OFFSET);
	delete surface;

	return 1;
}

int32 Tama7thPlugin::showGenericErrorMessage() {
	messageBoxScriptStringArg(kTama7thStringTitle, kTama7thStringPrinterError, 0, kTama7thBoxWarningStyle, false);

	return 0;
}

int32 Tama7thPlugin::helpShow() {
	Tama7thMessageDialog dialog(_host, _("The help files of this game cannot be shown."), _("OK"), Common::U32String());
	dialog.setEscapeResult(GUI::kMessageOK);
	_host->runModalDialog(dialog);

	return kTama7thResultOk;
}

int32 Tama7thPlugin::internetOpenUrl(int32 url) {
	const char *string = _host->getString(url);
	if (!string) {
		warning("Tama7thPlugin::internetOpenUrl(): the string %d does not exist", url);
		return 0;
	}

	Common::String address(string);
	Common::String title = _resources.loadString(kTama7thStringTitle);

	Tama7thMessageDialog dialog(_host, Common::U32String(title + "\n\n" + address, Common::kWindows1252), _("OK"), _("Open URL"));
	dialog.setEscapeResult(GUI::kMessageOK);

	if (_host->runModalDialog(dialog) == GUI::kMessageAlt && !_host->openUrl(address))
		messageBoxRawArg(kTama7thStringTitle, kTama7thStringInternetError, address.c_str(), kTama7thBoxOk, true);

	return 0;
}

int32 Tama7thPlugin::eMailIsAvailable(int32 showMessage) {
	if (showMessage != 0)
		messageBoxScriptStringArg(kTama7thStringTitle, kTama7thStringNoMailService, 0, kTama7thBoxWarningStyle, false);

	return 0;
}

} // End of namespace Topgun
