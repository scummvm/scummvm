/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

#include "gk3/Engine/Sheep/API/SheepAPI_GK3.h"

#include "gk3/Engine/GEngine.h"
#include "gk3/GK3/UI/GK3UI.h"
#include "gk3/GK3/UI/Sidney/Sidney.h"

namespace GK3 {

shpvoid ForceQuitGame() {
	GEngine::Instance()->Quit();
	return 0;
}
RegFunc0(ForceQuitGame, void, IMMEDIATE, DEV_FUNC);

shpvoid QuitApp() {
	gGK3UI->ShowQuitPopup();
	return 0;
}
RegFunc0(QuitApp, void, IMMEDIATE, DEV_FUNC);

shpvoid ShowDrivingInterface() {
	gGK3UI->ShowDrivingScreen();
	return 0;
}
RegFunc0(ShowDrivingInterface, void, IMMEDIATE, REL_FUNC);

shpvoid ShowBinocs() {
	gGK3UI->ShowBinocsOverlay();
	return 0;
}
RegFunc0(ShowBinocs, void, IMMEDIATE, REL_FUNC);

shpvoid ShowFingerprintInterface(const Common::String &nounName) {
	gGK3UI->ShowFingerprintInterface(nounName);
	return 0;
}
RegFunc1(ShowFingerprintInterface, void, string, IMMEDIATE, REL_FUNC);

shpvoid ShowSidney() {
	gGK3UI->ShowSidney();
	return 0;
}
RegFunc0(ShowSidney, void, IMMEDIATE, REL_FUNC);

int DoesSidneyFileExist(const Common::String &fileName) {
	bool exists = gGK3UI->GetSidney()->HasFile(fileName);
	return exists ? 1 : 0;
}
RegFunc1(DoesSidneyFileExist, int, string, IMMEDIATE, REL_FUNC);

shpvoid FollowOnDrivingMap(int followState) {
	gGK3UI->ShowDrivingScreen(followState);
	return 0;
}
RegFunc1(FollowOnDrivingMap, void, int, WAITABLE, REL_FUNC);

/*
shpvoid SetPamphletPage(int page)
{
	return 0;
}
RegFunc1(SetPamphletPage, void, int, WAITABLE, REL_FUNC);
*/

shpvoid TurnLSRPageLeft() {
	gInventoryManager->InventoryInspectTurnLSRPageLeft();
	return 0;
}
RegFunc0(TurnLSRPageLeft, void, IMMEDIATE, REL_FUNC);

shpvoid TurnLSRPageRight() {
	gInventoryManager->InventoryInspectTurnLSRPageRight();
	return 0;
}
RegFunc0(TurnLSRPageRight, void, IMMEDIATE, REL_FUNC);

shpvoid ShowDeathLayer() {
	gGK3UI->ShowDeathScreen();
	return 0;
}
RegFunc0(ShowDeathLayer, void, IMMEDIATE, REL_FUNC);

shpvoid FinishedScreen() {
	gGK3UI->ShowFinishedScreen();
	return 0;
}
RegFunc0(FinishedScreen, void, IMMEDIATE, REL_FUNC);

void LinkSheepAPI_GK3() {
	ForceQuitGame_Register();
	QuitApp_Register();
	ShowDrivingInterface_Register();
	ShowBinocs_Register();
	ShowFingerprintInterface_Register();
	ShowSidney_Register();
	DoesSidneyFileExist_Register();
	FollowOnDrivingMap_Register();
	TurnLSRPageLeft_Register();
	TurnLSRPageRight_Register();
	ShowDeathLayer_Register();
	FinishedScreen_Register();
}

} // namespace GK3
