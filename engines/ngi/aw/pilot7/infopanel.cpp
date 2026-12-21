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
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"

namespace NGI {

namespace Pilot7 {

// overlay_drawHudAndScene (406000)
int overlay_drawHudAndScene() {
	if (g_infoPanel)
		InfoPanel_draw(g_infoPanel);

	if (g_sceneOverlayCallback)
		g_sceneOverlayCallback();

	return 1;
}

static InfoPanel g_infoPanelObject;
InfoPanel *g_infoPanel = nullptr;

// the static of the digit ani for the score digits: 3347 + ..., active or inactive
static const int kDigitActive[10] = { 3347, 3348, 3350, 3352, 3353, 3355, 3356, 3358, 3359, 3364 };
static const int kDigitInactive[10] = { 3331, 3328, 3329, 3333, 3335, 3337, 3339, 3341, 3343, 3345 };

// InfoPanel_ctor (407BF0)
InfoPanel *InfoPanel_ctor() {
	InfoPanel *p = &g_infoPanelObject;

	memset(p, 0, sizeof(InfoPanel));

	p->iconPos[0][0] = 112;
	p->iconPos[0][1] = 27;
	p->digitPos[0][0] = 129;
	p->digitPos[0][1] = 44;
	p->iconPos[1][0] = 569;
	p->iconPos[1][1] = 27;
	p->digitPos[1][0] = 586;
	p->digitPos[1][1] = 44;
	p->digitSpacing = 42;

	g_infoPanel = p;

	return p;
}

// InfoPanel_draw (407D90)
int InfoPanel_draw(InfoPanel *p) {
	if (!p->helpPicture)
		return 0;

	if (!p->enabled)
		return p->enabled;

	const Common::Rect savedRect = g_ngi->_sceneRect;

	g_ngi->_sceneRect.left = 0;
	g_ngi->_sceneRect.right = 800;
	g_ngi->_sceneRect.top = 0;
	g_ngi->_sceneRect.bottom = 600;

	const int y = 601 - p->panelHeight;

	p->panelBg->render(0, y, 0, 0);
	(p->active[0] ? p->scoreIconActive : p->scoreIcon)->render(p->iconPos[0][0], y + p->iconPos[0][1], 0, 0);
	(p->active[1] ? p->scoreIconActive : p->scoreIcon)->render(p->iconPos[1][0], y + p->iconPos[1][1], 0, 0);

	if (!p->hideScore) {
		for (int i = 0; i < 3; i++) {
			p->digits[i]->render();
			p->digits[i + 3]->render();
		}
	}

	if (p->ammoIcon) {
		if (p->ammoIcon2) {
			if (p->active[0]) {
				p->ammoBgr->render(19, 9, 0, 0);
				p->ammoIcon->render(23, 12, 0, 0);
			}

			if (p->active[1]) {
				p->ammoBgr->render(656, 9, 0, 0);
				p->ammoIcon2->render(735, 13, 0, 0);
			}

			if (p->timer) {
				if (p->active[0]) {
					p->timerBg->render(80, 27, 0, 0);
					InfoPanel_drawTimer(p, 87, 32, p->timerText[0]);
				}

				if (p->active[1]) {
					p->timerBg->render(663, 27, 0, 0);
					InfoPanel_drawTimer(p, 670, 32, p->timerText[1]);
				}
			}

			if (p->progress) {
				if (p->active[0])
					p->progressTable[0][p->progressIdx[0] + 2]->render(75, 54, 0, 0);

				if (p->active[1])
					p->progressTable[1][p->progressIdx[1] + 2]->render(661, 54, 0, 0);
			}
		} else if (p->active[0]) {
			p->ammoBgr->render(19, 9, 0, 0);
			p->ammoIcon->render(p->ammoIconOfs[0] + 19, p->ammoIconOfs[1] + 9, 0, 0);
			p->ammoCounterBg->render(80, 26, 0, 0);
			InfoPanel_drawAmmoCount(p);
		}

		if (profile_getPlayerFlag(g_profile, 0)) {
			const int state = p->helpState;

			switch (state) {
			case 3:
			case 4:
				p->helpAlpha--;

				if (p->helpAlpha <= 0) {
					p->helpAlpha = static_cast<byte>(-(state != 3));
					p->helpState = (state != 3) + 1;
				}
				break;
			case 1:
				p->helpAlpha += 60;

				if (p->helpAlpha >= 255) {
					p->helpCount--;

					if (p->helpCount <= 0) {
						p->helpAlpha = 255;
						p->helpState = 5;
					} else {
						p->helpAlpha = 6;
						p->helpState = 4;
					}
				}
				break;
			case 2:
				p->helpAlpha -= 60;

				if (p->helpAlpha <= 0) {
					p->helpAlpha = 6;
					p->helpState = 3;
				}
				break;
			default:
				break;
			}

			if (p->helpState == 5 || p->helpState == 4) {
				p->helpIcon->setAlpha(255);
				p->helpIcon->render(p->helpIconX + 30, p->helpIconY + 470, 0, 0);
			} else if (p->helpState != 3) {
				p->helpIcon->setAlpha((byte)p->helpAlpha);
				p->helpIcon->render(p->helpIconX + 30, p->helpIconY + 470, 0, 0);
			}
		}
	}

	if (p->helpPicture->_flags & 4)
		p->helpPicture->render();

	g_ngi->_sceneRect = savedRect;

	return 1;
}

// InfoPanel_init (408150)
void InfoPanel_init(InfoPanel *p, int unused) {
	p->scene = g_ngi->findScene(379);

	p->panelBg = p->scene->findPictureObjectById(383, 0)->_picture;
	p->panelHeight = p->panelBg->getDimensions().y;
	p->scoreIcon = p->scene->findPictureObjectById(3325, 0)->_picture;
	p->scoreIconActive = p->scene->findPictureObjectById(3324, 0)->_picture;

	p->helpPicture = p->scene->findPictureObjectById(3322, 0);
	p->helpPicture->setPos(326, 607 - p->panelHeight);
	p->helpPicture->setFlags(0);

	const int y = g_ngi->_sceneRect.bottom - p->panelHeight + 1;

	for (int i = 0; i < 3; i++) {
		p->digits[i] = p->scene->findAniObjectById(3326, i);
		p->digits[i]->setCurStatics(p->digits[i]->getStatic(3347));
		p->digits[i]->setCurMovement(nullptr);
		p->digits[i]->setPos(p->digitPos[0][0] + i * p->digitSpacing, y + p->digitPos[0][1]);

		p->digits[i + 3] = p->scene->findAniObjectById(3326, i + 3);
		p->digits[i + 3]->setCurStatics(p->digits[i + 3]->getStatic(3347));
		p->digits[i + 3]->setCurMovement(nullptr);
		p->digits[i + 3]->setPos(p->digitPos[1][0] + i * p->digitSpacing, y + p->digitPos[1][1]);
	}

	p->ammoCounterBg = p->scene->findPictureObjectById(3377, 0)->_picture;
	p->timerBg = p->scene->findPictureObjectById(3378, 0)->_picture;

	Movement *mov = p->scene->findAniObjectById(3370, -1)->getMovement(3371);

	p->digitTable[0] = mov->_nextStatic;
	p->digitTable[1] = mov->_prevStatic;

	for (int i = 0; i < 8; i++)
		p->digitTable[2 + i] = mov->getPhase(i);

	mov = p->scene->findAniObjectById(3370, -1)->getMovement(3374);

	p->timerTable[0] = mov->_nextStatic;
	p->timerTable[1] = mov->_prevStatic;

	for (int i = 0; i < 8; i++)
		p->timerTable[2 + i] = mov->getPhase(i);

	InfoPanel_refresh(p);
}

// InfoPanel_refresh (408390)
void InfoPanel_refresh(InfoPanel *p) {
	if (!p)
		return;

	p->active[0] = profile_getPlayerFlag(g_profile, 0);
	p->active[1] = profile_getPlayerFlag(g_profile, 1);

	InfoPanel_setScoreDigits(p, profile_getScore(g_profile, 0), 1, p->active[0]);
	InfoPanel_setScoreDigits(p, profile_getScore(g_profile, 1), 0, p->active[1]);

	snprintf(p->ammoText, sizeof(p->ammoText), "%i", profile_getAmmo(g_profile, 0));
}

// InfoPanel_setScoreDigits (408410)
void InfoPanel_setScoreDigits(InfoPanel *p, int value, int left, int active) {
	Scene *saved = g_ngi->_currentScene;
	g_ngi->_currentScene = p->scene;

	const Common::String text = Common::String::format("%03i", value);
	int staticId = 0;

	for (int i = 0; i < 3; i++) {
		const char ch = text[i];

		if (ch >= '0' && ch <= '9')
			staticId = active ? kDigitActive[ch - '0'] : kDigitInactive[ch - '0'];

		AniObject *ani = left ? p->digits[i] : p->digits[i + 3];

		if (ani)
			ani->setStatic(staticId);
	}

	g_ngi->_currentScene = saved;
}

// InfoPanel_loadSettings (408580)
int InfoPanel_loadSettings(InfoPanel *p, GameVar *node) {
	GameVar *var = node->getSubVarByName("INFOPANEL");

	if (var) {
		p->twoPlayers = GameVar_getAttrAsInt(var, "bTwoPlayers");
		p->timer = GameVar_getAttrAsInt(var, "bTimer");
		p->hideScore = GameVar_getAttrAsInt(var, "bHideScore");

		if (GameVar_getAttrAsInt(var, "nIdAmmoIcon")) {
			PictureObject *pic = p->scene->findPictureObjectById((int16)GameVar_getAttrAsInt(var, "nIdAmmoIcon"), 0);

			if (pic)
				p->ammoIcon = pic->_picture;
			else
				p->ammoIcon = p->scene->findPictureObjectById(3368, 0)->_picture;

			p->ammoIcon2 = nullptr;
			p->ammoIconOfs[0] = GameVar_getAttrAsInt(var, "nAmmoIconX");
			p->ammoIconOfs[1] = GameVar_getAttrAsInt(var, "nAmmoIconY");
		} else {
			p->ammoIcon = p->scene->findPictureObjectById(3368, 0)->_picture;
			p->ammoIcon2 = p->scene->findPictureObjectById(3369, 0)->_picture;
			p->ammoIconOfs[0] = 0;
			p->ammoIconOfs[1] = 0;
		}

		if (GameVar_getAttrAsInt(var, "nIdAmmoBgr"))
			p->ammoBgr = p->scene->findPictureObjectById((int16)GameVar_getAttrAsInt(var, "nIdAmmoBgr"), 0)->_picture;
		else
			p->ammoBgr = nullptr;

		if (GameVar_getAttrAsInt(var, "nIdProgressBar1")) {
			p->progress = 1;

			Movement *mov = p->scene->findAniObjectById(3392, -1)->getMovement((int16)GameVar_getAttrAsInt(var, "nIdProgressBar1"));
			Movement *src = mov->_currMovement ? mov->_currMovement : mov;

			p->progressCount = src->_phases.size() + 1;

			const int n = p->progressCount;

			if (n + 1 < 24) {
				p->progressTable[0][n + 1] = mov->_prevStatic;

				for (int i = 0; i < n - 1; i++)
					p->progressTable[0][n - i] = mov->getPhase(i);
			}

			mov = p->scene->findAniObjectById(3396, -1)->getMovement((int16)GameVar_getAttrAsInt(var, "nIdProgressBar2"));

			if (n + 1 < 24) {
				p->progressTable[1][n + 1] = mov->_prevStatic;

				for (int i = 0; i < n - 1; i++)
					p->progressTable[1][n - i] = mov->getPhase(i);
			}

			p->progressIdx[0] = 0;
			p->progressIdx[1] = 0;
		} else {
			p->progress = 0;
		}

		if (GameVar_getAttrAsInt(var, "nIdHelpIcon")) {
			p->helpIcon = p->scene->findPictureObjectById((int16)GameVar_getAttrAsInt(var, "nIdHelpIcon"), 0)->_picture;
			p->helpIconX = GameVar_getAttrAsInt(var, "nHelpIconX");
			p->helpIconY = GameVar_getAttrAsInt(var, "nHelpIconY");
			p->helpCount = 3;
			p->helpAlpha = 6;
			p->helpState = 3;
		}

		p->enabled = 1;
	} else {
		p->ammoIcon2 = nullptr;
		p->ammoIcon = nullptr;
		p->ammoBgr = nullptr;
		p->enabled = 0;
	}

	snprintf(p->timerText[0], sizeof(p->timerText[0]), "%04i", 0);
	snprintf(p->timerText[1], sizeof(p->timerText[1]), "%04i", 0);

	return 1;
}

// InfoPanel_drawAmmoCount (408870)
void InfoPanel_drawAmmoCount(InfoPanel *p) {
	int x = 100;

	for (int i = 0; i < 20 && p->ammoText[i]; i++) {
		const int digit = p->ammoText[i] - '0';

		if (digit >= 0 && digit < 10)
			p->digitTable[digit]->render(x, 21, 0, 0);

		x += 17;
	}
}

// InfoPanel_drawTimer (4088C0)
void InfoPanel_drawTimer(InfoPanel *p, int x, int y, const char *text) {
	for (int i = 0; i < 4; i++) {
		const int digit = text[i] - '0';

		if (digit >= 0 && digit < 10)
			p->timerTable[digit]->render(x, y, 0, 0);

		x += 13;

		if (i == 1)
			x += 7;
	}
}

// InfoPanel_setTimerText (408910)
void InfoPanel_setTimerText(InfoPanel *p, int player, int value) {
	snprintf(p->timerText[player ? 1 : 0], sizeof(p->timerText[0]), "%04i", value);
}

// InfoPanel_setProgress (408960)
void InfoPanel_setProgress(InfoPanel *p, int player, int percent) {
	const int idx = percent * (p->progressCount - 1) / 100;

	if (player)
		p->progressIdx[1] = idx;
	else
		p->progressIdx[0] = idx;
}

// InfoPanel_update (4089B0)
int InfoPanel_update(InfoPanel *p) {
	if (!p->helpPicture)
		return 0;

	if (p->helpPicture->hit(g_ngi->_mouseScreenPos.x, g_ngi->_mouseScreenPos.y)) {
		p->helpPicture->setFlags(4);
		g_ngi->_cursorId = 381;
	} else {
		p->helpPicture->setFlags(0);
	}

	return 1;
}

// InfoPanel_handleMessage (408A10)
int InfoPanel_handleMessage(InfoPanel *p, Command *cmd) {
	if (!p->helpPicture)
		return 0;

	if (cmd->_cmd != kCmdMessage || cmd->_messageNum != kMsgLButtonDown ||
			!p->helpPicture->hit(g_ngi->_mouseScreenPos.x, g_ngi->_mouseScreenPos.y))
		return 0;

	openOptionsMenu();
	cmd->_cmd = 0;

	return 1;
}

} // End of namespace Pilot7

} // End of namespace NGI
