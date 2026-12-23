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

#include "blueice/detection.h"
#include "blueice/detection_tables.h"

static const DebugChannelDef debugFlagList[] = {
	{BlueIce::kDebugGeneral, "general", "General debug level"},
	{BlueIce::kDebugFile, "file", "File access"},
	{BlueIce::kDebugSound, "sound", "Sound effects"},
	DEBUG_CHANNEL_END
};

static const char *const directoryGlobs[] = {
	"blueice",
	"music",
	nullptr
};

class BlueIceMetaEngineDetection : public AdvancedMetaEngineDetection<ADGameDescription> {
public:
	BlueIceMetaEngineDetection() : AdvancedMetaEngineDetection(BlueIce::gameDescriptions, BlueIce::blueIceGames) {
		// Only needed to recognise the cracked release, which keeps its music
		// in blueice/music. Its entry gives the bare file name: without
		// kADFlagMatchFullPaths, files found in subdirectories are matched by
		// name only
		_maxScanDepth = 3;
		_directoryGlobs = directoryGlobs;
	}

	const char *getName() const override {
		return "blueice";
	}

	const char *getEngineName() const override {
		return "Eriktorbjorn's BlueIce";
	}

	const char *getOriginalCopyright() const override {
		return "Blue Ice (C) 1995-2001 Psygnosis";
	}

	const DebugChannelDef *getDebugChannels() const override {
		return debugFlagList;
	}
};

REGISTER_PLUGIN_STATIC(BLUEICE_DETECTION, PLUGIN_TYPE_ENGINE_DETECTION, BlueIceMetaEngineDetection);
