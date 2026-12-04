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

// This screen displays some help info about the controls for the game.
//
#ifndef GK3_GK3_UI_HELPSCREEN_H
#define GK3_GK3_UI_HELPSCREEN_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include <string>
#include <vector>

#include "gk3/GK3/Layers/LayerManager.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "Vector2.h"

namespace GK3 {

class Font;
class Texture;
class UIButton;
class UIImage;
class UILabel;
class UINineSlice;

class HelpScreen : public Actor
{
public:
    HelpScreen();

    void Show();
    void Hide();

private:
    Layer mLayer;

    // The box containing the help contents.
    UINineSlice* mBox = nullptr;

    // The title label for the current page.
    UILabel* mTitleLabel = nullptr;

    // Buttons for changing the current page.
    UIButton* mPrevButton = nullptr;
    UIButton* mNextButton = nullptr;

    // Button to exit the help screen.
    UIButton* mExitButton = nullptr;

    // This screen recycles three different types of labels/images to create each page.
    // Created instances of each type are stored in these lists.
    std::vector<UILabel*> mKeyLabels;
    std::vector<UILabel*> mUseLabels;
    std::vector<UIImage*> mImages;

    // Fonts used for key/use labels respectively.
    Font* mKeyFont = nullptr;
    Font* mUseFont = nullptr;

    // The help screen displays a series of pages, with each page divided into sections.
    // Essentially a data-driven way to display a bunch of text/images.
    struct Section
    {
        // Position on containing page.
        Vector2 position;

        // Width (controls text wrapping for key code and use text).
        float width = 0.0f;

        // An action identifier (e.g. "Inventory" that maps to a specific key on the keyboard).
        std::string actionId;

        // Instruction text explaining what an action does.
        std::string useText;

        // Alternatively, a texture might be displayed instead of text.
        Texture* texture = nullptr;
    };
    struct Page
    {
        // The page size.
        Vector2 size;

        // The page title.
        std::string title;

        // Positions for next/prev/exit buttons.
        Vector2 nextButtonPosition;
        Vector2 prevButtonPosition;
        Vector2 exitButtonPosition;

        // The sections that make up the page.
        std::string_map_ci<Section> sections;
    };

    // The pages, in order.
    std::vector<Page> mPages;

    // The page current being shown.
    int mPageIndex = 0;

    void SetPage(int pageIndex);
    void PreviousPage();
    void NextPage();

    std::string ActionIdToKey(const std::string& actionId);
};

} // namespace GK3

#endif
