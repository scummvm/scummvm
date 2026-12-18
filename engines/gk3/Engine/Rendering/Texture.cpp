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

#include "gk3/Engine/Math/Interpolate.h"
#include "gk3/Engine/Rendering/Texture.h"

#include "common/file.h"
#include "common/memstream.h"
#include "common/path.h"
#include "common/substream.h"
#include "graphics/palette.h"
#include "graphics/pixelformat.h"
#include "graphics/surface.h"
#include "image/bmp.h"
#include "image/png.h"

#include "gk3/Engine/Rendering/Graphics/GAPI.h"
#include "gk3/Engine/Rendering/PNGCodec.h"
#include "gk3/Engine/Util/ImageResize.h"
#include "gk3/Engine/Reports/ReportManager.h"

namespace GK3 {

namespace {
// Describes the byte order of a pixel format as a ScummVM pixel format, independent of host endianness.
Graphics::PixelFormat GetSurfacePixelFormat(Texture::Format format) {
	switch (format) {
	case Texture::Format::BGR:
		return Graphics::PixelFormat::createFormatBGR24();
	case Texture::Format::RGB:
		return Graphics::PixelFormat::createFormatRGB24();
	case Texture::Format::BGRA:
		return Graphics::PixelFormat::createFormatBGRA32();
	case Texture::Format::RGBA:
	default:
		return Graphics::PixelFormat::createFormatRGBA32();
	}
}

uint8_t GetFormatBytesPerPixel(Texture::Format format) {
	switch (format) {
	case Texture::Format::BGR:
	case Texture::Format::RGB:
		return 3;

	case Texture::Format::BGRA:
	case Texture::Format::RGBA:
	default:
		return 4;
	}
}

} // namespace

TYPEINFO_INIT(Texture, Asset, GENERATE_TYPE_ID) {
	TYPEINFO_VAR(Texture, VariableType::Int, mWidth);
	TYPEINFO_VAR(Texture, VariableType::Int, mHeight);
	TYPEINFO_VAR(Texture, VariableType::Bool, mMipmaps);
}

Texture *Texture::sWhite = nullptr;
Texture *Texture::sBlack = nullptr;

/*static*/ Texture *Texture::GetWhite() {
	if (sWhite == nullptr) {
		sWhite = new Texture(1, 1, Color32::White);
	}
	return sWhite;
}

/*static*/ Texture *Texture::GetBlack() {
	if (sBlack == nullptr) {
		sBlack = new Texture(1, 1, Color32::Black);
	}
	return sBlack;
}

/*static*/ void Texture::DestroyDefaultTextures() {
	delete sWhite;
	sWhite = nullptr;
	delete sBlack;
	sBlack = nullptr;
}

Texture::Texture(uint32_t width, uint32_t height, Format format) : Asset("", AssetScope::Manual),
																   mWidth(width),
																   mHeight(height),
																   mFormat(format),
																   mBytesPerPixel(GetFormatBytesPerPixel(mFormat)) {
	// Create pixel array of desired size.
	size_t pixelsSize = mWidth * mHeight * mBytesPerPixel;
	mPixels = new uint8_t[pixelsSize];
}

Texture::Texture(uint32_t width, uint32_t height, Color32 color, Format format) : Asset("", AssetScope::Manual),
																				  mWidth(width),
																				  mHeight(height),
																				  mFormat(format),
																				  mBytesPerPixel(GetFormatBytesPerPixel(mFormat)) {
	// Create pixel array of desired size.
	int pixelsSize = mWidth * mHeight * mBytesPerPixel;
	mPixels = new uint8_t[pixelsSize];

	// Flood-fill pixels with desired color.
	SetAllPixelsColor(color);
}

Texture::Texture(Common::SeekableReadStream &stream) : Asset("", AssetScope::Manual) {
	LoadInternal(stream);
}

Texture::~Texture() {
	if (mTextureHandle != nullptr) {
		GAPI::Get()->DestroyTexture(mTextureHandle);
	}

	delete[] mPixels;
	mPixels = nullptr;

	delete[] mPalette;
	mPalette = nullptr;

	delete[] mPaletteIndexes;
	mPaletteIndexes = nullptr;
}

void Texture::ReleaseGPUTexture() {
	if (mTextureHandle != nullptr) {
		if (GAPI::Get() != nullptr) {
			GAPI::Get()->DestroyTexture(mTextureHandle);
		}
		mTextureHandle = nullptr;
	}

	// Everything must be uploaded again the next time the texture is used.
	mDirtyFlags = DirtyFlags::Pixels;
	if (mMipmaps) {
		mDirtyFlags |= DirtyFlags::Mipmaps;
	}
}

void Texture::Load(AssetData &data) {
	Common::MemoryReadStream stream(data.bytes.get(), data.length);
	LoadInternal(stream);
}

void Texture::Activate(uint8_t textureUnit) {
	// Make sure we're operating on the correct texture unit, first of all.
	// If this isn't set first, operations in UploadToGPU *may* errantly unbind an existing texture on the current texture unit.
	// This can result in weird render states (e.g. using newly uploaded lightmaps as color textures unintentionally).
	GAPI::Get()->SetTextureUnit(textureUnit);

	// Upload to GPU if dirty.
	UploadToGPU();

	// If UploadToGPU had work to do, it probably already did this.
	// But to be 100% sure, make sure the texture is active/bound to the texture unit!
	if (mTextureHandle != nullptr) {
		GAPI::Get()->ActivateTexture(mTextureHandle);
	}
}

/*static*/ void Texture::Deactivate(uint8_t textureUnit) {
	// We always want to have a valid texture active, to avoid garbage rendering if we accidentally render without an active texture.
	// So always fall back on the white texture, worst case.
	GetWhite()->Activate(textureUnit);
}

void Texture::SetFilterMode(FilterMode filterMode) {
	mFilterMode = filterMode;
	mDirtyFlags |= DirtyFlags::Properties;
}

void Texture::SetWrapMode(WrapMode wrapMode) {
	mWrapMode = wrapMode;
	mDirtyFlags |= DirtyFlags::Properties;
}

void Texture::SetMipmaps(bool useMipmaps) {
	mMipmaps = useMipmaps;
	mDirtyFlags |= DirtyFlags::Mipmaps;
}

void Texture::SetAllPixelsColor(Color32 color) {
	// If this is a palettized image, attempting to change a pixel color triggers conversion to pixel data.
	CreatePixelsFromPaletteData();

	// Must have pixels to continue.
	if (mPixels != nullptr) {
		// Iterate all pixels, setting the color for each.
		for (uint32_t pixelIndex = 0; pixelIndex < mWidth * mHeight; ++pixelIndex) {
			uint32_t pixelByteIndex = pixelIndex * mBytesPerPixel;
			if (mFormat == Format::BGR || mFormat == Format::BGRA) {
				mPixels[pixelByteIndex] = color.b;
				mPixels[pixelByteIndex + 1] = color.g;
				mPixels[pixelByteIndex + 2] = color.r;
			} else {
				mPixels[pixelByteIndex] = color.r;
				mPixels[pixelByteIndex + 1] = color.g;
				mPixels[pixelByteIndex + 2] = color.b;
			}

			if (mBytesPerPixel >= 4) {
				mPixels[pixelByteIndex + 3] = color.a;
			}
		}

		// This dirties the pixel.
		mDirtyFlags |= DirtyFlags::Pixels;
	}
}

void Texture::SetPixelColor(uint32_t x, uint32_t y, Color32 color) {
	// Make sure the x/y passed in are valid.
	uint32_t pixelIndex = y * mWidth + x;
	if (pixelIndex >= mWidth * mHeight) {
		return;
	}

	// Pass off to index version.
	SetPixelColor(pixelIndex, color);
}

void Texture::SetPixelColor(uint32_t pixelIndex, Color32 color) {
	// If this is a palettized image, attempting to change a pixel color triggers conversion to pixel data.
	CreatePixelsFromPaletteData();

	// Need pixels to do this.
	if (mPixels != nullptr) {
		// Update pixel based on format.
		uint32_t pixelByteIndex = pixelIndex * mBytesPerPixel;
		switch (mFormat) {
		case Format::BGR:
			mPixels[pixelByteIndex] = color.b;
			mPixels[pixelByteIndex + 1] = color.g;
			mPixels[pixelByteIndex + 2] = color.r;
			break;

		case Format::RGB:
			mPixels[pixelByteIndex] = color.r;
			mPixels[pixelByteIndex + 1] = color.g;
			mPixels[pixelByteIndex + 2] = color.b;
			break;

		case Format::BGRA:
			mPixels[pixelByteIndex] = color.b;
			mPixels[pixelByteIndex + 1] = color.g;
			mPixels[pixelByteIndex + 2] = color.r;
			mPixels[pixelByteIndex + 3] = color.a;
			break;

		case Format::RGBA:
			mPixels[pixelByteIndex] = color.r;
			mPixels[pixelByteIndex + 1] = color.g;
			mPixels[pixelByteIndex + 2] = color.b;
			mPixels[pixelByteIndex + 3] = color.a;
			break;
		}

		// This dirties the pixel.
		mDirtyFlags |= DirtyFlags::Pixels;
	}
}

Color32 Texture::GetPixelColor(uint32_t x, uint32_t y) const {
	// Get pixel index; if not valid, we have to return something...how about black???
	uint32_t pixelIndex = y * mWidth + x;
	if (pixelIndex >= (mWidth * mHeight)) {
		return Color32::Black;
	}

	// Pass off to index version.
	return GetPixelColor(pixelIndex);
}

Color32 Texture::GetPixelColor(uint32_t pixelIndex) const {
	// Whether this is a pixel-based texture or a palette-based texture, we can retrieve a pixel's color.
	// But each requires a slightly different approach.
	if (mPixels != nullptr) {
		// Get offset into pixel array of desired color.
		uint32_t pixelByteIndex = pixelIndex * mBytesPerPixel;

		// Return color correctly depending on pixel data format.
		switch (mFormat) {
		case Format::BGR:
			return Color32(mPixels[pixelByteIndex + 2],
						   mPixels[pixelByteIndex + 1],
						   mPixels[pixelByteIndex]);

		case Format::RGB:
			return Color32(mPixels[pixelByteIndex],
						   mPixels[pixelByteIndex + 1],
						   mPixels[pixelByteIndex + 2]);

		case Format::BGRA:
			return Color32(mPixels[pixelByteIndex + 2],
						   mPixels[pixelByteIndex + 1],
						   mPixels[pixelByteIndex],
						   mPixels[pixelByteIndex + 3]);

		case Format::RGBA:
			return Color32(mPixels[pixelByteIndex],
						   mPixels[pixelByteIndex + 1],
						   mPixels[pixelByteIndex + 2],
						   mPixels[pixelByteIndex + 3]);
		}
	} else if (mPalette != nullptr && mPaletteIndexes != nullptr) {
		// Palette data is always in BGRA format, but A component is unused.
		int paletteByteIndex = mPaletteIndexes[pixelIndex] * 4;
		return Color32(mPalette[paletteByteIndex + 2],
					   mPalette[paletteByteIndex + 1],
					   mPalette[paletteByteIndex]);
	}

	// This shouldn't happen, but return black worst case???
	return Color32::Black;
}

bool Texture::IsPixelTransparent(uint32_t x, uint32_t y) const {
	// Get the pixel's color.
	Color32 color = GetPixelColor(x, y);

	// If this texture has an alpha channel, a zero alpha is transparent.
	if (mBytesPerPixel == 4) {
		return color.a == 0;
	}

	// If this texture doesn't have an alpha channel, the pixel is transparent if it's magenta.
	return color == Color32::Magenta;
}

void Texture::SetPixelPaletteIndex(uint32_t x, uint32_t y, uint8_t val) {
	// No palette indexes means we can't get a value!
	if (mPaletteIndexes == nullptr) {
		return;
	}

	// If index isn't valid, we also can't get a value.
	uint32_t index = y * mWidth + x;
	if (index >= mWidth * mHeight) {
		return;
	}

	// Set it!
	mPaletteIndexes[index] = val;
}

uint8_t Texture::GetPixelPaletteIndex(uint32_t x, uint32_t y) const {
	// No palette indexes means we can't get a value!
	if (mPaletteIndexes == nullptr) {
		return 0;
	}

	// If index isn't valid...also return zero.
	uint32_t index = y * mWidth + x;
	if (index >= mWidth * mHeight) {
		return 0;
	}

	// Got it!
	return mPaletteIndexes[index];
}

/*static*/ void Texture::BlendPixels(const Texture &source, Texture &dest, uint32_t destX, uint32_t destY) {
	BlendPixels(source, 0, 0, source.mWidth, source.mHeight, dest, destX, destY);
}

/*static*/ void Texture::BlendPixels(const Texture &source, uint32_t sourceX, uint32_t sourceY, uint32_t sourceWidth, uint32_t sourceHeight,
									 Texture &dest, uint32_t destX, uint32_t destY) {
	// TODO: If pixel formats aren't aligned (e.g. RGB source and BGR dest or vice-versa), this code will not give correct results.

	// We can't copy out-of-bounds pixels from the source.
	if (sourceX >= source.mWidth || sourceY >= source.mHeight) {
		return;
	}

	// We can't copy to out-of-bounds pixels in the destination.
	if (destX >= dest.mWidth || destY >= dest.mHeight) {
		return;
	}

	// Brute force copy, pixel by pixel!
	for (uint32_t y = sourceY; y < sourceY + sourceHeight && y < source.mHeight; ++y) {
		for (uint32_t x = sourceX; x < sourceX + sourceWidth && x < source.mWidth; ++x) {
			// Calculate source pixel byte index.
			uint32_t sourcePixelByteIndex = (y * source.mWidth + x) * source.mBytesPerPixel;

			// Calculate dest x/y for this pixel.
			uint32_t copyToX = destX + (x - sourceX);
			uint32_t copyToY = destY + (y - sourceY);
			if (copyToX >= dest.mWidth || copyToY >= dest.mHeight) {
				continue;
			}

			// Calculate dest pixel byte index.
			uint32_t destPixelByteIndex = (copyToY * dest.mWidth + copyToX) * dest.mBytesPerPixel;

			// Interpolate between source/dest pixel colors based on source alpha value.
			// If source alpha is zero, use 100% dest color - this value will be 0.
			// If source alpha is 255, use 100% source color - this value will be 1.
			// If source alpha is between, use X% dest/source color - this value is 0-1.
			float alphaPercent = 1.0f;
			if (source.mBytesPerPixel >= 4) {
				alphaPercent = static_cast<float>(source.mPixels[sourcePixelByteIndex + 3]) / 255.0f;
			} else if (source.mPixels[sourcePixelByteIndex] == 255 && source.mPixels[sourcePixelByteIndex + 2] == 255) {
				alphaPercent = 0.0f;
			}

			// Copy!
			dest.mPixels[destPixelByteIndex] = Interpolate::Linear(dest.mPixels[destPixelByteIndex], source.mPixels[sourcePixelByteIndex], alphaPercent);
			dest.mPixels[destPixelByteIndex + 1] = Interpolate::Linear(dest.mPixels[destPixelByteIndex + 1], source.mPixels[sourcePixelByteIndex + 1], alphaPercent);
			dest.mPixels[destPixelByteIndex + 2] = Interpolate::Linear(dest.mPixels[destPixelByteIndex + 2], source.mPixels[sourcePixelByteIndex + 2], alphaPercent);
		}
	}

	// Don't upload dest to GPU here, since we might be doing a bunch of copy operations in a row.
	// We'll leave it up to the caller to do that manually (for now).
	dest.mDirtyFlags |= DirtyFlags::Pixels;
}

void Texture::SetTransparentColor(const Color32 &color) {
	if (mPixels == nullptr || mBytesPerPixel < 4) {
		LOG_ERROR("ERROR: transparent color can only be set on 32-bit textures.");
		return;
	}

	// Find instances of the desired transparent color and
	// make sure the alpha value is zero.
	int pixelByteCount = mWidth * mHeight * mBytesPerPixel;
	for (int i = 0; i < pixelByteCount; i += mBytesPerPixel) {
		if (mFormat == Format::RGBA && mPixels[i] == color.r && mPixels[i + 1] == color.g && mPixels[i + 2] == color.b) {
			mPixels[i + 3] = 0;
		} else if (mFormat == Format::BGRA && mPixels[i] == color.b && mPixels[i + 1] == color.g && mPixels[i + 2] == color.r) {
			mPixels[i + 3] = 0;
		} else {
			mPixels[i + 3] = 255;
		}
	}

	// Mark dirty so it uploads to GPU on next use.
	mDirtyFlags |= DirtyFlags::Pixels;
}

void Texture::ClearTransparentColor() {
	if (mPixels == nullptr || mBytesPerPixel < 4) {
		LOG_ERROR("ERROR: transparent color can only be cleared on 32-bit textures.");
		return;
	}

	// Make sure all pixels are opaque.
	int pixelByteCount = mWidth * mHeight * mBytesPerPixel;
	for (int i = 0; i < pixelByteCount; i += mBytesPerPixel) {
		mPixels[i + 3] = 255;
	}

	// Mark dirty so it uploads to GPU on next use.
	mDirtyFlags |= DirtyFlags::Pixels;
}

void Texture::ApplyAlphaChannel(const Texture &alphaTexture) {
	// For now, let's assume alpha texture has same width/height as target texture.
	if (alphaTexture.mWidth != mWidth || alphaTexture.mHeight != mHeight) {
		LOG_ERROR("Can't apply alpha texture! Width and height do not match.");
		return;
	}

	// If no pixel data exists, this may be a palettized image - this is an operation that would trigger a conversion to pixel data.
	if (mPixels == nullptr) {
		CreatePixelsFromPaletteData();
		if (mPixels == nullptr) {
			LOG_ERROR("Can't apply alpha texture! No pixel data exists.");
			return;
		}
	}

	// Applying an alpha channel to this image implies it should have an alpha channel!
	// Convert if needed.
	if (mBytesPerPixel < 4) {
		uint8_t *newPixels = new uint8_t[mWidth * mHeight * 4];
		for (uint32_t pixelIndex = 0; pixelIndex < mWidth * mHeight; ++pixelIndex) {
			uint32_t srcByteOffset = pixelIndex * mBytesPerPixel;
			uint32_t dstByteOffset = pixelIndex * 4;

			newPixels[dstByteOffset] = mPixels[srcByteOffset];
			newPixels[dstByteOffset + 1] = mPixels[srcByteOffset + 1];
			newPixels[dstByteOffset + 2] = mPixels[srcByteOffset + 2];
			newPixels[dstByteOffset + 3] = 255;
		}

		delete[] mPixels;
		mPixels = newPixels;

		mBytesPerPixel = 4;
		switch (mFormat) {
		case Format::BGR:
			mFormat = Format::BGRA;
			break;
		case Format::RGB:
			mFormat = Format::RGBA;
			break;
		default:
			LOG_ERROR("Unexpected pixel format in ApplyAlphaChannel!");
			break;
		}

		mDirtyFlags |= DirtyFlags::Pixels;
	}

	// If the alpha texture has a palette, we want to treat the R/G/B values as the alpha value.
	// Palettized textures as alpha channels usually have palette colors like (255, 255, 255, 0) or (128, 128, 128, 0).
	// At least, that's the case in GK3!
	bool useRgbForAlpha = alphaTexture.mPalette != nullptr;

	// For each pixel, copy over the alpha value.
	uint32_t pixelCount = mWidth * mHeight;
	for (uint32_t i = 0; i < pixelCount; ++i) {
		// If RGB is alpha value, just grab R val. Otherwise, +3 to get A val.
		Color32 color = alphaTexture.GetPixelColor(i);
		mPixels[(i * mBytesPerPixel) + 3] = useRgbForAlpha ? color.r : color.a;
	}

	// Pixels are dirty.
	mDirtyFlags |= DirtyFlags::Pixels;

	// If an alpha channel is applied, we'll assume this texture is now translucent.
	mRenderType = RenderType::Translucent;
}

Texture *Texture::Duplicate() {
	Texture *texture = new Texture(GetName(), GetScope());
	texture->mWidth = mWidth;
	texture->mHeight = mHeight;
	texture->mFormat = mFormat;
	texture->mBytesPerPixel = mBytesPerPixel;

	texture->mRenderType = mRenderType;
	texture->mFilterMode = mFilterMode;
	texture->mWrapMode = mWrapMode;
	texture->mMipmaps = mMipmaps;

	if (mPixels != nullptr) {
		size_t byteCount = mWidth * mHeight * mBytesPerPixel;
		texture->mPixels = new uint8_t[byteCount];
		memcpy(texture->mPixels, mPixels, byteCount);
	}

	if (mPalette != nullptr) {
		texture->mPalette = new uint8_t[mPaletteSize];
		texture->mPaletteSize = mPaletteSize;
		memcpy(texture->mPalette, mPalette, mPaletteSize);
	}

	if (mPaletteIndexes != nullptr) {
		texture->mPaletteIndexes = new uint8_t[mWidth * mHeight];
		memcpy(texture->mPaletteIndexes, mPaletteIndexes, mWidth * mHeight);
	}
	return texture;
}

void Texture::FlipVertically() {
	if (mPixels != nullptr) {
		Graphics::Surface surface;
		surface.init(mWidth, mHeight, mWidth * mBytesPerPixel, mPixels, GetSurfacePixelFormat(mFormat));
		surface.flipVertical(Common::Rect(mWidth, mHeight));

		// The pixels are dirty.
		mDirtyFlags |= DirtyFlags::Pixels;
	}
}

void Texture::FlipHorizontally() {
	if (mPixels != nullptr) {
		Graphics::Surface surface;
		surface.init(mWidth, mHeight, mWidth * mBytesPerPixel, mPixels, GetSurfacePixelFormat(mFormat));
		surface.flipHorizontal(Common::Rect(mWidth, mHeight));

		// This dirties the pixels.
		mDirtyFlags |= DirtyFlags::Pixels;
	}
}

void Texture::RotateClockwise() {
	RotatePixels(true);
}

void Texture::RotateCounterclockwise() {
	RotatePixels(false);
}

void Texture::RotatePixels(bool clockwise) {
	if (mPixels != nullptr) {
		// Rotating swaps the image's width and height, so the result goes into a new buffer.
		const uint32_t newWidth = mHeight;
		const uint32_t newHeight = mWidth;
		uint8_t *newPixels = new uint8_t[newWidth * newHeight * mBytesPerPixel];
		for (uint32_t y = 0; y < newHeight; ++y) {
			for (uint32_t x = 0; x < newWidth; ++x) {
				// Clockwise: the first source column becomes the top row, read from the bottom source row upward.
				// Counterclockwise: the first source row becomes the left column, read from the last source column backward.
				uint32_t srcX = clockwise ? y : newHeight - 1 - y;
				uint32_t srcY = clockwise ? newWidth - 1 - x : x;
				memcpy(newPixels + (y * newWidth + x) * mBytesPerPixel, mPixels + (srcY * mWidth + srcX) * mBytesPerPixel, mBytesPerPixel);
			}
		}

		delete[] mPixels;
		mPixels = newPixels;
		mWidth = newWidth;
		mHeight = newHeight;

		// The size changed and every pixel moved.
		AddDirtyFlags(DirtyFlags::Pixels | DirtyFlags::Properties | DirtyFlags::Mipmaps);
	}
}

void Texture::Resize(uint32_t width, uint32_t height) {
	if (mPixels != nullptr) {
		// Create a new pixel array at the desired size.
		uint8_t *newPixels = new uint8_t[width * height * mBytesPerPixel];

		ImageResize::Resize(mPixels, mWidth, mHeight, newPixels, width, height, mBytesPerPixel, ImageResize::Filter::CatmullRom);

		// Update width and height.
		mWidth = width;
		mHeight = height;

		// Replace pixels array.
		delete[] mPixels;
		mPixels = newPixels;

		// Just about everything is dirty.
		// TODO: Since the size changed, maybe we need to create a whole new texture here?
		AddDirtyFlags(DirtyFlags::Pixels | DirtyFlags::Properties | DirtyFlags::Mipmaps);
	}
}

void Texture::Crop(uint32_t width, uint32_t height, bool centered) {
	if (centered) {
		Crop((mWidth / 2) - (width / 2), (mHeight / 2) - (height / 2), width, height);
	} else {
		Crop(0, 0, width, height);
	}
}

void Texture::Crop(uint32_t x, uint32_t y, uint32_t width, uint32_t height) {
	if (mPixels != nullptr) {
		// You must crop within the current dimensions of the texture.
		assert(x < mWidth && y < mHeight && x + width <= mWidth && y + height <= mHeight);

		// Allocate new pixels for the updated size, and copy the cropped region over.
		uint8_t *newPixels = new uint8_t[width * height * mBytesPerPixel];
		Graphics::PixelFormat format = GetSurfacePixelFormat(mFormat);
		Graphics::Surface source;
		source.init(mWidth, mHeight, mWidth * mBytesPerPixel, mPixels, format);
		Graphics::Surface cropped;
		cropped.init(width, height, width * mBytesPerPixel, newPixels, format);
		cropped.copyRectToSurface(source, 0, 0, Common::Rect(x, y, x + width, y + height));

		// Save updated width/height.
		mWidth = width;
		mHeight = height;

		// Replace pixels.
		delete[] mPixels;
		mPixels = newPixels;

		// Mark everything as dirty.
		// TODO: Since the size changed, maybe we need to create a whole new texture here?
		AddDirtyFlags(DirtyFlags::Pixels | DirtyFlags::Properties | DirtyFlags::Mipmaps);
	}
}

void Texture::AddDirtyFlags(DirtyFlags flags) {
	mDirtyFlags |= flags;
}

void Texture::UploadToGPU() {
	// Nothing to do.
	if (mDirtyFlags == DirtyFlags::None) {
		return;
	}

	// If attempting to upload a palettized texture to the GPU for the first time,
	// We need to convert the palette data to pixel data first.
	if (mPixels == nullptr && mPaletteIndexes != nullptr) {
		CreatePixelsFromPaletteData();
	}

	// TODO: To perform upload operations, this function must change the bound texture on the current texture unit.
	// TODO: As a result, it may be a good idea to pass in which texture unit to use?
	// TODO: Alternatively, this function could change the bound texture, but then change it back once it's done uploading...

	// GPU textures have fixed storage. If the size or number of channels changed (Resize, Crop, or palette conversion), the existing texture can't hold the new pixels.
	// Throw it away, so that a new one is created below.
	if (mTextureHandle != nullptr && (mWidth != mGpuWidth || mHeight != mGpuHeight || mBytesPerPixel != mGpuBytesPerPixel)) {
		GAPI::Get()->DestroyTexture(mTextureHandle);
		mTextureHandle = nullptr;
		mDirtyFlags |= DirtyFlags::Pixels | DirtyFlags::Properties | DirtyFlags::Mipmaps;
	}

	// If no texture handle yet, we must create a new texture in the underlying graphics API.
	if (mTextureHandle == nullptr) {
		// Create a texture and set pixels.
		mTextureHandle = GAPI::Get()->CreateTexture(mWidth, mHeight, mFormat, mPixels);
		mGpuWidth = mWidth;
		mGpuHeight = mHeight;
		mGpuBytesPerPixel = mBytesPerPixel;

		// We must upload properties when texture is first generated too.
		mDirtyFlags |= DirtyFlags::Properties;
	} else {
		// If pixel data is dirty, upload new pixel data.
		if ((mDirtyFlags & DirtyFlags::Pixels) != DirtyFlags::None) {
			GAPI::Get()->SetTexturePixels(mTextureHandle, mWidth, mHeight, mFormat, mPixels);

			// If using mipmaps, we must regenerate mipmaps for this texture after changing its pixels.
			if (mMipmaps) {
				GAPI::Get()->GenerateMipmaps(mTextureHandle);
			}
		}
	}

	// Deal with changes to mipmaps enabled/disabled.
	if ((mDirtyFlags & DirtyFlags::Mipmaps) != DirtyFlags::None) {
		// If mipmaps have been enabled, generate mipmaps!
		// Note that if mipmaps have been disabled, we don't bother destroying the mipmaps - we just won't use them (see below).
		if (mMipmaps) {
			GAPI::Get()->GenerateMipmaps(mTextureHandle);
		}

		// Since trilinear filtering depends on mipmaps, we need to modify texture properties if trilinear filtering is enabled.
		if (mFilterMode == FilterMode::Trilinear) {
			mDirtyFlags |= DirtyFlags::Properties;
		}
	}

	// Deal with property changes.
	if ((mDirtyFlags & DirtyFlags::Properties) != DirtyFlags::None) {
		// Set wrap mode for the texture.
		GAPI::Get()->SetTextureWrapMode(mTextureHandle, mWrapMode);

		// Set filter mode for texture.
		GAPI::Get()->SetTextureFilterMode(mTextureHandle, mFilterMode, mMipmaps);
	}

	// We did it all - clear the dirty flags.
	mDirtyFlags = DirtyFlags::None;
}

void Texture::WriteToFile(const Common::String &filePath) {
	Common::DumpFile out;
	if (!out.open(Common::Path(filePath.c_str(), '/'))) {
		LOG_ERROR("Can't write to file %s!", filePath.c_str());
		return;
	}

	bool success;
	if (Common::String(filePath.c_str()).hasSuffixIgnoreCase(".png")) {
		// A palettized texture only has pixel data once it has been converted.
		CreatePixelsFromPaletteData();

		// Describe our pixel data as a ScummVM surface; the PNG writer converts to RGB(A) as needed.
		Graphics::Surface surface;
		surface.init(mWidth, mHeight, mWidth * mBytesPerPixel, mPixels, GetSurfacePixelFormat(mFormat));
		success = Image::writePNG(out, surface);
	} else if (mPalette != nullptr && mPaletteIndexes != nullptr) {
		// Palettized textures are written out as 8-bit BMPs. The texture's palette is BGRA; the BMP writer wants RGB.
		Graphics::Palette palette(mPaletteSize / 4);
		for (uint32_t i = 0; i < palette.size(); ++i) {
			palette.set(i, mPalette[i * 4 + 2], mPalette[i * 4 + 1], mPalette[i * 4]);
		}
		Graphics::Surface surface;
		surface.init(mWidth, mHeight, mWidth, mPaletteIndexes, Graphics::PixelFormat::createFormatCLUT8());
		success = Image::writeBMP(out, surface, palette);
	} else {
		// The BMP writer saves 24-bit BMPs (alpha is not written).
		Graphics::Surface surface;
		surface.init(mWidth, mHeight, mWidth * mBytesPerPixel, mPixels, GetSurfacePixelFormat(mFormat));
		success = Image::writeBMP(out, surface);
	}
	if (!success) {
		LOG_ERROR("Failed to write file %s!", filePath.c_str());
	}
}

void Texture::LoadInternal(Common::SeekableReadStream &stream) {
	// Texture can be in one of three formats:
	// 1) A custom/compressed format.
	// 2) A normal BMP format.
	// 3) A PNG (used for saved game thumbnails).
	// The first 2 byte value can tell us.
	uint16 fileIdentifier = stream.readUint16LE();
	if (fileIdentifier == 0x3136) // 16
	{
		LoadCompressedFormat(stream);
	} else if (fileIdentifier == 0x4D42) // BM
	{
		// The BMP and PNG decoders want to start at the beginning of the file, so back up the 2 bytes we read.
		stream.seek(-2, SEEK_CUR);
		LoadBmpFormat(stream);
	} else if (fileIdentifier == 0x5089) {
		stream.seek(-2, SEEK_CUR);
		LoadPngFormat(stream);
	}

	// This seeeeems to work consistently - if the top-left pixel is transparent or magenta, flag as alpha test.
	if (mHeight > 0 && mWidth > 0) {
		if ((mBytesPerPixel == 4 && mPixels[3] == 0) ||
			(mBytesPerPixel == 3 && mPixels[0] == 255 && mPixels[2] == 255)) {
			mRenderType = RenderType::AlphaTest;
		}
	}
}

void Texture::LoadCompressedFormat(Common::SeekableReadStream &stream) {
	// 2 bytes: compressed file identifier (assumed this has already been read in from constructor).
	// 2 bytes: The compressed format has a second value here.
	uint16 fileIdentifier2 = stream.readUint16LE();
	if (fileIdentifier2 != 0x4D6E) // Mn
	{
		LOG_ERROR("BMP file does not have correct identifier!");
		return;
	}

	// Read width and height values.
	mHeight = stream.readUint16LE();
	mWidth = stream.readUint16LE();

	// All GK3 compressed images are 3BPP.
	// We could store internally as either RGB or BGR - whichever is most convenient.
	mBytesPerPixel = 3;
	mFormat = Format::RGB;

	// Allocate pixels array.
	mPixels = new uint8_t[mWidth * mHeight * mBytesPerPixel];

	// Read in pixel data.
	// This pixel data is stored top-left to bottom-right, so we don't flip (our pixel array starts at top-left corner).
	for (uint32_t y = 0; y < mHeight; ++y) {
		for (uint32_t x = 0; x < mWidth; ++x) {
			int current = (y * mWidth + x) * mBytesPerPixel;
			uint16_t pixel = stream.readUint16LE();

			float red = static_cast<float>((pixel & 0xF800) >> 11);
			float green = static_cast<float>((pixel & 0x07E0) >> 5);
			float blue = static_cast<float>((pixel & 0x001F));

			mPixels[current] = (unsigned char)(red * 255 / 31);
			mPixels[current + 1] = (unsigned char)(green * 255 / 63);
			mPixels[current + 2] = (unsigned char)(blue * 255 / 31);
		}

		// Might need to skip some padding here.
		if ((mWidth & 0x00000001) != 0) {
			stream.readUint16LE();
		}
	}
}

void Texture::LoadBmpFormat(Common::SeekableReadStream &stream) {
	// Several BMPs can be packed back to back in one stream (e.g. BSP lightmaps), but the decoder treats
	// offsets in the BMP header as relative to the start of the stream. So decode from a sub-stream that
	// starts at this BMP, then move past it. The file size field in the header isn't reliable in GK3's data,
	// so the BMP's extent is computed from the pixel data offset and the uncompressed pixel data size.
	const int64 start = stream.pos();
	stream.skip(10);
	const uint32 dataOffset = stream.readUint32LE();
	stream.skip(4);
	const int32 width = stream.readSint32LE();
	const int32 height = stream.readSint32LE();
	stream.skip(2);
	const uint16 bitsPerPixel = stream.readUint16LE();
	const int64 rowSize = ((static_cast<int64>(ABS(width)) * bitsPerPixel + 31) / 32) * 4;
	const int64 end = MIN<int64>(start + dataOffset + rowSize * ABS(height), stream.size());

	Common::SeekableSubReadStream bmpStream(&stream, start, stream.size());

	Image::BitmapDecoder decoder;
	const bool loaded = decoder.loadStream(bmpStream);
	stream.seek(end);
	if (!loaded) {
		LOG_ERROR("Texture %s is not a supported BMP!", mName.c_str());
		return;
	}

	// The decoder returns the rows top to bottom, which is how our pixel array is laid out.
	const Graphics::Surface *surface = decoder.getSurface();
	mWidth = surface->w;
	mHeight = surface->h;
	if (surface->format.isCLUT8()) {
		// For palettized textures, the format isn't in stone until we convert the palette data to pixel data.
		// But given that palette data is only RGB, the pixel data probably won't have alpha.
		mBytesPerPixel = 1;
		mFormat = Format::BGR;

		// Keep the palette as BGRA (the BMP color table layout), where A is an unused placeholder.
		const Graphics::Palette &palette = decoder.getPalette();
		mPaletteSize = palette.size() * 4;
		mPalette = new uint8_t[mPaletteSize];
		for (uint32_t i = 0; i < palette.size(); ++i) {
			uint8 r, g, b;
			palette.get(i, r, g, b);
			mPalette[i * 4] = b;
			mPalette[i * 4 + 1] = g;
			mPalette[i * 4 + 2] = r;
			mPalette[i * 4 + 3] = 0;
		}

		mPaletteIndexes = new uint8_t[mWidth * mHeight];
		for (uint32_t y = 0; y < mHeight; ++y) {
			memcpy(mPaletteIndexes + y * mWidth, surface->getBasePtr(0, y), mWidth);
		}
	} else if (surface->format == Graphics::PixelFormat::createFormatBGR24() ||
			   surface->format == Graphics::PixelFormat::createFormatBGRA32()) {
		mBytesPerPixel = surface->format.bytesPerPixel;
		mFormat = mBytesPerPixel == 4 ? Format::BGRA : Format::BGR;

		mPixels = new uint8_t[mWidth * mHeight * mBytesPerPixel];
		for (uint32_t y = 0; y < mHeight; ++y) {
			memcpy(mPixels + y * mWidth * mBytesPerPixel, surface->getBasePtr(0, y), mWidth * mBytesPerPixel);
		}

		// The alpha byte of a 32-bit BMP is a placeholder; textures are fully opaque (255).
		if (mBytesPerPixel == 4) {
			for (uint32_t i = 3; i < mWidth * mHeight * 4; i += 4) {
				mPixels[i] = 255;
			}
		}
	} else {
		LOG_ERROR("Texture %s has an unsupported BMP bit depth!", mName.c_str());
		mWidth = 0;
		mHeight = 0;
	}
}

void Texture::LoadPngFormat(Common::SeekableReadStream &stream) {
	PNG::ImageData imageData;
	PNG::CodecResult result = PNG::Decode(stream, imageData);
	if (result == PNG::CodecResult::Success) {
		mWidth = imageData.width;
		mHeight = imageData.height;
		mBytesPerPixel = imageData.bytesPerPixel;
		mFormat = Format::RGBA; // the decoder currently always decodes to RGBA format
		mPixels = imageData.pixelData;
	}
}

void Texture::CreatePixelsFromPaletteData() {
	// If this is a palettized texture, but we want to render it or manipulate pixel data, we must generate the pixel data.
	if (mPixels == nullptr && mPalette != nullptr && mPaletteIndexes != nullptr) {
		// We'll assume palette data is in BGRA format, since that's what we read from the BMP file format.
		// Also, since BMP palette data doesn't actually store Alpha (it's placeholder), we can store as 24-bit.
		mBytesPerPixel = 3;
		mFormat = Format::BGR;

		// Allocate pixel array.
		int pixelCount = mWidth * mHeight;
		mPixels = new uint8_t[pixelCount * mBytesPerPixel];

		// Go pixel-by-pixel and fill in the pixels array by converting the palette to pixels.
		for (int pixelIndex = 0; pixelIndex < pixelCount; ++pixelIndex) {
			// Get the palette index this pixel uses and convert it to an offset within the palette index.
			// Remember, palette data is BGRA (even if A is unused), so we must multiply by 4 (for 4 bytes per pixel).
			int paletteByteIndex = mPaletteIndexes[pixelIndex] * 4;

			// Copy color from palette to the pixels array.
			int pixelsByteIndex = pixelIndex * mBytesPerPixel;
			mPixels[pixelsByteIndex] = mPalette[paletteByteIndex];
			mPixels[pixelsByteIndex + 1] = mPalette[paletteByteIndex + 1];
			mPixels[pixelsByteIndex + 2] = mPalette[paletteByteIndex + 2];
		}
	}
}

} // namespace GK3
