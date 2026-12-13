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

#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/sceneobjects.h"
#include "ngi/statics.h"
#include "ngi/pathmanager.h"
#include "ngi/xmlnode.h"
#include "ngi/xmlwriter.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/exitmanager.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc18controller.h"
#include "ngi/fullpipe/mobile/statemanager.h"
#include "ngi/fullpipe/mobile/taskmanager.h"

namespace NGI {

static const double kTwoPi = 6.28318530717958;

// CUtils::SetVes (14FCC8): the weights of the two ladder interactions
static void setLadderVes(const char *first, const char *second, const Common::String &message) {
	if (message == "MSG_TOLADDER") {
		setInteractionWeight(first, 1);
		setInteractionWeight(second, 5);
	} else if (message == "MSG_FROMLADDER") {
		setInteractionWeight(first, 5);
		setInteractionWeight(second, 1);
	}
}

// the virtual SetPos (+ 80) of an OLDANI: COldAniObject::SetPos (161924)
static void setPos(AniObject *ani, float x, float y, int z) {
	ani->setOldAniPos((int)x, (int)y, z);
}

// CScene::AddAni(ani, 0)
static void addAniKeepState(Scene *scene, AniObject *ani) {
	scene->addAni(ani, false);
}

// CSc18Controller::CSc18Controller (17D710)
Sc18Controller::Sc18Controller(int sceneId) : FPController(sceneId) {
}

// CSc18Controller::~CSc18Controller (17D6C0)
Sc18Controller::~Sc18Controller() {
}

// CSc18Controller::CanSwipeMan (17D670)
bool Sc18Controller::canSwipeMan(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::canSwipeMan(x, y);

	if (_manOnWheel)
		return false;
	return !_manReady;
}

// CSc18Controller::SetCloseUpsell (17D68C)
void Sc18Controller::setCloseUpsell() {
	_closeUpsell = true;
}

// CSc18Controller::SaveState (17D7D0)
void Sc18Controller::saveState() {
	_state.manCell = _manCell;
	_state.angle = _lastAngle;
	_state.lastAngle = _lastAngle;
	_state.targetCell = _targetCell;
	_state.boyCell = _boyCell;
	_state.riderKind = _riderKind;
	_state.manJumpCell = _manJumpCell;
	_state.boyRides = _boyRides;
	_state.girlRides = _girlRides;
	_state.boyWaiting = _boyWaiting;
	_state.manReady = _manReady;
	_state.manOnWheel = _manOnWheel;
	_state.flag303 = _flag303;
	_state.flag308 = _flag308;
	_state.girlWaiting = _girlWaiting;
	// 201611 (1.0.4 18B070): the swings are gone after OnHide, the saved values stay then
	if (g_ngi->_gameVersion < 201611 || _boy) {
		if (_boy->currMovement()) {
			_state.boyMovementId = _boy->currMovement()->_id;
			_state.boyFrame = _boy->getCurFrame();
		} else {
			_state.boyMovementId = -1;
			_state.boyFrame = -1;
		}
	}
	if (g_ngi->_gameVersion < 201611 || _girl) {
		if (_girl->currMovement()) {
			_state.girlMovementId = _girl->currMovement()->_id;
			_state.girlFrame = _girl->getCurFrame();
		} else {
			_state.girlMovementId = -1;
			_state.girlFrame = -1;
		}
	}
}

// CSc18Controller::GetSavePath (1.0.4 18ADEC)
Common::String Sc18Controller::getSavePath(bool temp) {
	if (g_ngi->_gameVersion < 201611)
		return FPController::getSavePath(temp);
	const Common::String scene = g_ngi->_gameProject->_objectIds.findName(static_cast<uint16>(_scene->_sceneId));
	return PathManager::savePath(temp) + "/" + scene + "_controller.sav";
}

// CSc18Controller::StoreCells (1.0.4 18B154)
void Sc18Controller::storeCells() {
	for (uint i = 0; i < _cells.size(); i++) {
		WheelCell &cell = _cells[i];
		if (!cell.ani)
			continue;
		cell.movementId = cell.ani->_lastMovementId;
		cell.visible = (cell.ani->_flags & 4) != 0;
		cell.staticsId = cell.ani->getStaticsId();
		cell.frame = cell.ani->getCurFrame();
	}
}

// CSc18Controller::GetXmlData (1.0.4 18B1A4)
void Sc18Controller::getXmlData(Common::String &text) {
	if (g_ngi->_gameVersion < 201611) {
		FPController::getXmlData(text);
		return;
	}
	const Common::String name = _scene->_sceneId == SC_19 ? "SC19_CONTROLLER" : "SC18_CONTROLLER";
	saveState();
	xmlOpenNodeWithAttr(text, name);
	xmlSerializeInt(text, "BoyGone", _state.boyWaiting ? 1 : 0);
	xmlSerializeInt(text, "EnableJumps", _state.field380 & 0xFF);
	xmlSerializeInt(text, "ManInTruba", _state.flag303 ? 1 : 0);
	xmlSerializeInt(text, "ManIsUp", _state.flag308 ? 1 : 0);
	xmlSerializeInt(text, "ManRiding", _state.manOnWheel ? 1 : 0);
	xmlSerializeInt(text, "ManWaiting", _state.manReady ? 1 : 0);
	xmlSerializeFloat(text, "CurAngle", _state.angle);
	xmlSerializeFloat(text, "PrevAngle", _state.lastAngle);
	xmlSerializeInt(text, "BoyInstAni", _state.boyMovementId);
	xmlSerializeInt(text, "BoyInstFrame", _state.boyFrame);
	xmlSerializeInt(text, "BoysIn", _state.boyRides);
	xmlSerializeInt(text, "GirlsIn", _state.girlRides);
	xmlSerializeInt(text, "GrlInstAni", _state.girlMovementId);
	xmlSerializeInt(text, "GrlInstFrame", _state.girlFrame);
	xmlSerializeInt(text, "KslJumpfrom", _state.boyCell);
	xmlSerializeInt(text, "KslJumpto", _state.targetCell);
	xmlSerializeInt(text, "KslManfrom", _state.manJumpCell);
	xmlSerializeInt(text, "KslManto", _state.manCell);
	xmlSerializeInt(text, "KslNext", _state.riderKind);
	xmlStartChildren(text);
	xmlOpenNode(text, "CELLS");
	storeCells();
	for (uint i = 0; i < _cells.size(); i++) {
		const WheelCell &cell = _cells[i];
		xmlOpenNodeWithAttr(text, "CELL");
		xmlSerializeFloat(text, "Angle", static_cast<float>(cell.angle));
		xmlSerializeFloat(text, "startAngle", static_cast<float>(cell.startAngle));
		xmlSerializeInt(text, "curFrame", cell.frame);
		xmlSerializeInt(text, "curMov", cell.movementId);
		xmlSerializeInt(text, "curStatic", cell.staticsId);
		xmlSerializeInt(text, "Flags", cell.kind);
		xmlSerializeInt(text, "Visible", cell.visible ? 1 : 0);
		Vector2 position;
		position.x = cell.x;
		position.y = cell.y;
		xmlSerializeVector2(text, "ptCur", position);
		position.x = cell.homeX;
		position.y = cell.homeY;
		xmlSerializeVector2(text, "ptStart", position);
		xmlCloseNodeWithAttr(text);
	}
	xmlCloseNode(text, "CELLS");
	xmlCloseNode(text, name);
}

// CSc18Controller::SetXmlData (1.0.4 18C9A8)
void Sc18Controller::setXmlData(const XmlNode &node) {
	_state.boyWaiting = node.attrBool("BoyGone", false);
	_state.field380 = node.attrBool("EnableJumps", false) ? 1 : 0;
	_state.flag303 = node.attrBool("ManInTruba", false);
	_state.flag308 = node.attrBool("ManIsUp", false);
	_state.manOnWheel = node.attrBool("ManRiding", false);
	_state.manReady = node.attrBool("ManWaiting", false);
	_state.angle = node.attrFloat("CurAngle", 0.0f);
	_state.lastAngle = node.attrFloat("PrevAngle", 0.0f);
	_state.boyMovementId = node.attrInt("BoyInstAni", 0);
	_state.boyFrame = node.attrInt("BoyInstFrame", 0);
	_state.boyRides = node.attrInt("BoysIn", 0);
	_state.girlRides = node.attrInt("GirlsIn", 0);
	_state.girlMovementId = node.attrInt("GrlInstAni", 0);
	_state.girlFrame = node.attrInt("GrlInstFrame", 0);
	_state.boyCell = node.attrInt("KslJumpfrom", 0);
	_state.targetCell = node.attrInt("KslJumpto", 0);
	_state.manJumpCell = node.attrInt("KslManfrom", 0);
	_state.manCell = node.attrInt("KslManto", 0);
	_state.riderKind = node.attrInt("KslNext", 0);
	_cells.clear();
	const XmlNode &cells = node["CELLS"];
	for (uint i = 0; i < cells.childCount(); i++) {
		const XmlNode &child = cells[i];
		if (child.name() != "CELL")
			continue;
		WheelCell cell;
		cell.frame = child.attrInt("curFrame", 0);
		cell.movementId = child.attrInt("curMov", 0);
		cell.staticsId = child.attrInt("curStatic", 0);
		cell.kind = child.attrInt("Flags", 0);
		cell.angle = child.attrFloat("Angle", 0.0f);
		cell.startAngle = child.attrFloat("startAngle", 0.0f);
		cell.visible = child.attrBool("Visible", false);
		const XmlVector2 current = child.attrVector2("ptCur", 0.0f, 0.0f);
		cell.x = current.x;
		cell.y = current.y;
		const XmlVector2 home = child.attrVector2("ptStart", 0.0f, 0.0f);
		cell.homeX = home.x;
		cell.homeY = home.y;
		_cells.push_back(cell);
	}
}

// CSc18Controller::CleanXml (1.0.4 18AD70)
void Sc18Controller::cleanXml() {
	if (g_ngi->_gameVersion < 201611) {
		FPController::cleanXml();
		return;
	}
	_wheelRuns = true;
	_wheel = nullptr;
	_centerX = 0.0f;
	_centerY = 0.0f;
	_boyX = 0.0f;
	_angle = 0.0f;
	_manRides = 3;
	_boyY = 0.0f;
	_girlX = 0.0f;
	_girlY = 0.0f;
	_boy = nullptr;
	_girl = nullptr;
	_domino = nullptr;
	_boyCell = 0;
	_targetCell = 0;
	_manCell = -1;
	_manJumpCell = -1;
	_wheelActive = false;
	_riderKind = -1;
	_boyRides = 0;
	_girlRides = 0;
	_boyWaiting = true;
	_manReady = false;
	_manOnWheel = false;
	_flag303 = false;
	_manJumpAngle = 13;
	_flag308 = false;
	_girlWaiting = true;
	_lastAngle = 0.0f;
	_cells.clear();
}

// CSc18Controller::PrepareBoyTo (17D8AC)
void Sc18Controller::prepareBoyTo() {
	debugC(1, kDebugInfo, "INFO t %u SC18 boy flies to the swing", g_system->getMillis());
	_boy->stopMovement(false);
	_boy->_flags |= 4;
	setPos(_boy, _boyX, _boyY, 50);
	_boy->startMovement(MV_BOY18_JUMPTO, 0, -1);
}

// CSc18Controller::PrepareGirlTo (17D914)
void Sc18Controller::prepareGirlTo() {
	debugC(1, kDebugInfo, "INFO t %u SC18 girl flies to the swing", g_system->getMillis());
	_girl->stopMovement(false);
	_girl->_flags |= 4;
	setPos(_girl, _girlX, _girlY, 50);
	_girl->startMovement(MV_GRL18_JUMPTO, 0, -1);
}

// CSc18Controller::PrepareManTo (17D978)
void Sc18Controller::prepareManTo() {
	debugC(1, kDebugInfo, "INFO t %u SC18 hero boards the swing", g_system->getMillis());
	hero()->setCenterF(967.0f, 379.0f);
	hero()->setStatic(ST_MAN_RIGHT, false);
	hero()->_z = 35;
	hero()->startMovement(MV_MAN18_STANDKRESLO, 0, -1);
}

// CSc18Controller::TickCellsNoswing (17D9D4)
void Sc18Controller::tickCellsNoswing() {
	for (uint i = 0; i < _cells.size(); i++) {
		AniObject *ani = _cells[i].ani;
		if (ani->currMovement())
			continue;
		const int kind = _cells[i].kind;
		if (kind & 2)
			ani->startMovement(MV_KSL_SWINGBOY, 0, -1);
		else if (kind & 4)
			ani->startMovement(MV_KSL_SWINGGIRL, 0, -1);
		else if (kind & 0x20)
			ani->startMovement(MV_KSL_SWINGMAN, 0, -1);
		if (!_cells[i].ani->currMovement())
			warning("STUB/untested: CSc18Controller::TickCellsNoswing (CMovement +24 of the last movement of a still swing); not called by the original");
	}
}

// CSc18Controller::DoShowBoyJump (17DA88)
void Sc18Controller::doShowBoyJump() {
	debugC(1, kDebugInfo, "INFO t %u SC18 boy jumps off", g_system->getMillis());
	const Vector2 center = _cells[_boyCell].ani->getCenterF();
	_boy->_flags |= 4;
	_boy->setStatic(ST_BOY18_FLYFROM, false);
	_boy->setCenterF(center.x - 48.0f, center.y + 8.0f);
	_boy->_z = 50;
	_boy->startMovement(MV_BOY18_JUMPFROM, 0, -1);
	_cells[_boyCell].kind = 1;
	_cells[_boyCell].ani->setStatic(ST_KSL_REACT, false);
	_cells[_boyCell].ani->startMovement(MV_KSL_CALMDOWN, 0, -1);
	_boyWaiting = true;
}

// CSc18Controller::DoShowGirlJump (17DB6C)
void Sc18Controller::doShowGirlJump() {
	debugC(1, kDebugInfo, "INFO t %u SC18 girl jumps off", g_system->getMillis());
	const Vector2 center = _cells[_boyCell].ani->getCenterF();
	float x = center.x - 62.0f;
	float y = center.y - 10.0f;
	if (_scene->_sceneId == SC_18)
		y -= 40.0f;
	_girl->_flags |= 4;
	_girl->setCenterF(x, y);
	_girl->setStatic(ST_GRL18_FLYFROM, false);
	_girl->_z = 50;
	_girl->startMovement(MV_GRL18_JUMPFROM, 0, -1);
	_cells[_boyCell].kind = 1;
	_cells[_boyCell].ani->setStatic(ST_KSL_REACT, false);
	_cells[_boyCell].ani->startMovement(MV_KSL_CALMDOWN, 0, -1);
	_riderKind = 1;
	_girlRides++;
}

// CSc18Controller::DoShowBoyJumpto (17DC60)
void Sc18Controller::doShowBoyJumpto() {
	debugC(1, kDebugInfo, "INFO t %u SC18 boy lands on the swing", g_system->getMillis());
	_boy->stopMovement(false);
	_boy->_flags &= ~4;
	_cells[_targetCell].kind = 2;
	_cells[_targetCell].ani->setStatic(ST_KSL_JUMPBOY, false);
	_cells[_targetCell].ani->startMovement(MV_KSL_INBOY, 0, -1);
	_riderKind--;
	_boyRides--;
}

// CSc18Controller::DoShowGirlJumpto (17DCD8)
void Sc18Controller::doShowGirlJumpto() {
	debugC(1, kDebugInfo, "INFO t %u SC18 girl lands on the swing", g_system->getMillis());
	_girl->stopMovement(false);
	_girl->_flags &= ~4;
	_cells[_targetCell].kind = 4;
	_cells[_targetCell].ani->setStatic(ST_KSL_JUMPGIRL, false);
	_cells[_targetCell].ani->startMovement(MV_KSL_INGIRL, 0, -1);
	_riderKind--;
	_girlRides--;
}

// CSc18Controller::GetManDist (17DD50)
float Sc18Controller::getManDist() {
	const Vector2 center = hero()->getCenterF();
	const float dx = 967.0f - center.x;
	const float dy = 379.0f - center.y;
	return sqrt((double)(dx * dx + dy * dy));
}

// CSc18Controller::ResetCells (17DDB0)
void Sc18Controller::resetCells() {
	for (uint i = 0; i < 8; i++) {
		WheelCell &cell = _cells[i];
		cell.angle = (double)i * kTwoPi * 0.125;
		cell.homeX = _centerX + (float)(int)(cos(cell.angle) * 575.0);
		cell.homeY = _centerY + (float)(int)(sin(cell.angle) * 575.0);
		cell.homeY += 87.0f;
		cell.x = cell.homeX;
		cell.y = cell.homeY;
		cell.ani->setStatic(ST_KSL_NORM, false);
		setPos(cell.ani, cell.homeX, cell.homeY, cell.ani->_z);
		_cells[i].ani->_flags |= 4;
	}
	_wheel->_rotation = 0.0f;
}

// CSc18Controller::InitState (17DEB8)
void Sc18Controller::initState() {
	_angle = _state.angle;
	_lastAngle = _state.lastAngle;
	_boyCell = _state.boyCell;
	_targetCell = _state.targetCell;
	_manCell = _state.manCell;
	_manJumpCell = _state.manJumpCell;
	_riderKind = _state.riderKind;
	_boyRides = _state.boyRides;
	_girlRides = _state.girlRides;
	_boyWaiting = _state.boyWaiting;
	_manReady = _state.manReady;
	_manOnWheel = _state.manOnWheel;
	_flag303 = _state.flag303;
	_flag308 = _state.flag308;
	_girlWaiting = _state.girlWaiting;
	_savedBoyMovementId = _state.boyMovementId;
	_savedGirlMovementId = _state.girlMovementId;
	_savedBoyFrame = _state.boyFrame;
	_savedGirlFrame = _state.girlFrame;
	_field149 = !_state.manOnWheel;
	setSaving(!_manOnWheel);
}

// CSc18Controller::OnCloseUpsell (17DF84)
void Sc18Controller::onCloseUpsell() {
	if (_scene->_sceneId == SC_18) {
		_follow = hero();
		_scene->_x = 668;
		_scene->_y = 0;
		_manOnWheel = false;
		_field149 = true;
		setSaving(true);
		hero()->_flags |= 4;
		hero()->setStatic(ST_MAN_RIGHT, false);
		hero()->setCenterF(967.0f, 379.0f);
		_closeUpsell = false;
	} else {
		g_ngi->_gameLoader->preloadScene(SC_18, 0); // CGame::SetScene
		static_cast<Sc18Controller *>(g_ngi->findScene(SC_18)->_controller.get())->setCloseUpsell();
	}
}

// CSc18Controller::PrepareSwitch1819 (17E018)
void Sc18Controller::prepareSwitch1819(uint entranceId) {
	bool saving;
	if (entranceId == TrubaRight) {
		_manOnWheel = true;
		saving = false;
	} else {
		_manOnWheel = false;
		_flag303 = entranceId == PIC_SC19_RTRUBA3;
		saving = true;
	}
	_field149 = saving;
	setSaving(saving);
}

// CSc18Controller::TickCells (17E068)
void Sc18Controller::tickCells() {
	for (uint i = 0; i < _cells.size(); i++) {
		WheelCell &cell = _cells[i];
		const double prev = cell.angle;
		cell.angle = cell.startAngle + (double)_angle;
		if (cell.angle > kTwoPi)
			cell.angle -= kTwoPi;
		const double angle = cell.angle;
		float x = (float)(int)(cos(angle) * 575.0) + _centerX;
		float y = ((float)(int)(sin(angle) * 575.0) + _centerY) + 87.0f;
		cell.x = x;
		cell.y = y;
		AniObject *ani = _cells[i].ani;
		if (ani->currMovement() && ani->currMovement()->_curFrame != -1) {
			float stepX;
			float stepY;
			ani->currMovement()->getStepToFrame(ani->currMovement()->_curFrame, stepX, stepY);
			x += stepX;
			y += stepY;
		}
		if (ani->currMovement()) {
			const int movementId = ani->_lastMovementId;
			if ((movementId & ~2) == MV_KSL_JUMPBOY) {
				x -= 5.0f;
			} else if (movementId == MV_KSL_CALMDOWN) {
				x += 50.0f;
			} else if (movementId == MV_KSL_INBOY) {
				x -= 50.0f;
			} else if (movementId == MV_KSL_INGIRL) {
				x -= 60.0f;
			}
		}
		ani->setCenterF(x, y);
		if (_wheelActive) {
			const int kind = cell.kind;
			if ((kind & 2) && cell.angle >= 2.7925268031909245 && prev < 2.7925268031909245) {
				cell.kind = 8;
				_cells[i].ani->setStatic(ST_KSL_BOY, false);
				_cells[i].ani->startMovement(MV_KSL_JUMPBOY, 0, -1);
				_boyCell = i;
			} else if ((kind & 4) && cell.angle >= 2.827433388230811 && prev < 2.827433388230811) {
				cell.kind = 16;
				_cells[i].ani->setStatic(ST_KSL_GIRL, false);
				_cells[i].ani->startMovement(MV_KSL_JUMPGIRL, 0, -1);
				_boyCell = i;
			} else {
				bool handled = false;
				if (_riderKind == 1) {
					if (_boyCell == (int)i && _girlRides > 0 && (kind & 1) && cell.angle >= 3.2637657012293926 && prev < 3.2637657012293926) {
						_targetCell = i;
						prepareGirlTo();
						handled = true;
					}
				} else if (_boyCell == (int)i && _boyRides > 0 && (kind & 1) && cell.angle >= 3.2288591161895064 && prev < 3.2288591161895064) {
					_targetCell = i;
					prepareBoyTo();
					handled = true;
				}
				if (!handled && cell.angle >= 3.4906585039886555 && prev < 3.4906585039886555) {
					if (_boyWaiting)
						_boyRides++;
					_boyWaiting = false;
				}
			}
		}
		if (_manReady) {
			if ((_cells[i].kind & 1) && _cells[i].angle >= 1.448623279155292 && prev < 1.448623279155292) {
				_manCell = i;
				prepareManTo();
			}
		}
		if (_manOnWheel) {
			if ((int)i == _manCell) {
				const double a = _cells[i].angle;
				if (a >= 2.9670597283903573 && prev < 2.9670597283903573) {
					g_ngi->_gameLoader->preloadScene(SC_19, TrubaRight); // CGame::SetScene
				} else if (a < 0.43633231299858194 || prev >= 0.43633231299858194) {
					if (a >= 4.188790204786387 && prev < 4.188790204786387)
						_scene->_x += 1200;
				} else {
					g_ngi->_gameLoader->preloadScene(SC_18, TrubaRight); // CGame::SetScene
				}
			}
			if (_manRides > 0) {
				if (_cells[i].kind & 0x20) {
					const double limit = (double)_manJumpAngle * 3.14159265358979 / 180.0;
					if (_cells[i].angle >= limit && prev < limit) {
						_cells[i].ani->setStatic(ST_KSL_MAN, false);
						_cells[i].ani->startMovement(MV_KSL_JUMPMAN, 0, -1);
						_cells[i].ani->_z = 35;
						_manJumpCell = i;
					}
				}
			}
		}
		if (_cells[i].ani->isOnScreen(_scene))
			_cells[i].ani->_flags |= 4;
		else
			_cells[i].ani->_flags &= ~4;
	}
}

// CSc18Controller::DoShowManJump (17E620)
void Sc18Controller::doShowManJump() {
	debugC(1, kDebugInfo, "INFO t %u SC18 hero jumps off", g_system->getMillis());
	const Vector2 center = _cells[_manJumpCell].ani->getCenterF();
	hero()->_flags |= 4;
	hero()->setCenterF(center.x + 62.0f, center.y + 5.0f);
	hero()->setStatic(ST_MAN18_JUMP, false);
	hero()->_z = 35;
	MessageQueue *queue = nullptr;
	switch (_manRides) {
	case 1:
		queue = copyQueue(_scene, QU_SC19_MANJUMP1);
		break;
	case 2:
		queue = copyQueue(_scene, QU_SC19_MANJUMP2);
		break;
	case 3:
		queue = copyQueue(_scene, QU_SC19_MANJUMP3);
		break;
	default:
		break;
	}
	if (queue) {
		_follow = hero();
		_manOnWheel = false;
		_field149 = true;
		setSaving(true);
		_scene->runQueueObject(queue, hero(), 2);
	}
	_cells[_manJumpCell].kind = 1;
	_cells[_manJumpCell].ani->setStatic(ST_KSL_NORM, false);
	_cells[_manJumpCell].ani->_z = 30;
	_smooth = false;
}

// CSc18Controller::DoShowManJumpto (17E770)
void Sc18Controller::doShowManJumpto() {
	debugC(1, kDebugInfo, "INFO t %u SC18 hero sits on the swing", g_system->getMillis());
	hero()->setStatic(ST_MAN_RIGHT, false);
	setSaving(false);
	hero()->_flags &= ~4;
	_cells[_manCell].kind = 32;
	_cells[_manCell].ani->setStatic(ST_KSL_JUMPMAN, false);
	_cells[_manCell].ani->startMovement(MV_KSL_INMAN, 0, -1);
	_cells[_manCell].ani->_z = 20;
	_manReady = false;
	_manOnWheel = true;
	_field149 = false;
	_follow = _cells[_manCell].ani;
	g_ngi->_taskManager->deactivateTask("RIDE_BIGWHEEL_SC18");
	_smooth = true;
}

// CSc18Controller::UpdateNumRides (17E850). "Дядя_катался" has no states in objstates.xml, so the
// count stays 0: both calls go by state title, as in the original
void Sc18Controller::updateNumRides() {
	debugC(1, kDebugInfo, "INFO t %u SC18 num rides", g_system->getMillis());
	StateManager &states = *g_ngi->_stateManager;
	int rides = atoi(states.getState(sO_DudeSwinged).c_str());
	rides++;
	if (rides > 1) {
		states.setState(sO_Girl, states.getStateValue(sO_Girl, sO_IsRiding));
		_girlRides++;
		_riderKind = 1;
		rides = 0;
	}
	states.setState(sO_DudeSwinged, Common::String::format("%d", rides));
}

// CSc18Controller::OnBoardClick (17E978)
void Sc18Controller::onBoardClick() {
	const Vector2 center = hero()->getCenterF();
	if (fabsf(967.0f - center.x) <= 2.0f && fabsf(379.0f - center.y) <= 2.0f && hero()->getStaticsId() == ST_MAN_RIGHT) {
		_manReady = true;
		return;
	}
	MessageQueue *queue = mctlStartMove(967, 379, true, ST_MAN_RIGHT, false);
	if (queue)
		queue->addCommandToEnd(messageCommand("MSG_SC18_MANREADY"));
}

// CSc18Controller::CreateCells (17EB48)
void Sc18Controller::createCells(AniObject *chair) {
	// D67: no cells of scene 18 to keep at a cold boot of scene 19
	if (_keepCells && _cells.size() < 8)
		_keepCells = false;
	Common::Array<WheelCell> cells;
	for (int i = 0; i < 8; i++) {
		WheelCell cell;
		double angle;
		int kind;
		if (!_keepCells) {
			cell.startAngle = (double)i * kTwoPi * 0.125;
			angle = cell.startAngle + (double)_angle;
			if (angle > kTwoPi)
				angle -= kTwoPi;
			cell.angle = angle;
			cell.homeX = _centerX + (float)(int)(cos(angle) * 575.0);
			cell.homeY = ((float)(int)(sin(angle) * 575.0) + _centerY) + 87.0f;
			cell.x = cell.homeX;
			cell.y = cell.homeY;
			kind = i == 0 ? (_girlWaiting ? 4 : 1) : 2;
		} else {
			const WheelCell &old = _cells[i];
			angle = old.angle;
			cell.angle = old.angle;
			cell.startAngle = old.startAngle;
			cell.homeX = _centerX + (float)(int)(cos(angle) * 575.0);
			cell.homeY = ((float)(int)(sin(angle) * 575.0) + _centerY) + 87.0f;
			kind = old.kind;
		}
		cell.kind = kind;
		if (i == 0) {
			cell.ani = chair;
		} else {
			cell.ani = new AniObject(chair);
			_scene->addAni(cell.ani, true);
		}
		cell.ani->setStatic(ST_KSL_NORM, false);
		if (!_keepCells || _cells[i].visible)
			cell.ani->_flags |= 4;
		else
			cell.ani->_flags &= ~4;
		cell.ani->setCenterF(cell.homeX, cell.homeY);
		cell.ani->_z = 30;
		int movementId;
		if (_keepCells) {
			movementId = _cells[i].movementId;
		} else if (kind & 2) {
			movementId = MV_KSL_SWINGBOY;
		} else if (kind & 4) {
			movementId = MV_KSL_SWINGGIRL;
		} else {
			movementId = MV_KSL_SWING;
		}
		cell.ani->startMovement(movementId, 0, -1);
		if (cell.ani->currMovement())
			cell.ani->currMovement()->_loopDelay = 83;
		int frame;
		if (_keepCells) {
			frame = _cells[i].frame;
		} else {
			frame = scaledRandom(17);
		}
		if (frame != -1)
			cell.ani->setCurFrame(frame, true);
		cells.push_back(cell);
	}
	_cells = cells;
}

// CSc18Controller::InitSwitch1819 (17EEA0)
void Sc18Controller::initSwitch1819() {
	if (_scene->_sceneId == SC_18) {
		_wheel = _scene->findPictureObjectById(PIC_SC18_BIGWHEEL, 0);
		_wheel->_flags |= 4;
		_boy = _scene->findAniObjectById(ANI_BOY18, 0);
		_girl = _scene->findAniObjectById(ANI_GIRL18, 0);
		_chair = _scene->findAniObjectById(ANI_KRESLO, 0);
		_chair->_sceneId = _scene->_sceneId; // CAniObject +20
		_domino = _scene->findAniObjectById(ANI_DOMINO_18, 0);
		_wheel->_flags |= 4;
		_centerX = 1032.0f;
		_centerY = -318.0f;
		_wheelActive = true;
	} else {
		Scene *wheelScene = g_ngi->findScene(SC_18);
		_wheel = _scene->findPictureObjectById(PIC_SC19_BIGWHEEL, 0);
		_wheel->_flags |= 4;
		_boy = wheelScene->findAniObjectById(ANI_BOY18, 0);
		_girl = wheelScene->findAniObjectById(ANI_GIRL18, 0);
		_chair = wheelScene->findAniObjectById(ANI_KRESLO, 0);
		_centerX = 1024.0f;
		_centerY = 242.0f;
		addAniKeepState(_scene, _chair);
		addAniKeepState(_scene, _boy);
		addAniKeepState(_scene, _girl);
		_wheelActive = true;
	}
	_angle = 0.0f;
	_cells.clear();
	const int sceneId = _scene->_sceneId;
	if (sceneId == SC_19 || sceneId == SC_18) {
		if (_keepCells) {
			// the original has made every controller at the start
			Sc18Controller *other = static_cast<Sc18Controller *>(&sceneController(*g_ngi->findScene(sceneId == SC_19 ? SC_18 : SC_19)));
			_cells = other->_cells;
			other->_cells.clear();
			_state = other->_state;
			initState();
			if (_savedBoyMovementId != -1) {
				_boy->startMovement(_savedBoyMovementId, 0, -1);
				_boy->setCurFrame(_savedBoyFrame, true);
			}
			if (_savedGirlMovementId != -1) {
				_girl->startMovement(_savedGirlMovementId, 0, -1);
				_girl->setCurFrame(_savedGirlFrame, true);
			}
		}
	}
	if (_wheelRuns) {
		_wheel->_rotation = _angle;
		_lastAngle = _angle;
	}
	createCells(_chair);
	if (_manOnWheel)
		doShowManJumpto();
	else
		_follow = hero();
	_manRides = 3;
	_manJumpAngle = 13;
	if (_scene->_sceneId == SC_19)
		g_ngi->playSound(_wheelRuns ? SND_19_015 : SND_19_016, 1);
	else
		g_ngi->playSound(_wheelRuns ? SND_18_006 : SND_18_010, 1);
}

// CSc18Controller::OnShow (17F1C0)
void Sc18Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic()) {
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
		if (_scene->_sceneId == SC_18) {
			AniObject *board = _scene->findAniObjectById(ANI_SC18_BOARD, 0);
			board->setStatic(ST_SC18_BOARD_STATE1, false);
			setPos(board, 920.0f, 410.0f, 50);
			if (_scene->_currentEntranceId != 0 && _scene->_currentEntranceId != TrubaUp) {
				if (_scene->_currentEntranceId != ENT_SC18_UPRIGHT) {
					g_ngi->_exitManager->setExitAngle(PIC_SC18_LADDER2, 0.0f);
					g_ngi->_exitManager->setExitAngle(PIC_SC18_LADDER3, 0.0f);
				}
			}
		}
		_wheelRuns = true;
		_wheel = nullptr;
		_angle = 0.0f;
		_centerX = 0.0f;
		_centerY = 0.0f;
		_manRides = 3;
		_boy = nullptr;
		_girl = nullptr;
		_domino = nullptr;
		_boyCell = 0;
		_targetCell = 0;
		_manCell = -1;
		_manJumpCell = -1;
		_boyX = 0.0f;
		_boyY = 0.0f;
		_girlX = 0.0f;
		_girlY = 0.0f;
		_wheelActive = false;
		_riderKind = -1;
		_boyRides = 0;
		_girlRides = 0;
		_boyWaiting = true;
		_manReady = false;
		_manOnWheel = false;
		_flag303 = false;
		_manJumpAngle = 13;
		_flag308 = false;
		_girlWaiting = true;
		_lastAngle = 0.0f;
		if (_scene->_currentEntranceId != 0) {
			if (_scene->_currentEntranceId == TrubaUp)
				setLadderVes("INT_103", "INT_108", "MSG_TOLADDER");
			else
				setLadderVes("INT_103", "INT_108", "MSG_FROMLADDER");
		}
	}
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;

	_boyX = 290.0f;
	_boyY = -363.0f;
	_girlX = 283.0f;
	_girlY = -350.0f;
	if (g_ngi->getState(sO_Bridge) != sO_Convoluted) {
		_wheelRuns = false;
		g_ngi->playSound(SND_18_010, 1);
	} else {
		_wheelRuns = true;
		g_ngi->playSound(SND_18_006, 1);
	}
	_girlWaiting = g_ngi->getState(sO_Girl) == sO_IsRiding;
	_keepCells = false;
	const uint entrance = _scene->_currentEntranceId;
	if (entrance == TrubaLeft) {
		g_ngi->_exitManager->setExitAngle(PIC_SC18_LADDER1, 0.0f);
	} else if (entrance == ENT_SC18_UPRIGHT || entrance == TrubaUp || entrance - ENT_SC19_LADDER2 <= 1 || entrance - TrubaRight <= 1) {
		_keepCells = true;
	}
	prepareSwitch1819(entrance);
	initSwitch1819();
	if (_closeUpsell)
		onCloseUpsell();
	const Vector2 center = hero()->getCenterF();
	if (fabsf(967.0f - center.x) < 2.0f && fabsf(379.0f - center.y) < 2.0f && hero()->getStaticsId() == ST_MAN_RIGHT)
		_manReady = true;
}

// CSc18Controller::OnHide (17F5AC)
void Sc18Controller::onHide() {
	FPController::onHide();
	if (!controllerRunsSceneLogic())
		return;

	for (uint i = 0; i < _cells.size(); i++) {
		WheelCell &cell = _cells[i];
		if (g_ngi->_gameVersion >= 201611 && !cell.ani) // crash guard: cells read from a save have no object yet
			continue;
		cell.movementId = cell.ani->_lastMovementId;
		cell.visible = (cell.ani->_flags & 4) != 0;
		cell.staticsId = cell.ani->getStaticsId();
		cell.frame = cell.ani->getCurFrame();
		if (i != 0) {
			if (_scene->_sceneId != SC_18)
				_scene->removeAni(cell.ani);
			// CAniObject::RemoveThis (EEB54): CScene::RemoveAni, then the destructor
			_scene->removeAni(cell.ani);
			delete cell.ani;
			cell.ani = nullptr;
		} else {
			cell.ani->_flags &= ~4;
			if (_scene->_sceneId != SC_18)
				_scene->removeAni(cell.ani);
		}
	}
	saveState();
	if (g_ngi->_gameVersion >= 201611 && (!_boy || !_girl || !_wheel || !_chair)) {
		// crash guard: CleanXml of a load cleared the pointers of the shown scene
		_scene->_behaviorController->enableAllQueuesForAni(hero()->getKey(), true);
		return;
	}
	_boy->_flags &= ~4;
	_girl->_flags &= ~4;
	_wheel->_flags &= ~4;
	_chair->_flags &= ~4;
	if (_scene->_sceneId != SC_18) {
		_scene->removeAni(_boy);
		_scene->removeAni(_girl);
		_scene->removeAni(_chair);
	}
	_boy = nullptr;
	_girl = nullptr;
	_wheel = nullptr;
	_chair = nullptr;
	_scene->_behaviorController->enableAllQueuesForAni(hero()->getKey(), true);
}

// CSc18Controller::GetCursorType (17F6C4)
int Sc18Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);

	if (g_ngi->_inputController->isObjectHit(PIC_SC18_LADDER1)) {
		const Vector2 center = hero()->getCenterF();
		if (center.y <= 250.0f)
			return 2;
		return 4;
	}
	if (g_ngi->_inputController->isObjectHit(PIC_SC18_LADDER2))
		return 4;
	if (g_ngi->_inputController->isObjectHit(PIC_SC18_LADDER3))
		return 4;
	return FPController::getCursorType(x, y);
}

// CSc18Controller::OnUpdate (17F738)
void Sc18Controller::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
	if (!controllerRunsSceneLogic())
		return;

	for (uint i = 0; i < _cells.size(); i++) {
		AniObject *ani = _cells[i].ani;
		if (ani->currMovement())
			continue;
		const int kind = _cells[i].kind;
		if (kind & 2) {
			ani->startMovement(MV_KSL_SWINGBOY, 0, -1);
			if (ani->isOnScreen(_scene))
				unlockCatalogItem("ANI_BOY");
		} else if (kind & 4) {
			ani->startMovement(MV_KSL_SWINGGIRL, 0, -1);
			if (ani->isOnScreen(_scene))
				unlockCatalogItem("ANI_GIRL");
		} else if (kind & 0x20) {
			ani->startMovement(MV_KSL_SWINGMAN, 0, -1);
		} else if (kind & 1) {
			ani->startMovement(MV_KSL_SWING, 0, -1);
		}
		if (ani->currMovement())
			ani->currMovement()->_loopDelay = 83;
	}
	if (_wheelRuns && _lastAngle != _angle) {
		if (_wheel->_rotation == 0.0f)
			g_ngi->playSound(_scene->_sceneId == SC_18 ? SND_18_006 : SND_19_015, 0);
		_lastAngle = _angle;
		tickCells();
	}
	if (_manReady && getManDist() >= 17.0f)
		_manReady = false;
	if (!_manReady && getManDist() < 17.0f)
		_manReady = true;
	_scene->_behaviorController->enableAllQueuesForAni(hero()->getKey(), !_manReady);
	if ((_cells[0].kind & 1) && _manReady && _cells[0].ani->isOnScreen(_scene))
		_scene->_motionController->deactivate();
	else
		_scene->_motionController->activate();
	if (_wheelRuns) {
		float angle = (float)((double)_lastAngle + (double)elapsed * 0.013962634224014083 / 83.0);
		if ((double)angle > kTwoPi)
			angle = (float)((double)angle - kTwoPi);
		_angle = angle;
		_wheel->_rotation = _angle;
	}
}

// CSc18Controller::OnMouseLKeyUp (17FA50)
bool Sc18Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseLKeyUp(id, x, y);

	if (_manOnWheel) {
		_touchOffsetX = -1;
		_touchStartCameraX = -1;
		_touchStartCameraY = -1;
		_touchOffsetY = -1;
		_touchCameraX = -1;
		_touchCameraY = -1;
		_touchX = -1;
		_touchY = -1;
		_touching = false;
		_dragged = false;
		return true;
	}
	bool handled = FPController::onMouseLKeyUp(id, x, y);
	if (!handled) {
		Interact *interact = findInteractionUnderCursor();
		if (interact && canInterruptManQueue() && _interactObject != interact->getObject()) {
			const Common::String &name = interact->_actionName;
			bool turnedDown = false;
			if (name == "INT_295" || name == "INT_102")
				turnedDown = g_ngi->_exitManager->getExitDestAngle(PIC_SC18_LADDER1) == 180.0f;
			if (turnedDown) {
				runInteractionWithMouse("INT_108", x, y);
				_interactObject = interact->getObject();
				handled = true;
			} else {
				bool turnedUp = false;
				if (name == "INT_104")
					turnedUp = g_ngi->_exitManager->getExitDestAngle(PIC_SC18_LADDER1) == 0.0f;
				if (turnedUp) {
					runInteractionWithMouse("INT_103", x, y);
					_interactObject = interact->getObject();
					handled = true;
				}
			}
		}
	}
	if (_scene->_sceneId == SC_19 && !_manOnWheel && g_ngi->_inputController->getInteractHitObjectId() == PIC_SC19_RTRUBA31)
		return true;
	return handled;
}

// CSc18Controller::OnMessage (17FC58)
void Sc18Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}

	if (message == "MSG_SC18_SHOWMANJUMPTO") {
		doShowManJumpto();
	} else if (message == "MSG_SC18_SHOWBOYJUMP") {
		doShowBoyJump();
	} else if (message == "MSG_SC18_SHOWGIRLJUMP") {
		doShowGirlJump();
	} else if (message == "MSG_SC18_SHOWMANJUMP") {
		doShowManJump();
	} else if (message == "MSG_SC18_SHOWBOYJUMPTO") {
		doShowBoyJumpto();
	} else if (message == "MSG_SC18_SHOWGIRLJUMPTO") {
		doShowGirlJumpto();
	} else if (message == "MSG_SC18_MANREADY") {
		_manReady = true;
	} else if (message == "MSG_SC3_HIDEDOMINO") {
		_domino->_flags &= ~4;
	} else if (message == "MSG_SC18_CLICKBOARD") {
		onBoardClick();
	} else if (message == "MSG_TOLADDER" || message == "MSG_FROMLADDER") {
		setLadderVes("INT_103", "INT_108", message);
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc18Controller::OnRender (17FE1C)
void Sc18Controller::onRender(Common::Point scroll) {
	FPController::onRender(scroll);
}

// CSc18Controller::UpdateScroll (17FE24)
void Sc18Controller::updateScroll() {
	if (!controllerRunsSceneLogic()) {
		FPController::updateScroll();
		return;
	}
	if (_follow)
		FPController::updateScroll();
}

// CSc18Controller::DefaultScroll (17FE32)
void Sc18Controller::defaultScroll() {
	if (!controllerRunsSceneLogic() || !_smooth) {
		FPController::defaultScroll();
		return;
	}

	if (_follow) {
		const Vector2 center = _follow->getCenterF();
		_heroCenterX = center.x;
		_heroCenterY = center.y;
	}
	const float margin = marginX();
	const int viewWidth = g_ngi->gameWidth();
	const int viewHeight = g_ngi->_backgroundSurface.h;
	if (_scrollX && isScrollXScene()) {
		if (_heroCenterX >= (_scene->_x - margin) + _marginX) {
			if (_heroCenterX > ((_scene->_x + viewWidth) + margin) - _marginX)
				_targetX = (_heroCenterX - ((_scene->_x + viewWidth) + margin)) + _offsetX;
		} else {
			_targetX = ((_heroCenterX - _scene->_x) + margin) - _offsetX;
		}
	}
	if (_scrollY && isScrollYScene()) {
		if (_heroCenterY >= _scene->_y + _marginY) {
			if (_heroCenterY > (_scene->_y + viewHeight) - _marginY)
				_targetY = (_heroCenterY - (_scene->_y + viewHeight)) + _offsetY;
		} else {
			_targetY = (_heroCenterY - _scene->_y) - _offsetY;
		}
	}
	limitScroll();
}

} // End of namespace NGI
