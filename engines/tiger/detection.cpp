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


#include "base/plugins.h"

#include "engines/advancedDetector.h"
#include "engines/game.h"

#include "tiger/detection.h"

static const PlainGameDescriptor tigerGames[] = {
	{"murder", "Murder Makes Strange Deadfellows"},
	{"condor", "The Case of the Cautious Condor"},
	{nullptr, nullptr}
};

static const DebugChannelDef debugFlagList[] = {
	{Tiger::kDebugGeneral, "general", "General debug level"},
	{Tiger::kDebugResource, "resource", "Resource loading"},
	{Tiger::kDebugScript, "script", "RTF scene script interpreter"},
	{Tiger::kDebugGraphics, "graphics", "Graphics and transitions"},
	{Tiger::kDebugSound, "sound", "Sound and CD audio"},
	DEBUG_CHANNEL_END
};

namespace Tiger {

static const ADGameDescription gameDescriptions[] = {
	// Murder Makes Strange Deadfellows - DOS CD-ROM, English
	{
		"murder",
		nullptr,
		AD_ENTRY1s("MURDER.EXE", "dfda6c71869ec38d094af555995caa08", 103622),
		Common::EN_ANY,
		Common::kPlatformDOS,
		ADGF_UNSTABLE,
		GUIO1(GUIO_NOMIDI)
	},

	// The Case of the Cautious Condor - DOS CD-ROM, English
	{
		"condor",
		nullptr,
		AD_ENTRY1s("CONDOR.EXE", "b7ea6c3048b1135e7ec87eeab8d872d3", 108626),
		Common::EN_ANY,
		Common::kPlatformDOS,
		ADGF_UNSTABLE,
		GUIO1(GUIO_NOMIDI)
	},

	AD_TABLE_END_MARKER
};

} // End of namespace Tiger

class TigerMetaEngineDetection : public AdvancedMetaEngineDetection<ADGameDescription> {
public:
	TigerMetaEngineDetection() : AdvancedMetaEngineDetection(Tiger::gameDescriptions, tigerGames) {
	}

	const char *getName() const override {
		return "tiger";
	}

	const char *getEngineName() const override {
		return "Tiger Media";
	}

	const char *getOriginalCopyright() const override {
		return "Murder Makes Strange Deadfellows, The Case of the Cautious Condor (C) 1989-1992 Tiger Media";
	}

	const DebugChannelDef *getDebugChannels() const override {
		return debugFlagList;
	}
};

REGISTER_PLUGIN_STATIC(TIGER_DETECTION, PLUGIN_TYPE_ENGINE_DETECTION, TigerMetaEngineDetection);
