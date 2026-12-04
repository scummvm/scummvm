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

#include "gk3/Engine/Tools/InspectorUtil.h"

#include "common/scummsys.h"

#ifdef USE_IMGUI

#include "backends/imgui/imgui.h"

#include "gk3/Engine/Assets/Asset.h"
#include "math/quat.h"
#include "gk3/Engine/RTTI/TypeInfo.h"
#include "math/vector3d.h"

namespace GK3 {

namespace {
// Dear ImGui's string helper (imgui_stdlib) isn't part of ScummVM's imgui, and Common::String has no writable buffer.
// Edit a copy in a fixed buffer and assign it back when it changed.
bool InputTextString(const char *label, Common::String &str) {
	char buffer[256];
	Common::strlcpy(buffer, str.c_str(), sizeof(buffer));
	if (ImGui::InputText(label, buffer, sizeof(buffer))) {
		str = buffer;
		return true;
	}
	return false;
}
} // namespace

void InspectorUtil::RenderVariables(GTypeInfo *typeInfo, void *instance) {
	// Display a collapsing section for the component, open by default.
	if (ImGui::CollapsingHeader(typeInfo->GetTypeName(), ImGuiTreeNodeFlags_DefaultOpen)) {
		// Since multiple components can have the same variable name (mEnabled), we need to uniquely ID *this* component's variables.
		// This is done by pushing/popping unique IDs in IMGUI.
		ImGui::PushID(instance);

		// Indent the variables within the collapsing section.
		ImGui::Indent();

		// Iterate from subclass to base class, outputting edit fields for each registered variable.
		while (typeInfo != nullptr) {
			for (VariableInfo &variableInfo : typeInfo->GetVariables()) {
				switch (variableInfo.GetType()) {
				case VariableType::Int:
					ImGui::InputInt(variableInfo.GetName(), &variableInfo.GetRef<int>(instance));
					break;

				case VariableType::Bool:
					ImGui::Checkbox(variableInfo.GetName(), &variableInfo.GetRef<bool>(instance));
					break;

				case VariableType::Float:
					ImGui::InputFloat(variableInfo.GetName(), variableInfo.GetPtr<float>(instance));
					break;

				case VariableType::String:
					InputTextString(variableInfo.GetName(), variableInfo.GetRef<Common::String>(instance));
					break;

				case VariableType::Vector2:
					ImGui::DragFloat2(variableInfo.GetName(), variableInfo.GetPtr<float>(instance));
					break;

				case VariableType::Vector3:
					ImGui::DragFloat3(variableInfo.GetName(), variableInfo.GetPtr<float>(instance));
					break;

				case VariableType::Quaternion: {
					Math::Quaternion &quat = variableInfo.GetRef<Math::Quaternion>(instance);
					Math::Angle angleZ, angleY, angleX;
					quat.getEuler(&angleZ, &angleY, &angleX, Math::EO_ZYX);
					Math::Vector3d eulerAngles(angleX.getRadians(), angleY.getRadians(), angleZ.getRadians());
					ImGui::DragFloat3(variableInfo.GetName(), eulerAngles.getData());
					quat = Math::Quaternion::fromEuler(Math::Angle::fromRadians(eulerAngles.z()), Math::Angle::fromRadians(eulerAngles.y()), Math::Angle::fromRadians(eulerAngles.x()), Math::EO_ZYX);
					break;
				}

				case VariableType::Asset: {
					Asset **asset = variableInfo.GetPtr<Asset *>(instance);
					if ((*asset) == nullptr) {
						ImGui::LabelText(variableInfo.GetName(), "null");
					} else {
						ImGui::LabelText(variableInfo.GetName(), "%s [%s]", (*asset)->GetName().c_str(), (*asset)->GetTypeName());
					}
					break;
				}

					// TODO: Pointer-to-type variables
					// TODO: Callbacks
					// TODO: Assets
					// TODO: Structs

				default:
					// Just display name, but uneditable.
					ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), "%s", variableInfo.GetName());
					break;
				}
			}
			typeInfo = typeInfo->GetBaseType();
		}

		ImGui::Unindent();
		ImGui::PopID();
	}
}

} // namespace GK3

#endif // USE_IMGUI
