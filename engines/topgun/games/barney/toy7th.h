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

#ifndef TOPGUN_GAMES_BARNEY_TOY7TH_H
#define TOPGUN_GAMES_BARNEY_TOY7TH_H

#include "common/scummsys.h"
#include "common/str.h"

#include "topgun/plugin.h"

namespace Topgun {

enum {
	kToy7thFunctionCount = 7,
	kToy7thMaxArguments = 4,
	kToy7thErrorNoDevice = 129,
	kToy7thMessagePerformanceDone = 0x0F10,
	kToy7thMessageBoxOk = 1,
	kToy7thUserNameSize = 256,
	kToy7thProductIdSize = 64,
	kToy7thMaxGifts = 200,
	kToy7thMaxChildNameLength = 50,
	kToy7thColorCount = 256,
	kToy7thBitmapFileHeaderSize = 14,
	kToy7thBitmapInfoHeaderSize = 40,
	kToy7thDibInfoSize = kToy7thBitmapInfoHeaderSize + kToy7thColorCount * 4,
	kToy7thMaxDibSize = 0x7FFF
};

enum Toy7thGiftError {
	kToy7thGiftErrorBitmap = 1,
	kToy7thGiftErrorArgument = 11,
	kToy7thGiftErrorWrite = 17,
	kToy7thGiftErrorChildName = 22,
	kToy7thGiftErrorCreate = 24,
	kToy7thGiftErrorTooMany = 25
};

enum Toy7thCommand {
	kToy7thCommandOpen = 0,
	kToy7thCommandAcquire = 1,
	kToy7thCommandConnect = 2,
	kToy7thCommandDeacquire = 3,
	kToy7thCommandClose = 4,
	kToy7thCommandSetNotificationScript = 6,
	kToy7thCommandSetPersistent = 9,
	kToy7thCommandIsAwake = 10,
	kToy7thCommandGetNotificationScript = 11
};

struct Toy7thContext {
	bool paletteDevice = false;
	int32 persistent = 0;
	int32 notificationScript = 0;
};

class Toy7thPlugin : public Plugin32 {
public:
	Toy7thPlugin(PluginServices32 *host);
	~Toy7thPlugin() override;

	bool init() override;
	void free() override;
	int findFunction(const Common::String &name) const override;
	int32 callFunction(int function, const int32 *arguments, uint32 count) override;

private:
	PluginServices32 *_host;
	Toy7thContext *_context = nullptr;

	// Lifecycle
	void initPluginContext();
	void freePluginContext();
	void setSelfReference(bool add);

	// Toy device
	int32 toy7th(int32 command, int32 argument);
	int32 toyOpenDevice(int32 showError) const;
	int32 toyAcquireDevice(int32 showError) const;
	int32 toyDeacquireDevice() const;
	int32 toyCloseDevice() const;
	int32 toyConnectModal() const;
	int32 toyConnectThread() const;
	int32 toyOpenAndAcquire(int32 showError) const;

	// Performances
	int32 toy7thPlayPhrase(int32 script, int32 value);
	int32 toyPostPerformanceDone(int32 script, int32 value, int32 result);
	int32 toy7thPlayRpd(int32 script, int32 value);

	// Registration
	int32 toy7thShowPid(int32 title);
	int32 toy7thGetUserInfo(int32 title, int32 userNameString, int32 productIdString);
	int32 showProductId(const char *title);
	bool readUserInfo(const char *title, char *userName, char *productId) const;

	// Gifts
	int32 toy7thSaveGift(int32 title, int32 module, int32 child, int32 bitmap);
	int32 toy7thPrintGift(int32 title, int32 module, int32 child, int32 bitmap);
	int32 giftFromBitmap(bool save, int32 title, int32 module, int32 child, int32 bitmap);
	bool bitmapDibCreateInfo(const byte *bitmap, byte *info);
	int32 giftsSave(const char *title, const char *module, const char *child, const byte *info, const byte *pixels);
	int32 giftsWriteBitmapFile(const Common::String &fileName, const byte *info, const byte *pixels);
	int32 giftsWriteListEntry(const Common::String &fileName, const Common::String &section, const char *title,
			const char *module, const char *child);
	int32 giftsPrint() const;
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_BARNEY_TOY7TH_H
