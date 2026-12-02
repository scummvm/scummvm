/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
 *
 */

#ifndef COMET_DETECTION_H
#define COMET_DETECTION_H

#include "engines/advancedDetector.h"

#define GAMEOPTION_COPY_PROTECTION GUIO_GAMEOPTIONS1
#define GAMEOPTION_INVERT_INVENTORY_ARROWS GUIO_GAMEOPTIONS2
#define GAMEOPTION_ORIGINAL_SAVELOAD GUIO_GAMEOPTIONS3

namespace Comet {

enum CometGameID {
	GID_COMET	= 0,	// Shadow of the Comet
	GID_MUSEUM	= 1		// Lovecraft Museum
};

enum CometGameFeatures {
	GF_DEMO				= 1 << 0,
	GF_CD				= 1 << 1,
	GF_CD_COMPRESSED	= 1 << 2,
	GF_FLOPPY			= 1 << 3
};

// Engine Debug Flags
enum CometDebugChannels {
	kDebugResource	= (1 << 0),
	kDebugAnimation	= (1 << 1),
	kDebugSaveLoad	= (1 << 2),
	kDebugScript	= (1 << 3),
	kDebugText		= (1 << 4),
	kDebugCollision	= (1 << 5),
	kDebugScreen	= (1 << 6),
	kDebugSound		= (1 << 7)
};

struct CometGameDescription {
	AD_GAME_DESCRIPTION_HELPERS(desc);

	ADGameDescription desc;

	int gameID;
	uint32 features;
};

extern const PlainGameDescriptor cometGames[];

extern const CometGameDescription gameDescriptions[];

} // End of namespace Comet

class CometMetaEngineDetection : public AdvancedMetaEngineDetection<Comet::CometGameDescription> {
	static const DebugChannelDef debugFlagList[];

public:
	CometMetaEngineDetection();
	~CometMetaEngineDetection() override {}

	const char *getName() const override {
		return "comet";
	}

	const char *getEngineName() const override {
		return "Comet Engine";
	}

	const char *getOriginalCopyright() const override {
		return "Shadow of the Comet";
	}

	const DebugChannelDef *getDebugChannels() const override {
		return debugFlagList;
	}
};

#endif // COMET_DETECTION_H
