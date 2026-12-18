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

#include "gk3/GK3/UI/OptionBar.h"

#include "common/tokenizer.h"
#include "common/textconsole.h"

#include "gk3/GK3/Actions/ActionManager.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Audio/AudioManager.h"
#include "gk3/GK3/UI/CaptionsOverlay.h"
#include "gk3/Engine/UI/Font.h"
#include "gk3/GK3/GameCamera.h"
#include "gk3/GK3/GameProgress.h"
#include "gk3/Engine/GEngine.h"
#include "gk3/GK3/UI/GK3UI.h"
#include "gk3/GK3/HintManager.h"
#include "gk3/Engine/IO/Ini/IniReader.h"
#include "gk3/Engine/Input/InputManager.h"
#include "gk3/GK3/InventoryManager.h"
#include "gk3/GK3/Layers/LayerManager.h"
#include "gk3/GK3/LocationManager.h"
#include "gk3/Engine/Rendering/Renderer.h"
#include "gk3/Engine/Assets/TextAsset.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/Engine/Tools/Tools.h"
#include "gk3/Engine/UI/UIButton.h"
#include "gk3/Engine/UI/UIDrag.h"
#include "gk3/Engine/UI/UIDropdown.h"
#include "gk3/Engine/UI/UIImage.h"
#include "gk3/Engine/UI/UILabel.h"
#include "gk3/Engine/UI/UISlider.h"
#include "gk3/Engine/UI/UIToggle.h"
#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Math/MatrixUtil.h"
#include "gk3/Engine/UI/UIUtil.h"
#include "gk3/Engine/Rendering/Window.h"

namespace GK3 {

namespace {
UIButton *CreateButton(Common::HashMap<Common::String, IniKeyValue> &config, const Common::String &buttonId, Actor *parent, bool setSprites = true) {
	UIButton *button = UI::CreateWidgetActor<UIButton>(buttonId, parent);
	button->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);

	Math::Vector2d buttonPos = config[buttonId + "Pos"].GetValueAsVector2();
	buttonPos.setY(buttonPos.getY() * -1);
	button->GetRectTransform()->SetAnchoredPosition(buttonPos);

	button->SetTooltipText("tb_" + buttonId);

	if (setSprites) {
		auto it = config.find(buttonId + "SpriteUp");
		if (it != config.end()) {
			button->SetUpTexture(gAssetManager->LoadAsset<Texture>(it->_value.value));
		}

		it = config.find(buttonId + "SpriteDown");
		if (it != config.end()) {
			button->SetDownTexture(gAssetManager->LoadAsset<Texture>(it->_value.value));
		}

		it = config.find(buttonId + "SpriteDis");
		if (it != config.end()) {
			button->SetDisabledTexture(gAssetManager->LoadAsset<Texture>(it->_value.value));
		}

		it = config.find(buttonId + "SpriteHov");
		if (it != config.end()) {
			button->SetHoverTexture(gAssetManager->LoadAsset<Texture>(it->_value.value));
		}
	}
	return button;
}

UIToggle *CreateToggle(Common::HashMap<Common::String, IniKeyValue> &config, const Common::String &toggleId, Actor *parent) {
	UIToggle *toggle = UI::CreateWidgetActor<UIToggle>(toggleId, parent);
	toggle->GetRectTransform()->SetAnchor(0.0f, 1.0f);
	toggle->GetRectTransform()->SetPivot(0.0f, 1.0f);

	Math::Vector2d togglePos = config[toggleId + "Pos"].GetValueAsVector2();
	togglePos.setY(togglePos.getY() * -1);
	toggle->GetRectTransform()->SetAnchoredPosition(togglePos);

	toggle->SetTooltipText("tb_" + toggleId);

	toggle->SetOnTexture(gAssetManager->LoadAsset<Texture>(config[toggleId + "SpriteDown"].value));
	toggle->SetOffTexture(gAssetManager->LoadAsset<Texture>(config[toggleId + "SpriteUp"].value));
	toggle->SetDisabledTexture(gAssetManager->LoadAsset<Texture>(config[toggleId + "SpriteDis"].value));
	return toggle;
}

UISlider *CreateSlider(Common::HashMap<Common::String, IniKeyValue> &config, const Common::String &sliderId, Actor *parent) {
	UISlider *slider = UI::CreateWidgetActor<UISlider>(sliderId, parent);
	slider->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);

	// Set slider min/max positions.
	// This makes the slider's rect transform the exact width required for the min/max slider positions.
	Math::Vector2d minPos = config[sliderId + "Min"].GetValueAsVector2();
	minPos.setY(minPos.getY() * -1);
	slider->GetRectTransform()->SetAnchoredPosition(minPos);

	Math::Vector2d maxPos = config[sliderId + "Max"].GetValueAsVector2();
	maxPos.setY(maxPos.getY() * -1);

	// Add handle image.
	UIImage *handleImage = UI::CreateWidgetActor<UIImage>("Handle", slider);
	handleImage->SetTexture(gAssetManager->LoadAsset<Texture>("RC_SO_SLIDER"), true);
	slider->SetHandleActor(handleImage->GetOwner());

	// Set slider's vertical size to be exactly equal to handle size.
	// This should make it so the handle can only move left/right.
	Math::Vector2d handleSize = handleImage->GetRectTransform()->GetSize();
	slider->GetRectTransform()->SetSizeDeltaY(handleSize.getY());

	// Slider's horizontal size is slider width, PLUS width of the handle itself.
	float sliderWidth = (maxPos.getX() - minPos.getX());
	slider->GetRectTransform()->SetSizeDeltaX(sliderWidth + handleSize.getX());
	return slider;
}
} // namespace

OptionBar::OptionBar() : Actor("OptionBar", TransformType::RectTransform) {
	// Load layout text file, parse to key/value map, and then delete it.
	TextAsset *optionBarText = gAssetManager->LoadAsset<TextAsset>("RC_LAYOUT.TXT", AssetScope::Manual);

	IniReader parser(optionBarText->GetText(), optionBarText->GetTextLength());
	parser.SetMultipleKeyValuePairsPerLine(false);
	Common::HashMap<Common::String, IniKeyValue> optionBarConfig = parser.ReadAllAsMap();

	// Create canvas, to contain the UI components.
	UI::AddCanvas(this, 11);

	// The background of the action bar consists of a fullscreen clickable button area.
	// This stops interaction with the scene while action bar is visible.
	mSceneBlockerButton = AddComponent<UIButton>();
	mSceneBlockerButton->SetPressCallback([this](UIButton *button) {
		Hide();
	});

	// Create "more options" button. These are options that weren't included in the original game.
	// They live in the developer tools, so the button only exists when those are available.
	if (Tools::Available()) {
		mMoreOptionsButton = UI::CreateWidgetActor<UIButton>("MoreOptions", this);
		mMoreOptionsButton->GetRectTransform()->SetAnchor(AnchorPreset::BottomRight);
		mMoreOptionsButton->SetUpTexture(gAssetManager->LoadAsset<Texture>("I_OPERATE_STD.BMP"));
		mMoreOptionsButton->SetHoverTexture(gAssetManager->LoadAsset<Texture>("I_OPERATE_HOV.BMP"));
		mMoreOptionsButton->SetDownTexture(gAssetManager->LoadAsset<Texture>("I_OPERATE_DWN.BMP"));
		mMoreOptionsButton->SetTooltipText("tb_optAdvanced");
		mMoreOptionsButton->SetPressCallback([](UIButton *button) {
			Tools::ShowSettings();
		});
	}

	// Create sections.
	CreateMainSection(optionBarConfig);
	CreateCamerasSection(optionBarConfig);
	CreateOptionsSection(optionBarConfig);

	// Hide by default.
	Hide();

	delete optionBarText;
}

void OptionBar::Show() {
	SetActive(true);

	// Only show the "active inventory item" button if there is an active inventory item.
	Common::String activeInvItem = gInventoryManager->GetActiveInventoryItem();
	mActiveInventoryItemButton->SetEnabled(!activeInvItem.empty());
	if (!activeInvItem.empty()) {
		mActiveInventoryItemButton->SetUpTexture(gInventoryManager->GetInventoryItemIconTexture(activeInvItem));
	}

	// Update score label.
	mScoreLabel->SetText(Common::String::format("%03i/%03i",
												gGameProgress->GetScore(),
												gGameProgress->GetMaxScore()));

	// The state of the cinematics button depends on whether cinematics are enabled or disabled.
	RefreshCinematicsButtonState();

	// The radio button only appears in Day 3, 9PM timeblock and hides the "hint button.
	mRadioButton->SetEnabled(gGameProgress->GetTimeblock() == Timeblock(3, 21));

	// The exit inventory button only shows when the inventory is open.
	mExitInventoryButton->SetEnabled(gInventoryManager->IsInventoryShowing());

	// The "exit this screen" button only shows when select UIs are visible.
	mExitScreenButton->SetEnabled(gGK3UI->IsOnExitableScreen());

	// Position option bar over mouse.
	{
		// Option bar pivot is in lower-left corner, but want mouse at center.
		// So get "half size" to offset by that amount from mouse cursor.
		Math::Vector2d halfSize = mOptionBarRoot->GetSize() * 0.5f;

		// Also, round the "half size" to ensure the UI renders "pixel perfect" - on exact pixel spots rather than between them.
		halfSize.setX(roundf(halfSize.getX()));
		halfSize.setY(roundf(halfSize.getY()));

		// Due to possible parent transform scaling, we can't assume the world space matches this canvas's space.
		// So, convert mouse world position to local space.
		Math::Vector2d localMousePos = MathUtil::ToVector2(MatrixUtil::TransformPoint(GetTransform()->GetWorldToLocalMatrix(), gInputManager->GetMousePosition().toVector3d()));

		// Set option bar to mouse pos minus half its size.
		mOptionBarRoot->SetAnchoredPosition(localMousePos - halfSize);
	}

	// Force to be fully on screen.
	KeepOnScreen();

	// When the option bar is showing, you are allowed to interact with it, even during an action.
	GEngine::Instance()->SetAllowInteractDuringActions(true);
}

void OptionBar::Hide() {
	// Reset sections to hidden.
	mCamerasSection->SetActive(false);
	mOptionsSection->SetActive(false);
	mAdvancedOptionsSection->SetActive(false);
	mSoundOptionsSection->SetActive(false);
	mGraphicOptionsSection->SetActive(false);
	mAdvancedGraphicOptionsSection->SetActive(false);
	mGameOptionsSection->SetActive(false);

	// Hide the main section.
	SetActive(false);

	// Since we're closing this bar, stop allowing interacting during actions.
	GEngine::Instance()->SetAllowInteractDuringActions(false);
}

bool OptionBar::CanShow() const {
	// Showing the option bar is often allowed, but there are a few screens where it isn't allowed.
	if (gLayerManager->IsTopLayer("PauseLayer") ||
		gLayerManager->IsTopLayer("ConfirmQuitLayer") ||
		gLayerManager->IsTopLayer("HelpLayer") ||
		gLayerManager->IsLayerInStack("SaveLayer") || gLayerManager->IsLayerInStack("LoadLayer") ||
		gLayerManager->IsTopLayer("DeathLayer") ||
		gLayerManager->IsTopLayer("BinocsLayer")) {
		return false;
	}

	// Allowed to open options bar.
	return true;
}

void OptionBar::OnUpdate(float deltaTime) {
	bool actionActive = gActionManager->IsActionPlaying();
	bool onDrivingScreen = gGK3UI->IsOnDrivingScreen();

	// Inventory buttons can't be interacted with during actions and on driving screen.
	mActiveInventoryItemButton->SetCanInteract(!actionActive && !onDrivingScreen);
	mInventoryButton->SetCanInteract(!actionActive && !onDrivingScreen);

	// Hint button is only available when a hint is available (and no action is happening).
	mHintButton->SetCanInteract(!actionActive && gHintManager->IsHintAvailable());

	// Radio button is only interactive when no action is occurring.
	mRadioButton->SetCanInteract(!actionActive);

	// Camera/help buttons are only available when not doing actions and not on driving screen.
	mCamerasButton->SetCanInteract(!actionActive && !onDrivingScreen);
	mHelpButton->SetCanInteract(!actionActive && !onDrivingScreen);

	// Options can't be accessed during actions or on driving screen.
	mOptionsButton->SetCanInteract(!actionActive && !onDrivingScreen);

	// Cinematic buttons are almost always interactive - the only time I've seen it not so was on the driving screen.
	mCinematicsOffButton->SetCanInteract(!gGK3UI->IsOnDrivingScreen());
	mCinematicsOnButton->SetCanInteract(!gGK3UI->IsOnDrivingScreen());

	// Note: Close button is always interactive.

	// Only show the "more options" button if the advanced options section is open.
	if (mMoreOptionsButton != nullptr) {
		mMoreOptionsButton->SetEnabled(mAdvancedOptionsSection->IsActive());
	}

	// Most keyboard input counts as a cancel action, unless some text input is active (like debug window).
	// Any key press EXCEPT ~ counts as a cancel action.
	// This logic technically blocks any other cancel action due to key presses WHILE ~ is pressed but...close enough.
	if (gGK3UI->IsAnyKeyPressedOutsideTextInput()) {
		Hide();
	}

	// The option bar should always stay on-screen, so run the "keep on screen" logic every frame.
	// This also forces the bar to stay on screen if the resolution is changed by the player.
	KeepOnScreen();
}

void OptionBar::KeepOnScreen() {
	// Make sure the options bar stays on-screen.
	mOptionBarRoot->MoveInsideRect(Window::GetRect());
}

void OptionBar::CreateMainSection(Common::HashMap<Common::String, IniKeyValue> &config) {
	// Add background image.
	UIImage *backgroundImage = UI::CreateWidgetActor<UIImage>("Window", this);
	backgroundImage->SetTexture(gAssetManager->LoadAsset<Texture>(config["backSprite"].value), true);
	mOptionBarRoot = backgroundImage->GetRectTransform();
	mOptionBarRoot->SetAnchor(AnchorPreset::BottomLeft);

	// The background is draggable.
	UIDrag *drag = backgroundImage->GetOwner()->AddComponent<UIDrag>();
	drag->SetBoundaryRectTransform(GetComponent<RectTransform>());
	drag->SetUseHighlightCursor(false); // but don't highlight cursor when hovering it

	// Load font.
	Font *font = gAssetManager->LoadAsset<Font>(config["statusFont"].value);

	// Add score text.
	mScoreLabel = UI::CreateWidgetActor<UILabel>("ScoreLabel", mOptionBarRoot);
	mScoreLabel->GetRectTransform()->SetSizeDelta(config["scoreSize"].GetValueAsVector2());
	mScoreLabel->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);

	Math::Vector2d scorePos = config["scorePos"].GetValueAsVector2();
	scorePos.setY(scorePos.getY() * -1);
	mScoreLabel->GetRectTransform()->SetAnchoredPosition(scorePos);

	mScoreLabel->SetFont(font);
	mScoreLabel->SetHorizonalAlignment(HorizontalAlignment::Center);
	mScoreLabel->SetVerticalAlignment(VerticalAlignment::Top);
	mScoreLabel->SetMasked(true);

	// Determine display strings for the day/time.
	// We only have to do this on creation (and not show) because the day/time never change in the middle of a scene.
	Common::Array<Common::String> dayAndTimeStrings = Common::StringTokenizer(gGameProgress->GetTimeblockDisplayName(), ",").split();
	dayAndTimeStrings[0].trim();
	dayAndTimeStrings[1].trim();

	// Add day text.
	UILabel *dayLabel = UI::CreateWidgetActor<UILabel>("Day", mOptionBarRoot);
	dayLabel->GetRectTransform()->SetSizeDelta(config["daySize"].GetValueAsVector2());
	dayLabel->GetRectTransform()->SetAnchor(0.0f, 1.0f);
	dayLabel->GetRectTransform()->SetPivot(0.0f, 1.0f);

	Math::Vector2d dayPos = config["dayPos"].GetValueAsVector2();
	dayPos.setY(dayPos.getY() * -1);
	dayLabel->GetRectTransform()->SetAnchoredPosition(dayPos);

	dayLabel->SetFont(font);
	dayLabel->SetText(dayAndTimeStrings[0]);
	dayLabel->SetHorizonalAlignment(HorizontalAlignment::Center);
	dayLabel->SetVerticalAlignment(VerticalAlignment::Top);
	dayLabel->SetMasked(true);

	// Add time text.
	UILabel *timeLabel = UI::CreateWidgetActor<UILabel>("Time", mOptionBarRoot);
	timeLabel->GetRectTransform()->SetSizeDelta(config["timeSize"].GetValueAsVector2());
	timeLabel->GetRectTransform()->SetAnchor(0.0f, 1.0f);
	timeLabel->GetRectTransform()->SetPivot(0.0f, 1.0f);

	Math::Vector2d timePos = config["timePos"].GetValueAsVector2();
	timePos.setY(timePos.getY() * -1);
	timeLabel->GetRectTransform()->SetAnchoredPosition(timePos);

	timeLabel->SetFont(font);
	timeLabel->SetText(dayAndTimeStrings[1]);
	timeLabel->SetHorizonalAlignment(HorizontalAlignment::Center);
	timeLabel->SetVerticalAlignment(VerticalAlignment::Top);
	timeLabel->SetMasked(true);

	// Add active inventory item button.
	mActiveInventoryItemButton = CreateButton(config, "currInv", mOptionBarRoot->GetOwner());
	mActiveInventoryItemButton->SetPressCallback([this](UIButton *button) {
		Hide();

		// This button usually shows the inventory inspect/closeup of the active inventory item.
		// But it has an odd behavior if the closeup is already active: it closes it!
		if (!gInventoryManager->IsInventoryInspectShowing()) {
			gInventoryManager->InventoryInspect();
		} else {
			gInventoryManager->InventoryUninspect();
		}
	});

	// Since the active inventory item may not be set when first starting the game, zero the size until an image is set.
	// This fixes a bug where the default size of 100x100 causes the option bar to be taller than it visually seems to be, which affects dragging boundaries.
	mActiveInventoryItemButton->GetRectTransform()->SetSizeDelta(Math::Vector2d());

	// Add inventory button.
	mInventoryButton = CreateButton(config, "closed", mOptionBarRoot->GetOwner());
	mInventoryButton->SetPressCallback([this](UIButton *button) {
		Hide();
		gInventoryManager->ShowInventory();
	});

	// Add close inventory button.
	// This button only appears when the inventory is visible, and allows you to exit the inventory via the option bar.
	mExitInventoryButton = CreateButton(config, "open", mOptionBarRoot->GetOwner());
	mExitInventoryButton->SetPressCallback([this](UIButton *button) {
		Hide();
		gInventoryManager->HideInventory();
	});

	// Add exit screen button.
	// This button only appears when exitable screens are up, and allows you to exit that screen.
	mExitScreenButton = CreateButton(config, "invExit", mOptionBarRoot->GetOwner());
	mExitScreenButton->SetPressCallback([this](UIButton *button) {
		Hide();
		gGK3UI->ExitCurrentScreen();
	});

	// Add hint button.
	mHintButton = CreateButton(config, "hint", mOptionBarRoot->GetOwner());
	mHintButton->SetPressCallback([this](UIButton *button) {
		Hide();
		gHintManager->ShowHint();
	});

	// Add radio button.
	mRadioButton = CreateButton(config, "radio", mOptionBarRoot->GetOwner());
	mRadioButton->SetPressCallback([this](UIButton *button) {
		OnRadioButtonPressed();
	});

	// Add camera button.
	mCamerasButton = CreateButton(config, "camera", mOptionBarRoot->GetOwner());
	mCamerasButton->SetPressCallback([this](UIButton *button) {
		mCamerasSection->SetActive(!mCamerasSection->IsActive());
		mOptionsSection->SetActive(false);
	});

	// Add cinematics button.
	mCinematicsOffButton = CreateButton(config, "cine", mOptionBarRoot->GetOwner());
	mCinematicsOffButton->SetPressCallback([this](UIButton *button) { OnCinematicsButtonPressed(button); });

	mCinematicsOnButton = CreateButton(config, "cineoff", mOptionBarRoot->GetOwner());
	mCinematicsOnButton->SetPressCallback([this](UIButton *button) { OnCinematicsButtonPressed(button); });
	RefreshCinematicsButtonState();

	// Add help button.
	mHelpButton = CreateButton(config, "help", mOptionBarRoot->GetOwner());
	mHelpButton->SetPressCallback([this](UIButton *button) {
		Hide();
		gGK3UI->ShowHelpScreen();
	});

	// Add options button.
	mOptionsButton = CreateButton(config, "options", mOptionBarRoot->GetOwner());
	mOptionsButton->SetPressCallback([this](UIButton *button) {
		mCamerasSection->SetActive(false);
		mOptionsSection->SetActive(!mOptionsSection->IsActive());
		mGlobalVolumeSlider->SetValueSilently(gAudioManager->GetMasterVolume());
	});

	// Add close button.
	UIButton *closeButton = CreateButton(config, "exit", mOptionBarRoot->GetOwner());
	closeButton->SetPressCallback([this](UIButton *button) {
		Hide();
	});
}

void OptionBar::CreateCamerasSection(Common::HashMap<Common::String, IniKeyValue> &config) {
	// Add background image.
	UIImage *backgroundImage = UI::CreateWidgetActor<UIImage>("CamerasSection", mOptionBarRoot);
	backgroundImage->SetTexture(gAssetManager->LoadAsset<Texture>(config["camBackSprite"].value), true);
	mCamerasSection = backgroundImage->GetOwner();

	// Position directly below main section.
	backgroundImage->GetRectTransform()->SetAnchor(0.0f, 0.0f);
	backgroundImage->GetRectTransform()->SetPivot(0.0f, 1.0f);
	backgroundImage->SetReceivesInput(true);
}

void OptionBar::CreateOptionsSection(Common::HashMap<Common::String, IniKeyValue> &config) {
	// Add background image.
	UIImage *backgroundImage = UI::CreateWidgetActor<UIImage>("OptionsSection", mOptionBarRoot);
	backgroundImage->SetTexture(gAssetManager->LoadAsset<Texture>(config["optBackSprite"].value), true);
	mOptionsSection = backgroundImage->GetOwner();

	// Position directly below main section.
	backgroundImage->GetRectTransform()->SetAnchor(0.0f, 0.0f);
	backgroundImage->GetRectTransform()->SetPivot(0.0f, 1.0f);
	backgroundImage->SetReceivesInput(true);

	// Create volume slider.
	mGlobalVolumeSlider = CreateSlider(config, "optSlider", mOptionsSection);
	mGlobalVolumeSlider->SetValueChangeCallback([this](float value) { OnGlobalVolumeSliderValueChanged(value); });

	// Create save button.
	UIButton *saveButton = CreateButton(config, "optSave", mOptionsSection);
	saveButton->SetPressCallback([this](UIButton *button) {
		Hide();
		gGK3UI->ShowSaveScreen();
	});

	// Create restore button.
	UIButton *restoreButton = CreateButton(config, "optRestore", mOptionsSection);
	restoreButton->SetPressCallback([this](UIButton *button) {
		Hide();
		gGK3UI->ShowLoadScreen();
	});

	// Created "advanced options" button.
	UIButton *advOptButton = CreateButton(config, "optAdvanced", mOptionsSection);
	advOptButton->SetPressCallback([this](UIButton *button) {
		mAdvancedOptionsSection->SetActive(!this->mAdvancedOptionsSection->IsActive());
		KeepOnScreen();
	});

	// Create "quit game" button.
	UIButton *quitButton = CreateButton(config, "optQuit", mOptionsSection);
	quitButton->SetPressCallback([this](UIButton *button) {
		Hide();
		gGK3UI->ShowQuitPopup();
	});

	// Create advanced options section.
	CreateAdvancedOptionsSection(config);
}

void OptionBar::CreateAdvancedOptionsSection(Common::HashMap<Common::String, IniKeyValue> &config) {
	// Add background image.
	UIImage *backgroundImage = UI::CreateWidgetActor<UIImage>("AdvOptionsSection", mOptionsSection);
	backgroundImage->SetTexture(gAssetManager->LoadAsset<Texture>(config["advOptBackSprite"].value), true);
	mAdvancedOptionsSection = backgroundImage->GetOwner();

	// Position directly below main section.
	backgroundImage->GetRectTransform()->SetAnchor(0.0f, 0.0f);
	backgroundImage->GetRectTransform()->SetPivot(0.0f, 1.0f);
	backgroundImage->SetReceivesInput(true);

	// Create sound options button.
	UIButton *soundOptsButton = CreateButton(config, "advOptSound", mAdvancedOptionsSection);
	soundOptsButton->SetPressCallback([this](UIButton *button) { OnSoundOptionsButtonPressed(button); });

	// Create graphics options button.
	UIButton *graphicsOptsButton = CreateButton(config, "advOptGraphics", mAdvancedOptionsSection);
	graphicsOptsButton->SetPressCallback([this](UIButton *button) { OnGraphicsOptionsButtonPressed(button); });

	// Create game options button.
	UIButton *gameOptsButton = CreateButton(config, "advOptGame", mAdvancedOptionsSection);
	gameOptsButton->SetPressCallback([this](UIButton *button) { OnGameOptionsButtonPressed(button); });

	// Create each subsection...
	CreateSoundOptionsSection(config);
	CreateGraphicOptionsSection(config);
	CreateGameOptionsSection(config);
}

void OptionBar::CreateSoundOptionsSection(Common::HashMap<Common::String, IniKeyValue> &config) {
	// Add background image.
	UIImage *backgroundImage = UI::CreateWidgetActor<UIImage>("SoundOptions", mAdvancedOptionsSection);
	backgroundImage->SetTexture(gAssetManager->LoadAsset<Texture>(config["soundOptBackSprite"].value), true);
	mSoundOptionsSection = backgroundImage->GetOwner();

	// Position directly below main section.
	backgroundImage->GetRectTransform()->SetAnchor(0.0f, 0.0f);
	backgroundImage->GetRectTransform()->SetPivot(0.0f, 1.0f);
	backgroundImage->SetReceivesInput(true);

	// Create global volume slider.
	mGlobalVolumeSliderSecondary = CreateSlider(config, "optSoundGlobalSlider", mSoundOptionsSection);
	mGlobalVolumeSliderSecondary->SetValueChangeCallback([this](float value) { OnGlobalVolumeSliderValueChanged(value); });

	// Create global mute toggle.
	mGlobalMuteToggle = CreateToggle(config, "soundOptGlobal", mSoundOptionsSection);
	mGlobalMuteToggle->SetToggleCallback([](bool isOn) {
		gAudioManager->SetMuted(isOn);
	});

	// Create sfx volume slider.
	mSfxVolumeSlider = CreateSlider(config, "optSoundSfxSlider", mSoundOptionsSection);
	mSfxVolumeSlider->SetValueChangeCallback([](float value) {
		// The SFX volume slider also controls ambient volume.
		gAudioManager->SetVolume(AudioType::SFX, value);
		gAudioManager->SetVolume(AudioType::Ambient, value);
	});

	// Create sfx mute toggle.
	mSfxMuteToggle = CreateToggle(config, "soundOptSfx", mSoundOptionsSection);
	mSfxMuteToggle->SetToggleCallback([](bool isOn) {
		// The SFX toggle also controls ambient.
		gAudioManager->SetMuted(AudioType::SFX, isOn);
		gAudioManager->SetMuted(AudioType::Ambient, isOn);
	});

	// Create VO volume slider.
	mVoVolumeSlider = CreateSlider(config, "optSoundDialogueSlider", mSoundOptionsSection);
	mVoVolumeSlider->SetValueChangeCallback([](float value) {
		gAudioManager->SetVolume(AudioType::VO, value);
	});

	// Create VO mute toggle.
	mVoMuteToggle = CreateToggle(config, "soundOptDialogue", mSoundOptionsSection);
	mVoMuteToggle->SetToggleCallback([](bool isOn) {
		gAudioManager->SetMuted(AudioType::VO, isOn);
	});

	// Create music volume slider.
	mMusicVolumeSlider = CreateSlider(config, "optSoundMusicSlider", mSoundOptionsSection);
	mMusicVolumeSlider->SetValueChangeCallback([](float value) {
		gAudioManager->SetVolume(AudioType::Music, value);
	});

	// Create music mute toggle.
	mMusicMuteToggle = CreateToggle(config, "soundOptMusic", mSoundOptionsSection);
	mMusicMuteToggle->SetToggleCallback([](bool isOn) {
		gAudioManager->SetMuted(AudioType::Music, isOn);
	});

	// Create max sounds slider.
	UISlider *maxSoundsSlider = CreateSlider(config, "optSoundNumSlider", mSoundOptionsSection);
	maxSoundsSlider->SetValueChangeCallback([](float value) {
		warning("STUB: max sounds option is not implemented");
	});
}

void OptionBar::CreateGraphicOptionsSection(Common::HashMap<Common::String, IniKeyValue> &config) {
	// Add background image.
	UIImage *backgroundImage = UI::CreateWidgetActor<UIImage>("GraphicsOptions", mAdvancedOptionsSection);
	backgroundImage->SetTexture(gAssetManager->LoadAsset<Texture>(config["graphicsOptBackSprite"].value), true);
	mGraphicOptionsSection = backgroundImage->GetOwner();

	// Position directly below main section.
	backgroundImage->GetRectTransform()->SetAnchor(0.0f, 0.0f);
	backgroundImage->GetRectTransform()->SetPivot(0.0f, 1.0f);
	backgroundImage->SetReceivesInput(true);

	// TODO: Gamma slider

	// TODO: 3D driver dropdown

	// Create "incremental rendering" text (text can be "disabled", like a button, if graphics system doesn't support this option).
	UIButton *incRenderingText = CreateButton(config, "graphOptIncrementalText", mGraphicOptionsSection, false);
	incRenderingText->SetUpTexture(gAssetManager->LoadAsset<Texture>(config["graphOptIncrementalEnabled"].value));
	incRenderingText->SetDisabledTexture(gAssetManager->LoadAsset<Texture>(config["graphOptIncrementalDisabled"].value));
	incRenderingText->SetReceivesInput(false);

	// Create "incremental rendering" toggle.
	UIToggle *incRenderingToggle = CreateToggle(config, "graphOptIncremental", mGraphicOptionsSection);
	incRenderingToggle->SetToggleCallback([](bool isOn) {
		warning("STUB: incremental rendering option is not implemented");
	});

	// Create advanced graphics options button.
	UIButton *advGraphicsButton = CreateButton(config, "graphOptAdvanced", mGraphicOptionsSection);
	advGraphicsButton->SetPressCallback([this](UIButton *button) {
		mAdvancedGraphicOptionsSection->SetActive(!mAdvancedGraphicOptionsSection->IsActive());

		if (mAdvancedGraphicOptionsSection->IsActive()) {
			mMipmapsToggle->SetValue(gRenderer->UseMipmaps());
			mTrilinearFilteringToggle->SetValue(gRenderer->UseTrilinearFiltering());
		}
	});

	CreateAdvancedGraphicOptionsSection(config);

	// There is no resolution dropdown: ScummVM owns the window size and fullscreen state.

	// Create 3D driver dropdown.
	{
		UIDropdown *mDriverDropdown = new UIDropdown("3DDriverDropdown", this);
		RectTransform *driverDropdownRT = mDriverDropdown->GetComponent<RectTransform>();
		driverDropdownRT->SetParent(mGraphicOptionsSection->GetTransform());
		driverDropdownRT->SetAnchor(AnchorPreset::TopLeft);

		// Dropdown sizes in the config file seem wrong, at least based on what I'm expecting.
		// e.g. this one says height is 39, but the area in the art is clearly 15...
		Math::Vector2d dropdownSize = config["graphOptDriverBoxSize"].GetValueAsVector2();
		dropdownSize.setY(15);

		// Dropdown position is also a bit weird - the pos is from top-left, but it's the bottom-left corner pos.
		Math::Vector2d dropdownPos = config["graphOptDriverBoxPos"].GetValueAsVector2();
		dropdownPos.setY(dropdownPos.getY() - dropdownSize.getY());
		dropdownPos.setY(dropdownPos.getY() * -1);

		driverDropdownRT->SetAnchoredPosition(dropdownPos);
		driverDropdownRT->SetSizeDelta(dropdownSize);

		mDriverDropdown->SetChoices({"OpenGL"});
		// mDriverDropdown->SetCurrentChoice("OpenGL");
		mDriverDropdown->SetMaxVisibleChoices(5);
	}
}

void OptionBar::CreateAdvancedGraphicOptionsSection(Common::HashMap<Common::String, IniKeyValue> &config) {
	// Add background image.
	UIImage *backgroundImage = UI::CreateWidgetActor<UIImage>("AdvancedGraphicSection", mGraphicOptionsSection);
	backgroundImage->SetTexture(gAssetManager->LoadAsset<Texture>(config["advGraphOptBackSprite"].value), true);
	mAdvancedGraphicOptionsSection = backgroundImage->GetOwner();

	// Position directly below main section.
	backgroundImage->GetRectTransform()->SetAnchor(0.0f, 0.0f);
	backgroundImage->GetRectTransform()->SetPivot(0.0f, 1.0f);
	backgroundImage->SetReceivesInput(true);

	// TODO: Texture quality dropdown
	// TODO: Lighting quality dropdown

	// Create "mipmap" text (text can be "disabled", like a button, if graphics system doesn't support this option).
	UIButton *mipmapText = CreateButton(config, "advGraphOptMipMapText", mAdvancedGraphicOptionsSection, false);
	mipmapText->SetUpTexture(gAssetManager->LoadAsset<Texture>(config["advGraphOptMipMapEnabled"].value));
	mipmapText->SetDisabledTexture(gAssetManager->LoadAsset<Texture>(config["advGraphOptMipMapDisabled"].value));
	mipmapText->SetReceivesInput(false);

	// Create "mipmap" toggle.
	mMipmapsToggle = CreateToggle(config, "advGraphOptMipMap", mAdvancedGraphicOptionsSection);
	mMipmapsToggle->SetToggleCallback([](bool isOn) {
		gRenderer->SetUseMipmaps(isOn);
	});

	// Create "animation interpolation" text (text can be "disabled", like a button, if graphics system doesn't support this option).
	UIButton *animInterpText = CreateButton(config, "advGraphOptInterpolationText", mAdvancedGraphicOptionsSection, false);
	animInterpText->SetUpTexture(gAssetManager->LoadAsset<Texture>(config["advGraphOptInterpolationEnabled"].value));
	animInterpText->SetDisabledTexture(gAssetManager->LoadAsset<Texture>(config["advGraphOptInterpolationDisabled"].value));
	animInterpText->SetReceivesInput(false);

	// Create "animation interpolation" toggle.
	UIToggle *animInterpToggle = CreateToggle(config, "advGraphOptInterpolation", mAdvancedGraphicOptionsSection);
	animInterpToggle->SetToggleCallback([](bool isOn) {
		warning("STUB: animation interpolation option is not implemented");
	});

	// Create "trilinear filtering" text (text can be "disabled", like a button, if graphics system doesn't support this option).
	UIButton *filteringText = CreateButton(config, "advGraphOptFilteringText", mAdvancedGraphicOptionsSection, false);
	filteringText->SetUpTexture(gAssetManager->LoadAsset<Texture>(config["advGraphOptFilteringEnabled"].value));
	filteringText->SetDisabledTexture(gAssetManager->LoadAsset<Texture>(config["advGraphOptFilteringDisabled"].value));
	filteringText->SetReceivesInput(false);

	// Create "trilinear filtering" toggle.
	mTrilinearFilteringToggle = CreateToggle(config, "advGraphOptFiltering", mAdvancedGraphicOptionsSection);
	mTrilinearFilteringToggle->SetToggleCallback([](bool isOn) {
		gRenderer->SetUseTrilinearFiltering(isOn);
	});

	// Create "lod" text (text can be "disabled", like a button, if graphics system doesn't support this option).
	UIButton *lodText = CreateButton(config, "advGraphOptLODText", mAdvancedGraphicOptionsSection, false);
	lodText->SetUpTexture(gAssetManager->LoadAsset<Texture>(config["advGraphOptLODEnabled"].value));
	lodText->SetDisabledTexture(gAssetManager->LoadAsset<Texture>(config["advGraphOptLODDisabled"].value));
	lodText->SetReceivesInput(false);

	// TODO: LOD Slider
}

void OptionBar::CreateGameOptionsSection(Common::HashMap<Common::String, IniKeyValue> &config) {
	// Add background image.
	UIImage *backgroundImage = UI::CreateWidgetActor<UIImage>("GameOptionsSection", mAdvancedOptionsSection);
	backgroundImage->SetTexture(gAssetManager->LoadAsset<Texture>(config["gameOptBackSprite"].value), true);
	mGameOptionsSection = backgroundImage->GetOwner();

	// Position directly below main section.
	backgroundImage->GetRectTransform()->SetAnchor(0.0f, 0.0f);
	backgroundImage->GetRectTransform()->SetPivot(0.0f, 1.0f);
	backgroundImage->SetReceivesInput(true);

	// Create glide camera toggle.
	mCameraGlideToggle = CreateToggle(config, "gameOptGlide", mGameOptionsSection);
	mCameraGlideToggle->SetToggleCallback([](bool isOn) {
		GameCamera::SetCameraGlideEnabled(isOn);
	});

	// Create captions toggle.
	mCaptionsToggle = CreateToggle(config, "gameOptCaptions", mGameOptionsSection);
	mCaptionsToggle->SetToggleCallback([](bool isOn) {
		CaptionsOverlay::SetCaptionsEnabled(isOn);
	});

	// Create keyboard controls button.
	UIButton *controlsButton = CreateButton(config, "gameOptControls", mGameOptionsSection);
	controlsButton->SetPressCallback([](UIButton *button) {
		warning("STUB: keyboard controls screen is not implemented");
	});
}

void OptionBar::OnRadioButtonPressed() {
	Hide();
	gActionManager->ExecuteSheepAction(Common::String::format("wait CallSheep(\"%s\", \"RadioButton$\")", gLocationManager->GetLocation().c_str()));
}

void OptionBar::OnCinematicsButtonPressed(UIButton *button) {
	if (button == mCinematicsOffButton) {
		GameCamera::SetCinematicsEnabled(false);
	} else if (button == mCinematicsOnButton) {
		GameCamera::SetCinematicsEnabled(true);
	}
	RefreshCinematicsButtonState();
}

void OptionBar::RefreshCinematicsButtonState() {
	bool cinematicsEnabled = GameCamera::AreCinematicsEnabled();
	mCinematicsOffButton->SetEnabled(cinematicsEnabled);
	mCinematicsOnButton->SetEnabled(!cinematicsEnabled);
}

void OptionBar::OnSoundOptionsButtonPressed(UIButton *button) {
	// Toggle UI elements and keep on-screen if size expands.
	mSoundOptionsSection->SetActive(!mSoundOptionsSection->IsActive());
	mGraphicOptionsSection->SetActive(false);
	mGameOptionsSection->SetActive(false);

	// If active, refresh options in this section.
	if (mSoundOptionsSection->IsActive()) {
		// Set toggles based on audio system state.
		// NOTE: the SFX toggle affects both SFX/Ambient audio types...BUT the initial state is only based on SFX state for...idk reasons.
		mGlobalMuteToggle->SetValue(gAudioManager->GetMuted());
		mSfxMuteToggle->SetValue(gAudioManager->GetMuted(AudioType::SFX));
		mVoMuteToggle->SetValue(gAudioManager->GetMuted(AudioType::VO));
		mMusicMuteToggle->SetValue(gAudioManager->GetMuted(AudioType::Music));

		// Set sliders based on audio system state.
		// As with the toggles, SFX slider controls both SFX & Ambient volumes. However, the initial value is set from just SFX.
		// I imagine that Ambient is internally a separate audio type, but to the end user, it is just treated as more SFX.
		mGlobalVolumeSliderSecondary->SetValueSilently(gAudioManager->GetMasterVolume());
		mSfxVolumeSlider->SetValueSilently(gAudioManager->GetVolume(AudioType::SFX));
		mVoVolumeSlider->SetValueSilently(gAudioManager->GetVolume(AudioType::VO));
		mMusicVolumeSlider->SetValueSilently(gAudioManager->GetVolume(AudioType::Music));
	}
}

void OptionBar::OnGlobalVolumeSliderValueChanged(float value) {
	// Change the volume.
	gAudioManager->SetMasterVolume(value);

	// Since there are two (!!) sliders for global volume, make sure they stay in-sync.
	mGlobalVolumeSlider->SetValueSilently(value);
	mGlobalVolumeSliderSecondary->SetValueSilently(value);
}

void OptionBar::OnGraphicsOptionsButtonPressed(UIButton *button) {
	mSoundOptionsSection->SetActive(false);
	mGraphicOptionsSection->SetActive(!this->mGraphicOptionsSection->IsActive());
	mGameOptionsSection->SetActive(false);
}

void OptionBar::OnGameOptionsButtonPressed(UIButton *button) {
	mSoundOptionsSection->SetActive(false);
	mGraphicOptionsSection->SetActive(false);
	mGameOptionsSection->SetActive(!this->mGameOptionsSection->IsActive());

	// Make sure toggles reflect the current preferences.
	mCameraGlideToggle->SetValue(GameCamera::IsCameraGlideEnabled());
	mCaptionsToggle->SetValue(CaptionsOverlay::CaptionsEnabled());
}

} // namespace GK3
