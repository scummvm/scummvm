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

#ifndef TOPGUN_PRINTING_H
#define TOPGUN_PRINTING_H

#include "common/printman.h"
#include "common/scummsys.h"

#include "gui/printing-dialog.h"

#define TG_PRINT_PAGE_DPI                  300
#define TG_PRINT_PAGE_SHORT_SIDE           2330
#define TG_PRINT_PAGE_LONG_SIDE            3358
#define TG_PRINT_PAGE_OFFSET               75
#define TG_PRINT_POINTS_PER_INCH           72

namespace Graphics {

class ManagedSurface;

} // End of namespace Graphics

namespace Topgun {

class TopgunPrintingDialog : public GUI::PrintingDialog {
public:
	TopgunPrintingDialog(const Graphics::ManagedSurface &surface, bool defaultFitToPage, bool defaultCenter, PageOrientation defaultOrientation);

	void handleCommand(GUI::CommandSender *sender, uint32 command, uint32 data) override;
	bool isPrintRequested() const { return _printRequested; }

private:
	bool _printRequested = false;
};

Graphics::ManagedSurface *createPrintSurface(const byte *bitmap, const byte *palette, bool wideHeader = false);
void createPrintPage(Graphics::ManagedSurface &page, bool landscape);
int16 stretchBitmapToPage(const Graphics::ManagedSurface &bitmap, Graphics::ManagedSurface &page, int16 offset);

} // End of namespace Topgun

#endif // TOPGUN_PRINTING_H
