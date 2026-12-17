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
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/sc01controller.h"
#include "ngi/adv/fullpipe/mobile/sc02controller.h"
#include "ngi/adv/fullpipe/mobile/sc06controller.h"
#include "ngi/adv/fullpipe/mobile/sc08controller.h"
#include "ngi/adv/fullpipe/mobile/sc09controller.h"
#include "ngi/adv/fullpipe/mobile/sc11controller.h"
#include "ngi/adv/fullpipe/mobile/sc14controller.h"
#include "ngi/adv/fullpipe/mobile/sc27controller.h"
#include "ngi/adv/fullpipe/mobile/sc29controller.h"
#include "ngi/adv/fullpipe/mobile/sc17controller.h"
#include "ngi/adv/fullpipe/mobile/sc38controller.h"
#include "ngi/adv/fullpipe/mobile/sc05controller.h"
#include "ngi/adv/fullpipe/mobile/sc07controller.h"
#include "ngi/adv/fullpipe/mobile/sc10controller.h"
#include "ngi/adv/fullpipe/mobile/sc12controller.h"
#include "ngi/adv/fullpipe/mobile/sc13controller.h"
#include "ngi/adv/fullpipe/mobile/sc15controller.h"
#include "ngi/adv/fullpipe/mobile/sc16controller.h"
#include "ngi/adv/fullpipe/mobile/sc21controller.h"
#include "ngi/adv/fullpipe/mobile/sc36controller.h"
#include "ngi/adv/fullpipe/mobile/sc20controller.h"
#include "ngi/adv/fullpipe/mobile/sc24controller.h"
#include "ngi/adv/fullpipe/mobile/sc31controller.h"
#include "ngi/adv/fullpipe/mobile/sc30controller.h"
#include "ngi/adv/fullpipe/mobile/sc35controller.h"
#include "ngi/adv/fullpipe/mobile/sc37controller.h"
#include "ngi/adv/fullpipe/mobile/sc32controller.h"
#include "ngi/adv/fullpipe/mobile/sc26controller.h"
#include "ngi/adv/fullpipe/mobile/sc28controller.h"
#include "ngi/adv/fullpipe/mobile/sc33controller.h"
#include "ngi/adv/fullpipe/mobile/sc22controller.h"
#include "ngi/adv/fullpipe/mobile/sc34controller.h"
#include "ngi/adv/fullpipe/mobile/sc18controller.h"
#include "ngi/adv/fullpipe/mobile/sc19controller.h"
#include "ngi/adv/fullpipe/mobile/sc25controller.h"
#include "ngi/adv/fullpipe/mobile/sc23controller.h"
#include "ngi/adv/fullpipe/mobile/scenecontrollers.h"
#include "ngi/adv/fullpipe/mobile/scfinalcontroller.h"
#include "ngi/adv/fullpipe/mobile/scoptionscontroller.h"
#include "ngi/adv/fullpipe/mobile/sc03controller.h"
#include "ngi/adv/fullpipe/mobile/sc04controller.h"
#include "ngi/adv/fullpipe/mobile/achievementcontroller.h"
#include "ngi/adv/fullpipe/mobile/achievementscontroller.h"
#include "ngi/adv/fullpipe/mobile/chaptercontroller.h"
#include "ngi/adv/fullpipe/mobile/confirmationdlg.h"
#include "ngi/adv/fullpipe/mobile/creditscontroller.h"
#include "ngi/adv/fullpipe/mobile/debugcontroller.h"
#include "ngi/adv/fullpipe/mobile/help.h"
#include "ngi/adv/fullpipe/mobile/notebook.h"
#include "ngi/adv/fullpipe/mobile/fbfriendsdlg.h"
#include "ngi/adv/fullpipe/mobile/querydlg.h"
#include "ngi/adv/fullpipe/mobile/reviewdlg.h"
#include "ngi/adv/fullpipe/mobile/savegamedlg.h"
#include "ngi/adv/fullpipe/mobile/introcontroller.h"
#include "ngi/adv/fullpipe/mobile/inventorycontroller.h"
#include "ngi/adv/fullpipe/mobile/liftcontroller.h"
#include "ngi/adv/fullpipe/mobile/mainmenucontroller.h"
#include "ngi/adv/fullpipe/mobile/mapwindowcontroller.h"
#include "ngi/adv/fullpipe/mobile/tutorialcontroller.h"
#include "ngi/adv/fullpipe/mobile/tutorialmanager.h"
#include "ngi/adv/fullpipe/mobile/upsell.h"
#include "ngi/adv/fullpipe/mobile/waitscreen.h"
#include "ngi/inventory.h"

namespace NGI {

namespace Fullpipe {

// CSplashScreenController::CreateControllers: the class of the scene number, else CFPController
void createSceneController(int sceneId) {
	switch (sceneId) {
	case SC_1:
		new Sc01Controller(sceneId);
		break;
	case SC_2:
		new Sc02Controller(sceneId);
		break;
	case SC_3:
		new Sc03Controller(sceneId);
		break;
	case SC_4:
		new Sc04Controller(sceneId);
		break;
	case SC_5:
		new Sc05Controller(sceneId);
		break;
	case SC_6:
		new Sc06Controller(sceneId);
		break;
	case SC_7:
		new Sc07Controller(sceneId);
		break;
	case SC_8:
		new Sc08Controller(sceneId);
		break;
	case SC_9:
		new Sc09Controller(sceneId);
		break;
	case SC_10:
		new Sc10Controller(sceneId);
		break;
	case SC_11:
		new Sc11Controller(sceneId);
		break;
	case SC_12:
		new Sc12Controller(sceneId);
		break;
	case SC_13:
		new Sc13Controller(sceneId);
		break;
	case SC_14:
		new Sc14Controller(sceneId);
		break;
	case SC_15:
		new Sc15Controller(sceneId);
		break;
	case SC_16:
		new Sc16Controller(sceneId);
		break;
	case SC_17:
		new Sc17Controller(sceneId);
		break;
	case SC_18:
		new Sc18Controller(sceneId);
		break;
	case SC_19:
		new Sc19Controller(sceneId);
		break;
	case SC_20:
		new Sc20Controller(sceneId);
		break;
	case SC_21:
		new Sc21Controller(sceneId);
		break;
	case SC_22:
		new Sc22Controller(sceneId);
		break;
	case SC_23:
		new Sc23Controller(sceneId);
		break;
	case SC_23_MINI:
		new Sc23MiniController(sceneId);
		break;
	case SC_24:
		new Sc24Controller(sceneId);
		break;
	case SC_25:
		new Sc25Controller(sceneId);
		break;
	case SC_26:
		new Sc26Controller(sceneId);
		break;
	case SC_27:
		new Sc27Controller(sceneId);
		break;
	case SC_28:
		new Sc28Controller(sceneId);
		break;
	case SC_29:
		new Sc29Controller(sceneId);
		break;
	case SC_30:
		new Sc30Controller(sceneId);
		break;
	case SC_31:
		new Sc31Controller(sceneId);
		break;
	case SC_32:
		new Sc32Controller(sceneId);
		break;
	case SC_33:
		new Sc33Controller(sceneId);
		break;
	case SC_34:
		new Sc34Controller(sceneId);
		break;
	case SC_35:
		new Sc35Controller(sceneId);
		break;
	case SC_36:
		new Sc36Controller(sceneId);
		break;
	case SC_37:
		new Sc37Controller(sceneId);
		break;
	case SC_38:
		new Sc38Controller(sceneId);
		break;
	case SC_ACHIEVEMENTS:
		new AchievementsController(sceneId);
		break;
	case SC_ACHIEVEMENT:
		new AchievementController(sceneId);
		break;
	case SC_CHAPTER:
		new ChapterController(sceneId);
		break;
	case SC_NOTEBOOK:
		new Notebook(sceneId);
		break;
	case SC_LIFT:
		new LiftController(sceneId);
		break;
	case SC_TUTORIAL:
		new TutorialController(sceneId);
		break;
	case SC_INTRO1:
	case SC_INTRO2:
		new ScIntroController(sceneId);
		break;
	case SC_MAINMENU:
		new MainMenuController(sceneId);
		break;
	case SC_FINAL1:
	case SC_FINAL2:
	case SC_FINAL3:
	case SC_FINAL4:
		new ScFinalController(sceneId);
		break;
	case SC_SAVELOAD:
		new SaveGameDlgController(sceneId);
		break;
	case SC_YESNO:
		new QueryDlgController(sceneId);
		break;
	case SC_REVIEW:
		new ReviewDlgController(sceneId);
		break;
	case SC_UPSELL:
		new UpsellController(sceneId);
		break;
	case SC_FB_FRIENDS:
		new FBFriendsDlgController(sceneId);
		break;
	case SC_CONFIRMATION:
		new ConfirmationDlg(sceneId);
		break;
	case SC_OPTIONS:
		new ScOptionsController(sceneId);
		break;
	case SC_TITLES:
		new CreditsController(sceneId);
		break;
	case SC_MAP:
		new MapWindowController(sceneId);
		break;
	case SC_HELP:
		new HelpController(sceneId);
		break;
	case SC_DBGMENU:
		new DebugController(sceneId);
		break;
	case 0: // the inventory scene (CGame +116)
		new InventoryController(sceneId);
		break;
	case 1: // the wait screen (CGame +120)
		new WaitScreenController(sceneId);
		break;
	default:
		new FPController(sceneId);
		break;
	}
}

} // End of namespace Fullpipe

} // End of namespace NGI
