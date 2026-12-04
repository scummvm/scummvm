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

// UI that shows options during gameplay.
// Appears on right-click and shows buttons for inventory, options, quit, etc.
//
#ifndef GK3_GK3_UI_OPTIONBAR_H
#define GK3_GK3_UI_OPTIONBAR_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include <string>
#include <unordered_map>

#include "gk3/Engine/IO/Ini/IniReader.h"

namespace GK3 {

class RectTransform;
class UIButton;
class UIDropdown;
class UILabel;
class UISlider;
class UIToggle;

class OptionBar : public Actor
{
public:
    OptionBar();

    void Show();
    void Hide();

    bool CanShow() const;

protected:
    void OnUpdate(float deltaTime) override;

private:
    // A large clickable area behind the action bar that stops scene interaction while visible.
    UIButton* mSceneBlockerButton = nullptr;

    // Main section.
    RectTransform* mOptionBarRoot = nullptr;
    UILabel* mScoreLabel = nullptr;
    UIButton* mActiveInventoryItemButton = nullptr;

    // The primary buttons on the option bar - these appear in a row near the top and provide access to subsections.
    UIButton* mInventoryButton = nullptr;
    UIButton* mHintButton = nullptr;
    UIButton* mCamerasButton = nullptr;
    UIButton* mCinematicsOffButton = nullptr;
    UIButton* mCinematicsOnButton = nullptr;
    UIButton* mHelpButton = nullptr;
    UIButton* mOptionsButton = nullptr;

    // In one rare occasion, this button replaces the "hint" button so that you can radio Grace instead.
    UIButton* mRadioButton = nullptr;

    // In some occasions, these buttons replace the inventory button.
    // When in the inventory screen, the "exit inventory screen" button is used instead.
    // When in certain examine/gadget interfaces, the "exit current screen" button is used instead.
    UIButton* mExitInventoryButton = nullptr;
    UIButton* mExitScreenButton = nullptr;

    // Camera section.
    Actor* mCamerasSection = nullptr;

    // Options section.
    Actor* mOptionsSection = nullptr;
    UISlider* mGlobalVolumeSlider = nullptr;

    // Advanced Options section.
    Actor* mAdvancedOptionsSection = nullptr;

    // Sound Options section.
    Actor* mSoundOptionsSection = nullptr;
    UIToggle* mGlobalMuteToggle = nullptr;
    UIToggle* mSfxMuteToggle = nullptr;
    UIToggle* mVoMuteToggle = nullptr;
    UIToggle* mMusicMuteToggle = nullptr;

    UISlider* mGlobalVolumeSliderSecondary = nullptr;
    UISlider* mSfxVolumeSlider = nullptr;
    UISlider* mVoVolumeSlider = nullptr;
    UISlider* mMusicVolumeSlider = nullptr;

    // Graphics Options section.
    Actor* mGraphicOptionsSection = nullptr;
    UIDropdown* mResolutionDropdown = nullptr;

    // Advanced Graphics Options section.
    Actor* mAdvancedGraphicOptionsSection = nullptr;
    UIToggle* mMipmapsToggle = nullptr;
    UIToggle* mTrilinearFilteringToggle = nullptr;

    // Game Options section.
    Actor* mGameOptionsSection = nullptr;
    UIToggle* mCameraGlideToggle = nullptr;
    UIToggle* mCaptionsToggle = nullptr;

    // A "more options" button, which exposes additional options that weren't in the original game.
    UIButton* mMoreOptionsButton = nullptr;

    void KeepOnScreen();

    void CreateMainSection(std::unordered_map<std::string, IniKeyValue>& config);
    void CreateCamerasSection(std::unordered_map<std::string, IniKeyValue>& config);
    void CreateOptionsSection(std::unordered_map<std::string, IniKeyValue>& config);
    void CreateAdvancedOptionsSection(std::unordered_map<std::string, IniKeyValue>& config);
    void CreateSoundOptionsSection(std::unordered_map<std::string, IniKeyValue>& config);
    void CreateGraphicOptionsSection(std::unordered_map<std::string, IniKeyValue>& config);
    void CreateAdvancedGraphicOptionsSection(std::unordered_map<std::string, IniKeyValue>& config);
    void CreateGameOptionsSection(std::unordered_map<std::string, IniKeyValue>& config);

    void OnRadioButtonPressed();

    void OnCinematicsButtonPressed(UIButton* button);
    void RefreshCinematicsButtonState();

    void OnSoundOptionsButtonPressed(UIButton* button);
    void OnGlobalVolumeSliderValueChanged(float value);

    void OnGraphicsOptionsButtonPressed(UIButton* button);

    void OnGameOptionsButtonPressed(UIButton* button);
};

} // namespace GK3

#endif
