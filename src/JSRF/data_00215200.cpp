/* JSRF Decompilation: JSRF/data_00215200.cpp
Data only: tables used from several objects, between the data of two others.
*/
// Layout: stand-in (data in a file named by its address; which object defines it is not known)
#include "Player/PlayerStateTables.hpp"


// Address: 0x00215200
// Layout: stand-in (member functions of other signatures cast into the type of the table)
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
