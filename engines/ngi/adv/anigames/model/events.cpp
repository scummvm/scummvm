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

#include "ngi/adv/anigames/model/events.h"

namespace NGI {

namespace AniGames {

static const EventInfo kEventInfos[] = {
	{ 1, EventInfo::kMessage, "sos_fir_call", "hlp_fir_call", 3 },
	{ 2, EventInfo::kMessage, "sos_fir_success", nullptr, 3 },
	{ 3, EventInfo::kMessage, "sos_fir_fail1", nullptr, 3 },
	{ 4, EventInfo::kMessage, "sos_fir_fail2", nullptr, 3 },
	{ 5, EventInfo::kMessage, "sos_epz_vac", "hlp_epz_call", 2 },
	{ 6, EventInfo::kMessage, "sos_epz_sho", "hlp_epz_call", 2 },
	{ 7, EventInfo::kMessage, "sos_epz_success", nullptr, 2 },
	{ 8, EventInfo::kMessage, "sos_win_call", "hlp_win_call", 2 },
	{ 9, EventInfo::kMessage, "sos_win_success", nullptr, 2 },
	{ 10, EventInfo::kMessage, "sos_win_fail", nullptr, 2 },
	{ 11, EventInfo::kMessage, "sos_def_call", "hlp_def_call", 3 },
	{ 12, EventInfo::kMessage, "sos_def_success", nullptr, 3 },
	{ 13, EventInfo::kMessage, "sos_def_fail1", nullptr, 3 },
	{ 14, EventInfo::kMessage, "sos_def_fail2", nullptr, 3 },
	{ 15, EventInfo::kMessage, "sos_gen_call", "hlp_gen", 1 },
	{ 16, EventInfo::kMessage, "sos_gen_fail", nullptr, 1 },
	{ 17, EventInfo::kMessage, "hire_poachr", "hlp_poachr", -1 },
	{ 18, EventInfo::kMessage, "hire_leoprd", "hlp_leoprd", -1 },
	{ 19, EventInfo::kMessage, "hire_fodder", "hlp_fodder", -1 },
	{ 20, EventInfo::kMessage, "hire_forest", "hlp_forest", -1 },
	{ 21, EventInfo::kMessage, "hire_membrs", "hlp_membrs", -1 },
	{ 22, EventInfo::kMessage, "hire_corpor", "hlp_corpor", -1 },
	{ 23, EventInfo::kMessage, "hire_ecotur", "hlp_ecotur", -1 },
	{ 24, EventInfo::kMessage, "hire_goverm", "hlp_goverm", -1 },
	{ 25, EventInfo::kMessage, "gam_photo_offer", "hlp_photo", 4 },
	{ 26, EventInfo::kMessage, "gam_photo_success", nullptr, 4 },
	{ 27, EventInfo::kMessage, "gam_photo_fail", nullptr, 4 },
	{ 28, EventInfo::kMessage, "gam_boat_offer", "hlp_boat", 0 },
	{ 29, EventInfo::kMessage, "gam_boat_success", nullptr, 0 },
	{ 30, EventInfo::kMessage, "gam_boat_fail", nullptr, 0 },
	{ 31, EventInfo::kMessage, "gam_talk1_offer", "hlp_talk1", 5 },
	{ 32, EventInfo::kMessage, "gam_talk1_success", nullptr, 5 },
	{ 33, EventInfo::kMessage, "gam_talk1_fail", nullptr, 5 },
	{ 34, EventInfo::kMessage, "gam_talk2_offer", "hlp_talk2", 5 },
	{ 35, EventInfo::kMessage, "gam_talk2_success", nullptr, 5 },
	{ 36, EventInfo::kMessage, "gam_talk2_fail", nullptr, 5 },
	{ 37, EventInfo::kMessage, "gam_talk3_offer", "hlp_talk3", 5 },
	{ 38, EventInfo::kMessage, "gam_talk3_success", nullptr, 5 },
	{ 39, EventInfo::kMessage, "gam_talk3_fail", nullptr, 5 },
	{ 47, EventInfo::kMessage, "msg_prk_closed", nullptr, 1 },
	{ 48, EventInfo::kMessage, "msg_vil_alive", nullptr, 0 },
	{ 49, EventInfo::kMessage, "msg_rei_closed", nullptr, 1 },
	{ 47, EventInfo::kMessage, "msg_prk_closed", nullptr, 1 },
	{ 58, EventInfo::kMessage, "msg_no_defn1", "hlp_no_defn", -1 },
	{ 59, EventInfo::kMessage, "msg_no_defn2", "hlp_no_defn", -1 },
	{ 60, EventInfo::kMessage, "msg_no_comn", "hlp_no_defn", -1 },
	{ 50, EventInfo::kMessage, "msg_stop_usaid", "hlp_gov_stop", 7 },
	{ 51, EventInfo::kMessage, "msg_stop_fed", "hlp_gov_stop", 7 },
	{ 52, EventInfo::kMessage, "msg_stop_reg", "hlp_gov_stop", 7 },
	{ 53, EventInfo::kMessage, "msg_stop_matra", "hlp_gov_stop", 7 },
	{ 54, EventInfo::kMessage, "msg_stop_sdc", "hlp_gov_stop", 7 },
	{ 55, EventInfo::kMessage, "msg_stop_gef", "hlp_gov_stop", 7 },
	{ 56, EventInfo::kMessage, "msg_stop_depa", "hlp_gov_stop", 7 },
	{ 57, EventInfo::kMessage, "msg_stop_any", "hlp_gov_stop", 7 },
	{ 61, EventInfo::kMessage, "msg_have_adv", nullptr, -1 },
	{ 62, EventInfo::kMessage, "started_poa", nullptr, -1 },
	{ 63, EventInfo::kMessage, "started_prk_grt", nullptr, -1 },
	{ 64, EventInfo::kMessage, "started_prk_rst", nullptr, -1 },
	{ 65, EventInfo::kMessage, "started_edu", nullptr, -1 },
	{ 66, EventInfo::kMessage, "started_fod_sol", nullptr, -1 },
	{ 67, EventInfo::kMessage, "started_fod_roe", nullptr, -1 },
	{ 68, EventInfo::kMessage, "started_fod_soy", nullptr, -1 },
	{ 69, EventInfo::kMessage, "started_fir_brk", nullptr, -1 },
	{ 70, EventInfo::kMessage, "started_fir_tea", nullptr, -1 },
	{ 71, EventInfo::kMessage, "started_gen", nullptr, -1 },
	{ 72, EventInfo::kMessage, "started_rsv", nullptr, -1 },
	{ 73, EventInfo::kMessage, "started_rei", nullptr, -1 },
	{ 40, EventInfo::kClient, nullptr, nullptr, 3 },
	{ 41, EventInfo::kClient, nullptr, nullptr, 4 },
	{ 42, EventInfo::kClient, nullptr, nullptr, 5 },
	{ 43, EventInfo::kClient, nullptr, nullptr, 6 },
	{ 44, EventInfo::kClient, nullptr, nullptr, 7 },
	{ 45, EventInfo::kClient, nullptr, nullptr, 1 },
	{ 46, EventInfo::kClient, nullptr, nullptr, 2 },
	{ 74, EventInfo::kScreen, nullptr, nullptr, 21 },
	{ 75, EventInfo::kScreen, nullptr, nullptr, 22 },
	{ 76, EventInfo::kScreen, nullptr, nullptr, 23 },
	{ 77, EventInfo::kScreen, nullptr, nullptr, 20 },
	{ 78, EventInfo::kScreen, nullptr, nullptr, 24 },
	{ 0, 0, nullptr, nullptr, 0 }
};

// Event_findInfo (43E360)
const EventInfo *EventQueue::findInfo(int id) {
	for (const EventInfo *info = kEventInfos; info->_id != 0; info++) {
		if (info->_id == id)
			return info;
	}

	return nullptr;
}

EventQueue::~EventQueue() {
	clear();
}

// EventQueue_push (43DF90)
Event *EventQueue::push(int id) {
	Event *event = new Event();
	const EventInfo *info = findInfo(id);

	event->_id = id;

	if (info)
		event->_param = info->_param;

	_events.push_back(event);

	return event;
}

// EventQueue_process (43E0B0)
void EventQueue::process(Host &host) {
	if (_events.empty())
		return;

	Event *event = _events[0];
	const EventInfo *info = findInfo(event->_id);

	if (!info) {
		// a crash guard: the original reads the line behind the table
		_events.remove_at(0);
		delete event;

		return;
	}

	switch (info->_kind) {
	case EventInfo::kScreen:
		host.showScreen(*event, *info);
		break;

	case EventInfo::kMessage:
		if (event->_answer)
			*event->_answer = 0;

		if (host.adviserActive(event->_param))
			host.showMessage(*event, *info);

		break;

	default:
		host.startClient(info->_param);
		break;
	}

	_events.remove_at(0);
	delete event;
}

// EventQueue_clear (43E1C0)
void EventQueue::clear() {
	for (uint i = 0; i < _events.size(); i++)
		delete _events[i];

	_events.clear();
}

} // End of namespace AniGames

} // End of namespace NGI
