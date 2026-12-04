/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

#include "gk3/Engine/Sheep/API/SheepAPI_Debug.h"

#include "gk3/Engine/Debug.h"
#include "gk3/GK3/Layers/LayerManager.h"

namespace GK3 {

int GetDebugFlag(const Common::String &flagName) {
	return Debug::GetFlag(flagName);
}
RegFunc1(GetDebugFlag, int, string, IMMEDIATE, DEV_FUNC);

shpvoid SetDebugFlag(const Common::String &flagName) {
	Debug::SetFlag(flagName);
	return 0;
}
RegFunc1(SetDebugFlag, void, string, IMMEDIATE, DEV_FUNC);

shpvoid ClearDebugFlag(const Common::String &flagName) {
	Debug::ClearFlag(flagName);
	return 0;
}
RegFunc1(ClearDebugFlag, void, string, IMMEDIATE, DEV_FUNC);

shpvoid ToggleDebugFlag(const Common::String &flagName) {
	Debug::ToggleFlag(flagName);
	return 0;
}
RegFunc1(ToggleDebugFlag, void, string, IMMEDIATE, DEV_FUNC);

shpvoid DumpDebugFlags() {
	Debug::DumpFlags();
	return 0;
}
RegFunc0(DumpDebugFlags, void, IMMEDIATE, DEV_FUNC);

shpvoid DumpLayerStack() {
	gLayerManager->DumpLayerStack();
	return 0;
}
RegFunc0(DumpLayerStack, void, IMMEDIATE, DEV_FUNC);

void LinkSheepAPI_Debug() {
	GetDebugFlag_Register();
	SetDebugFlag_Register();
	ClearDebugFlag_Register();
	ToggleDebugFlag_Register();
	DumpDebugFlags_Register();
	DumpLayerStack_Register();
}

} // namespace GK3
