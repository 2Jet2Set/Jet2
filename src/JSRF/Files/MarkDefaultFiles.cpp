/* JSRF Decompilation: JSRF/Files/MarkDefaultFiles.cpp
The default mark files of FileManager (init, check, get, free and read) with the table of their paths: the
image has the paths right behind the garage paths of FontGarageFiles and ahead of FileManager's data, where
an object's own data comes out.
*/
#include "FileManager.hpp"
#include "../Core/CTextureSlots.hpp"

// Address: 0x001EDE40
char * g_markDefaultFileNames[4] = {
	"Z:\\Media\\Mark\\DEFAULT\\JSRF_TEXS0.JTX",
	"Z:\\Media\\Mark\\DEFAULT\\JSRF_TEXS1.JTX",
	"Z:\\Media\\Mark\\DEFAULT\\JSRF_TEXM0.JTX",
	"Z:\\Media\\Mark\\DEFAULT\\JSRF_TEXM1.JTX"
};

// Address: 0x0002CFC0
// Status: matching
// Quality: stand-in (the global's id is a number cast to the enum)
BOOL FileManager::initMarkDefault(UINT id) {
	this->markDefaultState = 0;
	this->markDefaultDone = FALSE;
	this->markDefaultIndex = id;
	if (g_lpActMan->GetGlobal((eGLOBAL)0x1C5) != 0) {
		this->markDefaultDone = TRUE;
		this->markDefaultState = 4;
	}
	return TRUE;
}

// Address: 0x0002D010
// Status: matching
BOOL FileManager::checkMarkDefault(UINT id) {
	return this->markDefaultDone;
}

// Address: 0x0002D020
// Status: matching
void * FileManager::getMarkDefault(UINT id, UINT y, UINT z) {
	if (this->markDefaultDone != FALSE) return &this->markDefaultFile;
	return NULL;
}

// Address: 0x0002D040
// Status: matching
// Quality: stand-in (the global's id is a number cast to the enum)
void FileManager::freeMarkDefault(UINT id) {
	this->markDefaultDone = FALSE;
	g_textureSlots.ReleaseTexture(0x102);
	g_textureSlots.ReleaseTexture(0x103);
	g_lpActMan->SetGlobal((eGLOBAL)0x1C5, 0);
}

// Address: 0x0002D080
// Status: matching
// Quality: stand-in (a failure label between two cases reached by goto, with the second test turned round for the order of the blocks)
// The case 2 failure is written `if (ok) {...} else goto failed;`: with
// `if (!ok) goto failed;` VC7 lays the shared failure block out inline after the
// case 2 test instead of after case 3.
// Reads the two default texture files (the JTX of the Z: Mark\DEFAULT folder), one
// step at a time like readMark.
BOOL FileManager::readMarkDefault() {
	char path[256];
	switch (this->markDefaultState) {
	case 0: {
		if (this->markDefaultIndex == 0) {
			wsprintf(path, g_markDefaultFileNames[0]);
		} else {
			wsprintf(path, g_markDefaultFileNames[2]);
		}
		if (!this->BeginReadFromPath(path, &this->markDefaultFile)) {
			goto failed;
		}
		this->markDefaultState = 1;
	}
	case 1:
		if (this->CacheHeldFile()) {
			g_textureSlots.LoadFixedKeyTexture(0, (int)this->markDefaultFile);
			VirtualFree(this->markDefaultFile, 0, MEM_RELEASE);
			this->markDefaultFile = NULL;
			this->markDefaultState = 2;
		}
		break;
	case 2: {
		if (this->markDefaultIndex == 0) {
			wsprintf(path, g_markDefaultFileNames[1]);
		} else {
			wsprintf(path, g_markDefaultFileNames[3]);
		}
		if (this->BeginReadFromPath(path, &this->markDefaultFile)) {
			this->markDefaultState = 3;
		} else {
			goto failed;
		}
	}
	case 3:
		if (this->CacheHeldFile()) {
			g_textureSlots.LoadFixedKeyTexture(1, (int)this->markDefaultFile);
			VirtualFree(this->markDefaultFile, 0, MEM_RELEASE);
			this->markDefaultFile = NULL;
			this->markDefaultState = 4;
			return FALSE;
		}
		break;
	failed:
		this->AbandonRead();
		this->markDefaultDone = TRUE;
		return TRUE;
	case 4:
		g_lpActMan->SetGlobal((eGLOBAL)0x1C5, 1);
		this->markDefaultDone = TRUE;
		return TRUE;
	}
	return FALSE;
}
