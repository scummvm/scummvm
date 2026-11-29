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

#ifndef TOPGUN_GAMES_VIRGIL_RE_H
#define TOPGUN_GAMES_VIRGIL_RE_H

#include "common/array.h"
#include "common/formats/winexe_ne.h"
#include "common/rect.h"
#include "common/scummsys.h"
#include "common/str.h"

#include "topgun/games/scrolltext.h"
#include "topgun/games/virgil/refengine.h"
#include "topgun/plugin.h"

namespace Topgun {

enum {
	kReFontCount = 6,
	kReArticleGrowSize = 0x4000,
	kReClipboardMargin = 0x400,
	kReClipboardColumns = 72,
	kReClosestMatchTerms = 50,
	kReStringTitle = 0x1000,
	kReStringLoadError = 0x1001,
	kReTitleSize = 60,
	kReMessageSize = 256,
	kReNonZeroResult = 1
};

enum ReFontSlot {
	kReFontHeading = 0,
	kReFontText = 1,
	kReFontItalic = 2,
	kReFontMedium = 3,
	kReFontUnderline = 4,
	kReFontSmall = 5
};

enum ReMarker {
	kReMarkerStyle = 1,
	kReMarkerAttribute = 2
};

enum ReTokenFlags {
	kReTokenSpace = 0x02,
	kReTokenNewField = 0x04,
	kReTokenAttribute = 0x08
};

enum ReAttribute {
	kReAttributeMedium = 0x01,
	kReAttributeItalic = 0x02,
	kReAttributeUnderline = 0x04,
	kReAttributeSmall = 0x10,
	kReAttributeRaised = 0x20,
	kReAttributeUpperCase = 0x40
};

class RePlugin : public Plugin, public ScrollTextWindow {
public:
	RePlugin(PluginHost *host, const Common::String &fileName, const TopgunEngine *engine);
	~RePlugin() override;

	bool init() override;
	void free() override;
	int findFunction(const Common::String &name) const override;
	uint16 callFunction(int function, const uint16 *arguments, uint16 count) override;

private:
	PluginHost *_host;
	const TopgunEngine *_engine;
	Common::String _fileName;
	Common::NEResources _resources;
	ReferenceEngine *_referenceEngine = nullptr;

	bool _open = false;
	ReObject *_application = nullptr;
	ReObject *_database = nullptr;
	ReObject *_entryList = nullptr;
	ReObject *_indexList = nullptr;
	uint32 _articleCapacity = 0;
	Common::Array<byte> _article;
	uint32 _articleLength = 0;

	// Plug-in state
	void freeCurrentState();
	void initCurrentState();

	// Article
	void appendArticleText(const char *text, uint16 length);
	void formatText(ScrollTextContext &context, ScrollTextRect &rect, uint16 flags, const Common::Point &limits) override;
	void reFormat(ScrollTextContext &context, ScrollTextRect &rect, uint16 flags, const Common::Point &limits);

	// Encyclopedia
	void showEncyclopediaLoadError();
	void closeEncyclopedia();
	uint16 openEncyclopedia();
	uint16 reInitEncyclopedia();
	uint16 reClosestMatch(uint16 stringId);
	uint16 reClosestMatchFree(uint16 handle);
	uint16 reLookup(uint16 stringId, uint16 unused, uint16 hit);
	uint16 reCopy();
	uint16 rePrint(uint16 resource, uint16 bitmapOnly, uint16 orientation);
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_VIRGIL_RE_H
