/* JSRF Decompilation: JSRF/data_002152C4.cpp
Data only: tables used from several objects, between the data of two others.
*/
#include "Player/PlayerStateTables.hpp"


// Address: 0x002152C4
PlayerContactMethod g_wallrideContactHandlers[12] = {
	0,
	(PlayerContactMethod)&CPlayer::DispatchContact,
	0,
	0,
	0,
	(PlayerContactMethod)&CPlayer::damageMisc2,
	(PlayerContactMethod)&CPlayer::damageExplosion,
	0,
	0,
	(PlayerContactMethod)&CPlayer::ResetBoostToFlatSkate,
	(PlayerContactMethod)&CPlayer::AirTimedContact_MAYBE,
	(PlayerContactMethod)&CPlayer::damageMisc1
};
