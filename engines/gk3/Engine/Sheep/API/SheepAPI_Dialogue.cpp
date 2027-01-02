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

#include "gk3/Engine/Sheep/API/SheepAPI_Dialogue.h"

#include "gk3/GK3/Animation/Animation.h"
#include "gk3/GK3/Animation/Animator.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/GK3/Actors/DialogueManager.h"
#include "gk3/GK3/UI/GK3UI.h"
#include "gk3/GK3/Scene/SceneManager.h"

namespace GK3 {

shpvoid StartVoiceOver(const Common::String &dialogueName, int numLines) {
	gDialogueManager->StartDialogue(dialogueName, numLines, false, AddWait());
	return 0;
}
RegFunc2(StartVoiceOver, void, string, int, WAITABLE, REL_FUNC);

shpvoid StartYak(const Common::String &yakAnimationName) {
	AnimParams params;
	params.animation = gAssetManager->LoadAsset<Animation>(yakAnimationName, AssetScope::Scene, "yak");
	params.finishCallback = AddWait();
	params.isYak = true;
	Scene::GetActiveAnimator()->Start(params);
	return 0;
}
RegFunc1(StartYak, void, string, WAITABLE, DEV_FUNC);

shpvoid StartDialogue(const Common::String &licensePlate, int numLines) {
	gDialogueManager->StartDialogue(licensePlate, numLines, true, AddWait());
	return 0;
}
RegFunc2(StartDialogue, void, string, int, WAITABLE, REL_FUNC);

shpvoid StartDialogueNoFidgets(const Common::String &licensePlate, int numLines) {
	gDialogueManager->StartDialogue(licensePlate, numLines, false, AddWait());
	return 0;
}
RegFunc2(StartDialogueNoFidgets, void, string, int, WAITABLE, REL_FUNC);

shpvoid ContinueDialogue(int numLines) {
	gDialogueManager->ContinueDialogue(numLines, true, AddWait());
	return 0;
}
RegFunc1(ContinueDialogue, void, int, WAITABLE, REL_FUNC);

shpvoid ContinueDialogueNoFidgets(int numLines) {
	gDialogueManager->ContinueDialogue(numLines, false, AddWait());
	return 0;
}
RegFunc1(ContinueDialogueNoFidgets, void, int, WAITABLE, REL_FUNC);

shpvoid SetDefaultDialogueCamera(const Common::String &cameraName) {
	return 0;
}
RegFunc1(SetDefaultDialogueCamera, void, string, IMMEDIATE, REL_FUNC);

shpvoid SetConversation(const Common::String &conversationName) {
	gDialogueManager->SetConversation(conversationName, AddWait());
	return 0;
}
RegFunc1(SetConversation, void, string, WAITABLE, REL_FUNC);

shpvoid EndConversation() {
	gDialogueManager->EndConversation(AddWait());
	return 0;
}
RegFunc0(EndConversation, void, WAITABLE, REL_FUNC);

shpvoid AddCaptionDefault(const Common::String &captionText) {
	gGK3UI->AddCaption(captionText);
	return 0;
}
RegFunc1(AddCaptionDefault, void, string, IMMEDIATE, REL_FUNC);

shpvoid AddCaptionEgo(const Common::String &captionText) {
	gGK3UI->AddCaption(captionText, Scene::GetEgoName());
	return 0;
}
RegFunc1(AddCaptionEgo, void, string, IMMEDIATE, REL_FUNC);

shpvoid AddCaptionVoiceOver(const Common::String &captionText) {
	gGK3UI->AddCaption(captionText, "VOICEOVER");
	return 0;
}
RegFunc1(AddCaptionVoiceOver, void, string, IMMEDIATE, REL_FUNC);

shpvoid ClearCaptionText() {
	gGK3UI->HideAllCaptions();
	return 0;
}
RegFunc0(ClearCaptionText, void, IMMEDIATE, DEV_FUNC);

void LinkSheepAPI_Dialogue() {
	StartVoiceOver_Register();
	StartYak_Register();
	StartDialogue_Register();
	StartDialogueNoFidgets_Register();
	ContinueDialogue_Register();
	ContinueDialogueNoFidgets_Register();
	SetDefaultDialogueCamera_Register();
	SetConversation_Register();
	EndConversation_Register();
	AddCaptionDefault_Register();
	AddCaptionEgo_Register();
	AddCaptionVoiceOver_Register();
	ClearCaptionText_Register();
}

} // namespace GK3
