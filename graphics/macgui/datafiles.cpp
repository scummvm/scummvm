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

/*
 * Based on MacVenture engine, based on
 * WebVenture (c) 2010, Sean Kasun
 * https://github.com/mrkite/webventure, https://seancode.com/webventure/
 *
 * Used with explicit permission from the author
 */

#include "graphics/macgui/macwindowmanager.h"

#include "common/archive.h"
#include "common/compression/unzip.h"
#include "common/ptr.h"

namespace Graphics {

static const char * const MACGUI_DATA_BUNDLE = "macgui.dat";
// The same as in devtools/create_macgui/VERSION. Version 2 has the borders of Mac OS 9
static const int MACGUI_DATA_VERSION = 2;

struct BorderName {
	uint32 type;
	const char *name;
	BorderOffsets offsets;
};

static const BorderName borders[] = {
	{0x00, 					"StandardClose",			{ 1,  2, 19,  2,		 2,  2,		false,	25,  15, 8, 11, -1, 0, 0, 0, 10}},
	{0x01, 					"ThickNoTitle",		 		{ 5,  5,  5,  5,		-1, -1,		false,	0,  -1, -1, 0,  -1, 0, 0, 0, 0}},
	{0x02, 					"ThinNoTitle",		 		{ 1,  1,  1,  1,		-1, -1,		false,	0,  -1, -1, 0,  -1, 0, 0, 0, 0}},
	{0x03, 					"ThinNoTitleShadow",		{ 1,  3,  1,  3,		-1, -1,		false,	0,  -1, -1, 0,  -1, 0, 0, 0, 0}},
	{0x04, 					"StandardClose",			{ 1,  2, 19,  2,		 2,  2,		false,	25,  15, 8, 11, -1, 0, 0, 0, 10}},
	{0x05, 					"Thick",					{ 5,  5, 20,  5,		 2,  3,		false,	13, -1, -1, 0,  -1, 0, 0, 0, 10}},
	{0x06, 					"ThinNoTitle",		 		{ 1,  1,  1,  1,		-1, -1,		false,	0,  -1, -1, 0,  -1, 0, 0, 0, 0}},
	{0x07, 					"ThinNoTitleShadow",		{ 1,  3,  1,  3,		-1, -1, 	false,	0,  -1, -1, 0,  -1, 0, 0, 0, 0}},
	{0x08, 					"StandardCloseZoom",		{ 1,  2, 19,  2,		 2,  2,		false,	25,  15, 8, 11, -1, 0, 0, 0, 10}},
	{0x09, 					"ThickZoom",				{ 5,  5, 20,  5,		 2,  3,		false,	13, -1, -1, 0,  -1, 0, 0, 0, 10}},
	{0x0A, 					"ThinNoTitle",		 		{ 1,  1,  1,  1,		-1, -1,		false,	0,  -1, -1, 0,  -1, 0, 0, 0, 0}},
	{0x0B, 					"ThinNoTitleShadow",  		{ 1,  3,  1,  3,		-1, -1,		false,	0,  -1, -1, 0,  -1, 0, 0, 0, 0}},
	{0x0C, 					"StandardCloseZoom",		{ 1,  2, 19,  2,		 2,  2,		false,	25,  15, 8, 11, -1, 0, 0, 0, 10}},
	{0x0D, 					"ThickZoom",				{ 5,  5, 20,  5,		 2,  3,		false,	13, -1, -1, 0,  -1, 0, 0, 0, 10}},
	{0x0E, 					"ThinNoTitle",		 		{ 1,  1,  1,  1,		-1, -1,		false,	0,  -1, -1, 0,  -1, 0, 0, 0, 0}},
	{0x0F, 					"ThinNoTitleShadow",  		{ 1,  3,  1,  3,		-1, -1,		false,	0,  -1, -1, 0,  -1, 0, 0, 0, 0}},
	{0x10, 					"RoundClose",		 		{ 1,  1, 19,  6,		 1,  1,		true,	25,  15, 8, 11, -1, 0, 0, 0, 0}},
	{kBorderScroll + 0x00,	"Win95BorderScrollbar",		{ 1,  17, 1,  1,		 1,  1,		true,	25, -1, -1, 0,  -1, 0, 15, 17, 8}},
	{kBorderScroll + 0x01, 	"Win95NoBorderScrollbar",	{ 1,  17, 1,  1,		 1,  1,		true,	25, -1, -1, 0,  -1, 0, 15, 17, 8}},
	{kBorderScroll + 0x02, 	"MacOSNoBorderScrollbar",	{ 1,  17, 1,  1,		 1,  1,		true,	25, -1, -1, 0,  -1, 0, 17, 17, 8}},
	// The close button is counted from the right side here
	{kWindowBorderWindowsSizeable,		"",				{ 4,  4, 23,  4,		 6, -1,		true,	0,  17, 18, 16, -1, 0, 0, 0, 0}},
	{kWindowBorderWindowsFixed,			"",				{ 3,  3, 22,  3,		 5, -1,		true,	0,  17, 18, 16, -1, 0, 0, 0, 0}},
	{kWindowBorderWindowsFixedNoClose,	"",				{ 3,  3, 22,  3,		 5, -1,		true,	0,  -1, -1, 0,  -1, 0, 0, 0, 0}},
	{kWindowBorderWindowsNoTitle,		"",				{ 3,  3,  3,  3,		-1, -1,		true,	0,  -1, -1, 0,  -1, 0, 0, 0, 0}},
	{kWindowBorderWindowsLine,			"",				{ 1,  1,  1,  1,		-1, -1,		true,	0,  -1, -1, 0,  -1, 0, 0, 0, 0}},
	{0xFF, 					"No type",			 		{-1, -1, -1, -1,		-1, -1,		false,	0,  -1, -1, 0,  -1, 0, 0, 0, 0}}
};

// The size box belongs to the frame in Mac OS 9. Types which are not listed look like before
static const BorderName macOS9Borders[] = {
	{0x00,					"MacOS9Size",				{ 6,  7, 22,  7,		 3,  2,		false,	28,  17, -1, 11, -1, 0, 0, 0, 7}},
	{0x01,					"MacOS9Dialog",				{ 6,  7,  6,  7,		-1, -1,		false,	0,  -1, -1, 0,  -1, 0, 0, 0, 0}},
	{0x04,					"MacOS9Close",				{ 6,  7, 22,  7,		 3,  2,		false,	28,  17, -1, 11, -1, 0, 0, 0, 7}},
	{0x05,					"MacOS9NoClose",			{ 6,  7, 22,  7,		 3,  2,		false,	12,  -1, -1, 0, -1, 0, 0, 0, 7}},
	{0x08,					"MacOS9SizeZoom",			{ 6,  7, 22,  7,		 3,  2,		false,	28,  17, -1, 11, -1, 0, 0, 0, 7}},
	{0x0C,					"MacOS9CloseZoom",			{ 6,  7, 22,  7,		 3,  2,		false,	28,  17, -1, 11, -1, 0, 0, 0, 7}}
};

static const BorderName *findBorder(uint32 windowType, uint32 mode, int dataVersion) {
	if ((mode & kWMModeMacOS9) && dataVersion >= 2) {
		for (uint i = 0; i < ARRAYSIZE(macOS9Borders); i++) {
			if (macOS9Borders[i].type == windowType)
				return &macOS9Borders[i];
		}
	}

	const BorderName *border = borders;
	while (border->type != 0xFF && border->type != windowType)
		border++;
	return border;
}

void MacWindowManager::loadDataBundle() {
	_dataBundle = Common::makeZipArchive(MACGUI_DATA_BUNDLE);
	_dataVersion = 0;
	if (!_dataBundle) {
		warning("MACGUI: Couldn't load data bundle '%s'.", MACGUI_DATA_BUNDLE);
		return;
	}

	Common::ScopedPtr<Common::SeekableReadStream> version(_dataBundle->createReadStreamForMember("VERSION"));
	if (version)
		_dataVersion = atoi(version->readLine().c_str());
	if (_dataVersion < MACGUI_DATA_VERSION)
		warning("MACGUI: '%s' is outdated, it has version %d instead of %d. An old copy may be in the extra path", MACGUI_DATA_BUNDLE, _dataVersion, MACGUI_DATA_VERSION);
}

void MacWindowManager::cleanupDataBundle() {
	delete _dataBundle;
}

bool MacWindowManager::isMacOS9Border(uint32 windowType) const {
	return findBorder(windowType, _mode, _dataVersion) != findBorder(windowType, 0, _dataVersion);
}

const BorderOffsets &MacWindowManager::getBorderOffsets(uint32 windowType) {
	return findBorder(windowType, _mode, _dataVersion)->offsets;
}

Common::SeekableReadStream *MacWindowManager::getBorderFile(uint32 windowType, uint32 flags) {
	if (!_dataBundle)
		return NULL;

	const BorderName *border = findBorder(windowType, _mode, _dataVersion);
	Common::String filename = border->type == 0xFF ? "ThinNoTitle" : border->name;
	filename += (flags & kWindowBorderActive) ? "_act" : "_inac";
	filename += (flags & kWindowBorderTitle) ? "_title" : "";
	filename += ".bmp";
	Common::Path path(filename, Common::Path::kNoSeparator);
	if (!_dataBundle->hasFile(path)) {
		warning("Missing border file '%s' in data bundle", filename.c_str());
		return NULL;
	}

	return _dataBundle->createReadStreamForMember(path);
}

Common::SeekableReadStream *MacWindowManager::getFile(const Common::Path &filename) {
	if (!_dataBundle)
		return NULL;

	if (!_dataBundle->hasFile(filename)) {
		warning("Missing file '%s' in data bundle", filename.toString().c_str());
		return NULL;
	}

	return _dataBundle->createReadStreamForMember(filename);
}

} // End of namespace Graphics
