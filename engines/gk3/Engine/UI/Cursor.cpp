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

#include "gk3/Engine/UI/Cursor.h"

#include "common/ptr.h"
#include "common/rect.h"
#include "graphics/cursorman.h"
#include "graphics/pixelformat.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/GK3/GKPrefs.h"
#include "gk3/Engine/IO/Ini/IniReader.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Util/ImageResize.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/Engine/Input/InputManager.h"
#include "gk3/Engine/Rendering/Graphics/GAPI.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/UI/UIUtil.h"

namespace GK3 {

TYPEINFO_INIT(Cursor, Asset, GENERATE_TYPE_ID) {
	TYPEINFO_VAR(Cursor, VariableType::Bool, mAnimate);
	TYPEINFO_VAR(Cursor, VariableType::Int, mFramesPerSecond);
}

Cursor::~Cursor() {
	FreeCursorFrames();
}

void Cursor::Load(AssetData &data) {
	// Texture used is always the same as the name of the cursor.
	mTexture = gAssetManager->LoadAsset<Texture>(GetNameNoExtension(), GetScope());
	if (mTexture == nullptr) {
		LOG_ERROR("Create cursor %s failed: couldn't load texture.", mName.c_str());
		return;
	}

	// Parse data from ini format.
	bool hotspotIsPercent = false;
	IniReader parser(data.bytes.get(), data.length);
	parser.SetMultipleKeyValuePairsPerLine(false);
	while (parser.ReadLine()) {
		while (parser.ReadKeyValuePair()) {
			const IniKeyValue &keyValue = parser.GetKeyValue();
			if (keyValue.key.equalsIgnoreCase("hotspot")) {
				if (keyValue.value.equalsIgnoreCase("center")) {
					mHotspot.setX(0.5f);
					mHotspot.setY(0.5f);
					hotspotIsPercent = true;
				} else {
					mHotspot = keyValue.GetValueAsVector2();
				}
			} else if (keyValue.key.equalsIgnoreCase("frame count")) {
				mFrameCount = MAX(keyValue.GetValueAsInt(), 1);
			} else if (keyValue.key.equalsIgnoreCase("frame rate")) {
				mFramesPerSecond = static_cast<float>(keyValue.GetValueAsInt());
			} else if (keyValue.key.equalsIgnoreCase("allow fading")) {
				// TODO
				// keyValue.GetValueAsBool();
			}
			// Function
			// Source Opacity
			// Destination Opacity
		}
	}

	// If hotspot was a percent, convert to pixel position.
	if (hotspotIsPercent) {
		uint32_t frameWidth = mTexture->GetWidth() / mFrameCount;
		uint32_t frameHeight = mTexture->GetHeight();
		mHotspot.setX(frameWidth * mHotspot.getX());
		mHotspot.setY(frameHeight * mHotspot.getY());
	}

	// Convert the texture data into individual cursor frames.
	RecreateCursorFramesIfNeeded();
}

void Cursor::Activate(bool animate) {
	// See if this cursor needs its frames recreated (due to scale factor change).
	RecreateCursorFramesIfNeeded();

	// Set to first frame.
	mFrameIndex = 0.0f;
	SetCursorFrame(0);
	if (!gInputManager->IsMouseLocked()) {
		CursorMan.showMouse(true);
	}

	// Save animation pref.
	mAnimate = animate;
}

void Cursor::Update(float deltaTime) {
	// See if this cursor needs its frames recreated (due to scale factor change).
	if (RecreateCursorFramesIfNeeded()) {
		SetCursorFrame(static_cast<size_t>(mFrameIndex));
	}

	// Only need to update if there are multiple frames to animate.
	if (!mAnimate || mCursorFrames.size() < 2) {
		return;
	}

	// Increase timer, but keep in bounds.
	mFrameIndex += mFramesPerSecond * deltaTime;
	while (mFrameIndex >= mCursorFrames.size()) {
		mFrameIndex -= mCursorFrames.size();
	}

	// Set frame (only when it changed, since updating the cursor re-uploads it to the GPU).
	if (static_cast<int>(mFrameIndex) != mShownFrame) {
		SetCursorFrame(static_cast<size_t>(mFrameIndex));
	}
}

void Cursor::SetCursorFrame(size_t frameIndex) {
	if (frameIndex >= mCursorFrames.size()) {
		return;
	}
	mShownFrame = static_cast<int>(frameIndex);

	// ScummVM's graphics backend draws the cursor on top of the rendered frame (including while videos play and in fullscreen).
	// The frame is already scaled, so ask the backend not to scale it again (scale of 0).
	// Frames have a real alpha channel. Transparent pixels are 0,0,0,0, so a color key of 0 never matches an opaque pixel
	// (a white key would make opaque white pixels transparent, since no mask is passed).
	Graphics::PixelFormat format = Graphics::PixelFormat::createFormatRGBA32();
	CursorMan.replaceCursor(mCursorFrames[frameIndex].data(), mFrameWidth, mFrameHeight,
							mFrameHotspotX, mFrameHotspotY, 0, &format, nullptr, 0, 0);

	// Changing the cursor can make ScummVM create/bind GL textures behind the graphics API's back.
	if (GAPI::Get() != nullptr) {
		GAPI::Get()->ResetStateCache();
	}
}

bool Cursor::RecreateCursorFramesIfNeeded() {
	float scaleFactor = UI::GetScaleFactor(Prefs::GetMinimumScaleUIHeight(), Prefs::UsePixelPerfectUIScaling(), Prefs::GetUIScalingBias());
	if (!MathUtil::AreEqual(mScaleFactor, scaleFactor)) {
		CreateCursorFrames(scaleFactor);
		return true;
	}
	return false;
}

void Cursor::CreateCursorFrames(float scaleFactor) {
	// Make sure any previously allocated cursor frames are freed.
	FreeCursorFrames();

	// Record the scale factor up front, so a failure below isn't retried (and re-logged) every update.
	mScaleFactor = scaleFactor;

	// Get cursor texture info.
	uint32_t texBytesPerPixel = mTexture->GetBytesPerPixel();
	uint32_t texWidth = mTexture->GetWidth();
	uint32_t texHeight = mTexture->GetHeight();
	uint8_t *texPixels = mTexture->GetPixelData();
	if (texPixels == nullptr || texBytesPerPixel < 3) {
		LOG_ERROR("Create cursor %s failed: texture has no usable pixel data.", mName.c_str());
		return;
	}
	bool texIsBgr = (mTexture->GetFormat() == Texture::Format::BGR || mTexture->GetFormat() == Texture::Format::BGRA);

	// Figure out hotspot pixel.
	int hotspotX = static_cast<int>(mHotspot.getX());
	int hotspotY = static_cast<int>(mHotspot.getY());

	// If scaling the texture, we need to duplicate the texture pixels and resize.
	Common::ScopedPtr<uint8_t, Common::ArrayDeleter<uint8_t>> allocatedPixelData;
	if (!MathUtil::AreEqual(scaleFactor, 1.0f)) {
		// Width and height are increased by scale factor.
		texWidth *= scaleFactor;
		texHeight *= scaleFactor;

		// Make a new set of pixels at the desired size.
		allocatedPixelData.reset(new uint8_t[texWidth * texHeight * texBytesPerPixel]);

		// Resize original pixels into new pixel buffer.
		// Using the box filter avoids color interpolation - needed for color key transparency to work correctly.
		ImageResize::Resize(texPixels, mTexture->GetWidth(), mTexture->GetHeight(),
							allocatedPixelData.get(), texWidth, texHeight, texBytesPerPixel, ImageResize::Filter::Box);
		texPixels = allocatedPixelData.get();

		// Hotspot also adjusts by scale factor.
		hotspotX *= scaleFactor;
		hotspotY *= scaleFactor;
	}
	// BELOW HERE: DO NOT USE mTexture! Use local vars only (texPixels, texWidth, texHeight, etc).

	// Create cursors for each frame.
	if (mFrameCount <= 0 || texWidth < static_cast<uint32_t>(mFrameCount)) {
		LOG_ERROR("Create cursor %s failed: invalid frame count %d for texture width %u.", mName.c_str(), mFrameCount, texWidth);
		return;
	}
	int frameWidth = texWidth / mFrameCount;
	int frameHeight = texHeight;
	for (int i = 0; i < mFrameCount; ++i) {
		// Frames are drawn by ScummVM using an RGBA (byte order) buffer.
		Common::Array<uint8_t> frame(static_cast<size_t>(frameWidth) * frameHeight * 4);

		// Cursor frames are all in a single horizontal row.
		// So x varies by frame index, y is always 0. Width/height are also constant.
		for (int y = 0; y < frameHeight; ++y) {
			const uint8_t *src = texPixels + (static_cast<size_t>(y) * texWidth + static_cast<size_t>(i) * frameWidth) * texBytesPerPixel;
			uint8_t *dst = &frame[static_cast<size_t>(y) * frameWidth * 4];
			for (int x = 0; x < frameWidth; ++x) {
				uint8_t r = texIsBgr ? src[2] : src[0];
				uint8_t g = src[1];
				uint8_t b = texIsBgr ? src[0] : src[2];
				uint8_t a = (texBytesPerPixel >= 4) ? src[3] : 255;

				// If texture is 3BPP, it won't have an alpha channel. But such textures CAN still have transparent pixels.
				// In this case, magenta is treated as transparent.
				if (texBytesPerPixel < 4 && r == 255 && g == 0 && b == 255) {
					r = g = b = a = 0;
				}

				dst[0] = r;
				dst[1] = g;
				dst[2] = b;
				dst[3] = a;
				src += texBytesPerPixel;
				dst += 4;
			}
		}
		mCursorFrames.push_back(Common::move(frame));
	}
	mFrameWidth = frameWidth;
	mFrameHeight = frameHeight;
	mFrameHotspotX = hotspotX;
	mFrameHotspotY = hotspotY;
}

void Cursor::FreeCursorFrames() {
	mCursorFrames.clear();
}

} // namespace GK3
