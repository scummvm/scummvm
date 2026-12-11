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

#include "common/archive.h"
#include "common/path.h"
#include "common/str.h"
#include "engines/engine.h"
#include "audio/mixer.h"
#include "graphics/pixelformat.h"
#include "graphics/surface.h"
#include "video/avi_decoder.h"
#include "video/bink_decoder.h"
#include "video/video_decoder.h"

#include "gk3/Engine/UI/UIVideoImage.h"

#include "gk3/Engine/Rendering/Texture.h"

namespace GK3 {

namespace {
// Max number of frames decoded in a single update when playback falls behind.
const int kMaxFramesPerUpdate = 4;

bool HasVideoExtension(const Common::String &name) {
	return name.hasSuffixIgnoreCase(".bik") || name.hasSuffixIgnoreCase(".avi");
}

// Creates a decoder for the named video, or null if the video doesn't exist or can't be loaded.
// Names can be passed with or without extension (e.g. "intro" or "intro.bik"), in any case.
// The file is looked up through SearchMan (game directory and its Data directory).
Video::VideoDecoder *CreateVideoDecoder(const Common::String &videoName) {
	Common::String name(videoName.c_str());

	// Build the list of candidate file names to try, in order of preference.
	Common::String candidates[3];
	int candidateCount = 0;
	if (HasVideoExtension(name)) {
		candidates[candidateCount++] = name;
	}
	candidates[candidateCount++] = name + ".bik";
	candidates[candidateCount++] = name + ".avi";

	for (int i = 0; i < candidateCount; ++i) {
		Common::Path path(candidates[i]);
		if (!SearchMan.hasFile(path)) {
			continue;
		}

		Common::SeekableReadStream *stream = SearchMan.createReadStreamForMember(path);
		if (stream == nullptr) {
			continue;
		}

		Video::VideoDecoder *decoder = nullptr;
		if (candidates[i].hasSuffixIgnoreCase(".bik")) {
			decoder = new Video::BinkDecoder();
		} else {
			decoder = new Video::AVIDecoder();
		}

		// On success, the decoder takes ownership of the stream.
		if (decoder->loadStream(stream)) {
			return decoder;
		}
		delete decoder;
	}
	return nullptr;
}
} // namespace

UIVideoImage::UIVideoImage(Actor *owner) : UIImage(owner) {
}

UIVideoImage::~UIVideoImage() {
	// End any playing video (cleans up video memory).
	// The video didn't finish, and the callback's owners may be destroyed already (e.g. the scene is unloading), so it isn't fired.
	mCallback = nullptr;
	EndVideoPlayback();

	// If we have a video texture, we own it - delete it to avoid a memory leak.
	delete mVideoTexture;
}

bool UIVideoImage::Play(const Common::String &videoName, const Function<void()> &callback) {
	// If a video was previously already playing, end that one first.
	EndVideoPlayback();

	// Save passed in callback.
	mCallback = callback;

	// Create the decoder. Names may be passed with or without extension, so we resolve the file ourselves.
	mVideo = CreateVideoDecoder(videoName);
	if (mVideo == nullptr) {
		// Something happened, and video will not play. Clean up and get out of here.
		EndVideoPlayback();
		return false;
	}

	// Decode to RGBA, which is what our textures use.
	// Some formats (e.g. palettized AVIs) can't do this, so surfaces are converted when displayed too.
	mVideo->setOutputPixelFormat(Graphics::PixelFormat::createFormatRGBA32(true));

	// Video audio is played through the mixer at full volume; the user's volume preferences are applied by the mixer per sound type.
	// ScummVM has no movie sound type, and GK3 movies carry sound effects, speech and music, so they follow the SFX volume.
	mVideo->setSoundType(::Audio::Mixer::kSFXSoundType);
	mVideo->setVolume(::Audio::Mixer::kMaxChannelVolume);

	// Begin playback, and decode the first frame right away so the texture is ready on return.
	mPaused = false;
	mVideo->start();
	if (g_engine != nullptr && g_engine->isPaused()) {
		mPaused = true;
		mVideo->pauseVideo(true);
	}
	const Graphics::Surface *firstFrame = mVideo->decodeNextFrame();

	// If a video texture was previously saved, and we're now playing a new movie, delete the old video texture.
	delete mVideoTexture;
	mVideoTexture = new Texture(mVideo->getWidth(), mVideo->getHeight(), Color32::Black);
	if (firstFrame != nullptr) {
		UpdateVideoTexture(*firstFrame);
	} else {
		mVideoTexture->UploadToGPU();
	}

	// Set texture to display on this image, resizing if needed.
	// This only needs to be set once, since we just keep updating the texture's pixels!
	SetTexture(mVideoTexture, true);
	return true;
}

bool UIVideoImage::Play(const Common::String &videoName, const Color32 &transparentColor, const Function<void()> &callback) {
	// Use the passed in color as the transparent color in this video.
	SetTransparentColor(transparentColor);

	// Play per usual.
	return Play(videoName, callback);
}

void UIVideoImage::Stop() {
	// Just end video playback prematurely.
	// If no video is playing, this should do nothing.
	EndVideoPlayback();
}

bool UIVideoImage::IsPlaying() const {
	// Video is playing as long as non-null and not finished.
	return mVideo != nullptr && !mVideo->endOfVideo();
}

void UIVideoImage::Pause(bool pause) {
	if (mVideo == nullptr || mPaused == pause) {
		return;
	}
	mPaused = pause;
	mVideo->pauseVideo(pause);
}

void UIVideoImage::OnUpdate(float deltaTime) {
	if (mVideo == nullptr || mPaused) {
		return;
	}

	// Decode any frames that are due, based on the decoder's own clock (which follows the audio track).
	// If we've fallen behind, decode a few frames in a row, but only upload the last one.
	const Graphics::Surface *latest = nullptr;
	for (int i = 0; i < kMaxFramesPerUpdate && !mVideo->endOfVideo() && mVideo->needsUpdate(); ++i) {
		const Graphics::Surface *frame = mVideo->decodeNextFrame();
		if (frame != nullptr) {
			latest = frame;
		}
	}
	if (latest != nullptr) {
		UpdateVideoTexture(*latest);
	}

	// When the video ends (either naturally or prematurely), video playback is over.
	// Clean up and execute callback.
	if (mVideo->endOfVideo()) {
		EndVideoPlayback();
	}
}

void UIVideoImage::UpdateVideoTexture(const Graphics::Surface &surface) {
	// Make sure the texture is properly sized.
	if (mVideoTexture->GetWidth() != static_cast<uint32_t>(surface.w) || mVideoTexture->GetHeight() != static_cast<uint32_t>(surface.h)) {
		mVideoTexture->Resize(surface.w, surface.h);
	}

	// Textures use RGBA byte order. Convert anything else (palettized frames use the decoder's current palette).
	const Graphics::PixelFormat &format = surface.format;
	Graphics::Surface *converted = nullptr;
	const Graphics::Surface *source = &surface;
	if (format != Graphics::PixelFormat::createFormatRGBA32(true) && format != Graphics::PixelFormat::createFormatRGBA32(false)) {
		converted = surface.convertTo(Graphics::PixelFormat::createFormatRGBA32(true), mVideo->getPalette());
		source = converted;
	}

	// Copy rows, forcing the alpha channel opaque.
	uint8_t *dest = mVideoTexture->GetPixelData();
	const size_t destPitch = static_cast<size_t>(surface.w) * 4;
	for (int y = 0; y < surface.h; ++y) {
		uint8_t *row = dest + y * destPitch;
		memcpy(row, source->getBasePtr(0, y), destPitch);
		for (int x = 0; x < surface.w; ++x) {
			row[x * 4 + 3] = 0xFF;
		}
	}
	if (converted != nullptr) {
		converted->free();
		delete converted;
	}

	// Upload texture data to GPU.
	mVideoTexture->AddDirtyFlags(Texture::DirtyFlags::Pixels);
	mVideoTexture->UploadToGPU();
}

void UIVideoImage::EndVideoPlayback() {
	// Delete any video that was playing.
	if (mVideo != nullptr) {
		delete mVideo;
		mVideo = nullptr;
	}
	mPaused = false;

	// Fire video end callback.
	if (mCallback != nullptr) {
		auto callback = mCallback;
		mCallback = nullptr;
		callback();
	}
}

} // namespace GK3
