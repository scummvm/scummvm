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

#include "magicturn/detection.h"
#include "magicturn/detection_tables.h"

const DebugChannelDef MagicTurnMetaEngineDetection::debugFlagList[] = {
	{ MagicTurn::kDebugLoading, "Loading", "Loading of the game files" },
	{ MagicTurn::kDebugScript, "Script", "Script execution" },
	{ MagicTurn::kDebugSound, "Sound", "Sound and music playback" },
	DEBUG_CHANNEL_END
};

MagicTurnMetaEngineDetection::MagicTurnMetaEngineDetection() : AdvancedMetaEngineDetection(
	MagicTurn::gameDescriptions, MagicTurn::magicTurnGames) {
}

REGISTER_PLUGIN_STATIC(MAGICTURN_DETECTION, PLUGIN_TYPE_ENGINE_DETECTION, MagicTurnMetaEngineDetection);
