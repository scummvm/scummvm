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

#include "gk3/Engine/Tools/SettingsTool.h"

#include "common/scummsys.h"

#ifdef USE_IMGUI

#include "backends/imgui/imgui.h"

#include "gk3/GK3/GKPrefs.h"
#include "gk3/Engine/Persistence/SaveManager.h"
#include "gk3/Engine/Tools/Tools.h"

namespace GK3 {

namespace {
void AddTooltip(const char *text) {
	ImGui::SameLine();
	ImGui::Text(" (i)");
	if (ImGui::IsItemHovered()) {
		ImGui::BeginTooltip();
		ImGui::Text("%s", text);
		ImGui::EndTooltip();
	}
}
} // namespace

void SettingsTool::Render(bool &toolActive) {
	if (!toolActive) {
		return;
	}

	// Sets the default size of the window on first open.
	ImGui::SetNextWindowSize(ImVec2(430 * Tools::GetScale(), 450 * Tools::GetScale()), ImGuiCond_FirstUseEver);

	// Begin the window. Early out if collapsed.
	if (!ImGui::Begin("Settings", &toolActive)) {
		ImGui::End();
		return;
	}

	bool useOriginalUIScalingLogic = Prefs::UseOriginalUIScalingLogic();
	ImGui::Checkbox(PREFS_USE_ORIGINAL_UI_SCALING_LOGIC, &useOriginalUIScalingLogic);
	AddTooltip("Enables UI scaling logic present in the original game.\nFor example, scaling the title screen, driving screen, and a few others.");
	gSaveManager->GetPrefs()->Set(PREFS_UI, PREFS_USE_ORIGINAL_UI_SCALING_LOGIC, useOriginalUIScalingLogic);

	bool scaleUIsAtHighResolution = Prefs::ScaleUIAtHighResolutions();
	ImGui::Checkbox(PREFS_SCALE_UI_AT_HIGH_RESOLUTIONS, &scaleUIsAtHighResolution);
	AddTooltip("Increases UI scale when playing the game at high resolutions.");
	gSaveManager->GetPrefs()->Set(PREFS_UI, PREFS_SCALE_UI_AT_HIGH_RESOLUTIONS, scaleUIsAtHighResolution);

	int minScaleHeight = Prefs::GetMinimumScaleUIHeight();
	ImGui::SetNextItemWidth(100.0f * Tools::GetScale());
	ImGui::InputInt(PREFS_SCALE_UI_MINIMUM_HEIGHT, &minScaleHeight);
	AddTooltip("If the resolution height is below this value, UI scaling will not occur.\nModify this if you think the UI is too big or too small at your target resolution.");
	gSaveManager->GetPrefs()->Set(PREFS_UI, PREFS_SCALE_UI_MINIMUM_HEIGHT, minScaleHeight);

	bool pixelPerfectUIScaling = Prefs::UsePixelPerfectUIScaling();
	ImGui::Checkbox(PREFS_PIXEL_PERFECT_UI_SCALING, &pixelPerfectUIScaling);
	AddTooltip("Only allows scaling UI if pixel boundaries are maintained.\nDisabling allows very flexible scaling behavior, but expect graphical artifacts.");
	gSaveManager->GetPrefs()->Set(PREFS_UI, PREFS_PIXEL_PERFECT_UI_SCALING, pixelPerfectUIScaling);

	float uiScaleBias = Prefs::GetUIScalingBias();
	ImGui::InputFloat("UI Scale Bias", &uiScaleBias);
	AddTooltip("Adjusts UI scaling factor up or down from calculated values based on your preference.\nFor example, if a UI would usually be scaled 3x, setting this to -1 causes it to only scale 2x.");
	gSaveManager->GetPrefs()->Set(PREFS_UI, PREFS_UI_SCALING_BIAS, uiScaleBias);

	// End window.
	ImGui::End();
}

} // namespace GK3

#endif // USE_IMGUI
