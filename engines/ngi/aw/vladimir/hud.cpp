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

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/lostpilots/render.h"
#include "ngi/aw/vladimir/framework.h"
#include "ngi/aw/vladimir/hud.h"
#include "ngi/aw/vladimir/generators.h"
#include "ngi/aw/vladimir/ui.h"

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

template<class T>
static CSerializable *make() {
	return new T();
}

const ClassInfo kAwStripClass = {
	"CAwStrip", 296, 0x469710, &make<CAwStrip>, "CVisibleObject"
};

const ClassInfo kCounterClass = {
	"CCounter", 664, 0x478620, &make<CCounter>, "CAnimatedObject"
};

const ClassInfo kNumberClass = {
	"CNumber", 344, 0x478A40, &make<CNumber>, "CAnimatedObject"
};

const ClassInfo kMultyNumberClass = {
	"CMultyNumber", 368, 0x478CF0, &make<CMultyNumber>, "CAnimatedObject"
};

const ClassInfo kStatusPanelClass = {
	"CVladimirStatusPanel", 960, 0x419B90, &make<CVladimirStatusPanel>, "CVisibleObject"
};

// ---- CAwStrip ----

// CAwStrip_ctor (4697C0)
CAwStrip::CAwStrip() {
}

const ClassInfo *CAwStrip::getRuntimeClass() const {
	return &kAwStripClass;
}

// CAwStrip_vf5 (4698A0)
int CAwStrip::serialize(GameVar *node, int save, int flag) {
	CVisibleObject::serialize(node, save, flag);

	Serializable_string(node, save, "m_sFile", _file);

	return 0;
}

// CAwStrip_vf17 (469910)
int CAwStrip::load() {
	if (_texture)
		return 1;

	// guard: the texture of a strip without a file fails in the original as well, without a message
	if (_file.empty())
		return 0;

	// CBeam_loadImage (46A110)
	_texture = dxCreateTextureFromFile(_file);

	return _texture && makeAlphaTexture();
}

// CAwStrip_makeAlphaTexture (469BC0): gfx_copyTextureLevelToSurface (4A1330)
bool CAwStrip::makeAlphaTexture() {
	_alphaCopy = DxTexturePtr(new DxTexture(*_texture));

	return true;
}

// CAwStrip_vf18 (469950)
int CAwStrip::unload() {
	_texture.reset();
	_alphaCopy.reset();

	return 0;
}

// CAwStrip_vf16 (469990)
int CAwStrip::draw(void *screen, const WinPoint *offset) {
	if (!_texture)
		load();

	const float x = (float)offset->x;
	const float y = (float)offset->y;
	const CFloatRect rect = _region.getWorldPointRect();
	const float left = (float)((double)x + rect._left);
	const float right = (float)((double)x + rect._right);
	const float top = (float)((double)y + rect._top);
	const float bottom = (float)((double)y + rect._bottom);
	DxVertex vertices[4];

	dxQuad(vertices, left, top, right, bottom, 0.0f, 0.0f, 1.0f, 1.0f);

	// guard: the original draws with the texture that it has, loaded or not
	if (_texture)
		dxDrawStrip(*_texture, vertices);

	return CVisibleObject::draw(screen, offset);
}

// ---- CCounter ----

// CCounter_ctor (4786B0)
CCounter::CCounter() {
}

const ClassInfo *CCounter::getRuntimeClass() const {
	return &kCounterClass;
}

// CCounter_vf5 (478780)
int CCounter::serialize(GameVar *node, int save, int flag) {
	const int result = CAnimatedObject::serialize(node, save, flag);

	if (flag) {
		if (save)
			Serializable_saveMember(node, "m_Pic", &_pic, flag, "CAwPicture");
		else
			Serializable_loadMember(node, "m_Pic", &_pic, flag);
	}

	return result;
}

// slot 9 of CCounter is nullsub_1 (405E10): the counter does not animate by itself
int CCounter::update(int ms) {
	return 0;
}

// CCounter_vf16 (478850)
int CCounter::draw(void *screen, const WinPoint *offset) {
	CAnimatedObject::draw(screen, offset);

	WinPoint pos;
	WinPoint pt;

	getPosition(&pos);
	pt.x = offset->x + pos.x;
	pt.y = offset->y + pos.y;

	return _pic.draw(screen, &pt);
}

// CCounter_vf17 (4788B0)
int CCounter::load() {
	return CAnimatedObject::load() && _pic.load();
}

// CCounter_vf18 (4788E0)
int CCounter::unload() {
	CAnimatedObject::unload();

	return _pic.unload();
}

// CCounter_setProgress (478900)
void CCounter::setProgress(float progress) {
	if (progress >= 0.0f) {
		if (progress > 1.0f)
			progress = 1.0f;
	} else {
		progress = 0.0f;
	}

	playMovement(_curMoveId, 0);
	setFrame((int)((double)getMovementFrameCount(_curMoveId) * progress));
}

// CCounter_setProgress (478900) for the loading bar of the project (a CCounter)
void CCounter_setProgress(CAnimatedObject *counter, float progress) {
	// guard: the original calls the function of the loading bar without a test
	if (counter && isKindOf(counter, "CCounter"))
		static_cast<CCounter *>(counter)->setProgress(progress);
}

// CCounter_assign (478980)
void CCounter::assign(const CCounter &src) {
	// CRegion_assign2 (45AAF0)
	_id = src._id;
	_name = src._name;
	_flags = src._flags;
	_unusedId = src._unusedId;
	_region.setOrigin(src._region.getOrigin());
	_region._data = src._region._data;
	_region.updateBounds();
	_idVis = src._idVis;
	_visibleFlag = src._visibleFlag;

	unload();

	_curFrame = src._curFrame;
	_idBaseStatics = src._idBaseStatics;
	_curStaticsId = src._curStaticsId;
	_offX = src._offX;
	_offY = src._offY;
	_cycled = src._cycled;
	_idCycledMove = src._idCycledMove;
	_curMoveId = src._curMoveId;
	_queueId = src._queueId;
	_idCycledSnd = src._idCycledSnd;

	load();
	postLoad();

	CAwPicture_assign(&_pic, src._pic);
}

// ---- CNumber ----

// CNumber_ctor (478AD0)
CNumber::CNumber() {
	set(0, 0, 0, 0);
}

// CNumber_dtor (478B40)
CNumber::~CNumber() {
	_ani = nullptr;
}

const ClassInfo *CNumber::getRuntimeClass() const {
	return &kNumberClass;
}

// CNumber_clampDigit (478BF0)
uint CNumber::clampDigit(uint digit) {
	return digit >= 10 ? 0 : digit;
}

// CNumber_set (478BC0)
void CNumber::set(int digit, int x, int y, int unused) {
	_digit = (byte)clampDigit((byte)digit);
	_x = x;
	_y = y;
}

// CNumber_setPos (478CA0)
void CNumber::setPos(int x, int y) {
	_x = x;
	_y = y;
}

// CNumber_setDigit (478CC0)
void CNumber::setDigit(int digit) {
	_digit = (byte)clampDigit((byte)digit);
}

// CNumber_getDigit (478CE0)
byte CNumber::getDigit() const {
	return _digit;
}

// CNumber_vf14 (478B60)
int CNumber::postLoad() {
	WinPoint pos;

	CAnimatedObject::postLoad();
	getPosition(&pos);

	_x = pos.x;
	_y = pos.y;

	return 1;
}

// CNumber_vf16 (478C10)
int CNumber::draw(void *screen, const WinPoint *offset) {
	if (_ani) {
		setFrame(_digit);
		setPosition(_x, _y);

		return CAnimatedObject::draw(screen, offset);
	}

	const Common::String text = Common::String::format("%i", _digit);

	drawText(text.c_str(), _x, _y);

	return 0;
}

// ---- CMultyNumber ----

// CMultyNumber_ctor (478D80)
CMultyNumber::CMultyNumber() {
	init(0, 0, 0, 0, 1);
}

// CMultyNumber_dtor (478E20)
CMultyNumber::~CMultyNumber() {
	setDigitCount(0);
}

const ClassInfo *CMultyNumber::getRuntimeClass() const {
	return &kMultyNumberClass;
}

// CMultyNumber_init (478ED0)
void CMultyNumber::init(int x, int y, int unused, int value, int minDigits) {
	_x = x;
	_y = y;
	_step = 20;

	setValue(value);

	if (minDigits != -1)
		setMinDigits(minDigits);
}

// CMultyNumber_drawDigits (478F20)
void CMultyNumber::drawDigits(void *screen, const WinPoint *offset) {
	for (int i = 0; i < getDigitCount(); i++)
		_digits[i]->draw(screen, offset);
}

// CMultyNumber_layoutDigits (478F70)
void CMultyNumber::layoutDigits() {
	int x = _x;

	for (int i = 0; i < getDigitCount(); i++) {
		CNumber *digit = _digits[i];

		if (!digit->_ani) {
			digit->_ani = _ani;
			digit->setIdVis(_idVis);
		}

		digit->setPos(x, _y);
		x += _step;
	}
}

// CMultyNumber_updateDigits (479010)
void CMultyNumber::updateDigits() {
	int divisor = _divisor;

	if (!getDigitCount())
		return;

	int i = 0;

	do {
		int sum = 0;
		int scale = 10;

		for (int j = i - 1; j >= 0; j--) {
			sum += scale * _digits[j]->getDigit();
			scale *= 10;
		}

		_digits[i]->setDigit(_value / divisor - sum);
		divisor /= 10;
		i++;
	} while (i < getDigitCount());
}

// CMultyNumber_setDigitCount (479100)
void CMultyNumber::setDigitCount(int count) {
	const uint wanted = (byte)count;

	for (uint i = wanted; i < _digits.size(); i++)
		delete _digits[i];

	if (wanted < _digits.size()) {
		_digits.resize(wanted);
	} else {
		while (_digits.size() < wanted)
			_digits.push_back(new CNumber());
	}

	for (uint i = 0; i < _digits.size(); i++) {
		CNumber *digit = _digits[i];

		if (!digit->_ani) {
			digit->_ani = _ani;
			digit->setIdVis(_idVis);
		}
	}

	_divisor = 1;

	if (getDigitCount() > 1) {
		int i = 1;

		do {
			_divisor *= 10;
			i++;
		} while (i < getDigitCount());
	}

	layoutDigits();
}

// CMultyNumber_setPos (4793F0)
void CMultyNumber::setPos(int x, int y) {
	_x = x;
	_y = y;
	layoutDigits();
}

// CMultyNumber_setValue (479410)
void CMultyNumber::setValue(int value) {
	const int count = countDigits(value);

	if (getDigitCount() != count)
		setDigitCount(count);

	_value = value;
	updateDigits();
}

// CMultyNumber_setMinDigits (479460)
bool CMultyNumber::setMinDigits(int minDigits) {
	bool result = true;
	byte wanted = (byte)minDigits;
	const byte count = countDigits(_value);

	if (count > wanted) {
		result = false;
		wanted = count;
	}

	if (wanted != getDigitCount()) {
		setDigitCount(wanted);
		updateDigits();
	}

	return result;
}

// CMultyNumber_getDigitCount (4794D0)
byte CMultyNumber::getDigitCount() const {
	return (byte)_digits.size();
}

// CMultyNumber_countDigits (4794E0)
byte CMultyNumber::countDigits(int value) {
	byte count = 1;

	for (int i = 10; value / i; ++count)
		i *= 10;

	return count;
}

// CMultyNumber_vf14 (4793A0)
int CMultyNumber::postLoad() {
	WinPoint pos;

	CAnimatedObject::postLoad();
	getPosition(&pos);
	setPos(pos.x, pos.y);

	return 1;
}

// CMultyNumber_vf16 (4793D0)
int CMultyNumber::draw(void *screen, const WinPoint *offset) {
	drawDigits(screen, offset);

	return 0;
}

// CMultyNumber_vf17 (479520)
int CMultyNumber::load() {
	CAnimatedObject::load();

	for (uint i = 0; i < _digits.size(); i++)
		delete _digits[i];

	_digits.clear();

	CAnimatedObject::postLoad();

	return 1;
}

// CMultyNumber_vf18 (4795A0)
int CMultyNumber::unload() {
	CAnimatedObject::unload();

	for (uint i = 0; i < _digits.size(); i++)
		_digits[i]->_ani = nullptr;

	return 0;
}

// ---- CVladimirStatusPanel ----

// CVladimirStatusPanel_ctor (419C20)
CVladimirStatusPanel::CVladimirStatusPanel() {
}

const ClassInfo *CVladimirStatusPanel::getRuntimeClass() const {
	return &kStatusPanelClass;
}

// CVladimirStatusPanel_serialize (419D10)
int CVladimirStatusPanel::serialize(GameVar *node, int save, int flag) {
	const int result = CVisibleObject::serialize(node, save, flag);

	if (flag) {
		if (save)
			Serializable_saveMember(node, "m_EnemyHealthIndy", &_enemyHealthIndy, flag, "CCounter");
		else
			Serializable_loadMember(node, "m_EnemyHealthIndy", &_enemyHealthIndy, flag);
	}

	return result;
}

// CVladimirStatusPanel_vf14 (419DE0)
int CVladimirStatusPanel::postLoad() {
	_enemy = nullptr;
	_generator = nullptr;

	CScene *scene = getCurrentScene();

	if (!scene)
		return 0;

	for (uint i = 0; i < scene->_children.size(); i++) {
		CGameObject *child = scene->_children[i];

		if (isKindOf(child, "CObjectGenerator") && !isKindOf(child, "CBonusGenerator")) {
			_generator = static_cast<CObjectGenerator *>(child);
			break;
		}
	}

	return 1;
}

// CVladimirStatusPanel_vf16 (419E80)
int CVladimirStatusPanel::draw(void *screen, const WinPoint *offset) {
	CScene *scene = getCurrentScene();
	CGameObject *hero = scene ? Scene_getCurrentHero(scene) : nullptr;

	if (hero)
		CHeroKnyazVladimir_drawHud(static_cast<CHeroBase *>(hero), screen);

	if (_generator)
		_generator->updateProgress(screen);

	drawEnemyBar(screen, offset);

	return 0;
}

// CVladimirStatusPanel_drawEnemyBar (419ED0)
void CVladimirStatusPanel::drawEnemyBar(void *screen, const WinPoint *offset) {
	if (!_enemy)
		return;

	WinPoint zero;

	zero.x = 0;
	zero.y = 0;

	_enemyHealthIndy.setProgress((float)(1.0 - (double)_enemy->_curHitpoints / (double)_enemy->_maxHitpoints));
	_enemyHealthIndy.draw(screen, &zero);
}

// CVladimirStatusPanel_vf7 (419F30)
int CVladimirStatusPanel::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != 17)
		return 0;

	if (msg->_messageNum == 639) {
		CScene *scene = getCurrentScene();

		if (!scene)
			return 0;

		for (uint i = 0; i < scene->_children.size(); i++) {
			CGameObject *child = scene->_children[i];

			if (!isKindOf(child, "CCharacter") || static_cast<CStaticGameObject *>(child)->getId() != msg->_param)
				continue;

			_enemy = static_cast<CCharacter *>(child);
			_enemyHealthIndy.unload();

			// ANI_KRYVZHA (5323) and ANI_KURYA (5252): the picture and the place of the enemy bar
			switch (_enemy->getId()) {
			case 5323:
				_enemyHealthIndy._pic.setFile("Krivza.tga");
				_enemyHealthIndy._pic.setPosition(-12, -15);
				_enemyHealthIndy.setPosition(750, 30);
				break;
			case 5252:
				_enemyHealthIndy._pic.setFile("Kura.tga");
				_enemyHealthIndy._pic.setPosition(-12, -13);
				_enemyHealthIndy.setPosition(750, 110);
				break;
			default:
				break;
			}

			_enemyHealthIndy.load();

			return 1;
		}

		return 0;
	}

	if (msg->_messageNum != 640)
		return 0;

	_enemy = nullptr;

	return 1;
}

// CVladimirStatusPanel_vf17 (41A0A0)
int CVladimirStatusPanel::load() {
	_enemyHealthIndy.load();

	return 1;
}

// CVladimirStatusPanel_vf18 (41A0C0)
int CVladimirStatusPanel::unload() {
	return _enemyHealthIndy.unload();
}

} // End of namespace Vladimir

} // End of namespace NGI
