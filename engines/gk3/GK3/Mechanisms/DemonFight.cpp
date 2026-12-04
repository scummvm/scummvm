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

#include "gk3/GK3/Mechanisms/DemonFight.h"

#include "gk3/GK3/GameProgress.h"
#include "gk3/GK3/Actors/GKActor.h"
#include "gk3/GK3/Heading.h"
#include "gk3/GK3/Scene/SceneManager.h"
#include "gk3/GK3/Actors/Walker.h"

namespace GK3 {

DemonFight::DemonFight() : Actor("DemonFightHelper")
{
    // In this scene, Gabe can't walk freely.
    // Instead, trying to walk sets a flag that tells TE6.SHP to play some move animations.
    gSceneManager.GetScene()->SetWalkOverride([](){
        if(!gGameProgress.GetFlag("Te6GabeWalk"))
        {
            gGameProgress.SetFlag("Te6ClickedOnFloor");
        }
    });

    // Also, the Demon can't walk skip, as that messes up the timing of this fight.
    GKActor* actor = gSceneManager.GetScene()->GetActorByNoun("Asmodeus");
    if(actor != nullptr)
    {
        actor->GetWalker()->SetAllowSkip(false);
    }
}

void DemonFight::OnLateUpdate(float deltaTime)
{
    // Since this Actor isn't officially part of the scene, it doesn't get paused when the scene gets paused.
    // But don't update when the scene is paused (which usually happens if a UI is open over the game).
    if(gSceneManager.GetScene()->IsPaused())
    {
        return;
    }

    // Despite my best efforts, Gabe's "walk backwards" animations during this fight are not cooperating.
    // No matter what I do, Gabe ends up rotating into a wall or the center of the room, and not circling the pentagram as expected.
    // (This likely means there are bugs in GKActor/Model anim rotation code...which is not surprising.)

    // To work around this, the below code forces Gabe to stay on a circular walk path as he moves around the room during the demon fight.
    // The result isn't perfect, but it looks a heck of a lot better than it does without this HACK!
    GKActor* actor = gSceneManager.GetScene()->GetActorByNoun("Gabriel");
    if(actor != nullptr)
    {
        // Only apply fixes while Gabe is actively walking.
        // The Sheepscript for this scene sets this flag when Gabe is walking backwards.
        if(gGameProgress.GetFlag("Te6GabeWalk"))
        {
            // Remember where actor is before we force-update their position.
            Vector3 startPosition = actor->GetPosition();

            // Keep position on a radius around the center of the room.
            const float kWalkRadius = 210.0f;
            Vector3 originToActorDir = Vector3::Normalize(actor->GetPosition());
            actor->SetPosition(originToActorDir * kWalkRadius);

            // Calculate how much we updated the position.
            // This is distance that was lost because we forced Gabe back onto the circular track around the room.
            float adjustPosDistance = (startPosition - actor->GetPosition()).GetLength();

            // Using cross product, we can calculate expected facing direction (looking along movement circle edge).
            Vector3 cross = Vector3::Normalize(Vector3::Cross(Vector3::UnitY, originToActorDir));
            actor->SetForcedFacingDir(cross);
            actor->SetHeading(Heading::FromDirection(cross));

            // This is not very scientific, but it seems to give better positioning results.
            // Because we're forcing Gabe onto a track as he moves around the room, he loses any movement perpendicular to the track.
            // We try to compensate by taking some of the lost movement and reapplying it in the circular movement direction.
            actor->SetPosition(actor->GetPosition() - cross * adjustPosDistance * 0.5f);
        }
        else
        {
            // When not walking, don't force a facing direction - use what's calculated internally.
            actor->SetForcedFacingDir(Vector3::Zero);
        }
    }
}

} // namespace GK3
