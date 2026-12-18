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

#include "gk3/GK3/UI/Sidney/Components/SidneyUtil.h"

#include "common/ptr.h"

#include "gk3/GK3/Actions/ActionManager.h"
#include "gk3/Engine/ObjectModel/Actor.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Audio/Audio.h"
#include "gk3/Engine/UI/Font.h"
#include "gk3/GK3/GameProgress.h"
#include "gk3/GK3/UI/GK3UI.h"
#include "gk3/GK3/UI/Sidney/Sidney.h"
#include "gk3/GK3/UI/Sidney/Components/SidneyButton.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/Engine/UI/UIButton.h"
#include "gk3/Engine/UI/UIImage.h"
#include "gk3/Engine/UI/UILabel.h"
#include "gk3/Engine/UI/UINineSlice.h"
#include "gk3/Engine/UI/UIUtil.h"

namespace GK3 {

Color32 SidneyUtil::TransBgColor() {
	return Color32(0, 0, 0, 128);
}

Color32 SidneyUtil::VeryTransBgColor() {
	return Color32(0, 0, 0, 96);
}

Actor *SidneyUtil::CreateBackground(Actor *parent) {
	// Create actor that is child of the parent.
	Actor *backgroundActor = new Actor(TransformType::RectTransform);
	backgroundActor->GetTransform()->SetParent(parent->GetTransform());

	// Add the background image and size to fit.
	UIImage *backgroundImage = backgroundActor->AddComponent<UIImage>();
	backgroundImage->SetTexture(gAssetManager->LoadAsset<Texture>("S_BKGND.BMP"), true);

	// Receive input to avoid sending inputs to main screen below this screen.
	backgroundImage->SetReceivesInput(true);
	return backgroundActor;
}

SidneyButton *SidneyUtil::CreateMainMenuButton(Actor *parent, const Function<void()> &pressCallback) {
	SidneyButton *button = new SidneyButton("MainMenuButton", parent);
	button->SetFont(gAssetManager->LoadAsset<Font>("SID_TEXT_18.FON"));
	button->SetText(GetMainScreenLocalizer().GetText("HomeButton"));
	button->SetWidth(button->GetLabel()->GetTextWidth() + 12); // Sized based on text width to support localizations

	button->SetPressCallback(pressCallback);
	button->SetPressAudio(gAssetManager->LoadAsset<Audio>("SIDEXIT.WAV"));

	button->GetRectTransform()->SetAnchor(AnchorPreset::BottomRight);
	button->GetRectTransform()->SetAnchoredPosition(-10.0f, 10.0f); // 10x10 offset from Bottom-Right
	return button;
}

UIButton *SidneyUtil::CreateCloseWindowButton(Actor *parent, const Function<void()> &pressCallback) {
	UIButton *closeButton = UI::CreateWidgetActor<UIButton>("CloseButton", parent);
	closeButton->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);
	closeButton->GetRectTransform()->SetAnchoredPosition(2.0f, -2.0f);

	closeButton->SetUpTexture(gAssetManager->LoadAsset<Texture>("CLOSEWIN_UP.BMP"));
	closeButton->SetDownTexture(gAssetManager->LoadAsset<Texture>("CLOSEWIN_DOWN.BMP"));
	closeButton->SetHoverTexture(gAssetManager->LoadAsset<Texture>("CLOSEWIN_HOVER.BMP"));

	closeButton->SetPressCallback([pressCallback](UIButton *button) {
		pressCallback();
	});
	return closeButton;
}

SidneyButton *SidneyUtil::CreateBigButton(Actor *parent) {
	SidneyButton *button = new SidneyButton(parent);
	button->SetFont(gAssetManager->LoadAsset<Font>("SID_TEXT_18.FON"), gAssetManager->LoadAsset<Font>("SID_TEXT_18_UL.FON"));
	return button;
}

SidneyButton *SidneyUtil::CreateSmallButton(Actor *parent) {
	SidneyButton *button = new SidneyButton(parent);
	button->SetFont(gAssetManager->LoadAsset<Font>("SID_PDN_10_L.FON"), gAssetManager->LoadAsset<Font>("SID_PDN_10_UL.FON"));
	button->SetWidth(80.0f);
	button->SetHeight(13.0f);
	return button;
}

FilePreviewWindow SidneyUtil::CreateFilePreviewWindow(Actor *parent) {
	// Add window border.
	UINineSlice *border = UI::CreateWidgetActor<UINineSlice>("FilePreviewWindow", parent, SidneyUtil::GetGrayBoxParams(SidneyUtil::TransBgColor()));
	border->GetRectTransform()->SetSizeDelta(153.0f, 167.0f);

	// Add one line for the box header.
	UIImage *boxHeaderDividerImage = UI::CreateWidgetActor<UIImage>("Divider", border);
	boxHeaderDividerImage->SetTexture(gAssetManager->LoadAsset<Texture>("S_BOX_TOP.BMP"), true);
	boxHeaderDividerImage->GetRectTransform()->SetAnchor(AnchorPreset::TopStretch);
	boxHeaderDividerImage->GetRectTransform()->SetAnchoredPosition(0.0f, -17.0f);
	boxHeaderDividerImage->GetRectTransform()->SetSizeDeltaX(0.0f);

	// Add header label.
	UILabel *headerLabel = UI::CreateWidgetActor<UILabel>("HeaderLabel", border);
	headerLabel->SetFont(gAssetManager->LoadAsset<Font>("SID_TEXT_14.FON"));
	headerLabel->SetText("");
	headerLabel->SetHorizonalAlignment(HorizontalAlignment::Right);
	headerLabel->SetVerticalAlignment(VerticalAlignment::Top);
	headerLabel->SetMasked(true);

	headerLabel->GetRectTransform()->SetAnchor(AnchorPreset::TopRight);
	headerLabel->GetRectTransform()->SetAnchoredPosition(-8.0f, -3.0f);
	headerLabel->GetRectTransform()->SetSizeDeltaY(14.0f);

	// Add item image.
	UIImage *image = UI::CreateWidgetActor<UIImage>("Image", border);
	image->GetRectTransform()->SetAnchoredPosition(0.0f, -8.0f);
	image->GetRectTransform()->SetSizeDelta(94.0f, 94.0f);

	FilePreviewWindow window;
	window.root = border->GetOwner();
	window.image = image;
	window.header = headerLabel;
	return window;
}

namespace {
// Lazily created, and cached for the life of an engine run. They refer to assets and localized text, so ResetState clears them.
UINineSliceParams &GetGrayBoxStorage() {
	static UINineSliceParams params;
	return params;
}

UINineSliceParams &GetGoldBoxStorage() {
	static UINineSliceParams params;
	return params;
}

constexpr int kLocalizerCount = 8;
Common::ScopedPtr<Localizer> *GetLocalizerStorage() {
	static Common::ScopedPtr<Localizer> localizers[kLocalizerCount];
	return localizers;
}

const Localizer &GetSidneyLocalizer(int index, const char *sectionName) {
	Common::ScopedPtr<Localizer> *sidneyLocalizers = GetLocalizerStorage();
	if (sidneyLocalizers[index] == nullptr) {
		sidneyLocalizers[index].reset(new Localizer("SIDNEY.TXT", sectionName));
	}
	return *sidneyLocalizers[index];
}
} // namespace

/*static*/ void SidneyUtil::ResetState() {
	GetGrayBoxStorage() = UINineSliceParams();
	GetGoldBoxStorage() = UINineSliceParams();
	Common::ScopedPtr<Localizer> *sidneyLocalizers = GetLocalizerStorage();
	for (int i = 0; i < kLocalizerCount; ++i) {
		sidneyLocalizers[i].reset();
	}
}

const UINineSliceParams &SidneyUtil::GetGrayBoxParams(const Color32 &centerColor) {
	UINineSliceParams &params = GetGrayBoxStorage();
	if (params.topTexture == nullptr) {
		params.topLeftTexture = gAssetManager->LoadAsset<Texture>("S_BOX_CORNER_TL.BMP");
		params.topRightTexture = gAssetManager->LoadAsset<Texture>("S_BOX_CORNER_TR.BMP");
		params.bottomLeftTexture = gAssetManager->LoadAsset<Texture>("S_BOX_CORNER_BL.BMP");
		params.bottomRightTexture = gAssetManager->LoadAsset<Texture>("S_BOX_CORNER_BR.BMP");
		params.topLeftColor = params.topRightColor = params.bottomLeftColor = params.bottomRightColor = Color32::Clear;

		params.leftTexture = params.rightTexture = gAssetManager->LoadAsset<Texture>("S_BOX_SIDE.BMP");
		params.bottomTexture = params.topTexture = gAssetManager->LoadAsset<Texture>("S_BOX_TOP.BMP");
	}
	params.centerColor = centerColor;
	return params;
}

const UINineSliceParams &SidneyUtil::GetGoldBoxParams(const Color32 &centerColor) {
	UINineSliceParams &params = GetGoldBoxStorage();
	if (params.topTexture == nullptr) {
		params.topLeftTexture = gAssetManager->LoadAsset<Texture>("S_BOX_CORNER_TL_L.BMP");
		params.topRightTexture = gAssetManager->LoadAsset<Texture>("S_BOX_CORNER_TR_L.BMP");
		params.bottomLeftTexture = gAssetManager->LoadAsset<Texture>("S_BOX_CORNER_BL_L.BMP");
		params.bottomRightTexture = gAssetManager->LoadAsset<Texture>("S_BOX_CORNER_BR_L.BMP");
		params.topLeftColor = params.topRightColor = params.bottomLeftColor = params.bottomRightColor = Color32::Clear;

		params.leftTexture = params.rightTexture = gAssetManager->LoadAsset<Texture>("S_BOX_SIDE_L.BMP");
		params.bottomTexture = params.topTexture = gAssetManager->LoadAsset<Texture>("S_BOX_TOP_L.BMP");
	}
	params.centerColor = centerColor;
	return params;
}

const Localizer &SidneyUtil::GetMainScreenLocalizer() {
	return GetSidneyLocalizer(0, "Main Screen");
}

const Localizer &SidneyUtil::GetSearchLocalizer() {
	return GetSidneyLocalizer(1, "Search Screen");
}

const Localizer &SidneyUtil::GetEmailLocalizer() {
	return GetSidneyLocalizer(2, "EMail Screen");
}

const Localizer &SidneyUtil::GetAnalyzeLocalizer() {
	return GetSidneyLocalizer(3, "Analyze Screen");
}

const Localizer &SidneyUtil::GetTranslateLocalizer() {
	return GetSidneyLocalizer(4, "Translate Screen");
}

const Localizer &SidneyUtil::GetAddDataLocalizer() {
	return GetSidneyLocalizer(5, "AddData Screen");
}

const Localizer &SidneyUtil::GetMakeIdLocalizer() {
	return GetSidneyLocalizer(6, "MakeID Screen");
}

const Localizer &SidneyUtil::GetSuspectsLocalizer() {
	return GetSidneyLocalizer(7, "Suspects Screen");
}

int SidneyUtil::GetCurrentLSRStep() {
	int step = 0;
	if (gGameProgress->GetFlag("Aquarius")) {
		++step;
	}
	if (gGameProgress->GetFlag("Pisces")) {
		++step;
	}
	if (gGameProgress->GetFlag("Aries")) {
		++step;
	}
	if (gGameProgress->GetFlag("Taurus")) {
		++step;
	}
	if (gGameProgress->GetFlag("Gemini")) {
		++step;
	}
	if (gGameProgress->GetFlag("Cancer")) {
		++step;
	}
	if (gGameProgress->GetFlag("Leo")) {
		++step;
	}
	if (gGameProgress->GetFlag("Virgo")) {
		++step;
	}
	if (gGameProgress->GetFlag("Libra")) {
		++step;
	}
	if (gGameProgress->GetFlag("Scorpio")) {
		++step;
	}
	if (gGameProgress->GetFlag("Ophiuchus")) {
		++step;
	}
	if (gGameProgress->GetFlag("Sagittarius")) {
		++step;
	}
	if (gGameProgress->GetFlag("Capricorn")) {
		++step;
	}
	return step;
}

void SidneyUtil::UpdateLSRState() {
	// Some game logic uses this variable to trigger time advances. So, keep it up to date!
	gGameProgress->SetGameVariable("LSRState", GetCurrentLSRStep());
}

void SidneyUtil::CheckForceExitSidney307A() {
	// Day 3, 7AM has several timeblock end conditions that can be done in any order. Several of them are in Sidney.
	// If it seems like doing this action did end the timeblock, force exit Sidney so the timeblock ends.
	if (gActionManager->IsActionAllowed("SCENE", "ENTER", "END_TIME_BLOCK")) {
		gGK3UI->GetSidney()->Hide();
	}
}

} // namespace GK3
