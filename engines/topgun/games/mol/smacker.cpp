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

#include "common/archive.h"
#include "common/config-manager.h"
#include "common/path.h"
#include "common/textconsole.h"
#include "common/translation.h"
#include "common/ustr.h"
#include "common/util.h"
#include "graphics/surface.h"
#include "gui/message.h"
#include "video/smk_decoder.h"

#include "topgun/games/mol/smacker.h"

namespace Topgun {

static const char *const kSmackerFunctionNames[kSmackerFunctionCount] = {
	"SmackerSetupView",
	"SmackerPlayAnimation",
	"SmackerSetScreenRes",
	"SmackerUnload",
	"SmackerMessageBox",
	"SmackerRefresh"
};

SmackerBuffer::SmackerBuffer() {
	for (int i = 0; i < kSmackerPaletteEntries; i++)
		remap[i] = (byte)i;

	memset(colorTable, 0, sizeof(colorTable));
}

SmackerContext::SmackerContext() {
}

SmackerContext::~SmackerContext() {
	detachSoundDevice();
	setSoundDevice(nullptr);

	delete buffer;
	delete smack;
}

void SmackerContext::followSoundDriver(byte faderLeft, byte faderRight) {
	if (!smack)
		return;

	int8 balance = 0;

	if (faderLeft > faderRight)
		balance = (int8)(((int32)faderRight * kSmackerBalanceRange + faderLeft / 2) / faderLeft - kSmackerBalanceRange);
	else if (faderRight > faderLeft)
		balance = (int8)(kSmackerBalanceRange - ((int32)faderLeft * kSmackerBalanceRange + faderRight / 2) / faderRight);

	smack->setVolume(MAX<byte>(faderLeft, faderRight));
	smack->setBalance(balance);
}

void SmackerContext::setSoundDevice(MolSoundDriverDevice *device) {
	if (device)
		device->addReference();

	if (soundDevice)
		soundDevice->release();

	soundDevice = device;
}

void SmackerContext::attachSoundDevice() {
	detachSoundDevice();

	if (!soundDevice)
		return;

	followedDevice = soundDevice;
	followedDevice->addReference();
	followedDevice->addFollower(this);
}

void SmackerContext::detachSoundDevice() {
	if (!followedDevice)
		return;

	followedDevice->removeFollower(this);
	followedDevice->release();
	followedDevice = nullptr;
}

SmackerPlugin::SmackerPlugin(PluginServices32 *host, bool firstBuild) : _host(host), _firstBuild(firstBuild) {
}

SmackerPlugin::~SmackerPlugin() {
	delete _context;
}

bool SmackerPlugin::init() {
	_context = new SmackerContext();

	if (!initContext()) {
		freeContext();
		return false;
	}

	return true;
}

void SmackerPlugin::free() {
	clearCallbacks();

	freeContext();
}

int SmackerPlugin::findFunction(const Common::String &name) const {
	for (int i = 0; i < kSmackerFunctionCount; i++) {
		if (_firstBuild && i == kSmackerFunctionRefresh)
			continue;

		if (name == kSmackerFunctionNames[i])
			return i;
	}

	return -1;
}

int32 SmackerPlugin::callFunction(int function, const int32 *arguments, uint32 count) {
	if (function < 0 || function >= kSmackerFunctionCount) {
		warning("SmackerPlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	uint32 expected = 0;

	switch (function) {
	case kSmackerFunctionSetupView:
		expected = 6;
		break;
	case kSmackerFunctionPlayAnimation:
		expected = 7;
		break;
	case kSmackerFunctionSetScreenRes:
	case kSmackerFunctionMessageBox:
		expected = 3;
		break;
	}

	if (count < expected)
		warning("SmackerPlugin::callFunction(): the function '%s' expects %u arguments, got %u", kSmackerFunctionNames[function], expected, count);

	int32 values[kSmackerMaxArguments];
	for (uint32 i = 0; i < kSmackerMaxArguments; i++)
		values[i] = (i < count) ? arguments[i] : 0;

	switch (function) {
	case kSmackerFunctionSetupView:
		return scriptSetupView(values[0], values[1], values[2], values[3], values[4], values[5]);
	case kSmackerFunctionPlayAnimation:
		return scriptPlayAnimation(values[0], values[1], values[2], values[3], values[4], values[5], values[6]);
	case kSmackerFunctionSetScreenRes:
		return scriptSetScreenRes(values[0], values[1], values[2]);
	case kSmackerFunctionUnload:
		return scriptUnload();
	case kSmackerFunctionMessageBox:
		return scriptMessageBox(values[0], values[1], values[2]);
	case kSmackerFunctionRefresh:
		return scriptRefresh();
	}

	return 0;
}

void SmackerPlugin::tick() {
	if (!_context->playing)
		return;

	if (_context->smack->needsUpdate())
		playNextFrame();
}

void SmackerPlugin::focusChanged(bool active) {
	_context->active = active;
}

int32 SmackerPlugin::scriptSetupView(int32 useMolSoundDriver, int32 molSoundDriverObject, int32 bufferFlags, int32 zoomWidth, int32 zoomHeight, int32 options) {
	if (useMolSoundDriver != 0) {
		MolSoundDriverDevice *device = _host->soundDriverRegistry()->find(molSoundDriverObject);

		if (!device && molSoundDriverObject != 0)
			warning("SmackerPlugin::scriptSetupView(): the object %d is not a sound driver", molSoundDriverObject);

		_context->setSoundDevice(device);
	}

	_context->bufferFlags = bufferFlags;
	_context->zoomWidth = zoomWidth;
	_context->zoomHeight = zoomHeight;
	_context->openFlags = 0;

	if ((options & kSmackerOptionInterlace) != 0) {
		_context->openFlags |= kSmackerOpenInterlace;

		if (!_firstBuild)
			_context->bufferFlags |= kSmackerBufferInterlace;
	} else if ((options & kSmackerOptionDouble) != 0) {
		_context->openFlags |= kSmackerOpenDouble;
	}

	return 0;
}

int32 SmackerPlugin::scriptPlayAnimation(int32 stringId, int32 tracks, int32 openFlags, int32, int32 completionScript, int32 completionArgument, int32 loop) {
	_context->completionScript = completionScript;
	_context->completionArgument = completionArgument;
	_context->loop = loop;

	const char *name = _host->getString(stringId);
	uint32 trackMask = 0;

	if ((tracks & 1) != 0 || tracks == 0) {
		trackMask = kSmackerTrackAll;
	} else {
		for (int track = 1; track < 8; track++) {
			if ((tracks & (1 << track)) != 0)
				trackMask |= kSmackerFirstTrack << (track - 1);
		}
	}

	if (!_firstBuild)
		_host->audioActivate(false);

	if (!smackOpen(name, trackMask | (uint32)openFlags | (uint32)_context->openFlags)) {
		_context->playing = false;
		return 0;
	}

	if (!_firstBuild) {
		fillClientBlack();

		_context->savedViewportOrigin = _host->windowGetClientViewportOrigin();
		_host->windowSetViewportOrigin(0, 0);
	}

	_context->buffer = smackBufferOpen(_context->bufferFlags, _context->smack->getWidth(), _context->smackHeight, _context->zoomWidth, _context->zoomHeight);

	if (!_context->buffer) {
		smackClose();
		_context->playing = false;

		if (!_firstBuild) {
			_host->windowSetViewportOrigin(_context->savedViewportOrigin.x, _context->savedViewportOrigin.y);
			_host->audioActivate(true);
		}

		return 0;
	}

	smackBufferClear(0);
	_context->smack->start();
	_context->playing = true;

	return 1;
}

int32 SmackerPlugin::scriptSetScreenRes(int32 width, int32 height, int32 restore) {
	if (restore != 0)
		return _host->setScreenResolution(0, 0, 0, true) ? 1 : 0;

	return _host->setScreenResolution(width, height, kSmackerColorDepth, true) ? 1 : 0;
}

int32 SmackerPlugin::scriptUnload() {
	if (_context->playing)
		finishAnimation();

	return 0;
}

int32 SmackerPlugin::scriptMessageBox(int32 captionId, int32 textId, int32 type) {
	const char *caption = _host->getString(captionId);
	const char *text = _host->getString(textId);
	Common::String message = Common::String(caption ? caption : "") + "\n\n" + (text ? text : "");
	Common::U32String line(message, Common::kWindows1252);

	switch (type & kSmackerBoxTypeMask) {
	case kSmackerBoxOk: {
		GUI::MessageDialog dialog(line, _("OK"));
		_host->runModalDialog(dialog);

		return kSmackerResultOk;
	}

	case kSmackerBoxOkCancel: {
		GUI::MessageDialog dialog(line, _("OK"), _("Cancel"));

		if (_host->runModalDialog(dialog) == GUI::kMessageOK)
			return kSmackerResultOk;

		return kSmackerResultCancel;
	}

	case kSmackerBoxYesNoCancel: {
		Common::U32StringArray buttons;
		buttons.push_back(_("No"));
		buttons.push_back(_("Cancel"));

		GUI::MessageDialog dialog(line, _("Yes"), buttons);
		int result = _host->runModalDialog(dialog);

		if (result == GUI::kMessageOK)
			return kSmackerResultYes;

		if (result == GUI::kMessageAlt)
			return kSmackerResultNo;

		return kSmackerResultCancel;
	}

	case kSmackerBoxYesNo: {
		GUI::MessageDialog dialog(line, _("Yes"), _("No"));

		if (_host->runModalDialog(dialog) == GUI::kMessageOK)
			return kSmackerResultYes;

		return kSmackerResultNo;
	}

	case kSmackerBoxRetryCancel: {
		GUI::MessageDialog dialog(line, _("Retry"), _("Cancel"));

		if (_host->runModalDialog(dialog) == GUI::kMessageOK)
			return kSmackerResultRetry;

		return kSmackerResultCancel;
	}

	default:
		warning("SmackerPlugin::scriptMessageBox(): the box type 0x%X is not supported", type);
		return 0;
	}
}

int32 SmackerPlugin::scriptRefresh() {
	fillClientBlack();

	if (!_context->buffer || !_context->smack) {
		warning("SmackerPlugin::scriptRefresh(): no clip is playing");
		return 0;
	}

	uint32 sourceX = (uint32)(_context->buffer->width - _context->smack->getWidth()) >> 1;
	uint32 sourceY = (uint32)(_context->buffer->height - _context->smackHeight) >> 1;

	return smackBufferBlit(0, 0, (int32)sourceX, (int32)sourceY, _context->zoomWidth, _context->zoomHeight);
}

void SmackerPlugin::playNextFrame() {
	Video::SmackerDecoder *smack = _context->smack;
	const Graphics::Surface *frame = smack->decodeNextFrame();
	int32 destinationX = 0;
	int32 destinationY = 0;

	if (_firstBuild) {
		destinationX = -(int16)(_context->buffer->zoomWidth >> 1);
		destinationY = -(int16)(_context->buffer->zoomHeight >> 1);
	}

	if (frame) {
		if (smack->hasDirtyPalette()) {
			smackBufferNewPalette(*frame, smack->getPalette());
			smackBufferBlit(destinationX, destinationY, 0, 0, _context->buffer->width, _context->buffer->height);
		}

		const Common::Rect *rect = smack->getNextDirtyRect();

		while (rect) {
			smackToBufferRect(*frame, *rect);

			if (smackBufferBlit(destinationX, destinationY, rect->left, rect->top * _context->rowStep, rect->width(), rect->height() * _context->rowStep) != 0)
				break;

			rect = smack->getNextDirtyRect();
		}
	}

	if ((int32)smack->getFrameCount() - 1 != smack->getCurFrame()) {
		return;
	}

	if (_context->loop == 0) {
		finishAnimation();
		return;
	}

	smack->rewind();
}

void SmackerPlugin::finishAnimation() {
	if (_context->buffer)
		smackBufferClose();

	smackClose();
	_context->playing = false;

	if (!_firstBuild) {
		_host->windowSetViewportOrigin(_context->savedViewportOrigin.x, _context->savedViewportOrigin.y);
		_host->audioActivate(true);
		_host->windowRealizePalette();
	}

	if (_context->completionScript != 0) {
		int32 argument = _context->completionArgument;
		_host->runMessage(_context->completionScript, &argument, 1);

		_context->completionScript = 0;
		_context->completionArgument = 0;
	}
}

bool SmackerPlugin::smackOpen(const char *name, uint32 flags) {
	if (!name)
		return false;

	Common::Path path(name, '\\');
	Common::SeekableReadStream *stream = SearchMan.createReadStreamForMember(path.getLastComponent());

	if (!stream)
		return false;

	Video::SmackerDecoder *smack = new Video::SmackerDecoder();

	if (!smack->loadStream(stream)) {
		delete smack;
		return false;
	}

	for (int track = 0; track < kSmackerTrackCount; track++) {
		if ((flags & (kSmackerFirstTrack << track)) != 0 && smack->setAudioTrack(track))
			break;
	}

	_context->smack = smack;
	_context->rowStep = 1;

	if (_context->scanlines && (flags & (kSmackerOpenInterlace | kSmackerOpenDouble)) == kSmackerOpenInterlace)
		_context->rowStep = 2;

	_context->smackHeight = smack->getHeight() * _context->rowStep;
	_context->sourceHeight = smack->getHeight();

	if (((flags & kSmackerOpenInterlace) != 0) != ((flags & kSmackerOpenDouble) != 0))
		_context->sourceHeight *= 2;

	_context->attachSoundDevice();

	return true;
}

void SmackerPlugin::smackClose() {
	_context->detachSoundDevice();

	delete _context->smack;
	_context->smack = nullptr;
}

SmackerBuffer *SmackerPlugin::smackBufferOpen(int32, int32 width, int32 height, int32 zoomWidth, int32 zoomHeight) {
	if (width <= 0 || height <= 0)
		return nullptr;

	if ((uint16)zoomWidth == 0)
		zoomWidth = width;

	if ((uint16)zoomHeight == 0)
		zoomHeight = _context->sourceHeight;

	SmackerBuffer *buffer = new SmackerBuffer();
	buffer->width = width;
	buffer->height = height;
	buffer->pitch = (width + 3) & ~3;
	buffer->zoomWidth = zoomWidth;
	buffer->zoomHeight = zoomHeight;
	buffer->pixels.resize((uint32)buffer->pitch * height);

	return buffer;
}

void SmackerPlugin::smackBufferClose() {
	delete _context->buffer;
	_context->buffer = nullptr;
}

void SmackerPlugin::smackBufferClear(byte color) {
	SmackerBuffer *buffer = _context->buffer;

	memset(buffer->pixels.data(), color, buffer->pixels.size());
}

void SmackerPlugin::smackBufferNewPalette(const Graphics::Surface &frame, const byte *colors) {
	SmackerBuffer *buffer = _context->buffer;

	_host->windowSetVideoPalette(colors, buffer->remap, &buffer->colorTable[0][0]);
	smackToBufferRect(frame, Common::Rect(0, 0, buffer->width, buffer->height));
}

void SmackerPlugin::smackToBufferRect(const Graphics::Surface &frame, const Common::Rect &rect) {
	SmackerBuffer *buffer = _context->buffer;
	int32 left = MAX<int32>(rect.left, 0);
	int32 top = MAX<int32>(rect.top, 0);
	int32 right = MIN<int32>(rect.right, MIN<int32>(buffer->width, frame.w));
	int32 bottom = MIN<int32>(rect.bottom, MIN<int32>(buffer->height / _context->rowStep, frame.h));

	for (int32 row = top; row < bottom; row++) {
		const byte *source = (const byte *)frame.getBasePtr(left, row);
		byte *destination = buffer->pixels.data() + (uint32)(buffer->height - 1 - row * _context->rowStep) * buffer->pitch + left;

		for (int32 column = left; column < right; column++)
			*destination++ = buffer->remap[*source++];
	}
}

int32 SmackerPlugin::smackBufferBlit(int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, int32 width, int32 height) {
	SmackerBuffer *buffer = _context->buffer;
	int32 left = MAX<int32>(sourceX, 0);
	int32 top = MAX<int32>(sourceY, 0);
	int32 right = MIN<int32>(sourceX + width, buffer->width);
	int32 bottom = MIN<int32>(sourceY + height, buffer->height);

	if (left >= right || top >= bottom)
		return 0;

	int32 zoomWidth = (buffer->zoomWidth > 0) ? buffer->zoomWidth : buffer->width;
	int32 zoomHeight = (buffer->zoomHeight > 0) ? buffer->zoomHeight : buffer->height;
	int32 firstColumn = left * zoomWidth / buffer->width;
	int32 lastColumn = right * zoomWidth / buffer->width;
	int32 firstRow = top * zoomHeight / buffer->height;
	int32 lastRow = bottom * zoomHeight / buffer->height;
	const byte *pixels = buffer->pixels.data() + (uint32)(buffer->height - bottom) * buffer->pitch + left;

	_host->windowPutBitmapRows(destinationX + firstColumn, destinationY + firstRow, lastColumn - firstColumn, lastRow - firstRow, right - left, bottom - top, pixels, buffer->pitch, &buffer->colorTable[0][0]);

	return 0;
}

void SmackerPlugin::fillClientBlack() {
	_host->windowFillBlack();
}

bool SmackerPlugin::initContext() {
	_context->scanlines = ConfMan.hasKey("smacker_scanlines") && ConfMan.getBool("smacker_scanlines");

	_hasFocusCallback = true;
	_hasTickCallback = true;

	return true;
}

void SmackerPlugin::freeContext() {
	delete _context;
	_context = nullptr;
}

} // End of namespace Topgun
