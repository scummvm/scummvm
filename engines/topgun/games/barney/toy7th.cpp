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

#include "common/textconsole.h"
#include "common/ustr.h"
#include "gui/message.h"

#include "topgun/games/barney/toy7th.h"

namespace Topgun {

enum {
	kFunctionToy7th,
	kFunctionToy7thPlayPhrase,
	kFunctionToy7thPlayRpd,
	kFunctionToy7thSaveGift,
	kFunctionToy7thPrintGift,
	kFunctionToy7thShowPid,
	kFunctionToy7thGetUserInfo
};

static const char *const kToy7thFunctionNames[kToy7thFunctionCount] = {
	"Toy7th",
	"Toy7th_PlayPhrase",
	"Toy7th_PlayRPD",
	"Toy7th_SaveGift",
	"Toy7th_PrintGift",
	"Toy7th_ShowPID",
	"Toy7th_GetUserInfo"
};

Toy7thPlugin::Toy7thPlugin(PluginServices32 *host) : _host(host) {
}

Toy7thPlugin::~Toy7thPlugin() {
	delete _context;
}

bool Toy7thPlugin::init() {
	if (_context) {
		setSelfReference(false);
		return true;
	}

	_context = new Toy7thContext();
	initPluginContext();

	return true;
}

void Toy7thPlugin::free() {
	if (_context->persistent != 0)
		setSelfReference(true);
	else
		freePluginContext();
}

int Toy7thPlugin::findFunction(const Common::String &name) const {
	for (int i = 0; i < kToy7thFunctionCount; i++) {
		if (name == kToy7thFunctionNames[i])
			return i;
	}

	return -1;
}

int32 Toy7thPlugin::callFunction(int function, const int32 *arguments, uint32 count) {
	if (function < 0 || function >= kToy7thFunctionCount) {
		warning("Toy7thPlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	uint32 expected = 0;
	switch (function) {
	case kFunctionToy7thShowPid:
		expected = 1;
		break;
	case kFunctionToy7th:
	case kFunctionToy7thPlayPhrase:
	case kFunctionToy7thPlayRpd:
		expected = 2;
		break;
	case kFunctionToy7thGetUserInfo:
		expected = 3;
		break;
	case kFunctionToy7thSaveGift:
	case kFunctionToy7thPrintGift:
		expected = 4;
		break;
	}

	if (count < expected)
		warning("Toy7thPlugin::callFunction(): function %d expects %u arguments, got %u", function, expected, count);

	int32 values[kToy7thMaxArguments];
	for (uint32 i = 0; i < kToy7thMaxArguments; i++)
		values[i] = (i < count) ? arguments[i] : 0;

	switch (function) {
	case kFunctionToy7th:
		return toy7th(values[0], values[1]);
	case kFunctionToy7thPlayPhrase:
		return toy7thPlayPhrase(values[0], values[1]);
	case kFunctionToy7thPlayRpd:
		return toy7thPlayRpd(values[0], values[1]);
	case kFunctionToy7thShowPid:
		return toy7thShowPid(values[0]);
	case kFunctionToy7thGetUserInfo:
		return toy7thGetUserInfo(values[0], values[1], values[2]);
	case kFunctionToy7thSaveGift:
		return toy7thSaveGift(values[0], values[1], values[2], values[3]);
	case kFunctionToy7thPrintGift:
		return toy7thPrintGift(values[0], values[1], values[2], values[3]);
	}

	warning("Toy7thPlugin::callFunction(): the function '%s' is not implemented", kToy7thFunctionNames[function]);
	return 0;
}

void Toy7thPlugin::initPluginContext() {
	_context->paletteDevice = _host->isPaletteDevice();
}

void Toy7thPlugin::freePluginContext() {
	delete _context;
	_context = nullptr;
}

void Toy7thPlugin::setSelfReference(bool add) {
	if (add) {
		_host->addModuleReference(this);
		_context->notificationScript = 0;
		return;
	}

	_host->releaseModuleReference(this);
	_context->persistent = 0;
}

int32 Toy7thPlugin::toy7th(int32 command, int32 argument) {
	switch (command) {
	case kToy7thCommandOpen:
		return toyOpenDevice(argument);
	case kToy7thCommandAcquire:
		return toyAcquireDevice(argument);
	case kToy7thCommandConnect:
		return toyConnectModal();
	case kToy7thCommandDeacquire:
		return toyDeacquireDevice();
	case kToy7thCommandClose:
		return toyCloseDevice();
	case kToy7thCommandSetNotificationScript:
		_context->notificationScript = argument;
		return 1;
	case kToy7thCommandSetPersistent:
		_context->persistent = argument;
		return 1;
	case kToy7thCommandIsAwake:
		return 0;
	case kToy7thCommandGetNotificationScript:
		return _context->notificationScript;
	default:
		return 1;
	}
}

int32 Toy7thPlugin::toyOpenDevice(int32 showError) const {
	if (showError != 0)
		warning("Toy7thPlugin::toyOpenDevice(): the error box of the toy is not implemented");

	return kToy7thErrorNoDevice;
}

int32 Toy7thPlugin::toyAcquireDevice(int32 showError) const {
	return toyOpenDevice(showError);
}

int32 Toy7thPlugin::toyDeacquireDevice() const {
	return 0;
}

int32 Toy7thPlugin::toyCloseDevice() const {
	return 0;
}

int32 Toy7thPlugin::toyConnectModal() const {
	return toyConnectThread();
}

int32 Toy7thPlugin::toyConnectThread() const {
	return toyOpenAndAcquire(0);
}

int32 Toy7thPlugin::toyOpenAndAcquire(int32 showError) const {
	return (toyOpenDevice(showError) != 0 || toyAcquireDevice(showError) != 0) ? 1 : 0;
}

int32 Toy7thPlugin::toy7thPlayPhrase(int32 script, int32 value) {
	return toyPostPerformanceDone(script, value, 0);
}

int32 Toy7thPlugin::toyPostPerformanceDone(int32 script, int32 value, int32 result) {
	if (script != 0)
		_host->postScript(script, kToy7thMessagePerformanceDone, value);
	else if (_context->notificationScript != 0)
		_host->postScript(_context->notificationScript, kToy7thMessagePerformanceDone, value);

	return result;
}

int32 Toy7thPlugin::toy7thPlayRpd(int32 script, int32 value) {
	return toyPostPerformanceDone(script, value, 0);
}

int32 Toy7thPlugin::toy7thShowPid(int32 title) {
	return showProductId(_host->getString(title));
}

int32 Toy7thPlugin::toy7thGetUserInfo(int32 title, int32 userNameString, int32 productIdString) {
	char userName[kToy7thUserNameSize] = {};
	char productId[kToy7thProductIdSize] = {};
	bool found = readUserInfo(_host->getString(title), userName, productId);

	_host->setString(userNameString, found ? userName : "");
	_host->setString(productIdString, found ? productId : "");
	return 1;
}

int32 Toy7thPlugin::showProductId(const char *title) {
	Common::String text("PID Error\n\n");

	if (title)
		text += Common::String("Registry key not found for ") + title;
	else
		text += "Title unknown";

	GUI::MessageDialog dialog(Common::U32String(text.c_str(), Common::kWindows1252));
	_host->runModalDialog(dialog);

	return kToy7thMessageBoxOk;
}

bool Toy7thPlugin::readUserInfo(const char *, char *, char *) const {
	return false;
}

} // End of namespace Topgun
