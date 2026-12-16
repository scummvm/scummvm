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


#include "snatcher/graphics.h"
#include "snatcher/palette.h"
#include "snatcher/animator.h"
#include "snatcher/resource.h"
#include "snatcher/text.h"
#include "snatcher/transition.h"
#include "snatcher/util.h"
#include "common/endian.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "common/system.h"
#include "graphics/cursorman.h"
#include "graphics/pixelformat.h"

namespace Snatcher {

GraphicsEngine::GraphicsEngine(const Graphics::PixelFormat *pxf, OSystem *system, Common::Platform platform, const VMInfo &vmstate, SoundEngine *snd, bool enableAspectRatioCorrection) : _system(system), _state(vmstate), _bpp(pxf ? pxf->bytesPerPixel : 1) {
	assert(system);
	_palette = Palette::create(pxf, _system->getPaletteManager(), platform, _state);
	assert(_palette);
	_trs = TransitionManager::create(platform, _state);
	_animator = Animator::create(pxf, platform, _state, _palette, _trs, snd, enableAspectRatioCorrection);
	_text = TextRenderer::create(platform, _animator);
	assert(_animator);
	_screen = new uint8[_animator->realScreenWidth() * _animator->realScreenHeight() * (pxf ? pxf->bytesPerPixel : 1)]();
	assert(_screen);
	_animSaveLoadData = new uint8[64]();
	assert(_animSaveLoadData);
	createMouseCursors(platform == Common::kPlatformSegaCD);
}

GraphicsEngine::~GraphicsEngine() {
	delete _animator;
	delete _palette;
	delete _trs;
	delete[] _screen;
	delete _text;
	delete[] _animSaveLoadData;
	for (uint i = 0; i < ARRAYSIZE(_mouseCursors); ++i)
		delete[] _mouseCursors[i].data;
}

void GraphicsEngine::runScript(ResourcePointer res, int func) {
	ResourcePointer sc = res.getDataFromTable(func);

	for (uint8 cmd = *sc++; cmd != 0xFF; cmd = *sc++) {
		uint8 len = *sc++;
		ResourcePointer next = sc + len;

		switch (cmd) {
		case 0:
			assert(_palette);
			_palette->enqueueEvent(sc);
			break;
		case 1:
			_state.clearFlag(1, 0);
			_animator->initData(sc, _dataMode);
			_state.setVar(8, 1);
			break;
		case 2:
			_animator->initAnimations(sc, len, true);
			break;
		case 3:
		case 4:
			_animator->linkAnimations(sc, len);
			break;

		case 5:
		case 6:
		case 7:
			_verbAreaType = sc[1];
			break;
		case 8:
			_animator->setPlaneMode(sc.readUINT16());
			break;
		case 9:
			_dataMode = sc[1];
			// Multi part data transfer for more than 2048 bytes. This is just due to original hardware limitations
			// (in particular, the dma transfer from word ram to vram). We can just copy the whole thing at once...
			break;
		default:
			error("%s(): Unknown opcode 0x%02x", __FUNCTION__, cmd);
		}

		sc = Common::move(next);
	}
}

void GraphicsEngine::enqueuePaletteEvent(ResourcePointer res) {
	_palette->enqueueEvent(res);
}

bool GraphicsEngine::enqueueDrawCommands(ResourcePointer res) {
	return _animator->enqueueDrawCommands(res);
}

void GraphicsEngine::initAnimations(ResourcePointer res, uint16 len, bool dontUpdate) {
	_animator->initAnimations(res, len, dontUpdate);
}

void GraphicsEngine::setScrollStep(uint8 mode, int16 step) {
	if (mode < 4)
		_trs->scroll_setDirectionAndSpeed(mode, step);
	else
		_trs->scroll_setSingleStep(mode & 3, step);
}

void GraphicsEngine::transitionCommand(uint8 cmd) {
	_trs->doCommand(cmd);
}

bool GraphicsEngine::transitionStateBusy() const {
	return _trs->scroll_getState().busy;
}

void GraphicsEngine::setTextFont(const uint8 *font, uint32 fontSize, const uint8 *charWidthTable, uint32 charWidthTableSize) {
	_text->setFont(font, fontSize);
	_text->setCharWidthTable(charWidthTable, charWidthTableSize);
}

void GraphicsEngine::printText(const uint8 *text) {
	_text->enqueuePrintJob(text);
}

void GraphicsEngine::setTextPrintDelay(uint16 delay) {
	_text->setPrintDelay(delay);
}

bool GraphicsEngine::isTextInQueue() const {
	return _text->needsPrint();
}

void GraphicsEngine::resetTextFields() {
	_animator->resetTextFields();
	_text->reset();
}

void GraphicsEngine::clearTextInputLine() {
	_animator->clearTextInputLine();
}

uint8 GraphicsEngine::getVerbAreaType() const {
	return _verbAreaType;
}

bool GraphicsEngine::isVerbsTabActive() const {
	return _trs->scroll_getState().verbsTabVisible;
}

void GraphicsEngine::updateSaveLoadDialog(SaveInfo &saveInfo) {
	_animator->updateSaveLoadDialog(saveInfo);
}

void GraphicsEngine::updateAnimations() {
	_animator->updateAnimations();
}

void GraphicsEngine::updateText() {
	if (_text->needsPrint())
		_text->draw();
}

void GraphicsEngine::nextFrame() {
	_palette->processEventQueue();
	_animator->updateScreen(_screen);
	_palette->update();
	updateMouseCursorPalette();

	_system->copyRectToScreen(_screen, _animator->realScreenWidth() * _bpp, 0, 0, _animator->realScreenWidth(), _animator->realScreenHeight());
	_system->updateScreen();

	_state.nextFrame();
}

void GraphicsEngine::reset(int mode) {
	if (mode & kResetSetDefaultsExt)
		restoreDefaultsExt();
	if (mode & kResetSetDefaults)
		restoreDefaults();
	if (mode & kResetPalEvents)
		_palette->clearEvents();
	if (mode & kResetAnimations)
		_animator->clearAnimations();
	if (mode & kResetCopyCmds)
		_animator->clearDrawCommands();
	if (mode & kResetScrollState)
		_trs->clear();
}

void GraphicsEngine::setVar(uint8 var, uint8 val) {
	_state.setVar(var, val);
}

uint8 GraphicsEngine::getVar(uint8 var) const {
	return _state.getVar(var);
}

void GraphicsEngine::setAnimParameter(uint8 animObjId, int param, int32 value) {
	_animator->setAnimParameter(animObjId, param, value);
}

void GraphicsEngine::setAnimGroupParameter(uint8 animObjId, int groupOp, int32 value) {
	_animator->setAnimGroupParameter(animObjId, groupOp, value);
}

int32 GraphicsEngine::getAnimParameter(uint8 animObjId, int param) const {
	return _animator->getAnimParameter(animObjId, param);
}

uint8 GraphicsEngine::getAnimScriptByte(uint8 animObjId, uint16 offset) const {
	return _animator->getAnimScriptByte(animObjId, offset);
}

void GraphicsEngine::addAnimParameterFlags(uint8 animObjId, int param, int flags) {
	setAnimParameter(animObjId, param, getAnimParameter(animObjId, param) | flags);
}

void GraphicsEngine::clearAnimParameterFlags(uint8 animObjId, int param, int flags) {
	setAnimParameter(animObjId, param, getAnimParameter(animObjId, param) & ~flags);
}

bool GraphicsEngine::testAnimParameterFlags(uint8 animObjId, int param, int flags) const {
	return (getAnimParameter(animObjId, param) & flags);
}

void GraphicsEngine::animCopySpec(uint8 srcAnimObjId, uint8 dstAnimObjId) {
	_animator->animCopySpec(srcAnimObjId, dstAnimObjId);
}

uint16 GraphicsEngine::screenWidth() const {
	return _animator ? _animator->screenWidth() : 0;
}

uint16 GraphicsEngine::screenHeight() const {
	return _animator ? _animator->screenHeight() : 0;
}

uint16 GraphicsEngine::realScreenWidth() const {
	return _animator ? _animator->realScreenWidth() : 0;
}

uint16 GraphicsEngine::realScreenHeight() const {
	return _animator ? _animator->realScreenHeight() : 0;
}

bool GraphicsEngine::busy(int type) const {
	if (type == 0)
		return ((_state.getVar(0) != 0) || (_state.getVar(8) != 0));
	else if (type == 1)
		return _state.getVar(3);
	else if (type == 2)
		return ((_state.getVar(4) & 0x7F) || (_state.testFlag(1, 0)));
	return false;
}

uint16 GraphicsEngine::frameCount() const {
	return _state.frameCount();
}

void GraphicsEngine::loadState(Common::SeekableReadStream *in, SaveFlags flags) {
	if (in->readUint32BE() != MKTAG('S', 'N', 'A', 'T'))
		error("%s(): Save file invalid or corrupt", __FUNCTION__);

	// prevent ugly artifacts on screen during the phase until all postload processing is done.
	_palette->block();

	if (!flags & (kFlagTempData))
		reset(kResetAnimations | kResetCopyCmds);

	in->read(_animSaveLoadData, 64);

	if (flags & (kFlagTempData))
		return;

	_verbAreaType = 0;

	for (int i = 0; i < 13; ++i)
		_state.setVar(i, in->readByte());

	_trs->loadState(in, flags);
	_trsNeedsUpdate = true;

	if (flags & (kFlagScriptedSave))
		return;

	_animSaveLoadDataExt.reset();
	if (flags & kFlagNeedAnimExtData) {
		uint16 size = in->readSint16BE();
		if (size) {
			uint8 *data = new uint8[size]();
			assert(data);
			in->read(data, size);
			_animSaveLoadDataExt = Common::SharedPtr<const uint8>(data, Common::ArrayDeleter<const uint8>());
		} else {
			_animSaveLoadDataExt = nullptr;
		}
	}

	if (flags & kFlagNeedPaletteData)
		_palette->loadState(in);
}

void GraphicsEngine::saveState(Common::SeekableWriteStream *out, SaveFlags flags) {
	out->writeUint32BE(MKTAG('S', 'N', 'A', 'T'));
	for (int i = 0; i < 64; ++i) {
		uint8 v = 0;
		if (getAnimParameter(i, kAnimParaEnable)) {
			v |= 0x80;
			uint8 cf = getAnimParameter(i, kAnimParaScriptComFlags);
			if (cf & 0x80) {
				v |= 0x40;
			} else {
				v |= (getAnimParameter(i, kAnimParaControlFlags) & 0x03);
				v |= (getAnimParameter(i, kAnimParaPhase) & 0x0C);
				if (cf & 1)
					v |= 0x10;
				if (getAnimParameter(i, kAnimParaAllowFrameDrop))
					v |= 0x20;
			}
		}
		_animSaveLoadData[i] = v;
	}
	out->write(_animSaveLoadData, 64);

	if (flags & (kFlagTempData))
		return;

	for (int i = 0; i < 13; ++i)
		out->writeByte(_state.getVar(i));

	_trs->saveState(out, flags);

	if (flags & (kFlagScriptedSave))
		return;

	if (flags & kFlagNeedAnimExtData) {
		int count = 0;
		for (int i = 0; i < 64; ++i) {
			if (_animSaveLoadData[i])
				++count;
		}
		uint8 *data = new uint8[count * 29]();
		uint8 *d = data;

		for (int i = 0; i < 64; ++i) {
			if (_animSaveLoadData[i] == 0)
				continue;

			uint8 v = (getAnimParameter(i, kAnimParaScriptComFlags) & 2) >> 1;
			v |= getAnimParameter(i, kAnimParaDrawFlags) << 1;
			v |= (getAnimParameter(i, kAnimFreezeFlag) ? 0x20 : 0);
			*d++ = v;

			uint16 b = getAnimParameter(i, kAnimParaPosX);
			WRITE_BE_UINT16(d, b);
			d += 2;
			b = getAnimParameter(i, kAnimParaPosY);
			WRITE_BE_UINT16(d, b);
			d += 2;
			b = getAnimParameter(i, kAnimParaRelSpeedX);
			WRITE_BE_UINT16(d, b);
			d += 2;
			b = getAnimParameter(i, kAnimParaRelSpeedY);
			WRITE_BE_UINT16(d, b);
			d += 2;

			v = getAnimParameter(i, kAnimParaOvrTile) & 0xFC;
			uint8 v2 = (getAnimParameter(i, kAnimParaPhase) & 0xF3);
			b = ((v2 & 0xF0) << 8) | (v2 & 0x0F) | v;
			v = getAnimParameter(i, kAnimParaPalette) & 0x83;
			b |= (((v & 0x80) << 4) | ((v & 0x03) << 9));
			WRITE_BE_UINT16(d, b);
			d += 2;

			b = getAnimParameter(i, kAnimParaTarget);
			WRITE_BE_UINT16(d, b);
			d += 2;
			v = getAnimParameter(i, kAnimParaF1c);
			*d++ = v;

			uint32 t = getAnimParameter(i, kAnimParaTimeStamp);
			WRITE_BE_UINT32(d, t);
			d += 4;
			v = getAnimParameter(i, kAnimParaFrameSeqCounter);
			*d++ = v;
			b = getAnimParameter(i, kAnimParaFrame);
			WRITE_BE_UINT16(d, b);
			d += 2;
			b = getAnimParameter(i, kAnimParaFrameDelay);
			WRITE_BE_UINT16(d, b);
			d += 2;
			b = getAnimParameter(i, kAnimParaActionTimer);
			WRITE_BE_UINT16(d, b);
			d += 2;
			b = getAnimParameter(i, kAnimParaAbsSpeedX);
			WRITE_BE_UINT16(d, b);
			d += 2;
			b = getAnimParameter(i, kAnimParaAbsSpeedY);
			WRITE_BE_UINT16(d, b);
			d += 2;
		}

		out->writeUint16BE(d - data);
		out->write(data, d - data);
		delete[] data;
	}

	if (flags & (kFlagNeedPaletteData))
		_palette->saveState(out);
}

void GraphicsEngine::postLoadProcess() {
	for (int i = 0; i < 64; ++i) {
		if (!getAnimParameter(i, kAnimParaEnable))
			continue;
		uint8 v = _animSaveLoadData[i];
		if (!(v & 0x80)) {
			setAnimParameter(i, kAnimParaEnable, 0);
			continue;
		}
		if (v & 0x40)
			continue;
		uint8 cf = getAnimParameter(i, kAnimParaControlFlags) & 0xFC;
		setAnimParameter(i, kAnimParaControlFlags, cf | (v & 0x03));
		cf = getAnimParameter(i, kAnimParaPhase) & 0xF3;
		setAnimParameter(i, kAnimParaPhase, cf | (v & 0x0C));
		if (v & 0x10)
			setAnimParameter(i, kAnimParaScriptComFlags, getAnimParameter(i, kAnimParaScriptComFlags) | 1);
		else
			setAnimParameter(i, kAnimParaScriptComFlags, getAnimParameter(i, kAnimParaScriptComFlags) & ~1);
		setAnimParameter(i, kAnimParaAllowFrameDrop, (v & 0x20) ? 1 : 0);
	}

	if (_trsNeedsUpdate)
		_trs->postLoadProcess();
	_trsNeedsUpdate = false;

	if (_animSaveLoadDataExt != nullptr) {
		const uint8 *s = _animSaveLoadDataExt.get();
		for (int i = 0; i < 64; ++i) {
			if (_animSaveLoadData[i] == 0)
				continue;

			uint16 v = *s++;
			setAnimParameter(i, kAnimParaScriptComFlags, getAnimParameter(i, kAnimParaScriptComFlags) | ((v & 1) << 1));
			setAnimParameter(i, kAnimParaDrawFlags, (v & 0x1E) >> 1);
			setAnimParameter(i, kAnimFreezeFlag, (v & 0x20) >> 5);

			setAnimParameter(i, kAnimParaPosX, READ_BE_INT16(s));
			s += 2;
			setAnimParameter(i, kAnimParaPosY, READ_BE_INT16(s));
			s += 2;
			setAnimParameter(i, kAnimParaRelSpeedX, READ_BE_INT16(s));
			s += 2;
			setAnimParameter(i, kAnimParaRelSpeedY, READ_BE_INT16(s));
			s += 2;

			v = READ_BE_INT16(s);
			s += 2;
			setAnimParameter(i, kAnimParaOvrTile, v & 0xFC);
			setAnimParameter(i, kAnimParaPhase, ((v >> 8) & 0xF0) | (v & 3));
			setAnimParameter(i, kAnimParaPalette, ((v >> 4) & 0x80) | ((v >> 9) & 0x03));

			setAnimParameter(i, kAnimParaTarget, READ_BE_UINT16(s));
			s += 2;
			setAnimParameter(i, kAnimParaF1c, *s++);
			setAnimParameter(i, kAnimParaTimeStamp, READ_BE_UINT32(s));
			s += 4;
			setAnimParameter(i, kAnimParaFrameSeqCounter, *s);
			s++;
			setAnimParameter(i, kAnimParaFrame, READ_BE_UINT16(s));
			s += 2;
			setAnimParameter(i, kAnimParaFrameDelay, READ_BE_UINT16(s));
			s += 2;
			setAnimParameter(i, kAnimParaActionTimer, READ_BE_UINT16(s));
			s += 2;
			setAnimParameter(i, kAnimParaAbsSpeedX, READ_BE_INT16(s));
			s += 2;
			setAnimParameter(i, kAnimParaAbsSpeedY, READ_BE_INT16(s));
			s += 2;
		}
		_animSaveLoadDataExt.reset();
	}

	_palette->postLoadProcess();
	// Remove the blocker we set in loadState()
	_palette->unblock();
}

void GraphicsEngine::toggleMouseCursor(MouseCursorType type) {
	if (_mouseCurType == type)
		return;

	if (type >= 0 && type < ARRAYSIZE(_mouseCursors)) {
		const MouseCursor &cursor = _mouseCursors[static_cast<int8>(type)];
		CursorMan.replaceCursor(cursor.data, cursor.width, cursor.height, cursor.hotX, cursor.hotY, 0);

		if (_mouseCurType == kMouseCursorNone)
			CursorMan.showMouse(true);

		if (type == kMouseCursorDefault) {
			_mouseRGBCur = _mouseLoRGB = _mouseMinRGB;
			_mouseRGBIncr = 3;
		} else {
			// The mouse cursor color fading is supposed to improve visibility. But in lightgun mode, with
			// fast mouse movements, it achieves the opposite effect, so we just keep the color at white.
			_mouseRGBCur = _mouseMaxRGB;
			updateMouseCursorPalette(true);
			_mouseRGBIncr = 0;
		}

	} else {
		if (_mouseCurType == kMouseCursorDefault)
			_mouseLoRGB = 0;
		else
			CursorMan.showMouse(false);
	}

	_mouseCurType = type;
}

int GraphicsEngine::displayBootLogoFrame(int frameNo) {
	int res = _animator->drawBootLogoFrame(_screen, frameNo);
	_system->copyRectToScreen(_screen, _animator->realScreenWidth() * _bpp, 0, 0, _animator->realScreenWidth(), _animator->realScreenHeight());
	_system->updateScreen();
	return res;
}

void GraphicsEngine::createMouseCursors(bool includeCrosshair) {
	static const uint8 mouseCursorData0[] = {
		0x13, 0x13, 0x09, 0x09, 0x01, 0x69, 0xd8, 0x00, 0x00, 0x00, 0x93, 0x96, 0xff, 0x06, 0x0a, 0x10, 0x13, 0x7f,	0x1d,
		0x26, 0x0c, 0x3c, 0x1d, 0x4c, 0x03, 0x75, 0x10, 0x72, 0x0f, 0x84, 0x08, 0x96, 0xff, 0xfc, 0xff, 0xff, 0x93, 0x03,
		0xa8, 0x09, 0x0c, 0x1d, 0x47, 0x07, 0xd9, 0x1d, 0xe4, 0x7f, 0x23, 0x0d, 0x3d, 0x0a, 0x23, 0x33, 0x3d, 0x30, 0x23,
		0x59, 0x27, 0x56, 0x1f
	};

	static const uint8 mouseCursorData1[] = {
		0x1B, 0x1B, 0x0D, 0x0D, 0x02, 0xd9, 0x98, 0x00, 0x00, 0x00, 0x93, 0x03, 0x06, 0x00, 0xff, 0x0a, 0x0e, 0xc7, 0x18,
		0x1b, 0x1d, 0x36, 0x04, 0x4f, 0xff, 0xff, 0xff, 0x12, 0x53, 0x01, 0x16, 0xff, 0x00, 0x6c, 0x0f, 0x1d, 0x03, 0x2f,
		0x02, 0x87, 0x0c, 0x3a, 0x04, 0x9b, 0x04, 0xa2, 0x09, 0xa9, 0xff, 0x0d, 0xb5, 0x08, 0xc5, 0x17, 0x1b, 0x0f, 0xea,
		0x06, 0xfc, 0x2f, 0x05, 0x25, 0x17, 0x11, 0x3f, 0xff, 0x0b, 0x98, 0x0e, 0x64, 0x22, 0x03, 0x04, 0xd6, 0x21, 0x0f,
		0x26, 0x17, 0x22, 0x19, 0x11, 0x90, 0xff, 0x1c, 0x51, 0x1d, 0xbd, 0x17, 0xd8, 0x3d, 0x29, 0x49, 0x0a, 0x30, 0x60,
		0x0e, 0xe9, 0x23, 0xe2, 0xff, 0x35, 0xb0, 0x02, 0xfc, 0x34, 0xe6, 0x5a, 0x1c, 0x33, 0x9e, 0x38, 0xb9, 0x34, 0xd4,
		0x1f
	};

	const uint8 *mouseCursorData[] = { mouseCursorData0, mouseCursorData1 };

	int num = includeCrosshair ? ARRAYSIZE(mouseCursorData) : ARRAYSIZE(mouseCursorData) - 1;
	for (int i = 0; i < num; ++i) {
		delete[] _mouseCursors[i].data;
		_mouseCursors[i].data = nullptr;

		const uint8 *s = mouseCursorData[i];
		_mouseCursors[i].width = *s++;
		_mouseCursors[i].height = *s++;
		_mouseCursors[i].hotX = *s++;
		_mouseCursors[i].hotY = *s++;

		uint16 len = READ_BE_UINT16(s);
		uint8 *dest = new uint8[len]();
		assert(dest);
		if (len != Util::decodeSCDData(s + 2, dest))
			error("%s(): Decode size mismatch", __FUNCTION__);
		_mouseCursors[i].data = dest;
	}
}

void GraphicsEngine::updateMouseCursorPalette(bool force) {
	if (_mouseRGBIncr == 0 && !force)
		return;

	if (_mouseRGBCur == 0) {
		CursorMan.showMouse(false);
		_mouseRGBIncr = 0;
		return;
	}

	const uint8 palData[] = { 0, 0, 0, _mouseRGBCur, _mouseRGBCur, _mouseRGBCur };
	CursorMan.replaceCursorPalette(palData, 254, 2);

	_mouseRGBCur += _mouseRGBIncr;

	if (_mouseRGBCur == _mouseMaxRGB || _mouseRGBCur == _mouseLoRGB)
		_mouseRGBIncr = -_mouseRGBIncr;
}

void GraphicsEngine::restoreDefaultsExt() {
	if (!_state.getVar(4))
		restoreDefaults();
	_palette->clearEvents();

	if (_state.getVar(5)) {
		_palette->setDefaults(1);
		_state.setVar(5, 0);
	}

	_animator->clearDrawCommands();
	_trs->doCommand(0xFC);
	_animator->clearAnimations(1);

	if (!(_state.testFlag(4, 1)))
		_state.setVar(0, 1);
	_state.setVar(4, 0);
}

void GraphicsEngine::restoreDefaults() {
	_state.setVar(3, 1);
	if (_state.testFlag(1, 0))
		return;
	_state.setFlag(1, 0);
	_palette->clearEvents();
	_palette->setDefaults(0);
	_state.setVar(2, 1);
}

} // End of namespace Snatcher
