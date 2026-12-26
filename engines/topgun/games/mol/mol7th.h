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

#ifndef TOPGUN_GAMES_MOL_MOL7TH_H
#define TOPGUN_GAMES_MOL_MOL7TH_H

#include "common/scummsys.h"
#include "common/str.h"

#include "topgun/plugin.h"

namespace Topgun {

enum {
	kMol7thFunctionCount = 8,
	kMol7thBitmapResourceType = 1,
	kMol7thSpriteResourceType = 20,
	kMol7thTextResourceType = 21,
	kMol7thDibWidthOffset = 4,
	kMol7thDibPitchOffset = 8,
	kMol7thDibHeightOffset = 12,
	kMol7thDibFlagsOffset = 16,
	kMol7thDibCompressedFlag = 0x80
};

enum Mol7thFunction {
	kMol7thFunctionDibCopyRect,
	kMol7thFunctionDibGetHeight,
	kMol7thFunctionDibGetWidth,
	kMol7thFunctionDibScale,
	kMol7thFunctionDibScaleClip,
	kMol7thFunctionHideAllSprites,
	kMol7thFunctionGetSignonPath,
	kMol7thFunctionGetBinName
};

struct Mol7thContext {
	bool ready = false;
	bool paletteDevice = false;
};

class Mol7thPlugin : public Plugin32 {
public:
	Mol7thPlugin(PluginServices32 *host);
	~Mol7thPlugin() override;

	bool init() override;
	void free() override;
	int findFunction(const Common::String &name) const override;
	int32 callFunction(int function, const int32 *arguments, uint32 count) override;

private:
	PluginServices32 *_host;
	Mol7thContext *_context = nullptr;

	// Lifecycle
	bool initPluginContext();
	void freePluginContext();
	bool pluginSubsystemsInit();
	void pluginSubsystemsFree();

	// Strings and sprites
	int32 scriptGetSignonPath(int32 slot);
	int32 scriptGetBinName(int32 slot);
	int32 scriptHideAllSprites();

	// Bitmaps
	int32 scriptDibGetHeight(int32 bitmap);
	int32 scriptDibGetWidth(int32 bitmap);
	int32 scriptDibCopyRect(int32 sprite, int32 bitmap, int32 source, uint32 left, uint32 top, uint32 right, uint32 bottom);
	int32 scriptDibScale(int32 sprite, int32 bitmap, int32 source, int32 percentX, int32 percentY);
	int32 scriptDibScaleClip(int32 sprite, int32 bitmap, int32 source, int32 percentX, int32 percentY, uint32 clipWidth, uint32 clipHeight);
	bool dibCheckResources(int32 sprite, int32 bitmap, int32 source);
	int32 dibCopyRect(int32 sprite, int32 bitmap, int32 source, uint32 left, uint32 top, uint32 right, uint32 bottom);
	int32 dibScale(int32 sprite, int32 bitmap, int32 source, int32 percentX, int32 percentY, uint32 clipWidth, uint32 clipHeight);
	void dibReplaceSpriteBitmap(int32 sprite, byte *oldBitmap, byte *newBitmap);
	byte *dibSourceBitmap(const ResourceRecord *source, bool &expanded);
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_MOL_MOL7TH_H
