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

#ifndef MAGICTURN_DETECTION_H
#define MAGICTURN_DETECTION_H

#include "engines/advancedDetector.h"

namespace MagicTurn {

enum MagicTurnDebugChannels {
	kDebugLoading = 1,
	kDebugScript,
	kDebugSound,
};

extern const PlainGameDescriptor magicTurnGames[];

extern const ADGameDescription gameDescriptions[];

#define GAMEOPTION_INVERT_Y GUIO_GAMEOPTIONS1

} // End of namespace MagicTurn

class MagicTurnMetaEngineDetection : public AdvancedMetaEngineDetection<ADGameDescription> {
	static const DebugChannelDef debugFlagList[];

public:
	MagicTurnMetaEngineDetection();
	~MagicTurnMetaEngineDetection() override {}

	const char *getName() const override {
		return "magicturn";
	}

	const char *getEngineName() const override {
		return "Magic Turn";
	}

	const char *getOriginalCopyright() const override {
		return "Magic Turn (C) 2000 Nikita";
	}

	const DebugChannelDef *getDebugChannels() const override {
		return debugFlagList;
	}
};

#endif // MAGICTURN_DETECTION_H
