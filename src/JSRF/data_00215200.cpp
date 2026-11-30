/* JSRF Decompilation: JSRF/data_00215200.cpp
Data only: tables used from several objects, between the data of two others.
*/
#include "Player/PlayerStateTables.hpp"


// Address: 0x00215200
PlayerContactMethod g_skateContactHandlers[12] = {
	0,
	(PlayerContactMethod)&CPlayer::DispatchDamage,
	(PlayerContactMethod)&CPlayer::SlowCopContact,
	(PlayerContactMethod)&CPlayer::SlowCopContact,
	(PlayerContactMethod)&CPlayer::MiscContact,
	(PlayerContactMethod)&CPlayer::FenceContact,
	(PlayerContactMethod)&CPlayer::ExplosionContact,
	(PlayerContactMethod)&CPlayer::damageFire,
	(PlayerContactMethod)&CPlayer::GunContact,
	(PlayerContactMethod)&CPlayer::ResetBoostToFlatSkate,
	(PlayerContactMethod)&CPlayer::GroundTimedContact_MAYBE,
	(PlayerContactMethod)&CPlayer::MiscContact
};
