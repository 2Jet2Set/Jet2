/* JSRF Decompilation: JSRF/CSpray.cpp
Object 0x000EB750-0x000EBD52: the sound callback of the component
CSprayer (0x000EB750, with its jump table at 0x000EB7D0) and the methods
of the helper CSpray that the component derives from (0x000EB830 to
0x000EBCF0): the colliders of the spray, its four tags and the poses of the
model.

Evidence for the edges. The previous object (FlyingPiece) ends with
Exec1Default, 0x000EB740-0x000EB74C. 0x000EB750 is the callback that the
factory of the component (0x000EAC20) stores in the mission object, like
0x000E3090 for CFlockBird_MAYBE, which comes first in its object; its jump
table ends at 0x000EB82F, the constructor of the helper follows. The helper
has no vtable: its constructor (0x000EB830) comes first and the methods
follow, all called by the component (CSprayer) or by the destructor
0x000EBD60 and the constructor 0x000ECB50 of the class of the next object.
0x000EBD60 stores two vtables, so it begins that object. Data is
0x002193A0-0x0021A0EB (tag records, the lists of points and normals, the
tables of the poses), declared extern here with rows for the data addresses.
*/

#include <string.h>
#include "CSpray.hpp"

// Address: 0x000EB750
// Status: matching
// The sound callback of the component: the event picks the kind of the effect
// (the sound is the one of the owner table, 0x22 for the first event).
int __cdecl RequestSpraySound(UINT id, D3DVECTOR * position) {
	int sound = g_missionGeometry->GetSoundGroup(0xC);
	UINT kind;
	switch (id) {
	case 0x2E:
		kind = 0;
		break;
	case 0x2F:
		kind = 1;
		break;
	case 0x30:
		kind = 2;
		break;
	case 0x32:
		kind = 4;
		break;
	case 0x33:
		kind = 5;
		break;
	case 0x34:
		kind = 6;
		break;
	case 0x35:
		kind = 7;
		break;
	case 0x36:
		kind = 8;
		break;
	case 3:
		sound = 0x22;
	case 0x31:
		kind = 3;
		break;
	default:
		return -1;
	}
	return g_missionPlayer->RequestSound(sound, kind, position);
}

// Address: 0x000EB830
// Status: matching
CSpray::CSpray(DWORD kind) {
	this->sprayKind = kind;
	for (int i = 0; i < 6; i++) {
		this->rails[i] = -1;
	}
	memset(this->tagFraction, 0, sizeof(this->tagFraction));
	memset(this->tagGlowTo_MAYBE, 0, sizeof(this->tagGlowTo_MAYBE));
}

// Address: 0x000EB870
// Status: matching
// Indexing the handles with the list index also reproduces the register
// holding 11 during initialization; a separate handle pointer chooses ecx.
// Makes the collision objects of the spray: five for kind 0, two for the
// other kind; the handles are the first words of the helper.
void CSpray::MakeRails() {
	UINT i = 0;
	ObjectGrindPathFile source;
	source.nodes = (GrindPathNode *)&g_scratchPad;
	source.flags = 0;
	if (this->sprayKind == 0) {
		UINT types[5] = { 0xC, 0xB, 6, 6, 0xB };
		do {
			source.nodeCnt = types[i];
			this->rails[i] = g_collisionManager.MakeRail(&source, -1);
			i++;
		} while (i < 5);
	} else {
		UINT types[2] = { 0xB, 0x15 };
		do {
			source.nodeCnt = types[i];
			this->rails[i] = g_collisionManager.MakeRail(&source, -1);
			i++;
		} while (i < 2);
	}
}

// Address: 0x000EB920
// Status: matching
// Frees the collision objects. The sixth word is the first of the sounds of
// the component, which is -1 until the component starts one.
void CSpray::FreeRails() {
	UINT * handle = &this->rails[0];
	for (int n = 6; n > 0; n--, handle++) {
		if (*handle != -1) {
			g_collisionManager.RemoveRail(*handle);
		}
	}
}

// Address: 0x000EB950
// Status: matching
// The indexed outer loop keeps the handle and table indices in step. A local
// for the first copy destination reproduces the later normal-copy lea operands.
// Puts the collision objects on the nodes of the model: the points and normals
// of each list are transformed by the node and become the new previous ones.
void CSpray::PlaceRails(Progress * model) {
	UINT lists;
	UINT first;
	PushMatrix();
	if (this->sprayKind == 0) {
		lists = 5;
		first = 0;
	} else {
		lists = 2;
		first = 4;
	}
	for (UINT list = 0; list < lists; list++) {
		UINT * handle = &this->rails[list];
		UINT index = first + list;
		ObjectGrindPathNode * object = g_collisionManager.FindGrindPathNode(*handle);
		if (object != NULL) {
			for (int i = 0; i < (int)object->nodeCnt; i++) {
				model->LoadMeshMatrix(g_sprayRailMeshLists[index][i]);
				TransformVertex(&object->nodes[0][i].pos.x, &g_sprayRailPointLists[index][i].x);
				TransformNormal(&object->nodes[0][i].normal.x, &g_sprayRailNormalLists[index][i].x);
				D3DVECTOR * point = &object->nodes[1][i].pos;
				*point = object->nodes[0][i].pos;
				object->nodes[1][i].normal = object->nodes[0][i].normal;
			}
			g_collisionManager.PathBounds(&object->bounds, object->nodes[0], object->nodeCnt);
		}
	}
	PopMatrix();
}

// Address: 0x000EBAA0
// Status: matching
// Registers the four tags of the spray (the fourth only for kind 0) for the
// action with the ID.
void CSpray::RegisterTags(UINT actId) {
	this->tags[0] = g_lpTagManager.registerTag_MAYBE(&g_sprayTagMiddle, -1, -1, TRUE, 0.3f, 2, actId, -1);
	this->tags[1] = g_lpTagManager.registerTag_MAYBE(&g_sprayTagPosX, -1, -1, TRUE, 0.3f, 2, actId, -1);
	this->tags[2] = g_lpTagManager.registerTag_MAYBE(&g_sprayTagNegX, -1, -1, TRUE, 0.3f, 2, actId, -1);
	if (this->sprayKind == 0) {
		this->tags[3] = g_lpTagManager.registerTag_MAYBE(&g_sprayTagBottom, -1, -1, TRUE, 2.0f, 2, actId, -1);
	} else {
		this->tags[3] = -1;
	}
}

// Address: 0x000EBB50
// Status: matching
void CSpray::RemoveTags() {
	UINT * tag = &this->tags[0];
	for (int n = 4; n > 0; n--, tag++) {
		if (*tag != -1) {
			g_lpTagManager.RemoveTag(*tag);
		}
	}
}

// Address: 0x000EBB80
// Status: matching
void CSpray::RefreshTags(Progress * model) {
	PushMatrix();
	if (this->tags[0] != -1) {
		model->LoadMeshMatrix(0x12);
		g_missionGeometry->RefreshTagPosition(this->tags[0]);
	}
	model->LoadMeshMatrix(0);
	UINT * tag = &this->tags[1];
	for (int n = 3; n > 0; n--, tag++) {
		if (*tag != -1) {
			g_missionGeometry->RefreshTagPosition(*tag);
		}
	}
	PopMatrix();
}

// Address: 0x000EBBF0
// Status: matching
// Asks which of the four tags are painted over; returns how many are and
// sets the flag 0x10000 when the paint adds up to the amount that the kind
// needs.
UINT CSpray::CountPaintedTags(UINT * flags) {
	UINT count = 0;
	float total = 0.0f;
	for (int i = 0; i < 4; i++) {
		if (g_missionGeometry->UpdateTag(&this->tags[i], (float *)&this->tagGlowTo_MAYBE[i], (float *)&this->tagFraction[i])) {
			count++;
		}
		total += *(float *)&this->tagFraction[i];
	}
	if (total >= g_sprayPaintNeeded[this->sprayKind]) {
		*flags |= 0x10000;
	}
	return count;
}

// Address: 0x000EBC60
// Status: matching
// Gives the entries of the pose of the model the paint of each spray and the
// amount that goes with it.
void CSpray::SetPosePaint(Progress * model) {
	SprayPoseProgress * pose = (SprayPoseProgress *)model;
	for (int i = 0; i < 4; i++) {
		pose->paintLevels[g_sprayPoseSlots[i]] = *(float *)&this->tagFraction[i] * 2.0f;
		pose->glowLevels[g_sprayPoseSlots[i]] = this->tagGlowTo_MAYBE[i];
	}
}

// Address: 0x000EBCF0
// Status: matching
void CSpray::DrawTags(Progress * model) {
	PushMatrix();
	if (this->tags[0] != -1) {
		model->LoadMeshMatrix(0x12);
		g_missionGeometry->DrawTagProgress(this->tags[0]);
	}
	model->LoadMeshMatrix(0);
	UINT * tag = &this->tags[1];
	for (int n = 3; n > 0; n--, tag++) {
		if (*tag != -1) {
			g_missionGeometry->DrawTagProgress(*tag);
		}
	}
	PopMatrix();
}

extern float g_sprayMarkMiddle[42];

// Address: 0x00219448
TagData g_sprayTagMiddle = { { { { -30.0f, -15.94448f, -34.52748f }, { 30.0f, -15.94448f, -34.52748f }, { 30.0f, -15.94448f, 5.47256f }, { -30.0f, -15.94448f, 5.47256f }, { 30.0f, -15.94448f, -34.52748f }, { -30.0f, 24.862598f, -34.52748f } }, { { -1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } }, { 0.00138f, 13.4682f, -9.30176f }, { { (UINT)g_sprayMarkMiddle }, 1 }, (eTAGTYPE)0, 0, { 0 }, { 0 }, { 0 } };

// Address: 0x00219500
float g_sprayMarkPosX[42] = {
	48.491917f, 40.092487f, 39.031826f, 48.491917f, 40.092487f, -40.274067f,
	0.146149f, 40.092487f, -40.27406f, 0.146155f, 40.092487f, 39.03183f,
	48.491917f, -10.355431f, 39.031826f, 48.491917f, 40.092487f, -40.274067f,
	0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f,
	0.0f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f,
	0.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f,
	19.026804f, 10.325953f, -1.88296f, 13.710104f, 5.556253f, -4.121576f
};

// Address: 0x002195A8
TagData g_sprayTagPosX = { { { { 48.491917f, 40.092487f, 39.031826f }, { 48.491917f, 40.092487f, -40.274067f }, { 0.146149f, 40.092487f, -40.27406f }, { 0.146155f, 40.092487f, 39.03183f }, { 48.491917f, -10.355431f, 39.031826f }, { 48.491917f, 40.092487f, -40.274067f } }, { { 0.0f, 0.0f, 1.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { -1.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } }, { 19.026804f, 10.325953f, -1.88296f }, { { (UINT)g_sprayMarkPosX }, 1 }, (eTAGTYPE)0, 0, { 0 }, { 0 }, { 0 } };

// Address: 0x00219660
float g_sprayMarkNegX[42] = {
	-48.49191f, -10.355431f, 39.03183f, -48.491924f, -10.355431f, -40.27406f,
	-0.146155f, -10.355431f, -40.27406f, -0.146152f, -10.355431f, 39.03183f,
	-48.491924f, -10.355431f, -40.27406f, -48.49191f, 40.092487f, 39.03183f,
	0.0f, 0.0f, 1.0f, -1.0f, 0.0f, 0.0f,
	0.0f, 0.0f, -1.0f, 1.0f, 0.0f, 0.0f,
	0.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f,
	-19.026846f, 10.325953f, -1.88296f, -13.710131f, 5.556253f, -4.121576f
};

// Address: 0x00219708
TagData g_sprayTagNegX = { { { { -48.49191f, -10.355431f, 39.03183f }, { -48.491924f, -10.355431f, -40.27406f }, { -0.146155f, -10.355431f, -40.27406f }, { -0.146152f, -10.355431f, 39.03183f }, { -48.491924f, -10.355431f, -40.27406f }, { -48.49191f, 40.092487f, 39.03183f } }, { { 0.0f, 0.0f, 1.0f }, { -1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } }, { -19.026846f, 10.325953f, -1.88296f }, { { (UINT)g_sprayMarkNegX }, 1 }, (eTAGTYPE)0, 0, { 0 }, { 0 }, { 0 } };

// Address: 0x002197C0
float g_sprayMarkBottomHead[16] = {
	-20.05734f, -94.56024f, -18.21924f, 19.908901f, -94.56024f, -18.21924f,
	19.908901f, -94.56024f, 18.6644f, -20.05734f, -94.56024f, 18.6644f,
	19.908901f, -94.56024f, -18.21924f, -20.05734f
};

// Address: 0x00219800
float g_sprayMarkBottomTail[26] = {
	-6.30176f, -18.21924f, -1.0f, 0.0f, 0.0f, 0.0f,
	0.0f, -1.0f, 1.0f, 0.0f, 0.0f, 0.0f,
	0.0f, 1.0f, 0.0f, -1.0f, 0.0f, 0.0f,
	1.0f, 0.0f, 0.00138f, -14.984079f, 0.07584f, 0.00138f,
	-6.42904f, 0.07584f
};

// Address: 0x00219868
TagData g_sprayTagBottom = { { { { -20.05734f, -94.56024f, -18.21924f }, { 19.908901f, -94.56024f, -18.21924f }, { 19.908901f, -94.56024f, 18.6644f }, { -20.05734f, -94.56024f, 18.6644f }, { 19.908901f, -94.56024f, -18.21924f }, { -20.05734f, -6.30176f, -18.21924f } }, { { -1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } }, { 0.00138f, -14.984079f, 0.07584f }, { { (UINT)g_sprayMarkBottomHead }, 1 }, (eTAGTYPE)0, 0, { 0 }, { 0 }, { 0 } };

// Address: 0x00219920
D3DVECTOR g_sprayRailPoints0[12] = {
	{ -8.3887f, -37.4772f, -6.9718f },
	{ 0.1358f, -0.7875f, -2.9641f },
	{ -10.3556f, 30.1163f, -8.3724f },
	{ 0.4093f, 2.4669f, -2.7616f },
	{ -22.6723f, -0.1702f, -17.4606f },
	{ -8.7267f, -0.1702f, -28.3382f },
	{ 8.7267f, -0.1702f, -28.3382f },
	{ 22.6723f, -0.1702f, -17.4606f },
	{ -0.4093f, 2.4669f, -2.7616f },
	{ 10.3556f, 30.1163f, -8.3724f },
	{ -0.1358f, -0.7875f, -2.9641f },
	{ 8.3887f, -37.4772f, -6.9718f }
};

// Address: 0x002199B0
D3DVECTOR g_sprayRailPoints1[6] = {
	{ -10.62f, -37.4771f, 2.2303f },
	{ -2.0955f, -0.7875f, -1.7774f },
	{ -12.5869f, 30.1163f, 3.6309f },
	{ -1.8221f, 2.4669f, -1.9798f },
	{ -24.4852f, -0.1702f, 11.464f },
	{ -27.7624f, -0.1702f, 0.0411f }
};

// Address: 0x002199F8
float g_sprayRailPoints1Tail[2] = {
	-24.4852f, -0.1702f
};

// Address: 0x00219A00
float g_sprayRailPoints1Tail2[14] = {
	-11.464f, -1.8221f, 2.4669f, 1.9798f, -12.5869f, 30.1163f,
	-3.6309f, -2.0955f, -0.7875f, 1.7774f, -10.62f, -37.4771f,
	-2.2303f, 0.0f
};

// Address: 0x00219A38
D3DVECTOR g_sprayRailPoints2[6] = {
	{ -8.3887f, -37.4772f, 6.9718f },
	{ 0.1358f, -0.7875f, 2.9641f },
	{ -10.3556f, 30.1163f, 8.3724f },
	{ 0.4093f, 2.4669f, 2.7616f },
	{ -22.6723f, -0.1702f, 17.4606f },
	{ -24.4852f, -0.1702f, 11.464f }
};

// Address: 0x00219A80
D3DVECTOR g_sprayRailPoints3[6] = {
	{ 8.3887f, -37.4772f, 6.9718f },
	{ -0.1358f, -0.7875f, 2.9641f },
	{ 10.3556f, 30.1163f, 8.3724f },
	{ -0.4093f, 2.4669f, 2.7616f },
	{ 22.6723f, -0.1702f, 17.4606f },
	{ 24.4852f, -0.1702f, 11.464f }
};

// Address: 0x00219AC8
D3DVECTOR g_sprayRailPoints4[11] = {
	{ 10.62f, -37.4771f, 2.2303f },
	{ 2.0955f, -0.7875f, -1.7774f },
	{ 12.5869f, 30.1163f, 3.6309f },
	{ 1.8221f, 2.4669f, -1.9798f },
	{ 24.4852f, -0.1702f, 11.464f },
	{ 27.7624f, -0.1702f, 0.0411f },
	{ 24.4852f, -0.1702f, -11.464f },
	{ 1.8221f, 2.4669f, 1.9798f },
	{ 12.5869f, 30.1163f, -3.6309f },
	{ 2.0955f, -0.7875f, 1.7774f },
	{ 10.62f, -37.4771f, -2.2303f }
};

// Address: 0x00219B50
D3DVECTOR g_sprayRailPoints5[21] = {
	{ 8.3887f, -37.4772f, -6.9718f },
	{ -0.1358f, -0.7875f, -2.9641f },
	{ 10.3556f, 30.1163f, -8.3724f },
	{ -0.4093f, 2.4669f, -2.7616f },
	{ 22.6723f, -0.1702f, -17.4606f },
	{ 8.7267f, -0.1702f, -28.3382f },
	{ -8.7267f, -0.1702f, -28.3382f },
	{ -22.6723f, -0.1702f, -17.4606f },
	{ -24.4852f, -0.1702f, -11.464f },
	{ -27.7624f, -0.1702f, 0.0411f },
	{ -24.4852f, -0.1702f, 11.464f },
	{ -22.6723f, -0.1702f, 17.4606f },
	{ -8.4646f, 19.6447f, 29.4543f },
	{ -8.4646f, 19.4751f, 46.9533f },
	{ 8.4646f, 19.4751f, 46.9533f },
	{ 8.4646f, 19.6447f, 23.1983f },
	{ 22.6723f, -0.1702f, 17.4606f },
	{ -0.4093f, 2.4669f, 2.7616f },
	{ 10.3556f, 30.1163f, 8.3724f },
	{ -0.1358f, -0.7875f, 2.9641f },
	{ 8.3887f, -37.4772f, 6.9718f }
};

extern D3DVECTOR g_sprayRailPoints0[12];
extern D3DVECTOR g_sprayRailPoints1[6];
extern D3DVECTOR g_sprayRailPoints2[6];
extern D3DVECTOR g_sprayRailPoints3[6];
extern D3DVECTOR g_sprayRailPoints4[11];
extern D3DVECTOR g_sprayRailPoints5[21];
// Address: 0x00219C4C
D3DVECTOR * g_sprayRailPointLists[6] = {
	g_sprayRailPoints0,
	g_sprayRailPoints1,
	g_sprayRailPoints2,
	g_sprayRailPoints3,
	g_sprayRailPoints4,
	g_sprayRailPoints5
};

// Address: 0x00219C68
D3DVECTOR g_sprayRailNormals0[12] = {
	{ -0.867863f, 0.241908f, -0.43393f },
	{ -0.566632f, 0.773731f, -0.283315f },
	{ 0.464939f, 0.854277f, 0.232469f },
	{ 0.812326f, 0.41852f, 0.406162f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ -0.812326f, 0.41852f, 0.406162f },
	{ -0.464939f, 0.854277f, 0.232469f },
	{ 0.566632f, 0.773731f, -0.283315f },
	{ 0.867863f, 0.241908f, -0.43393f }
};

// Address: 0x00219CF8
D3DVECTOR g_sprayRailNormals1[11] = {
	{ -0.867863f, 0.241908f, 0.43393f },
	{ -0.566632f, 0.773731f, 0.283315f },
	{ 0.464939f, 0.854277f, -0.232469f },
	{ 0.812326f, 0.41852f, -0.406162f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.812326f, 0.41852f, 0.406162f },
	{ 0.464939f, 0.854277f, 0.232469f },
	{ -0.566632f, 0.773731f, -0.283315f },
	{ -0.867863f, 0.241908f, -0.43393f }
};

// Address: 0x00219D80
D3DVECTOR g_sprayRailNormals2[6] = {
	{ -0.867863f, 0.241908f, 0.43393f },
	{ -0.566632f, 0.773731f, 0.283315f },
	{ 0.464939f, 0.854277f, -0.232469f },
	{ 0.812326f, 0.41852f, -0.406162f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f }
};

// Address: 0x00219DC8
D3DVECTOR g_sprayRailNormals3[6] = {
	{ 0.867863f, 0.241908f, 0.43393f },
	{ 0.566632f, 0.773731f, 0.283315f },
	{ -0.464939f, 0.854277f, -0.232469f },
	{ -0.812326f, 0.41852f, -0.406162f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f }
};

// Address: 0x00219E10
D3DVECTOR g_sprayRailNormals4[11] = {
	{ 0.867863f, 0.241908f, 0.43393f },
	{ 0.566632f, 0.773731f, 0.283315f },
	{ -0.464939f, 0.854277f, -0.232469f },
	{ -0.812326f, 0.41852f, -0.406162f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ -0.812326f, 0.41852f, 0.406162f },
	{ -0.464939f, 0.854277f, 0.232469f },
	{ 0.566632f, 0.773731f, -0.283315f },
	{ 0.867863f, 0.241908f, -0.43393f }
};

// Address: 0x00219E98
D3DVECTOR g_sprayRailNormals5[21] = {
	{ 0.867863f, 0.241908f, -0.43393f },
	{ 0.566632f, 0.773731f, -0.283315f },
	{ -0.464939f, 0.854277f, 0.232469f },
	{ -0.812326f, 0.41852f, 0.406162f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ -0.812326f, 0.41852f, -0.406162f },
	{ -0.464939f, 0.854277f, -0.232469f },
	{ 0.566632f, 0.773731f, 0.283315f },
	{ 0.867863f, 0.241908f, 0.43393f }
};

extern D3DVECTOR g_sprayRailNormals0[12];
extern D3DVECTOR g_sprayRailNormals1[11];
extern D3DVECTOR g_sprayRailNormals2[6];
extern D3DVECTOR g_sprayRailNormals3[6];
extern D3DVECTOR g_sprayRailNormals4[11];
extern D3DVECTOR g_sprayRailNormals5[21];
// Address: 0x00219F94
D3DVECTOR * g_sprayRailNormalLists[6] = {
	(D3DVECTOR *)g_sprayRailNormals0,
	(D3DVECTOR *)g_sprayRailNormals1,
	(D3DVECTOR *)g_sprayRailNormals2,
	(D3DVECTOR *)g_sprayRailNormals3,
	(D3DVECTOR *)g_sprayRailNormals4,
	(D3DVECTOR *)g_sprayRailNormals5
};

// Address: 0x00219FAC
int g_sprayRailMeshes0[12] = {
	3, 3, 2, 2, 0, 0, 0, 0,
	6, 6, 7, 7
};

// Address: 0x00219FDC
int g_sprayRailMeshes1[11] = {
	0xb, 0xb, 0xa, 0xa, 0, 0, 0, 2,
	2, 3, 3
};

// Address: 0x0021A008
int g_sprayRailMeshes2[6] = {
	0xb, 0xb, 0xa, 0xa, 0, 0
};

// Address: 0x0021A020
int g_sprayRailMeshes3[6] = {
	0xf, 0xf, 0xe, 0xe, 0, 0
};

// Address: 0x0021A038
int g_sprayRailMeshes4[12] = {
	0xf, 0xf, 0xe, 0xe, 0, 0, 0, 6,
	6, 7, 7, 0
};

// Address: 0x0021A068
int g_sprayRailMeshes5[21] = {
	7, 7, 6, 6, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0xe, 0xe, 0xf, 0xf
};

extern int g_sprayRailMeshes0[12];
extern int g_sprayRailMeshes1[11];
extern int g_sprayRailMeshes2[6];
extern int g_sprayRailMeshes3[6];
extern int g_sprayRailMeshes4[12];
extern int g_sprayRailMeshes5[21];
// Address: 0x0021A0BC
int * g_sprayRailMeshLists[6] = {
	(int *)g_sprayRailMeshes0,
	(int *)g_sprayRailMeshes1,
	(int *)g_sprayRailMeshes2,
	(int *)g_sprayRailMeshes3,
	(int *)g_sprayRailMeshes4,
	(int *)g_sprayRailMeshes5
};

// Address: 0x0021A0D4
float g_sprayPaintNeeded[2] = { 2.0f, 1.5f };

// Address: 0x0021A0DC
int g_sprayPoseSlots[4] = { 0, 3, 2, 1 };
