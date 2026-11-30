/* JSRF Decompilation: JSRF/FileManagerPlayerGet.cpp
Object 0x00033180-0x000337FF (provisional): the getter and the free function of
eFILETYPE_PLAYER (one player), after its init (0x31490), check (0x31500), and
read (0x32C70) in PlayerFileLoaders.

Edges (provisional). The table slots name them: the getter 0x33180 and the free
function 0x332F0 are the entries of the type PLAYER (2) in the get and free tables
(0x1EC200, 0x1EC288), where the type CURRENT_PLAYER (1) has 0x32610 and 0x32790. Both
are the same code as the CURRENT_PLAYER pair with another selection of the player
(a loaded player that is not current, for the getter; the player with the given id,
for the free function). No function here calls another of this range, and neither
has an EH frame, so nothing but the type tables places the cut at 0x33180 (the end of
the jump table of readPlayer, 0x3317F, which PlayerFileLoaders took as the end of its
object). The two types are interleaved in code (init 1, check 1, init 2, check 2, the
helpers, read 1, get 1, free 1, read 2, get 2, free 2), which makes 0x33180-0x337FF
likely part of the same object as 0x31450, to be merged by the Coordinator if the
objects are regrouped (both files hold FileManager methods and share the views of
PlayerFileLoaders.hpp). The group after (0x33800) is the init of the empty types 27 and 28.
*/

#include "FileManagerPlayerGet.hpp"
#include "CTextureSlots.hpp"
#include "TrtSoundXbox.hpp"

// Address: 0x00033180
// Status: matching
// Getter of the player files for eFILETYPE_PLAYER: the same as 0x32610 for a player that
// is not current (PlayerFileLoaders.cpp has the comments).
void * FileManager::getPlayer(UINT id, UINT y, UINT z) {
	FileManagerPlayers * self = (FileManagerPlayers *)this;
	LoadedCharacter * ch = self->characters;
	while (ch != NULL) {
		if (ch->charId == id && ch->current == 0) {
			goto found;
		}
		ch = ch->next;
	}
	ch = self->characters;
	while (ch != NULL) {
		if ((ch->charId & 0xFF) == id && ch->current == 0) {
			break;
		}
		ch = ch->next;
	}
	if (ch == NULL) {
		return NULL;
	}
found:
	LoadedSharedAnims * anims = self->sharedAnims;
	while (anims != NULL) {
		if (anims->id == ch->animsId) {
			goto haveAnims;
		}
		anims = anims->next;
	}
	anims = NULL;
haveAnims:
	switch (y) {
	case 0:
		return ch->models[z];
	case 1:
		return ch->section5Model;
	case 2:
		return ch->section3Model;
	case 3:
		return ch->section7Models[z];
	case 4:
		if (ch->binEntries[z] != NULL) {
			return ch->binEntries[z];
		}
		if (anims != NULL) {
			return anims->entries[z];
		}
		break;
	case 6:
		if (ch->binBlock != NULL) {
			return ch->binBlock;
		}
		if (anims != NULL) {
			return anims->block;
		}
		break;
	case 7:
		if (ch->binTable != NULL) {
			return ch->binTable;
		}
		if (anims != NULL) {
			return anims->table;
		}
		break;
	case 8:
		if (ch->binMotions[z] != NULL) {
			return ch->binMotions[z];
		}
		if (anims != NULL) {
			return anims->motions[z];
		}
		break;
	case 9:
		return (void *)10;
	case 10:
		return (void *)ch->pvFileId;
	}
	return NULL;
}

// Address: 0x000332F0
// Status: matching
// Free function of eFILETYPE_PLAYER: drops the reads in progress as 0x32790 does, then
// the player that was asked for with this id (the initializer set `requested`): a
// player that is current stays loaded and loses the request, any other is released:
// the reference on the shared animations (freed with the last one), the .bin, the
// texture keys, the copies and models of the .dat, and the users of the sound
// effect files.
// The copy of the pending player is read as `k * 4 + (UINT)player + 0x50`: with the
// index in front the address is [index + base - 0x34] as in the original (the member
// form gives [base + index - 0x34]); the loop over the texture keys and the search
// for the player are written the way VC7 compiles to the original (a for loop, and
// the next pointer read before the test).
void FileManager::freePlayer(UINT id) {
	FileManagerPlayers * self = (FileManagerPlayers *)this;
	if (self->pendingSharedAnims != NULL) {
		void * buf = self->pendingSharedAnims->buf;
		if (buf != NULL) {
			VirtualFree(buf, 0, MEM_RELEASE);
		}
		operator delete(self->pendingSharedAnims);
		self->pendingSharedAnims = NULL;
	}
	if (self->pendingCharacter != NULL) {
		LoadedCharacter * pending = self->pendingCharacter;
		if (pending->hasAnims != 0) {
			LoadedSharedAnims * anims = self->sharedAnims;
			if (anims != NULL) {
				do {
					if (anims->id == pending->animsId) {
						anims->refCount--;
						if (anims->refCount <= 0) {
							VirtualFree(anims->buf, 0, MEM_RELEASE);
							*anims->ptrToNextOfPrev = anims->next;
							if (anims->next != NULL) {
								anims->next->ptrToNextOfPrev = anims->ptrToNextOfPrev;
							} else {
								self->ptrToNextOfLastSharedAnims = anims->ptrToNextOfPrev;
							}
							operator delete(anims);
						}
						break;
					}
					anims = anims->next;
				} while (anims != NULL);
			}
		}
		if (self->pendingCharacter->binBuf != NULL) {
			VirtualFree(self->pendingCharacter->binBuf, 0, MEM_RELEASE);
		}
		if (self->pendingCharacter->textureKey != 0) {
			g_textureSlots.ReleaseTexture(self->pendingCharacter->textureKey);
		}
		for (UINT i = 0; i < self->pendingCharacter->textureCount; i++) {
			if (self->pendingCharacter->textureKeys[i] != 0) {
				g_textureSlots.ReleaseTexture(self->pendingCharacter->textureKeys[i]);
			}
		}
		for (UINT k = 0; k < 13; k++) {
			void * copy = *(void **)(k * 4 + (UINT)self->pendingCharacter + 0x50);
			if (copy != NULL) {
				operator delete(copy);
			}
			if (self->pendingCharacter->models[k] != NULL) {
				delete self->pendingCharacter->models[k];
			}
		}
		if (self->pendingCharacter->section2Copy != NULL) {
			operator delete(self->pendingCharacter->section2Copy);
		}
		if (self->pendingCharacter->section3Model != NULL) {
			delete self->pendingCharacter->section3Model;
		}
		if (self->pendingCharacter->section4Copy != NULL) {
			operator delete(self->pendingCharacter->section4Copy);
		}
		if (self->pendingCharacter->section5Model != NULL) {
			delete self->pendingCharacter->section5Model;
		}
		for (UINT k = 0; k < 10; k++) {
			if (self->pendingCharacter->section6Copies[k] != NULL) {
				operator delete(self->pendingCharacter->section6Copies[k]);
			}
			if (self->pendingCharacter->section7Models[k] != NULL) {
				delete self->pendingCharacter->section7Models[k];
			}
		}
		if (self->pendingCharacter->hasCommonSounds != 0) {
			self->commonSoundUsers--;
			if (self->commonSoundUsers == 0) {
				ReleaseWavInfo(eSFXFILE_P_CMN);
			}
		}
		if (self->pendingCharacter->hasPlayerSounds != 0) {
			UINT charId = self->pendingCharacter->charId & 0xFF;
			UINT * users = &self->playerSoundUsers[charId];
			*users = *users - 1;
			if (self->playerSoundUsers[self->pendingCharacter->charId & 0xFF] == 0) {
				ReleaseWavInfo(self->pendingCharacter->pvFileId);
			}
		}
		operator delete(self->pendingCharacter);
		self->pendingCharacter = NULL;
	}
	if (self->currentPlayerTempFileBuf != NULL) {
		VirtualFree(self->currentPlayerTempFileBuf, 0, MEM_RELEASE);
		self->currentPlayerTempFileBuf = NULL;
	}
	LoadedCharacter * ptr = self->characters;
	if (ptr != NULL) {
		LoadedCharacter * next;
		do {
			next = ptr->next;
			if (ptr->charId == id && ptr->requested != 0) {
				break;
			}
			ptr = next;
		} while (ptr != NULL);
		if (ptr == NULL) {
			return;
		}
		if (ptr->current != 0) {
			ptr->requested = 0;
			return;
		}
		if (ptr->hasAnims != 0) {
			LoadedSharedAnims * anims = self->sharedAnims;
			if (anims != NULL) {
				do {
					if (anims->id == ptr->animsId) {
						anims->refCount--;
						if (anims->refCount <= 0) {
							VirtualFree(anims->buf, 0, MEM_RELEASE);
							*anims->ptrToNextOfPrev = anims->next;
							if (anims->next != NULL) {
								anims->next->ptrToNextOfPrev = anims->ptrToNextOfPrev;
							} else {
								self->ptrToNextOfLastSharedAnims = anims->ptrToNextOfPrev;
							}
							operator delete(anims);
						}
						break;
					}
					anims = anims->next;
				} while (anims != NULL);
			}
		}
		if (ptr->binBuf != NULL) {
			VirtualFree(ptr->binBuf, 0, MEM_RELEASE);
		}
		if (ptr->textureKey != 0) {
			g_textureSlots.ReleaseTexture(ptr->textureKey);
		}
		UINT n = 0;
		if (ptr->textureCount > 0) {
			do {
				if (ptr->textureKeys[n] != 0) {
					g_textureSlots.ReleaseTexture(ptr->textureKeys[n]);
				}
				n++;
			} while (n < ptr->textureCount);
		}
		for (UINT k = 0; k < 13; k++) {
			if (ptr->section0Copies[k] != NULL) {
				operator delete(ptr->section0Copies[k]);
			}
			if (ptr->models[k] != NULL) {
				delete ptr->models[k];
			}
		}
		if (ptr->section2Copy != NULL) {
			operator delete(ptr->section2Copy);
		}
		if (ptr->section3Model != NULL) {
			delete ptr->section3Model;
		}
		if (ptr->section4Copy != NULL) {
			operator delete(ptr->section4Copy);
		}
		if (ptr->section5Model != NULL) {
			delete ptr->section5Model;
		}
		for (UINT k = 0; k < 10; k++) {
			if (ptr->section6Copies[k] != NULL) {
				operator delete(ptr->section6Copies[k]);
			}
			if (ptr->section7Models[k] != NULL) {
				delete ptr->section7Models[k];
			}
		}
		if (ptr->hasCommonSounds != 0) {
			self->commonSoundUsers--;
			if (self->commonSoundUsers == 0) {
				ReleaseWavInfo(eSFXFILE_P_CMN);
			}
		}
		if (ptr->hasPlayerSounds != 0) {
			self->playerSoundUsers[ptr->charId & 0xFF]--;
			if (self->playerSoundUsers[ptr->charId & 0xFF] == 0) {
				ReleaseWavInfo(ptr->pvFileId);
			}
		}
		*ptr->ptrToNextOfPrev = ptr->next;
		if (ptr->next != NULL) {
			ptr->next->ptrToNextOfPrev = ptr->ptrToNextOfPrev;
		} else {
			self->ptrToNextOfLastCharacter = ptr->ptrToNextOfPrev;
		}
		operator delete(ptr);
	}
}
