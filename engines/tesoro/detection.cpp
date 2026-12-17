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
#include "common/config-manager.h"
#include "common/file.h"
#include "common/md5.h"
#include "common/str-array.h"
#include "common/translation.h"
#include "common/util.h"

#include "tesoro/debug.h"
#include "tesoro/detection.h"
#include "tesoro/detection_tables.h"

static const DebugChannelDef debugFlagList[] = {
	{Tesoro::kDebugLoad, "load", "Level and data loading"},
	{Tesoro::kDebugScript, "script", "Scripts and speech lines"},
	{Tesoro::kDebugAnim, "anim", "Animations"},
	{Tesoro::kDebugRender, "render", "Drawing and the camera"},
	{Tesoro::kDebugObjects, "objects", "Objects and their interactions"},
	{Tesoro::kDebugSound, "sound", "Sound playback"},
	{Tesoro::kDebugSave, "savegame", "Saved games"},
	DEBUG_CHANNEL_END
};

TesoroMetaEngineDetection::TesoroMetaEngineDetection() : AdvancedMetaEngineDetection(
	Tesoro::gameDescriptions, Tesoro::tesoroGames) {
}

const DebugChannelDef *TesoroMetaEngineDetection::getDebugChannels() const {
	return debugFlagList;
}

REGISTER_PLUGIN_STATIC(TESORO_DETECTION, PLUGIN_TYPE_ENGINE_DETECTION, TesoroMetaEngineDetection);
