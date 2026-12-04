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

// Registers every SysFunc. Each SheepAPI file defines its SysFuncs with RegFuncN and lists the generated
// name_Register() calls in its LinkSheepAPI_X(); this calls them all. Safe to call more than once.
void LinkSheepAPI();

shpvoid Call(const Common::String &functionName);                                           // WAIT
shpvoid CallDefaultSheep(const Common::String &sheepFileName);                              // WAIT
shpvoid CallSheep(const Common::String &sheepFileName, const Common::String &functionName); // WAIT

shpvoid CallGlobal(const Common::String &functionName);                                           // WAIT
shpvoid CallGlobalSheep(const Common::String &sheepFileName, const Common::String &functionName); // WAIT

shpvoid CallIndexedSheep(const Common::String &sheepFileName, int sheepIndex, const Common::String &functionName); // DEV, WAIT

shpvoid CompileSheep(const Common::String &sheepFileName);

shpvoid SetGlobalSheep();
shpvoid SetTopSheep();

shpvoid NukeAllSheep();                             // DEV
shpvoid NukeSheep(const Common::String &sheepName); // DEV

shpvoid EnableSheepCaching();         // DEV
shpvoid DisableSheepCaching();        // DEV
shpvoid DisableCurrentSheepCaching(); // DEV

Common::String GetCurrentSheepFunction();
Common::String GetCurrentSheepName();

shpvoid ExecCommand(const Common::String &sheepCommand); // DEV, WAIT
shpvoid FindCommand(const Common::String &commandGuess); // DEV
shpvoid HelpCommand(const Common::String &commandName);  // DEV

shpvoid DumpActiveSheepObjects();                      // DEV
shpvoid DumpActiveSheepThreads();                      // DEV
shpvoid DumpCommands();                                // DEV
shpvoid DumpRawSheep(const Common::String &sheepName); // DEV
shpvoid DumpSheepEngine();                             // DEV

} // namespace GK3

#endif
