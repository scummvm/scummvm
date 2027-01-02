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

#include "gk3/Engine/Sheep/API/SheepAPI_Animation.h"

#include "gk3/GK3/Animation/Animation.h"
#include "gk3/GK3/Animation/Animator.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Localizer.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/GK3/Scene/SceneManager.h"

namespace GK3 {

shpvoid StartAnimation(const Common::String &animationName) {
	Animation *animation = gAssetManager->LoadAsset<Animation>(animationName, AssetScope::Scene);
	if (animation == nullptr) {
		gReportManager->Log("Error", "gk3 animation '" + animationName + ".anm' not found.");
		return 0;
	}

	gSceneManager->GetScene()->GetAnimator()->Start(animation, AddWait());
	return 0;
}
RegFunc1(StartAnimation, void, string, WAITABLE, REL_FUNC);

shpvoid LoopAnimation(const Common::String &animationName) {
	Animation *animation = gAssetManager->LoadAsset<Animation>(animationName, AssetScope::Scene);
	if (animation != nullptr) {
		AnimParams params;
		params.animation = animation;
		params.loop = true;
		gSceneManager->GetScene()->GetAnimator()->Start(params);
	}
	return 0;
}
RegFunc1(LoopAnimation, void, string, IMMEDIATE, REL_FUNC);

shpvoid StopAnimation(const Common::String &animationName) {
	Animation *animation = gAssetManager->LoadAsset<Animation>(animationName, AssetScope::Scene);
	if (animation != nullptr) {
		gSceneManager->GetScene()->GetAnimator()->Stop(animation);
		Scene::GetGlobalAnimator()->Stop(animation);
	}
	return 0;
}
RegFunc1(StopAnimation, void, string, IMMEDIATE, REL_FUNC);

shpvoid StopAllAnimations() {
	gSceneManager->GetScene()->GetAnimator()->StopAll();
	Scene::GetGlobalAnimator()->StopAll();
	return 0;
}
RegFunc0(StopAllAnimations, void, IMMEDIATE, DEV_FUNC);

shpvoid StartMoveAnimation(const Common::String &animationName) {
	Animation *animation = gAssetManager->LoadAsset<Animation>(animationName, AssetScope::Scene);
	if (animation != nullptr) {
		AnimParams animParams;
		animParams.animation = animation;
		animParams.allowMove = true;
		animParams.finishCallback = AddWait();
		gSceneManager->GetScene()->GetAnimator()->Start(animParams);
	}
	return 0;
}
RegFunc1(StartMoveAnimation, void, string, WAITABLE, REL_FUNC);

shpvoid StartMom(const Common::String &momAnimationName) {
	// MOM assets are localized, but the passed in name should not have a language prefix. We add the "E" here.

	// MOM anims are (unfortunately) localized, even though they don't really have to be.
	// The only aspect of a MOM that warrants localization is YAK file names embedded in the asset, and we can programmatically fix that for new languages.
	// However, official localization (such as French) do localize these assets, so we must take that into account.

	// First, try to load the localized version of the asset.
	Animation *animation = gAssetManager->LoadAsset<Animation>(Localizer::GetLocalePrefix() + momAnimationName, AssetScope::Scene, "mom");
	if (animation == nullptr) {
		// If we can't load that, fall back on the English version. For unofficial localizations, there is no need to localize these files.
		animation = gAssetManager->LoadAsset<Animation>("E" + momAnimationName, AssetScope::Scene, "mom");
	}
	if (animation != nullptr) {
		gSceneManager->GetScene()->GetAnimator()->Start(animation, AddWait());
	}
	return 0;
}
RegFunc1(StartMom, void, string, WAITABLE, REL_FUNC);

/*
shpvoid StartMorphAnimation(Common::String animationName, int animStartFrame, int morphFrames)
{
	return 0;
}
RegFunc3(StartMorphAnimation, void, string, int, int, WAITABLE, REL_FUNC);

shpvoid StopMorphAnimation(Common::String animationName)
{
	return 0;
}
RegFunc1(StopMorphAnimation, void, string, IMMEDIATE, REL_FUNC);

//StopAllMorphAnimations
*/

void LinkSheepAPI_Animation() {
	StartAnimation_Register();
	LoopAnimation_Register();
	StopAnimation_Register();
	StopAllAnimations_Register();
	StartMoveAnimation_Register();
	StartMom_Register();
}

} // namespace GK3
