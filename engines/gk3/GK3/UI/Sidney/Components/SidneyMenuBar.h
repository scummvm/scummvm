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

// The menu bar that appears at the top of each subscreen.
// Sometimes has buttons or dropdown menus.
//
#ifndef GK3_GK3_UI_SIDNEY_COMPONENTS_SIDNEYMENUBAR_H
#define GK3_GK3_UI_SIDNEY_COMPONENTS_SIDNEYMENUBAR_H

#include <functional>
#include <string>
#include <vector>

namespace GK3 {

class Actor;
class Font;
class SidneyButton;
class Texture;
class UIButton;
class UIImage;
class UILabel;

class SidneyMenuBar
{
public:
    void Init(Actor* parent, const std::string& label);
    void Update();

    void SetInteractive(bool interactive) { mInteractive = interactive; }

    // Dropdowns
    void SetFirstDropdownPosition(float position);
    void SetDropdownSpacing(float spacing);
    void AddDropdown(const std::string& label);
    void SetDropdownEnabled(size_t index, bool enabled);

    // Dropdown choices
    void AddDropdownChoice(const std::string& label, const std::function<void()>& pressCallback);
    void AddDropdownChoice(size_t dropdownIndex, const std::string& label, const std::function<void()>& pressCallback);
    void AddDropdownChoiceSeparator();
    void SetDropdownChoiceEnabled(size_t dropdownIndex, size_t choiceIndex, bool enabled);
    void ClearDropdownChoices(size_t dropdownIndex);
    size_t GetDropdownChoiceCount(size_t dropdownIndex) const { return mDropdowns[dropdownIndex].options.size(); }

private:
    // The root of the menu bar hierarchy.
    Actor* mRoot = nullptr;

    // Is the user allowed to interact with the menu bar right now?
    bool mInteractive = true;

    // For placing dropdowns: the next dropdown position, and the desired dropdown spacing.
    // Modifying these while adding dropdowns allows pretty flexible placement.
    float mDropdownSpacing = 15.0f;
    float mNextDropdownPosition = 14.0f;

    // Represents dropdown menus on the menu bar.
    // Hovering an item shows the nested choices. Each choice can be clicked.
    struct Dropdown
    {
        bool enabled = true;

        UIButton* rootButton = nullptr;
        UILabel* rootLabel = nullptr;
        UIImage* rootArrow = nullptr;

        // The background behind the dropdown - most visible if a separator is used.
        UIButton* background = nullptr;

        // The next choice's y-pos, if another one is added.
        float nextChoiceYPos = 0.0f;

        std::vector<SidneyButton*> options;
    };
    std::vector<Dropdown> mDropdowns;

    // Fonts for enabled vs. disabled dropdowns.
    Font* mDropdownFont = nullptr;
    Font* mDropdownDisabledFont = nullptr;

    // Arrow texture for enabled vs. disabled dropdowns.
    Texture* mDropdownArrowTexture = nullptr;
    Texture* mDropdownDisabledArrowTexture = nullptr;
};

} // namespace GK3

#endif
