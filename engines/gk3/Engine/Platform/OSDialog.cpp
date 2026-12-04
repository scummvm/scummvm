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

#include "gk3/Engine/Platform/OSDialog.h"

#include <SDL_messagebox.h>

#include "BuildEnv.h"
#include "gk3/Engine/Util/Log.h"

namespace GK3 {

namespace
{
    Uint32 MessageBoxTypeToSDLFlag(OSDialogType type)
    {
        if(type == OSDIALOG_INFO)
        {
            return SDL_MESSAGEBOX_INFORMATION;
        }
        else if(type == OSDIALOG_WARNING)
        {
            return SDL_MESSAGEBOX_WARNING;
        }
        return SDL_MESSAGEBOX_ERROR;
    }
}

void OSDialog::Ok(OSDialogType type, const std::string& message)
{
    Ok(type, APPLICATION_NAME, message);
}

void OSDialog::Ok(OSDialogType type, const std::string& title, const std::string& message)
{
    int result = SDL_ShowSimpleMessageBox(MessageBoxTypeToSDLFlag(type),
                                          title.c_str(),
                                          message.c_str(),
                                          nullptr);
    if(result != 0)
    {
        Logf("Failed to show message box with error: %s", SDL_GetError());
    }
}

bool OSDialog::YesNo(OSDialogType type, const std::string& message)
{
    return YesNo(type, APPLICATION_NAME, message);
}

bool OSDialog::YesNo(OSDialogType type, const std::string& title, const std::string& message)
{
    return YesNo(type, title, message, "Yes", "No");
}

bool OSDialog::YesNo(OSDialogType type, const std::string& title, const std::string& message, const std::string& leftButtonText, const std::string& rightButtonText)
{
    SDL_MessageBoxData messageBoxData { };
    messageBoxData.flags = MessageBoxTypeToSDLFlag(type);
    messageBoxData.title = title.c_str();
    messageBoxData.message = message.c_str();
    messageBoxData.numbuttons = 2;

    SDL_MessageBoxButtonData buttons[2] = { { 0 } };
    buttons[1].buttonid = 1;
    buttons[1].text = leftButtonText.c_str();
    buttons[0].buttonid = 0;
    buttons[0].text = rightButtonText.c_str();
    messageBoxData.buttons = buttons;

    int buttonIdPressed = 0;
    int result = SDL_ShowMessageBox(&messageBoxData, &buttonIdPressed);
    if(result != 0)
    {
        Logf("Failed to show message box with error: %s", SDL_GetError());
        return false;
    }
    return buttonIdPressed == 1;
}

} // namespace GK3
