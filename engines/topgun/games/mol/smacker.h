/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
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

#ifndef TOPGUN_GAMES_MOL_SMACKER_H
#define TOPGUN_GAMES_MOL_SMACKER_H

#include "common/array.h"
#include "common/rect.h"
#include "common/scummsys.h"
#include "common/str.h"

#include "topgun/games/mol/waveplay_driver.h"
#include "topgun/plugin.h"

namespace Graphics {
struct Surface;
} // End of namespace Graphics

namespace Video {
class SmackerDecoder;
} // End of namespace Video

namespace Topgun {

enum {
	kSmackerFunctionSetupView = 0,
	kSmackerFunctionPlayAnimation = 1,
	kSmackerFunctionSetScreenRes = 2,
	kSmackerFunctionUnload = 3,
	kSmackerFunctionMessageBox = 4,
	kSmackerFunctionRefresh = 5,
	kSmackerFunctionCount = 6,
	kSmackerMaxArguments = 8,
	kSmackerTrackAll = 0xFE000,
	kSmackerFirstTrack = 0x2000,
	kSmackerTrackCount = 7,
	kSmackerOpenInterlace = 0x100000,
	kSmackerOpenDouble = 0x200000,
	kSmackerBufferInterlace = 0x200,
	kSmackerOptionInterlace = 1,
	kSmackerOptionDouble = 2,
	kSmackerPaletteEntries = 256,
	kSmackerPaletteEntrySize = 4,
	kSmackerColorDepth = 8,
	kSmackerBalanceRange = 127,
	kSmackerBoxTypeMask = 0x0F,
	kSmackerBoxOk = 0,
	kSmackerBoxOkCancel = 1,
	kSmackerBoxYesNoCancel = 3,
	kSmackerBoxYesNo = 4,
	kSmackerBoxRetryCancel = 5,
	kSmackerResultOk = 1,
	kSmackerResultCancel = 2,
	kSmackerResultRetry = 4,
	kSmackerResultYes = 6,
	kSmackerResultNo = 7
};

struct SmackerBuffer {
	int32 width = 0;
	int32 height = 0;
	int32 pitch = 0;
	int32 zoomWidth = 0;
	int32 zoomHeight = 0;
	Common::Array<byte> pixels;
	byte remap[kSmackerPaletteEntries];
	byte colorTable[kSmackerPaletteEntries][kSmackerPaletteEntrySize];

	SmackerBuffer();
};

struct SmackerContext : public MolSoundDriverFollower {
	Video::SmackerDecoder *smack = nullptr;
	SmackerBuffer *buffer = nullptr;
	MolSoundDriverDevice *soundDevice = nullptr;
	MolSoundDriverDevice *followedDevice = nullptr;
	bool playing = false;
	bool active = false;
	int32 completionScript = 0;
	int32 completionArgument = 0;
	int32 bufferFlags = 0;
	int32 zoomWidth = 0;
	int32 zoomHeight = 0;
	int32 openFlags = 0;
	int32 loop = 0;
	int32 smackHeight = 0;
	int32 sourceHeight = 0;
	int32 rowStep = 1;
	bool scanlines = false;
	Common::Point32 savedViewportOrigin;

	SmackerContext();
	~SmackerContext() override;

	void followSoundDriver(byte faderLeft, byte faderRight) override;
	void setSoundDevice(MolSoundDriverDevice *device);
	void attachSoundDevice();
	void detachSoundDevice();
};

class SmackerPlugin : public Plugin32 {
public:
	SmackerPlugin(PluginServices32 *host, bool firstBuild);
	~SmackerPlugin() override;

	bool init() override;
	void free() override;
	int findFunction(const Common::String &name) const override;
	int32 callFunction(int function, const int32 *arguments, uint32 count) override;
	void tick() override;
	void focusChanged(bool active) override;

private:
	PluginServices32 *_host;
	bool _firstBuild;
	SmackerContext *_context = nullptr;

	// Lifecycle
	bool initContext();
	void freeContext();

	// Functions called by the scripts
	int32 scriptSetupView(int32 useMolSoundDriver, int32 molSoundDriverObject, int32 bufferFlags, int32 zoomWidth, int32 zoomHeight, int32 options);
	int32 scriptPlayAnimation(int32 stringId, int32 tracks, int32 openFlags, int32 extraBuffer, int32 completionScript, int32 completionArgument, int32 loop);
	int32 scriptSetScreenRes(int32 width, int32 height, int32 restore);
	int32 scriptUnload();
	int32 scriptMessageBox(int32 captionId, int32 textId, int32 type);
	int32 scriptRefresh();

	// Playback
	void playNextFrame();
	void finishAnimation();

	// The calls of the video library
	bool smackOpen(const char *name, uint32 flags);
	void smackClose();
	SmackerBuffer *smackBufferOpen(int32 flags, int32 width, int32 height, int32 zoomWidth, int32 zoomHeight);
	void smackBufferClose();
	void smackBufferClear(byte color);
	void smackBufferNewPalette(const Graphics::Surface &frame, const byte *colors);
	void smackToBufferRect(const Graphics::Surface &frame, const Common::Rect &rect);
	int32 smackBufferBlit(int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, int32 width, int32 height);

	void fillClientBlack();
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_MOL_SMACKER_H
