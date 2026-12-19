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

#ifndef WW_DARKHALF_DH_INTRO_H
#define WW_DARKHALF_DH_INTRO_H

#include "ww/intro.h"

namespace WW {
namespace DarkHalf {

class DHIntro : public Intro {
public:
	DHIntro(WWEngine *vm);
	virtual ~DHIntro() override {}

	void runIntro() override;

protected:
	bool init();
	bool introPt1();
	bool introPt2();
	bool introPt3();
	bool introPt4();
	bool introPt5();
	bool introPt6();
	bool intro_credits();
	bool introPt8();
	bool introPt9();
};

} // End of namespace DarkHalf
} // End of namespace WW

#endif // WW_DARKHALF_DH_INTRO_H
