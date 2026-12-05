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

#include "gk3/GK3/UI/ConfirmPopup.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/UI/Font.h"
#include "gk3/Engine/IO/Ini/IniReader.h"
#include "gk3/Engine/Input/InputManager.h"
#include "gk3/Engine/Assets/TextAsset.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/Engine/UI/UIButton.h"
#include "gk3/Engine/UI/UILabel.h"
#include "gk3/Engine/UI/UINineSlice.h"
#include "gk3/Engine/UI/UIUtil.h"

namespace GK3 {

ConfirmPopup::ConfirmPopup() : Actor("ConfirmPopup", TransformType::RectTransform),
							   mLayer("ModalMessageLayer") {
	// When the quit popup shows, all underlying audio stops entirely.
	mLayer.OverrideAudioState(true);

	// Add a fullscreen canvas that tints whatever's under it.
	UI::AddCanvas(this, 40, Color32(0, 0, 0, 128));

	// This popup reads its config from an INI text file.
	// Though there's only one that's ever used, I'll read it in, in case anyone ever wants to mod this thing.
	Font *font = nullptr;
	Texture *yesButtonUpTexture = nullptr;
	Texture *yesButtonDownTexture = nullptr;
	Texture *yesButtonHoverTexture = nullptr;
	Texture *noButtonUpTexture = nullptr;
	Texture *noButtonDownTexture = nullptr;
	Texture *noButtonHoverTexture = nullptr;
	UINineSliceParams boxParams;
	Math::Vector2d textOffset;
	Math::Vector2d minSize;
	{
		TextAsset *textFile = gAssetManager->LoadAsset<TextAsset>("MSGBOX.TXT", AssetScope::Manual);

		// Pass that along to INI parser, since it is plain text and in INI format.
		IniReader parser(textFile->GetText(), textFile->GetTextLength());
		parser.SetMultipleKeyValuePairsPerLine(false); // Stops splitting on commas.

		while (parser.ReadLine()) {
			while (parser.ReadKeyValuePair()) {
				const IniKeyValue &entry = parser.GetKeyValue();
				if (entry.key[0] == ';') {
					continue;
				}

				if (entry.key.equalsIgnoreCase("Font")) {
					font = gAssetManager->LoadAsset<Font>(entry.value);
				} else if (entry.key.equalsIgnoreCase("yesSpriteUp")) {
					yesButtonUpTexture = gAssetManager->LoadAsset<Texture>(entry.value);
				} else if (entry.key.equalsIgnoreCase("yesSpriteDown")) {
					yesButtonDownTexture = gAssetManager->LoadAsset<Texture>(entry.value);
				} else if (entry.key.equalsIgnoreCase("yesSpriteHov")) {
					yesButtonHoverTexture = gAssetManager->LoadAsset<Texture>(entry.value);
				} else if (entry.key.equalsIgnoreCase("noSpriteUp")) {
					noButtonUpTexture = gAssetManager->LoadAsset<Texture>(entry.value);
				} else if (entry.key.equalsIgnoreCase("noSpriteDown")) {
					noButtonDownTexture = gAssetManager->LoadAsset<Texture>(entry.value);
				} else if (entry.key.equalsIgnoreCase("noSpriteHov")) {
					noButtonHoverTexture = gAssetManager->LoadAsset<Texture>(entry.value);
				} else if (entry.key.equalsIgnoreCase("ulCornerSprite")) {
					boxParams.topLeftTexture = gAssetManager->LoadAsset<Texture>(entry.value);
				} else if (entry.key.equalsIgnoreCase("urCornerSprite")) {
					boxParams.topRightTexture = gAssetManager->LoadAsset<Texture>(entry.value);
				} else if (entry.key.equalsIgnoreCase("llCornerSprite")) {
					boxParams.bottomLeftTexture = gAssetManager->LoadAsset<Texture>(entry.value);
				} else if (entry.key.equalsIgnoreCase("lrCornerSprite")) {
					boxParams.bottomRightTexture = gAssetManager->LoadAsset<Texture>(entry.value);
				} else if (entry.key.equalsIgnoreCase("vertSprite")) {
					boxParams.leftTexture = boxParams.rightTexture = gAssetManager->LoadAsset<Texture>(entry.value);
				} else if (entry.key.equalsIgnoreCase("horizSprite")) {
					boxParams.topTexture = boxParams.bottomTexture = gAssetManager->LoadAsset<Texture>(entry.value);
				} else if (entry.key.equalsIgnoreCase("backgroundColor")) {
					Math::Vector3d colorAsVec = entry.GetValueAsVector3();
					Color32 color(static_cast<int>(colorAsVec.x()), colorAsVec.y(), colorAsVec.z());
					boxParams.centerColor = color;
				} else if (entry.key.equalsIgnoreCase("minSize")) {
					minSize = entry.GetValueAsVector2();
				} else if (entry.key.equalsIgnoreCase("textOffset")) {
					textOffset = entry.GetValueAsVector2();
					mTextOffsetY = textOffset.getY();
					textOffset.setY(textOffset.getY() * -1); // because the coordinate system is flipped
				}
			}
		}

		delete textFile;
	}

	// Create background box.
	UINineSlice *box = UI::CreateWidgetActor<UINineSlice>("Box", this, boxParams);
	box->GetRectTransform()->SetSizeDelta(minSize);
	mPopupTransform = box->GetRectTransform();

	// Create label.
	UILabel *label = UI::CreateWidgetActor<UILabel>("Message", box);
	label->SetFont(font);
	label->SetText("");
	label->SetHorizontalOverflow(HorizontalOverflow::Wrap);
	label->SetVerticalOverflow(VerticalOverflow::Overflow);
	label->SetVerticalAlignment(VerticalAlignment::Top);
	label->SetHorizonalAlignment(HorizontalAlignment::Left);
	label->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);
	label->GetRectTransform()->SetAnchoredPosition(textOffset);
	label->GetRectTransform()->SetSizeDeltaX(minSize.getX() - (textOffset.getX() * 2.0f));
	mMessageLabel = label;

	// Create "yes" button.
	mYesButton = UI::CreateWidgetActor<UIButton>("YesButton", box);
	mYesButton->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
	mYesButton->GetRectTransform()->SetAnchoredPosition(43.0f, 15.0f);
	mYesButton->SetUpTexture(yesButtonUpTexture);
	mYesButton->SetHoverTexture(yesButtonHoverTexture);
	mYesButton->SetDownTexture(yesButtonDownTexture);
	mYesButton->SetPressCallback([this](UIButton *button) {
		OnYesButtonPressed();
	});

	// Create "no" button.
	mNoButton = UI::CreateWidgetActor<UIButton>("NoButton", box);
	mNoButton->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
	mNoButton->GetRectTransform()->SetAnchoredPosition(109.0f, 15.0f);
	mNoButton->SetUpTexture(noButtonUpTexture);
	mNoButton->SetHoverTexture(noButtonHoverTexture);
	mNoButton->SetDownTexture(noButtonDownTexture);
	mNoButton->SetPressCallback([this](UIButton *button) {
		OnNoButtonPressed();
	});

	// Hide by default.
	SetActive(false);
}

void ConfirmPopup::Show(const Common::String &message, const Function<void(bool)> &callback) {
	// Assuming this has been localized before being passed in.
	mMessageLabel->SetText(message);

	// Save callback for later use.
	mCallback = callback;

	// Calculate desired height for the popup.
	// The width is fixed, and the buttons at the bottom are always ~50 pixels in height.
	// So the question is how much space the label takes up, based on its content.
	float messageHeight = mMessageLabel->GetTextHeight();
	float boxHeight = (mTextOffsetY * 2.0f) + messageHeight + 50.0f;
	mPopupTransform->SetSizeDeltaY(boxHeight);

	// Push layer onto stack.
	gLayerManager->PushLayer(&mLayer);
	SetActive(true);
}

void ConfirmPopup::Hide() {
	// Pop layer off stack.
	gLayerManager->PopLayer(&mLayer);
	SetActive(false);
}

void ConfirmPopup::OnUpdate(float deltaTime) {
	// Keyboard shortcuts for yes/no buttons.
	// NOTE: original game actually doesn't have keyboard shortcuts on this popup. But feels like a good thing to have?
	if (gInputManager->IsKeyLeadingEdge(Common::KEYCODE_RETURN)) {
		mYesButton->AnimatePress();
	} else if (gInputManager->IsKeyLeadingEdge(Common::KEYCODE_ESCAPE)) {
		mNoButton->AnimatePress();
	}
}

void ConfirmPopup::OnYesButtonPressed() {
	Hide();
	if (mCallback != nullptr) {
		mCallback(true);
	}
}

void ConfirmPopup::OnNoButtonPressed() {
	Hide();
	if (mCallback != nullptr) {
		mCallback(false);
	}
}

} // namespace GK3
