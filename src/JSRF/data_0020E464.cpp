/* JSRF Decompilation: JSRF/data_0020E464.cpp
Data only: tables used from several objects, between the data of two others.
*/
// Layout: stand-in (data in a file named by its address; which object defines it is not known)
#include "Player/PlayerGrindView.hpp"


// Address: 0x0020E464
// Layout: stand-in (member functions of other signatures cast into the type of the table)
PlayerContactMethod g_grindContactMethods[12] = {
	0,
	(PlayerContactMethod)&CPlayer::DispatchContactResult,
	0,
	0,
	0,
	(PlayerContactMethod)&CPlayer::damageMisc2,
	(PlayerContactMethod)&CPlayer::damageExplosion,
	0,
	0,
	(PlayerContactMethod)&CPlayer::ResetBoost,
	(PlayerContactMethod)&CPlayer::GrindTimedContact_MAYBE,
	(PlayerContactMethod)&CPlayer::damageMisc1
};
