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



#ifndef NGI_ANIGAMES_CLIENT_OFFICE_H
#define NGI_ANIGAMES_CLIENT_OFFICE_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/rect.h"

#include "ngi/adv/anigames/client/automove.h"
#include "ngi/adv/anigames/client/scene.h"
#include "ngi/adv/anigames/client/speechwin.h"
#include "ngi/adv/anigames/client/tables.h"

namespace NGI {

class PictureObject;

namespace AniGames {

class GameSystem;
struct EmployeeRow;

/** Employee (0x58 bytes, ctor 10012970): an automatic animation that stands for an adviser */
class Employee : public AutoObject {
public:
	Employee(GameSystem *system, const EmployeeRow &row, int x, int y, const Common::Rect &box);

	/** +36: the index of the adviser at the server */
	int adviserIndex() const { return _adviserIndex; }
	/** +56 .. +62: the pictures of the blank; the third and fourth are the employee selection cards */
	uint16 blank(uint index) const { return _blank[index]; }
	/** +64, +68, +72 .. +84 */
	uint16 speechPicture() const { return _speechPicture; }
	const char *name() const { return _name; }
	const Common::Rect &box() const { return _box; }
	int x() const { return _x; }
	int y() const { return _y; }
	int z() const { return _z; }
	IAdviser *adviser() const;

	/** Employee_getWorkMode (10012B50) */
	int workMode() const;
	/** Employee_setWorkMode (10012B90): the adviser works the way, a former off employee comes in */
	void setWorkMode(int mode);
	/** Employee_pulse (10012CB0) */
	void pulse();
	/** Employee_refresh (10012D90) */
	void refresh();

private:
	void hideAnimation();

	GameSystem *_system;
	int _adviserIndex;
	int _x;
	int _y;
	int _z;
	uint16 _blank[4];
	uint16 _speechPicture;
	const char *_name;
	Common::Rect _box;
};

/** OfficeBlank (0x20 bytes, ctor 100130B0): the card of the employees at the screen bottom */
class OfficeBlank {
public:
	OfficeBlank(GameSystem *system, uint count);

	/** OfficeBlank_attach (100131C0): the copies of the pictures of the employees join the scene */
	void attach(Employee *const *employees);
	/** OfficeBlank_detach (10013560) */
	void detach();
	/** OfficeBlank_show (10013690) */
	void show();
	/** OfficeBlank_processPress (10013CF0): a card selects the employee, a button the way he works */
	void processPress(int x, int y);
	/** OfficeBlank_pointInSelectedPicture (10014010) */
	bool pointInSelectedPicture(int x, int y) const;

	bool isAttached() const { return _attached; }
	/** +24: the employee of the card */
	uint selected() const { return _selected; }
	void select(uint index) { _selected = index; }
	/** +28: the card is open */
	bool isOpen() const { return _open; }
	/** The pictures of the blank: the six of the frame, the marker of the way, four per employee */
	PictureObject *background(uint index) const { return _background[index]; }
	PictureObject *marker() const { return _marker; }
	uint pictureCount() const { return _pictures.size(); }
	PictureObject *picture(uint index) const { return _pictures[index]; }

private:
	/** OfficeBlank_checkModeSwitch (10013E20) */
	void checkModeSwitch(int x, int y);

	GameSystem *_system;
	bool _attached = false;
	Employee *const *_employees = nullptr;
	/** +8: four pictures of every employee */
	Common::Array<PictureObject *> _pictures;
	/** +12 */
	PictureObject *_background[6];
	/** +16 */
	PictureObject *_marker = nullptr;
	uint _count;
	uint _selected = 0;
	bool _open = true;
};

/** Office (0x58 bytes, ctor 100170C0): the office of Leo (data scene 1) and the one of Fin (55) */
class Office : public MScene {
public:
	explicit Office(GameSystem *system);
	~Office() override;

	void handleMessage(const Message *message) override;

	Employee *employee(uint index) const { return _employees[index].get(); }
	Employee *current(uint index) const { return _current[index]; }
	OfficeBlank *blank() const { return _blank.get(); }
	SpeechWin *window() const { return _window.get(); }
	/** +80: the employee that speaks, 1 based, 0 for none */
	uint speaker() const { return _speaker; }

private:
	/** the point is in the click rectangle that leaves the office */
	bool isExit(const Common::Point &point) const;
	/** Office_start (10017A30) */
	void start();
	/** Office_processClick (10017B10) */
	void processClick(const Common::Point &point);
	/** Office_processRelease (10017F10) */
	void processRelease(const Common::Point &point);
	/** The window of an employee: text, name and box; the adviser's answers come when asked */
	void openWindow(uint index, const Common::String &text, bool withAnswers);

	Common::ScopedPtr<Employee> _employees[kEmployeeCount];
	Employee *_current[4];
	Common::ScopedPtr<OfficeBlank> _blank;
	Common::ScopedPtr<SpeechWin> _window;
	uint _speaker = 0;
	uint _countdown = 0;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
