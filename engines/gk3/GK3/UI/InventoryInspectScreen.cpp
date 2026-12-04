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

#include "gk3/GK3/UI/InventoryInspectScreen.h"

#include "gk3/GK3/Actions/ActionBar.h"
#include "gk3/GK3/Actions/ActionManager.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/GK3/GameProgress.h"
#include "gk3/Engine/GEngine.h"
#include "gk3/GK3/UI/GK3UI.h"
#include "gk3/Engine/Input/InputManager.h"
#include "gk3/GK3/InventoryManager.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/Engine/UI/UIButton.h"
#include "gk3/Engine/UI/UIUtil.h"

namespace GK3 {

InventoryInspectScreen::InventoryInspectScreen() : Actor("InventoryInspectScreen", TransformType::RectTransform),
    mLayer("CloseUpLayer")
{
    // Inventory overrides SFX/VO, but continues ambient audio from scene.
    mLayer.OverrideAudioState(true, true, false);

    // Add canvas to render UI elements.
    UI::AddCanvas(this, 6, Color32::Black);

    // Create closeup image. It's just positioned at center of screen, which is default.
    mCloseupImage = UI::CreateWidgetActor<UIButton>("CloseupButton", this);

    // Create extra LSR buttons, which are only used by the LSR inventory item.
    {
        for(int i = 0; i < 3; ++i)
        {
            mLSRButtons[i] = UI::CreateWidgetActor<UIButton>("LsrStanza" + std::to_string(i), mCloseupImage);
            mLSRButtons[i]->SetEnabled(false);
            mLSRButtons[i]->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
        }
    }

    // Add exit button to bottom-left corner of screen.
    // Do this AFTER creating closeup image, so the exit button renders above it.
    {
        UIButton* exitButton = UI::CreateWidgetActor<UIButton>("ExitButton", this);
        exitButton->SetUpTexture(gAssetManager.LoadAsset<Texture>("EXITN.BMP"));
        exitButton->SetDownTexture(gAssetManager.LoadAsset<Texture>("EXITD.BMP"));
        exitButton->SetHoverTexture(gAssetManager.LoadAsset<Texture>("EXITHOV.BMP"));
        exitButton->SetDisabledTexture(gAssetManager.LoadAsset<Texture>("EXITDIS.BMP"));
        exitButton->SetPressCallback([this](UIButton* button){
            Hide();
        });
        exitButton->SetTooltipText("closeupexit");

        exitButton->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
        exitButton->GetRectTransform()->SetAnchoredPosition(10.0f, 10.0f);
        mExitButton = exitButton;
    }

    // Hide by default.
    SetActive(false);
}

void InventoryInspectScreen::Show(const std::string& itemName)
{
    gLayerManager.PushLayer(&mLayer);

    // Save item name.
    mInspectItemName = itemName;

    // Keep track of whether this is an item in our inventory or not.
    mInspectingItemFromInventory = gInventoryManager.HasInventoryItem(itemName);

    // If we're viewing LSR, we have to do some special stuff.
    if(IsLSR())
    {
        // Figure out which page we should view initially. This depends on what part you're on.
        if(gGameProgress.GetFlag("Ophiuchus"))
        {
            mLSRPage = 6;
        }
        else if(gGameProgress.GetFlag("Libra"))
        {
            mLSRPage = 5;
        }
        else if(gGameProgress.GetFlag("Leo"))
        {
            mLSRPage = 4;
        }
        else if(gGameProgress.GetFlag("Taurus"))
        {
            mLSRPage = 3;
        }
        else if(gGameProgress.GetFlag("Pisces"))
        {
            mLSRPage = 2;
        }
        else
        {
            mLSRPage = 1;
        }
        InitLSR();
    }
    else
    {
        // Set closeup image.
        mCloseupImage->SetUpTexture(gInventoryManager.GetInventoryItemCloseupTexture(itemName));

        // Set press callback.
        mCloseupImage->SetPressCallback([this](UIButton* button){
            OnClicked(mInspectItemName);
        });

        // Hide LSR buttons.
        for(int i = 0; i < 3; ++i)
        {
            mLSRButtons[i]->SetEnabled(false);
        }
    }

    // Actually show the stuff!
    SetActive(true);
}

void InventoryInspectScreen::Hide()
{
    if(!IsActive()) { return; }
    SetActive(false);
    gLayerManager.PopLayer(&mLayer);
}

bool InventoryInspectScreen::IsShowing() const
{
    return gLayerManager.IsTopLayer(&mLayer);
}

void InventoryInspectScreen::TurnLSRPageLeft()
{
    if(IsLSR())
    {
        --mLSRPage;
        if(mLSRPage < 1) { mLSRPage = 1; }
        InitLSR();
    }
}

void InventoryInspectScreen::TurnLSRPageRight()
{
    if(IsLSR())
    {
        ++mLSRPage;
        if(mLSRPage > 6) { mLSRPage = 6; }
        InitLSR();
    }
}

void InventoryInspectScreen::OnUpdate(float deltaTime)
{
    // Escape key is a shortcut to exit. But be sure this screen's on the top of all others and no action is playing.
    if(gGK3UI.CanExitScreen(mLayer) && gInputManager.IsKeyLeadingEdge(SDL_SCANCODE_ESCAPE))
    {
        mExitButton->AnimatePress();
    }
}

void InventoryInspectScreen::OnClicked(const std::string& noun)
{
    // In demo mode, the inventory inspect screen is "misused" to show some placards to the player explaining what the game is about.
    // In this context, clicking each item just goes to the next one with the TURN_RIGHT action.
    if(IsDemoIntro())
    {
        gActionManager.ExecuteAction(noun, "TURN_RIGHT");
        return;
    }

    // Show the action bar for this noun.
    gActionManager.ShowActionBar(noun, true, [this, noun](const Action* action){

        // Perform the action.
        gActionManager.ExecuteAction(action, [this, noun](const Action* action){

            // If we interacted with an item from our inventory, and it's not in our inventory after, hide this screen.
            // In some rare cases (ex: eating a candy), the item no longer exists, so we should close this screen.
            if(StringUtil::EqualsIgnoreCase(noun, mInspectItemName))
            {
                bool isInInventory = gLayerManager.IsLayerInStack("InventoryLayer");
                if(isInInventory && mInspectingItemFromInventory && !gInventoryManager.HasInventoryItem(mInspectItemName))
                {
                    Hide();
                }
            }
        });
    });

    // A "PICKUP" action should appear after the "LOOK" action (or at the front if no "LOOK" action exists).
    // This allows the player to make this the active inventory item, even from the closeup view.
    ActionBar* actionBar = gActionManager.GetActionBar();
    if(!actionBar->HasVerb("PICKUP") && gInventoryManager.HasInventoryItem(mInspectItemName))
    {
        actionBar->AddVerbAtIndex("PICKUP", actionBar->GetVerbIndex("LOOK") + 1, [this](){
            gInventoryManager.SetActiveInventoryItem(mInspectItemName);
        });
    }

    // Since we're showing the close-up, add INSPECT_UNDO to back out of the close-up. Also always at the front.
    if(!actionBar->HasVerb("INSPECT_UNDO"))
    {
        actionBar->AddVerbToFront("INSPECT_UNDO", [](){
            gInventoryManager.InventoryUninspect();
        });
    }

    // When the inspect screen is not showing from the inventory screen, we shouldn't show the SCANNER verb action.
    if(!gLayerManager.IsLayerInStack("InventoryLayer"))
    {
        actionBar->RemoveVerb("SCANNER");
    }
}

bool InventoryInspectScreen::IsDemoIntro() const
{
    return GEngine::Instance()->IsDemoMode() && StringUtil::StartsWithIgnoreCase(mInspectItemName, "MS3I");
}

bool InventoryInspectScreen::IsLSR() const
{
    return StringUtil::EqualsIgnoreCase(mInspectItemName, "LSR");
}

void InventoryInspectScreen::InitLSR()
{
    // Set main image based on current page of LSR.
    mCloseupImage->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG" + std::to_string(mLSRPage) + "_BASE.BMP"));

    // Closeup image doesn't have a press callback in this case. You have to click on the individual sections.
    mCloseupImage->SetPressCallback(nullptr);

    // Show appropriate buttons for each section.
    if(mLSRPage == 1)
    {
        bool finishedAquarius = gGameProgress.GetFlag("Aquarius");
        bool finishedPisces = gGameProgress.GetFlag("Pisces");

        // Because Aquarius is the first one, it's only got two states: finished or in-progress.
        mLSRButtons[0]->SetEnabled(true);
        mLSRButtons[0]->GetRectTransform()->SetAnchoredPosition(150.0f, 188.0f);
        if(finishedAquarius)
        {
            mLSRButtons[0]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG1_AQU_FIN.BMP"));
        }
        else
        {
            mLSRButtons[0]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG1_AQU_LIT.BMP"));
        }
        mLSRButtons[0]->SetPressCallback([this](UIButton* button){
            OnClicked("LSR_AQUARIUS");
        });

        // Pisces can be unstarted, in-progress, or finished.
        mLSRButtons[1]->SetEnabled(true);
        mLSRButtons[1]->GetRectTransform()->SetAnchoredPosition(150.0f, 12.0f);
        mLSRButtons[1]->GetRectTransform()->SetSizeDelta(307.0f, 178.0f);
        if(!finishedAquarius) // Unstarted
        {
            mLSRButtons[1]->SetUpTexture(nullptr, Color32::Clear);
        }
        else if(finishedAquarius && !finishedPisces) // In-Progress
        {
            mLSRButtons[1]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG1_PIS_LIT.BMP"));
        }
        else // Finished
        {
            mLSRButtons[1]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG1_PIS_FIN.BMP"));
        }
        mLSRButtons[1]->SetPressCallback([this](UIButton* button){
            OnClicked("LSR_PISCES");
        });

        // Third button is unused (there's only two sections on this page).
        mLSRButtons[2]->SetEnabled(false);
    }
    else if(mLSRPage == 2)
    {
        bool finishedPisces = gGameProgress.GetFlag("Pisces");
        bool finishedAries = gGameProgress.GetFlag("Aries");
        bool finishedTaurus = gGameProgress.GetFlag("Taurus");

        // Aries can be unstarted, in-progress, or finished.
        mLSRButtons[0]->SetEnabled(true);
        mLSRButtons[0]->GetRectTransform()->SetAnchoredPosition(165.0f, 217.0f);
        mLSRButtons[0]->GetRectTransform()->SetSizeDelta(294.0f, 172.0f);
        if(!finishedPisces) // Unstarted
        {
            mLSRButtons[0]->SetUpTexture(nullptr, Color32::Clear);
        }
        else if(finishedPisces && !finishedAries) // In-Progress
        {
            mLSRButtons[0]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG2_ARI_LIT.BMP"));
        }
        else // Finished
        {
            mLSRButtons[0]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG2_ARI_FIN.BMP"));
        }
        mLSRButtons[0]->SetPressCallback([this](UIButton* button){
            OnClicked("LSR_ARIES");
        });

        // Taurus can be unstarted, in-progress, or finished.
        mLSRButtons[1]->SetEnabled(true);
        mLSRButtons[1]->GetRectTransform()->SetAnchoredPosition(156.0f, 23.0f);
        mLSRButtons[1]->GetRectTransform()->SetSizeDelta(308.0f, 183.0f);
        if(!finishedAries) // Unstarted
        {
            mLSRButtons[1]->SetUpTexture(nullptr, Color32::Clear);
        }
        else if(finishedAries && !finishedTaurus) // In-Progress
        {
            mLSRButtons[1]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG2_TAU_LIT.BMP"));
        }
        else // Finished
        {
            mLSRButtons[1]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG2_TAU_FIN.BMP"));
        }
        mLSRButtons[1]->SetPressCallback([this](UIButton* button){
            OnClicked("LSR_TAURUS");
        });

        // Third button is unused (there's only two sections on this page).
        mLSRButtons[2]->SetEnabled(false);
    }
    else if(mLSRPage == 3)
    {
        bool finishedTaurus = gGameProgress.GetFlag("Taurus");
        bool finishedGemini = gGameProgress.GetFlag("Gemini");
        bool finishedCancer = gGameProgress.GetFlag("Cancer");
        bool finishedLeo = gGameProgress.GetFlag("Leo");

        // Gemini can be unstarted, in-progress, or finished.
        mLSRButtons[0]->SetEnabled(true);
        mLSRButtons[0]->GetRectTransform()->SetAnchoredPosition(170.0f, 162.0f);
        mLSRButtons[0]->GetRectTransform()->SetSizeDelta(299.0f, 232.0f);
        if(!finishedTaurus) // Unstarted
        {
            mLSRButtons[0]->SetUpTexture(nullptr, Color32::Clear);
        }
        else if(finishedTaurus && !finishedGemini) // In-Progress
        {
            mLSRButtons[0]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG3_GEM_LIT.BMP"));
        }
        else // Finished
        {
            mLSRButtons[0]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG3_GEM_FIN.BMP"));
        }
        mLSRButtons[0]->SetPressCallback([this](UIButton* button){
            OnClicked("LSR_GEMINI");
        });

        // Cancer can be unstarted, in-progress, or finished.
        // Cancer is a bit weird - it shows as "in-progress" while Gemini is in-progress too.
        mLSRButtons[1]->SetEnabled(true);
        mLSRButtons[1]->GetRectTransform()->SetAnchoredPosition(170.0f, 163.0f);
        mLSRButtons[1]->GetRectTransform()->SetSizeDelta(299.0f, 97.0f);
        if(!finishedTaurus) // Unstarted
        {
            mLSRButtons[1]->SetUpTexture(nullptr, Color32::Clear);
        }
        else if((finishedTaurus && !finishedGemini) || (finishedGemini && !finishedCancer)) // In-Progress
        {
            mLSRButtons[1]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG3_CAN_LIT.BMP"));
        }
        else // Finished
        {
            mLSRButtons[1]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG3_CAN_FIN.BMP"));
        }
        mLSRButtons[1]->SetPressCallback([this](UIButton* button){
            OnClicked("LSR_CANCER");
        });

        // Leo can be unstarted, in-progress, or finished.
        mLSRButtons[2]->SetEnabled(true);
        mLSRButtons[2]->GetRectTransform()->SetAnchoredPosition(154.0f, 14.0f);
        mLSRButtons[2]->GetRectTransform()->SetSizeDelta(311.0f, 149.0f);
        if(!finishedGemini) // Unstarted
        {
            mLSRButtons[2]->SetUpTexture(nullptr, Color32::Clear);
        }
        else if(finishedCancer && !finishedLeo) // In-Progress
        {
            mLSRButtons[2]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG3_LEO_LIT.BMP"));
        }
        else // Finished
        {
            mLSRButtons[2]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG3_LEO_FIN.BMP"));
        }
        mLSRButtons[2]->SetPressCallback([this](UIButton* button){
            OnClicked("LSR_LEO");
        });
    }
    else if(mLSRPage == 4)
    {
        bool finishedLeo = gGameProgress.GetFlag("Leo");
        bool finishedVirgo = gGameProgress.GetFlag("Virgo");
        bool finishedLibra = gGameProgress.GetFlag("Libra");

        // Virgo can be unstarted, in-progress, or finished.
        mLSRButtons[0]->SetEnabled(true);
        mLSRButtons[0]->GetRectTransform()->SetAnchoredPosition(170.0f, 219.0f);
        mLSRButtons[0]->GetRectTransform()->SetSizeDelta(292.0f, 176.0f);
        if(!finishedLeo) // Unstarted
        {
            mLSRButtons[0]->SetUpTexture(nullptr, Color32::Clear);
        }
        else if(finishedLeo && !finishedVirgo) // In-Progress
        {
            mLSRButtons[0]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG4_VIR_LIT.BMP"));
        }
        else // Finished
        {
            mLSRButtons[0]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG4_VIR_FIN.BMP"));
        }
        mLSRButtons[0]->SetPressCallback([this](UIButton* button){
            OnClicked("LSR_VIRGO");
        });

        // Libra can be unstarted, in-progress, or finished.
        mLSRButtons[1]->SetEnabled(true);
        mLSRButtons[1]->GetRectTransform()->SetAnchoredPosition(155.0f, 10.0f);
        mLSRButtons[1]->GetRectTransform()->SetSizeDelta(309.0f, 209.0f);
        if(!finishedVirgo) // Unstarted
        {
            mLSRButtons[1]->SetUpTexture(nullptr, Color32::Clear);
        }
        else if(finishedVirgo && !finishedLibra) // In-Progress
        {
            mLSRButtons[1]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG4_LIB_LIT.BMP"));
        }
        else // Finished
        {
            mLSRButtons[1]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG4_LIB_FIN.BMP"));
        }
        mLSRButtons[1]->SetPressCallback([this](UIButton* button){
            OnClicked("LSR_LIBRA");
        });

        // Third button is unused (there's only two sections on this page).
        mLSRButtons[2]->SetEnabled(false);
    }
    else if(mLSRPage == 5)
    {
        bool finishedLibra = gGameProgress.GetFlag("Libra");
        bool finishedScorpio = gGameProgress.GetFlag("Scorpio");
        bool finishedOphiuchus = gGameProgress.GetFlag("Ophiuchus");

        // Scorpio can be unstarted, in-progress, or finished.
        mLSRButtons[0]->SetEnabled(true);
        mLSRButtons[0]->GetRectTransform()->SetAnchoredPosition(172.0f, 204.0f);
        mLSRButtons[0]->GetRectTransform()->SetSizeDelta(294.0f, 191.0f);
        if(!finishedLibra) // Unstarted
        {
            mLSRButtons[0]->SetUpTexture(nullptr, Color32::Clear);
        }
        else if(finishedLibra && !finishedScorpio) // In-Progress
        {
            mLSRButtons[0]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG5_SCO_LIT.BMP"));
        }
        else // Finished
        {
            mLSRButtons[0]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG5_SCO_FIN.BMP"));
        }
        mLSRButtons[0]->SetPressCallback([this](UIButton* button){
            OnClicked("LSR_SCORPIO");
        });

        // Ophiuchus can be unstarted, in-progress, or finished.
        mLSRButtons[1]->SetEnabled(true);
        mLSRButtons[1]->GetRectTransform()->SetAnchoredPosition(155.0f, 12.0f);
        mLSRButtons[1]->GetRectTransform()->SetSizeDelta(312.0f, 190.0f);
        if(!finishedScorpio) // Unstarted
        {
            mLSRButtons[1]->SetUpTexture(nullptr, Color32::Clear);
        }
        else if(finishedScorpio && !finishedOphiuchus) // In-Progress
        {
            mLSRButtons[1]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG5_OPH_LIT.BMP"));
        }
        else // Finished
        {
            mLSRButtons[1]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG5_OPH_FIN.BMP"));
        }
        mLSRButtons[1]->SetPressCallback([this](UIButton* button){
            OnClicked("LSR_OPHIUCHUS");
        });

        // Third button is unused (there's only two sections on this page).
        mLSRButtons[2]->SetEnabled(false);
    }
    else if(mLSRPage == 6)
    {
        bool finishedOphiuchus = gGameProgress.GetFlag("Ophiuchus");
        bool finishedSagittarius = gGameProgress.GetFlag("Sagittarius");
        bool finishedCapricorn = gGameProgress.GetFlag("Capricorn");

        // Sagittarius can be unstarted, in-progress, or finished.
        mLSRButtons[0]->SetEnabled(true);
        mLSRButtons[0]->GetRectTransform()->SetAnchoredPosition(149.0f, 232.0f);
        mLSRButtons[0]->GetRectTransform()->SetSizeDelta(323.0f, 166.0f);
        if(!finishedOphiuchus) // Unstarted
        {
            mLSRButtons[0]->SetUpTexture(nullptr, Color32::Clear);
        }
        else if(finishedOphiuchus && !finishedSagittarius) // In-Progress
        {
            mLSRButtons[0]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG6_SAG_LIT.BMP"));
        }
        else // Finished
        {
            mLSRButtons[0]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG6_SAG_FIN.BMP"));
        }
        mLSRButtons[0]->SetPressCallback([this](UIButton* button){
            OnClicked("LSR_SAGITTARIUS");
        });

        // Capricorn can be unstarted, in-progress, or finished.
        mLSRButtons[1]->SetEnabled(true);
        mLSRButtons[1]->GetRectTransform()->SetAnchoredPosition(135.0f, 12.0f);
        mLSRButtons[1]->GetRectTransform()->SetSizeDelta(340.0f, 221.0f);
        if(!finishedSagittarius) // Unstarted
        {
            mLSRButtons[1]->SetUpTexture(nullptr, Color32::Clear);
        }
        else if(finishedSagittarius && !finishedCapricorn) // In-Progress
        {
            mLSRButtons[1]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG6_CAP_LIT.BMP"));
        }
        else // Finished
        {
            mLSRButtons[1]->SetUpTexture(gAssetManager.LoadAsset<Texture>("LSR_PG6_CAP_FIN.BMP"));
        }
        mLSRButtons[1]->SetPressCallback([this](UIButton* button){
            OnClicked("LSR_CAPRICORN");
        });

        // Third button is unused (there's only two sections on this page).
        mLSRButtons[2]->SetEnabled(false);
    }
}

} // namespace GK3
