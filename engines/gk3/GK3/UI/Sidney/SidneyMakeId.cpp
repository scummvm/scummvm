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

#include "gk3/GK3/UI/Sidney/SidneyMakeId.h"

#include "gk3/Engine/ObjectModel/Actor.h"
#include "gk3/GK3/Actions/ActionManager.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Audio/Audio.h"
#include "gk3/Engine/UI/Font.h"
#include "gk3/GK3/GameProgress.h"
#include "gk3/GK3/InventoryManager.h"
#include "gk3/GK3/UI/Sidney/Components/SidneyButton.h"
#include "gk3/GK3/UI/Sidney/Components/SidneyMenuBar.h"
#include "gk3/GK3/UI/Sidney/Components/SidneyUtil.h"
#include "gk3/GK3/Scene/Scene.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/Engine/UI/UIButton.h"
#include "gk3/Engine/UI/UIImage.h"
#include "gk3/Engine/UI/UILabel.h"
#include "gk3/Engine/UI/UINineSlice.h"
#include "gk3/Engine/UI/UIUtil.h"

namespace GK3 {

void SidneyMakeId::Init(Actor* parent)
{
    // Add background. This will also be the root for this screen.
    mRoot = SidneyUtil::CreateBackground(parent);
    mRoot->SetName("MakeId");

    // Add main menu button.
    SidneyUtil::CreateMainMenuButton(mRoot, [this](){
        Hide();
    });

    // Add menu bar.
    mMenuBar.Init(mRoot, SidneyUtil::GetMakeIdLocalizer().GetText("ScreenName"));

    // The "Make ID" screen has a number of menu bar dropdowns.
    // Each dropdown corresponds to a job category, and each option is a specific job (e.g. Medical, Doctor).

    // To cut down on duplicate code, let's use a 2D vector corresponding to the job keywords used by the ID image resources.
    // This allows us to populate the dropdowns and all dropdown choices in a simple loop.
    std::vector<std::vector<std::string>> dropdownJobKeywords = {
        { "DOC", "CORONER", "BLOOD" },                      // Medical
        { "NYTIMES", "FREELANCE", "EMONTHLY", "SPORTSI" },  // Reporter
        { "ELEC", "PLUMB" },                                // Repair
        { "ENCY", "SHOES", "AUTO", "DIAPER" },              // Sales
        { "NOPD", "SECURITY" }                              // Police
    };
    for(size_t i = 0; i < dropdownJobKeywords.size(); ++i)
    {
        // Create main dropdown for this job category.
        std::string menuLocKey = "Menu" + std::to_string(i + 1) + "Name";
        mMenuBar.AddDropdown(SidneyUtil::GetMakeIdLocalizer().GetText(menuLocKey));

        // Create choices beneath this dropdown.
        for(size_t j = 0; j < dropdownJobKeywords[i].size(); ++j)
        {
            std::string choiceLocKey = "Menu" + std::to_string(i + 1) + "Item" + std::to_string(j + 1);
            std::string jobId = dropdownJobKeywords[i][j];

            // On click, we need to refresh the ID picture and the ID header text.
            mMenuBar.AddDropdownChoice(SidneyUtil::GetMakeIdLocalizer().GetText(choiceLocKey), [this, menuLocKey, choiceLocKey, jobId](){
                mJobId = jobId;
                RefreshId();
                RefreshIdHeader(menuLocKey, choiceLocKey);
            });
        }
    }

    // Create box/window for main ID making area.
    UINineSlice* idWindow = UI::CreateWidgetActor<UINineSlice>("Window", mRoot, SidneyUtil::GetGrayBoxParams(SidneyUtil::TransBgColor));
    idWindow->GetRectTransform()->SetSizeDelta(426.0f, 282.0f);
    {
        UIImage* boxHeaderDividerImage = UI::CreateWidgetActor<UIImage>("Divider", idWindow);
        boxHeaderDividerImage->SetTexture(gAssetManager.LoadAsset<Texture>("S_BOX_TOP.BMP"), true);
        boxHeaderDividerImage->GetRectTransform()->SetPivot(0.5f, 1.0f);
        boxHeaderDividerImage->GetRectTransform()->SetAnchorMin(0.0f, 1.0f);
        boxHeaderDividerImage->GetRectTransform()->SetAnchorMax(1.0f, 1.0f);
        boxHeaderDividerImage->GetRectTransform()->SetAnchoredPosition(0.0f, -17.0f);
        boxHeaderDividerImage->GetRectTransform()->SetSizeDeltaX(0.0f);

        // Add header label.
        mIdToPrintLabel = UI::CreateWidgetActor<UILabel>("IdToPrintLabel", idWindow);
        mIdToPrintLabel->SetFont(gAssetManager.LoadAsset<Font>("SID_TEXT_14.FON"));
        mIdToPrintLabel->SetText("MEDICAL ; DOCTOR");
        mIdToPrintLabel->SetHorizonalAlignment(HorizontalAlignment::Right);
        mIdToPrintLabel->SetVerticalAlignment(VerticalAlignment::Top);
        mIdToPrintLabel->SetMasked(true);

        mIdToPrintLabel->GetRectTransform()->SetAnchor(AnchorPreset::TopRight);
        mIdToPrintLabel->GetRectTransform()->SetAnchoredPosition(-8.0f, -3.0f);
        mIdToPrintLabel->GetRectTransform()->SetSizeDeltaY(14.0f);
    }

    // Add character select.
    {
        // Add framed area.
        UINineSlice* charBox = UI::CreateWidgetActor<UINineSlice>("CharacterBox", idWindow, SidneyUtil::GetGrayBoxParams(SidneyUtil::TransBgColor));
        charBox->GetRectTransform()->SetSizeDelta(76.0f, 192.0f);
        charBox->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
        charBox->GetRectTransform()->SetAnchoredPosition(22.0f, 61.0f);

        // Add header divider and "Select:" text.
        {
            UIImage* dividerImage = UI::CreateWidgetActor<UIImage>("Divider", charBox);
            dividerImage->SetTexture(gAssetManager.LoadAsset<Texture>("S_BOX_TOP.BMP"), true);
            dividerImage->GetRectTransform()->SetAnchor(AnchorPreset::TopStretch);
            dividerImage->GetRectTransform()->SetAnchoredPosition(0.0f, -17.0f);
            dividerImage->GetRectTransform()->SetSizeDeltaX(0.0f);

            UILabel* label = UI::CreateWidgetActor<UILabel>("HeaderLabel", charBox);
            label->SetFont(gAssetManager.LoadAsset<Font>("SID_TEXT_14.FON"));
            label->SetText(SidneyUtil::GetMakeIdLocalizer().GetText("Select"));
            label->SetHorizonalAlignment(HorizontalAlignment::Center);
            label->SetVerticalAlignment(VerticalAlignment::Top);
            label->SetMasked(true);

            label->GetRectTransform()->SetAnchor(AnchorPreset::Top);
            label->GetRectTransform()->SetAnchoredPosition(0.0f, -3.0f);
            label->GetRectTransform()->SetSizeDeltaY(14.0f);
        }

        // Add Gabriel button.
        {
            UIImage* buttonImage = UI::CreateWidgetActor<UIImage>("GabeButton", charBox);
            buttonImage->SetTexture(gAssetManager.LoadAsset<Texture>("GAB_MUGSHOT.BMP"), true);

            UIButton* button = buttonImage->GetOwner()->AddComponent<UIButton>();
            button->SetPressCallback([this](UIButton* button){
                mCharacterId = "GAB";
                RefreshId();
            });

            button->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
            button->GetRectTransform()->SetAnchoredPosition(4.0f, 91.0f);
        }

        // Add Grace button.
        {
            UIImage* buttonImage = UI::CreateWidgetActor<UIImage>("GraceButton", charBox);
            buttonImage->SetTexture(gAssetManager.LoadAsset<Texture>("GRA_MUGSHOT.BMP"), true);

            UIButton* button = buttonImage->GetOwner()->AddComponent<UIButton>();
            button->SetPressCallback([this](UIButton* button){
                mCharacterId = "GRA";
                RefreshId();
            });

            button->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
            button->GetRectTransform()->SetAnchoredPosition(4.0f, 6.0f);
        }
    }

    // Add ID preview window.
    {
        // The window with its border.
        UINineSlice* border = UI::CreateWidgetActor<UINineSlice>("PreviewWindow", idWindow, SidneyUtil::GetGrayBoxParams(SidneyUtil::TransBgColor));
        border->GetRectTransform()->SetSizeDelta(259.0f, 168.0f);
        border->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
        border->GetRectTransform()->SetAnchoredPosition(140.0f, 62.0f);

        // The ID image.
        mIdToPrintImage = UI::CreateWidgetActor<UIImage>("IdImage", border);
        mIdToPrintImage->SetTexture(gAssetManager.LoadAsset<Texture>("GAB_DOC.BMP"), true);
        mIdToPrintImage->GetRectTransform()->SetAnchor(AnchorPreset::Center);
        mIdToPrintImage->GetRectTransform()->SetAnchoredPosition(-0.5f, 0.0f); // small offset needed for pixel-perfect positioning
    }

    // Add the connector between the characters and the ID.
    {
        UIImage* connectorImage = UI::CreateWidgetActor<UIImage>("Connector", idWindow);
        connectorImage->SetTexture(gAssetManager.LoadAsset<Texture>("S_ID_BRACKET.BMP"), true);
        connectorImage->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
        connectorImage->GetRectTransform()->SetAnchoredPosition(96.0f, 143.0f);
    }

    // Add button to print an ID to bottom right of box.
    {
        SidneyButton* button = new SidneyButton("PrintButton", idWindow->GetOwner());
        button->SetText(SidneyUtil::GetMakeIdLocalizer().GetText("Print"));
        button->SetFont(gAssetManager.LoadAsset<Font>("SID_PDN_10_L.FON"));
        button->SetWidth(135.0f);

        button->GetRectTransform()->SetAnchor(AnchorPreset::BottomRight);
        button->GetRectTransform()->SetAnchoredPosition(-28.0f, 23.0f);

        button->SetPressCallback([this](){
            PrintId();
        });
    }

    Hide();
}

void SidneyMakeId::Show()
{
    mRoot->SetActive(true);
}

void SidneyMakeId::Hide()
{
    mRoot->SetActive(false);
}

void SidneyMakeId::OnUpdate(float deltaTime)
{
    if(!mRoot->IsActive()) { return; }
    mMenuBar.Update();
}

void SidneyMakeId::RefreshIdHeader(const std::string& category, const std::string& job)
{
    mIdToPrintLabel->SetText(SidneyUtil::GetMakeIdLocalizer().GetText(category) + " ; " +
                             SidneyUtil::GetMakeIdLocalizer().GetText(job));
}

void SidneyMakeId::RefreshId()
{
    mIdToPrintImage->SetTexture(gAssetManager.LoadAsset<Texture>(mCharacterId + "_" + mJobId + ".BMP"));
}

void SidneyMakeId::PrintId()
{
    // Printing IDs is only allowed during Day 2, 2PM timeblock.
    if(gGameProgress.GetTimeblock() != Timeblock("202P"))
    {
        // Gabe/Grace say "I don't need to a fake ID".
        if(StringUtil::EqualsIgnoreCase(Scene::GetEgoName(), "Gabriel"))
        {
            gActionManager.ExecuteSheepAction("wait StartDialogue(\"02O8G5FVU1\", 1)");
        }
        else
        {
            gActionManager.ExecuteSheepAction("wait StartDialogue(\"02O8G5FZ51\", 1)");
        }
    }
    else
    {
        // Day 2, 2PM: Gabe needs to print a fake ID to get into Chateau de Serras.
        // This is the ONLY time a fake ID is needed in the entire game!

        // First, if trying to print a Grace ID, Gabe will protest...because the picture is wrong.
        if(mCharacterId == "GRA")
        {
            // "Uh duh, what's wrong with this picture?"
            gActionManager.ExecuteSheepAction("wait StartDialogue(\"02O8G5F961\", 1)");
        }
        else
        {
            // Gabe is pretty picky about which IDs he's willing to print.
            // He refuses to print most IDs, with only a subset actually being printable.
            if(mJobId == "DOC" || mJobId == "CORONER" || mJobId == "ELEC" || mJobId == "PLUMB" ||
               mJobId == "ENCY" || mJobId == "SHOES" || mJobId == "NOPD" || mJobId == "SECURITY")
            {
                // "I don't think this ID will get me into a vineyard..."
                gActionManager.ExecuteSheepAction("wait StartDialogue(\"02O8G5F1K1\", 1)");
            }
            else if(mJobId == "EMONTHLY" || mJobId == "SPORTSI")
            {
                // "A reporter's good, but I don't think they'd be interested in this magazine."
                gActionManager.ExecuteSheepAction("wait StartDialogue(\"02O8G5FNV1\", 1)");
            }
            else
            {
                // Gabe either enthusiastically says "That should work!" or "Might provoke an interesting response."
                const char* kThatShouldWorkVO = "wait StartDialogue(\"02O8G5F772\", 1)";
                const char* kInterestingResponseVO = "wait StartDialogue(\"02O8G5FQ21\", 1)";

                // Figure out inventory item for printed ID.
                // Also which VO to play when printing.
                std::string invItemName;
                std::string vo;
                if(mJobId == "NYTIMES")
                {
                    invItemName = "FAKE_ID_NYT_REP";
                    vo = kThatShouldWorkVO;
                }
                else if(mJobId == "FREELANCE")
                {
                    invItemName = "FAKE_ID_REPORTER";
                    vo = kThatShouldWorkVO;
                }
                else if(mJobId == "BLOOD")
                {
                    invItemName = "FAKE_ID_BLOODBANK";
                    vo = kInterestingResponseVO;
                }
                else if(mJobId == "AUTO")
                {
                    invItemName = "FAKE_ID_CAR";
                    vo = kInterestingResponseVO;
                }
                else if(mJobId == "DIAPER")
                {
                    invItemName = "FAKE_ID_DIAPERS";
                    vo = kInterestingResponseVO;
                }

                // If we already printed this, we don't print it again.
                if(gInventoryManager.HasInventoryItem(invItemName))
                {
                    // "I already have it."
                    gActionManager.ExecuteSheepAction("wait StartDialogue(\"0XF724XBL1\", 1)");
                }
                else
                {
                    // Play VO for printing this ID.
                    gActionManager.ExecuteSheepAction(vo);

                    // Play a print SFX.
                    gAudioManager.PlaySFX(gAssetManager.LoadAsset<Audio>("SIDPRINTID.WAV", AssetScope::Scene));

                    // Grant the inventory item.
                    gInventoryManager.AddInventoryItem(invItemName);
                }

                // If we printed the correct ID, grant some score.
                if(vo == kThatShouldWorkVO)
                {
                    gGameProgress.ChangeScore("e_sidney_makeid_print");
                }
            }
        }
    }
}

} // namespace GK3
