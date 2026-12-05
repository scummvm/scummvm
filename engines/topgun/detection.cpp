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

#include "topgun/detection.h"
#include "topgun/detection_tables.h"

const DebugChannelDef TopgunMetaEngineDetection::debugFlagList[] = {
	{ Topgun::kDebugScript, "Script", "Print the debug strings of the game scripts" },
	DEBUG_CHANNEL_END
};

TopgunMetaEngineDetection::TopgunMetaEngineDetection() : AdvancedMetaEngineDetection(
	Topgun::gameDescriptions, Topgun::topgunGames) {
	// The volumes are set by the controls of the games
	_guiOptions = GUIO3(GUIO_NOMUSIC, GUIO_NOSFX, GUIO_NOSPEECHVOLUME);
	// Different builds of a game are told apart by the extra field
	_flags = kADFlagUseExtraAsHint;
	_maxScanDepth = 4;
	_directoryGlobs = Topgun::directoryGlobs;
}

REGISTER_PLUGIN_STATIC(TOPGUN_DETECTION, PLUGIN_TYPE_ENGINE_DETECTION, TopgunMetaEngineDetection);
