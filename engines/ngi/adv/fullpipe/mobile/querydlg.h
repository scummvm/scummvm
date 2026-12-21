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

#ifndef NGI_FULLPIPE_QUERYDLG_H
#define NGI_FULLPIPE_QUERYDLG_H

#include "ngi/adv/fullpipe/mobile/fpguicontroller.h"

namespace NGI {

class PictureObject;

namespace Fullpipe {


// CQueryDlg (0x20 bytes, CFPGuiController), SC_YESNO: the yes/no question of the old save dialog.
// Named QueryDlgController because the Windows dialog (modal.h) is a class of its own.
class QueryDlgController : public FPGuiController {
public:
	/** CQueryDlg::CQueryDlg (19AB10) */
	explicit QueryDlgController(int sceneId);

	/** CQueryDlg::Init (19AB40): the pictures of PIC_MEX_BGR or PIC_MOV_BGR, false if missing */
	bool init(int pictureId);
	/** CQueryDlg::GetRetVal (19ABC8): 1 ok, 0 cancel, -1 no answer yet */
	int getRetVal() const {
		return _result;
	}

	void onHide() override;
	void onRender(Common::Point scroll) override;
	void onUpdate(uint32 elapsed) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;

private:
	PictureObject *_bgr = nullptr; // +16
	PictureObject *_ok = nullptr; // +20
	PictureObject *_cancel = nullptr; // +24
	int _result = -1; // +28
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_QUERYDLG_H
