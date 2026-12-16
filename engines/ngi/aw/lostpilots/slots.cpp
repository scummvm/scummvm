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
#include "ngi/aw/lostpilots/framework.h"

// The virtual slots of lostpilots.exe that are empty (nullsub_N) or trivial

namespace NGI {

namespace Lostpilots {

// AwDlgCreditsMenu_open (447D10): the body is in dialogs.cpp
int CDlgCreditsMenu::open(int deleteOnClose, CAwDialog *parent) {
	return AwDlgCreditsMenu_open(this, deleteOnClose, parent);
}

// nullsub_2 (403E10)
int CChasingEnemy::onDeathEnd() {
	return 0;
}

// nullsub_2 (403E10)
int CCharacter::startTalkMovement() {
	return 0;
}

// the hooks that a hero class without the behaviour leaves empty
int CHeroBase::resetState() {
	return 0;
}

int CHeroBase::goIdle() {
	return 0;
}

int CHeroBase::onControlLost() {
	return 0;
}

int CHeroBase::copyState(CHeroBase *src) {
	return 0;
}

int CHeroBase::setInvincible(int on) {
	return 0;
}

int CHeroBase::pickUp(CAwInvItem *item) {
	return 0;
}

// nullsub_2 (403E10)
void CHero::onAction1() {
}

// nullsub_2 (403E10)
void CHero::onAction2() {
}

// nullsub_2 (403E10)
int CHero::onAction1Up() {
	return 0;
}

// nullsub_24 (48A710)
int CAwModalObject::stepPhysics(int ms) {
	return 0;
}

// nullsub_24 (48A710)
void CAwModalObject::updateFrame(int ms) {
}

// AwDialog_vfn18_initPoint (4484C0): the point is set to (0, 0)
void *CAwModalObject::getScrollPos(void *out) {
	int *point = static_cast<int *>(out);

	point[0] = 0;
	point[1] = 0;

	return out;
}

// nullsub_24 (48A710)
int CAwModalObject::draw(void *screen) {
	return 0;
}

// nullsub_5 (4516C0)
int CPhysicalObject::onContact(CCollision *info) {
	return 0;
}

// nullsub_12 (489DD0)
int CAwDialog::debugDraw(void *screen, WinPoint *offset) {
	return 0;
}

// nullsub_24 (48A710)
int CAwDialog::stepPhysics(int ms) {
	return 0;
}

// nullsub_12 (489DD0)
int CFpsIndicator::debugDraw(void *screen, WinPoint *offset) {
	return 0;
}

} // End of namespace Lostpilots

} // End of namespace NGI
