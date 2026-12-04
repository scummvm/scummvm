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

// Sheep SysFuncs related to dialogue and voice-overs.
//
#ifndef GK3_ENGINE_SHEEP_API_SHEEPAPI_DIALOGUE_H
#define GK3_ENGINE_SHEEP_API_SHEEPAPI_DIALOGUE_H

#include "gk3/Engine/Sheep/Machine/SheepSysFunc.h"

namespace GK3 {

// VO & TALKING
shpvoid StartVoiceOver(const std::string &dialogueName, int numLines); // WAIT
shpvoid StartYak(const std::string &yakAnimName);                      // WAIT, DEV

// DIALOGUE/CONVERSATIONS
shpvoid StartDialogue(const std::string &dialogueName, int numLines);          // WAIT
shpvoid StartDialogueNoFidgets(const std::string &dialogueName, int numLines); // WAIT
shpvoid ContinueDialogue(int numLines);                                        // WAIT
shpvoid ContinueDialogueNoFidgets(int numLines);                               // WAIT

shpvoid SetDefaultDialogueCamera(const std::string &cameraName);
shpvoid ClearDefaultDialogueCamera();

shpvoid SetDialogueCameras();
shpvoid ClearDialogueCameras();

shpvoid SetConversation(const std::string &conversationName); // WAIT
shpvoid EndConversation();                                    // WAIT

// CAPTIONS
shpvoid AddCaptionDefault(const std::string &captionText);
shpvoid AddCaptionEgo(const std::string &captionText);
shpvoid AddCaptionVoiceOver(const std::string &captionText);
shpvoid ClearCaptionText(); // DEV

} // namespace GK3

#endif
