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

#ifndef TOPGUN_DETECTION_H
#define TOPGUN_DETECTION_H

#include "engines/advancedDetector.h"

namespace Topgun {

enum TopgunDebugChannels {
	kDebugScript = 1,
};

enum EngineVersion {
	kVersionV1_0 = 1000,
	kVersionV1_1 = 1100,
	kVersionV1_2 = 1200,
	kVersionV1_2_1 = 1210,
	kVersionV1_2_2 = 1220,
	kVersionV1_2_3 = 1230,
	kVersionV1_2_3_1 = 1231,
	kVersionV1_2_3_2 = 1232,
	kVersionV1_2_3_3 = 1233,
	kVersionV1_2_4 = 1240,
	kVersionV1_2_5 = 1250,
	kVersionV1_2_6 = 1260,
	kVersionV1_2_7 = 1270,
	kVersionV1_2_7_1 = 1271,
	kVersionV1_2_7_2 = 1272,
	kVersionV1_2_7_3 = 1273,
	kVersionV1_2_8 = 1280,
	kVersionV1_2_9 = 1290,
	kVersionV1_2_10 = 1300,
	kVersionV1_2_11 = 1310,
	kVersionV1_2_12 = 1320,
	kVersionV2_0 = 2000,
	kVersionV2_0_1 = 2010,
	kVersionV2_0_2 = 2020,
	kVersionV2_0_2_1 = 2021,
	kVersionV2_0_3 = 2030,
	kVersionV2_0_4 = 2040,
	kVersionV2_0_5 = 2050,
	kVersionV2_0_6 = 2060,
	kVersionV2_0_7 = 2070
};

enum EngineClass {
	kEngineV1_0,
	kEngineV1_1,
	kEngineV1_2,
	kEngineV1_2_4,
	kEngineV2_0,
	kEngineTunesPlayer
};

struct TopgunGameDescription {
	AD_GAME_DESCRIPTION_HELPERS(desc);

	ADGameDescription desc;

	EngineClass engineClass;
	EngineVersion version;
};

extern const PlainGameDescriptor topgunGames[];

extern const char *const directoryGlobs[];

extern const TopgunGameDescription gameDescriptions[];

#define GAMEOPTION_SCREEN_800X600 GUIO_GAMEOPTIONS2
#define GAMEOPTION_HIGH_BIT_DEPTH GUIO_GAMEOPTIONS3
#define GAMEOPTION_MAXIMIZED_WINDOW GUIO_GAMEOPTIONS4
#define GAMEOPTION_SMACKER_SCANLINES GUIO_GAMEOPTIONS5
#define GAMEOPTION_DISABLE_FADES GUIO_GAMEOPTIONS6

} // End of namespace Topgun

class TopgunMetaEngineDetection : public AdvancedMetaEngineDetection<Topgun::TopgunGameDescription> {
	static const DebugChannelDef debugFlagList[];

public:
	TopgunMetaEngineDetection();
	~TopgunMetaEngineDetection() override {}

	const char *getName() const override {
		return "topgun";
	}

	const char *getEngineName() const override {
		return "Topgun";
	}

	const char *getOriginalCopyright() const override {
		return "Topgun (C) 7th Level, Inc.";
	}

	const DebugChannelDef *getDebugChannels() const override {
		return debugFlagList;
	}
};

#endif // TOPGUN_DETECTION_H
