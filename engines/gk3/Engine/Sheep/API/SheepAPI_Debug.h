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

int GetDebugFlag(const std::string& flagName);
shpvoid SetDebugFlag(const std::string& flagName);
shpvoid ClearDebugFlag(const std::string& flagName);
shpvoid ToggleDebugFlag(const std::string& flagName);
shpvoid DumpDebugFlags();

shpvoid BindDebugKey(const std::string& keyName, const std::string& sheepCommand);
shpvoid UnbindDebugKey(const std::string& keyName);

shpvoid DumpFile(const std::string& filename);
shpvoid DumpPathFileMap();
shpvoid DumpUsedPaths();
shpvoid DumpUsedFiles();
shpvoid DumpLayerStack(); // DEV
shpvoid DumpBuildInfo(); // DEV
shpvoid DumpActionManager(); // DEV
shpvoid DumpUIStates(); // DEV

shpvoid ReportMemoryUsage();
shpvoid ReportSurfaceMemoryUsage();

shpvoid DebugBreak(); // DEV
shpvoid ThrowException(); // DEV
shpvoid Death();
shpvoid Death2();

// CONSOLE
shpvoid OpenConsole();
shpvoid CloseConsole();
shpvoid ToggleConsole();

shpvoid ClearConsoleBuffer();

shpvoid SetConsole(const std::string& command);
shpvoid InsertConsole(const std::string& command);
shpvoid ClearConsole();

shpvoid AddTemplate(const std::string& templateText, const std::string& expandedText, int removeTemplate);
shpvoid RemoveTemplate(const std::string& templateText);

shpvoid Alias(const std::string& alias, const std::string& sheepCommand);
shpvoid Unalias(const std::string& alias);

// CONSTRUCTION
shpvoid ShowConstruction(); // DEV
shpvoid HideConstruction(); // DEV

std::string CreateCameraAngleGizmo(); // DEV
std::string CreateCameraAngleGizmoX(float horizAngle, float vertAngle,
                                    float x, float y, float z); // DEV
shpvoid ShowCameraAngleGizmo(const std::string& cameraName); // DEV
shpvoid HideCameraAngleGizmo(const std::string& cameraName); // DEV

std::string CreatePositionGizmo(); // DEV
std::string CreatePositionGizmoX(float heading, float x, float y, float z); // DEV
shpvoid ShowPositionGizmo(const std::string& positionName); // DEV
shpvoid HidePositionGizmo(const std::string& positionName); // DEV

shpvoid ShowWalkerBoundaryGizmo(); // DEV
shpvoid HideWalkerBoundaryGizmo(); // DEV

shpvoid SetSceneViewport(int xPercent, int yPercent, int widthPercent, int heightPercent); // DEV

shpvoid TextInspectCameraGizmo(const std::string& cameraName); // DEV
shpvoid TextInspectCameraGizmoX(const std::string& cameraName, int xPercent,
                                int yPercent, int fontSize); // DEV

shpvoid TextInspectPositionGizmo(const std::string& positionName); // DEV
shpvoid TextInspectPositionGizmoX(const std::string& positionName, int xPercent,
                                  int yPercent, int fontSize); // DEV

shpvoid ViewportInspectCameraGizmo(const std::string& cameraName); // DEV
shpvoid ViewportInspectCameraGizmoX(const std::string& cameraName, int xPercent,
                                    int yPercent, int widthPercent, int heightPercent); // DEV

// MISC

} // namespace GK3

#endif
