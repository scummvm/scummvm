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

// An asset that represents a mouse cursor.
//
#ifndef GK3_ENGINE_UI_CURSOR_H
#define GK3_ENGINE_UI_CURSOR_H

#include "gk3/Engine/Assets/Asset.h"

#include "common/array.h"

#include "gk3/Engine/Rendering/Texture.h"
#include "math/vector2d.h"

namespace GK3 {

class Texture;

class Cursor : public Asset {
	TYPEINFO_SUB(Cursor, Asset);

public:
	Cursor(const Common::String &name, AssetScope scope) : Asset(name, scope) {}
	~Cursor() override;

	void Load(AssetData &data);

	void Activate(bool animate = true);
	void Update(float deltaTime);

	bool IsAnimating() const { return mAnimate; }

private:
	//
	// ASSET DATA
	//
	// Each cursor has one texture.
	// In the case of animated cursors, the texture contains multiple frames.
	Texture *mTexture = nullptr;

	// The number of frames in the texture. Must be at least one.
	int mFrameCount = 1;

	// The position on the cursor that is considered "the tip" of the cursor.
	Math::Vector2d mHotspot;

	// For animated cursors, the speed of the animation.
	float mFramesPerSecond = 0.0f;

	//
	// RUNTIME DATA
	//
	// The RGBA pixels of each frame making up the cursor (all frames have the same size).
	// For animated cursors, there may be multiple entries.
	// The frames are drawn by ScummVM's cursor manager, so they are scaled to the UI scale factor up front.
	Common::Array<Common::Array<uint8_t>> mCursorFrames;

	// Size in pixels of a single (scaled) frame, and the (scaled) hotspot within it.
	int mFrameWidth = 0;
	int mFrameHeight = 0;
	int mFrameHotspotX = 0;
	int mFrameHotspotY = 0;

	// The frame most recently handed to ScummVM's cursor manager (-1 if none).
	int mShownFrame = -1;

	// The scale factor the cursor frames were created at.
	// If the scale factor changes, the cursor frames must be regenerated.
	float mScaleFactor = 0.0f;

	// If true, cursor will animate.
	// Sometimes, we want to purposely disable this.
	bool mAnimate = true;

	// For animated cursors, the current frame index.
	float mFrameIndex = 0.0f;

	bool RecreateCursorFramesIfNeeded();
	void SetCursorFrame(size_t frameIndex);
	void CreateCursorFrames(float scaleFactor);
	void FreeCursorFrames();
};

} // namespace GK3

#endif
