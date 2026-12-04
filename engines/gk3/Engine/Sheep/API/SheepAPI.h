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

// Core Sheep SysFuncs for manipulating the Sheep system itself.
//
#ifndef GK3_ENGINE_SHEEP_API_SHEEPAPI_H
#define GK3_ENGINE_SHEEP_API_SHEEPAPI_H

#include "gk3/Engine/Sheep/SheepScript.h"
#include "gk3/Engine/Sheep/Machine/SheepSysFunc.h"

#include "gk3/Engine/Sheep/API/SheepAPI_Actors.h"
#include "gk3/Engine/Sheep/API/SheepAPI_Animation.h"
#include "gk3/Engine/Sheep/API/SheepAPI_Assets.h"
#include "gk3/Engine/Sheep/API/SheepAPI_Camera.h"
#include "gk3/Engine/Sheep/API/SheepAPI_Debug.h"
#include "gk3/Engine/Sheep/API/SheepAPI_Dialogue.h"
#include "gk3/Engine/Sheep/API/SheepAPI_GameLogic.h"
#include "gk3/Engine/Sheep/API/SheepAPI_GK3.h"
#include "gk3/Engine/Sheep/API/SheepAPI_Inventory.h"
#include "gk3/Engine/Sheep/API/SheepAPI_LocTime.h"
#include "gk3/Engine/Sheep/API/SheepAPI_Rendering.h"
#include "gk3/Engine/Sheep/API/SheepAPI_Reports.h"
#include "gk3/Engine/Sheep/API/SheepAPI_Scene.h"
#include "gk3/Engine/Sheep/API/SheepAPI_Sound.h"

namespace GK3 {

shpvoid Call(const std::string &functionName);                                        // WAIT
shpvoid CallDefaultSheep(const std::string &sheepFileName);                           // WAIT
shpvoid CallSheep(const std::string &sheepFileName, const std::string &functionName); // WAIT

shpvoid CallGlobal(const std::string &functionName);                                        // WAIT
shpvoid CallGlobalSheep(const std::string &sheepFileName, const std::string &functionName); // WAIT

shpvoid CallIndexedSheep(const std::string &sheepFileName, int sheepIndex, const std::string &functionName); // DEV, WAIT

shpvoid CompileSheep(const std::string &sheepFileName);

shpvoid SetGlobalSheep();
shpvoid SetTopSheep();

shpvoid NukeAllSheep();                          // DEV
shpvoid NukeSheep(const std::string &sheepName); // DEV

shpvoid EnableSheepCaching();         // DEV
shpvoid DisableSheepCaching();        // DEV
shpvoid DisableCurrentSheepCaching(); // DEV

std::string GetCurrentSheepFunction();
std::string GetCurrentSheepName();

shpvoid ExecCommand(const std::string &sheepCommand); // DEV, WAIT
shpvoid FindCommand(const std::string &commandGuess); // DEV
shpvoid HelpCommand(const std::string &commandName);  // DEV

shpvoid DumpActiveSheepObjects();                   // DEV
shpvoid DumpActiveSheepThreads();                   // DEV
shpvoid DumpCommands();                             // DEV
shpvoid DumpRawSheep(const std::string &sheepName); // DEV
shpvoid DumpSheepEngine();                          // DEV

} // namespace GK3

#endif
