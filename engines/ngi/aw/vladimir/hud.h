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

#ifndef NGI_VLADIMIR_HUD_H
#define NGI_VLADIMIR_HUD_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/aw/lostpilots/classes.h"

// The HUD classes of vladimir.exe: the strip, the counters and the status panel

namespace NGI {

namespace Vladimir {

extern const Lostpilots::ClassInfo kAwStripClass;
extern const Lostpilots::ClassInfo kCounterClass;
extern const Lostpilots::ClassInfo kNumberClass;
extern const Lostpilots::ClassInfo kMultyNumberClass;
extern const Lostpilots::ClassInfo kStatusPanelClass;

class CObjectGenerator;

// CAwStrip (510320, 296 bytes): a texture over the region rectangle, the generator progress bar
class CAwStrip : public Lostpilots::CVisibleObject {
public:
	Common::String _file;			// +280
	Lostpilots::DxTexturePtr _texture;	// +288 (+284 is the device)
	Lostpilots::DxTexturePtr _alphaCopy;	// +292

	CAwStrip();				// CAwStrip_ctor (4697C0)

	bool makeAlphaTexture();		// CAwStrip_makeAlphaTexture (469BC0)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int serialize(GameVar *node, int save, int flag) override;	// CAwStrip_vf5 (4698A0)
	virtual int load() override;						// CAwStrip_vf17 (469910)
	virtual int unload() override;						// CAwStrip_vf18 (469950)
	virtual int draw(void *screen, const Lostpilots::WinPoint *offset) override;	// CAwStrip_vf16 (469990)
};

// CCounter (510B5C, 664 bytes): a bar of movement frames with a picture over it
class CCounter : public Lostpilots::CAnimatedObject {
public:
	Lostpilots::CAwPicture _pic;		// +328

	CCounter();				// CCounter_ctor (4786B0)

	void setProgress(float progress);	// CCounter_setProgress (478900)
	void assign(const CCounter &src);	// CCounter_assign (478980)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int serialize(GameVar *node, int save, int flag) override;	// CCounter_vf5 (478780)
	virtual int update(int ms) override;					// nullsub_1 (405E10)
	virtual int draw(void *screen, const Lostpilots::WinPoint *offset) override;	// CCounter_vf16 (478850)
	virtual int load() override;						// CCounter_vf17 (4788B0)
	virtual int unload() override;						// CCounter_vf18 (4788E0)
};

// CNumber (510BB0, 344 bytes): one digit of a CMultyNumber, a frame of the animation of the parent
class CNumber : public Lostpilots::CAnimatedObject {
public:
	byte _digit = 0;			// +328
	int _x = 0;				// +332
	int _y = 0;				// +336

	CNumber();				// CNumber_ctor (478AD0)
	~CNumber() override;			// CNumber_dtor (478B40): the AniObject belongs to the parent

	static uint clampDigit(uint digit);	// CNumber_clampDigit (478BF0)
	void set(int digit, int x, int y, int unused);	// CNumber_set (478BC0)
	void setPos(int x, int y);		// CNumber_setPos (478CA0)
	void setDigit(int digit);		// CNumber_setDigit (478CC0)
	byte getDigit() const;			// CNumber_getDigit (478CE0)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int postLoad() override;					// CNumber_vf14 (478B60)
	virtual int draw(void *screen, const Lostpilots::WinPoint *offset) override;	// CNumber_vf16 (478C10)
};

// CMultyNumber (510C04, 368 bytes): a number of up to 255 CNumber digits
class CMultyNumber : public Lostpilots::CAnimatedObject {
public:
	int _value = 0;			// +328
	int _divisor = 0;			// +332: 10 to the digit count minus one
	Common::Array<CNumber *> _digits;	// +336: CArray<CNumber> (data +340, count +344)
	int _x = 0;				// +356
	int _y = 0;				// +360
	int _step = 0;			// +364: the width of a digit, 20

	CMultyNumber();				// CMultyNumber_ctor (478D80)
	~CMultyNumber() override;		// CMultyNumber_dtor (478E20)

	void init(int x, int y, int unused, int value, int minDigits);	// CMultyNumber_init (478ED0)
	void drawDigits(void *screen, const Lostpilots::WinPoint *offset);	// CMultyNumber_drawDigits (478F20)
	void layoutDigits();			// CMultyNumber_layoutDigits (478F70)
	void updateDigits();			// CMultyNumber_updateDigits (479010)
	void setDigitCount(int count);		// CMultyNumber_setDigitCount (479100)
	void setPos(int x, int y);		// CMultyNumber_setPos (4793F0)
	void setValue(int value);		// CMultyNumber_setValue (479410, the thunk 4794C0 calls it)
	bool setMinDigits(int minDigits);	// CMultyNumber_setMinDigits (479460)
	byte getDigitCount() const;		// CMultyNumber_getDigitCount (4794D0)
	static byte countDigits(int value);	// CMultyNumber_countDigits (4794E0)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int postLoad() override;					// CMultyNumber_vf14 (4793A0)
	virtual int draw(void *screen, const Lostpilots::WinPoint *offset) override;	// CMultyNumber_vf16 (4793D0)
	virtual int load() override;						// CMultyNumber_vf17 (479520)
	virtual int unload() override;						// CMultyNumber_vf18 (4795A0)
};

// CVladimirStatusPanel (50E60C, 960 bytes): the hero HUD, the generator progress, the enemy bar
class CVladimirStatusPanel : public Lostpilots::CVisibleObject {
public:
	CObjectGenerator *_generator = nullptr;	// +280
	CCounter _enemyHealthIndy;			// +288
	Lostpilots::CCharacter *_enemy = nullptr;	// +952

	CVladimirStatusPanel();				// CVladimirStatusPanel_ctor (419C20)

	void drawEnemyBar(void *screen, const Lostpilots::WinPoint *offset);	// CVladimirStatusPanel_drawEnemyBar (419ED0)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int serialize(GameVar *node, int save, int flag) override;	// CVladimirStatusPanel_serialize (419D10)
	virtual int handleMessage(Command *msg, int parId) override;		// CVladimirStatusPanel_vf7 (419F30)
	virtual int postLoad() override;					// CVladimirStatusPanel_vf14 (419DE0)
	virtual int draw(void *screen, const Lostpilots::WinPoint *offset) override;	// CVladimirStatusPanel_vf16 (419E80)
	virtual int load() override;						// CVladimirStatusPanel_vf17 (41A0A0)
	virtual int unload() override;						// CVladimirStatusPanel_vf18 (41A0C0)
};

} // End of namespace Vladimir

} // End of namespace NGI

#endif
