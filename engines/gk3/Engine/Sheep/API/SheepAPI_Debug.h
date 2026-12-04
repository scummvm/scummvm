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

// Sheep SysFuncs related to debugging and development tools.
//
#ifndef GK3_ENGINE_SHEEP_API_SHEEPAPI_DEBUG_H
#define GK3_ENGINE_SHEEP_API_SHEEPAPI_DEBUG_H

#include "gk3/Engine/Sheep/Machine/SheepSysFunc.h"

namespace GK3 {

int GetDebugFlag(const Common::String &flagName);
shpvoid SetDebugFlag(const Common::String &flagName);
shpvoid ClearDebugFlag(const Common::String &flagName);
shpvoid ToggleDebugFlag(const Common::String &flagName);
shpvoid DumpDebugFlags();

shpvoid BindDebugKey(const Common::String &keyName, const Common::String &sheepCommand);
shpvoid UnbindDebugKey(const Common::String &keyName);

shpvoid DumpFile(const Common::String &filename);
shpvoid DumpPathFileMap();
shpvoid DumpUsedPaths();
shpvoid DumpUsedFiles();
shpvoid DumpLayerStack();    // DEV
shpvoid DumpBuildInfo();     // DEV
shpvoid DumpActionManager(); // DEV
shpvoid DumpUIStates();      // DEV

shpvoid ReportMemoryUsage();
shpvoid ReportSurfaceMemoryUsage();

shpvoid DebugBreak();     // DEV
shpvoid ThrowException(); // DEV
shpvoid Death();
shpvoid Death2();

// CONSOLE
shpvoid OpenConsole();
shpvoid CloseConsole();
shpvoid ToggleConsole();

shpvoid ClearConsoleBuffer();

shpvoid SetConsole(const Common::String &command);
shpvoid InsertConsole(const Common::String &command);
shpvoid ClearConsole();

shpvoid AddTemplate(const Common::String &templateText, const Common::String &expandedText, int removeTemplate);
shpvoid RemoveTemplate(const Common::String &templateText);

shpvoid Alias(const Common::String &alias, const Common::String &sheepCommand);
shpvoid Unalias(const Common::String &alias);

// CONSTRUCTION
shpvoid ShowConstruction(); // DEV
shpvoid HideConstruction(); // DEV

Common::String CreateCameraAngleGizmo(); // DEV
Common::String CreateCameraAngleGizmoX(float horizAngle, float vertAngle,
									   float x, float y, float z); // DEV
shpvoid ShowCameraAngleGizmo(const Common::String &cameraName);    // DEV
shpvoid HideCameraAngleGizmo(const Common::String &cameraName);    // DEV

Common::String CreatePositionGizmo();                                          // DEV
Common::String CreatePositionGizmoX(float heading, float x, float y, float z); // DEV
shpvoid ShowPositionGizmo(const Common::String &positionName);                 // DEV
shpvoid HidePositionGizmo(const Common::String &positionName);                 // DEV

shpvoid ShowWalkerBoundaryGizmo(); // DEV
shpvoid HideWalkerBoundaryGizmo(); // DEV

shpvoid SetSceneViewport(int xPercent, int yPercent, int widthPercent, int heightPercent); // DEV

shpvoid TextInspectCameraGizmo(const Common::String &cameraName); // DEV
shpvoid TextInspectCameraGizmoX(const Common::String &cameraName, int xPercent,
								int yPercent, int fontSize); // DEV

shpvoid TextInspectPositionGizmo(const Common::String &positionName); // DEV
shpvoid TextInspectPositionGizmoX(const Common::String &positionName, int xPercent,
								  int yPercent, int fontSize); // DEV

shpvoid ViewportInspectCameraGizmo(const Common::String &cameraName); // DEV
shpvoid ViewportInspectCameraGizmoX(const Common::String &cameraName, int xPercent,
									int yPercent, int widthPercent, int heightPercent); // DEV

// MISC

} // namespace GK3

#endif
