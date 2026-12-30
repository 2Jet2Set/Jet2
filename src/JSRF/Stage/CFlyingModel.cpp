/* CFlyingModel: a model that flies across the screen. Type 0 follows a cubic curve from the camera target to a place
beside it, type 1 is thrown from the camera target, falls, turns and fades out. */

#include "CFlyingModel.hpp"
#include "../Files/Files.hpp"
#include "../Files/MotionFile.hpp"
#include "../Player/CPlayer.hpp"
#include "../Event/PlayerCamera.hpp"
#include "../Core/TickRate.hpp"

// Flags from the draw list (drawn, visible), as of the last 60 Hz frame. Draws set bit 0, the frame's last Exec1
// moves it to bit 1 for the ticks between frames.
static inline BOOL Seen(int flag) {
	return (flag & (g_frame ? 1 : 2)) != 0;
}

static inline void SeenFrameEnd(int * flag) {
	if (g_frame) *flag = (*flag & 1) ? 2 : 0;
}

// Address: 0x0021FF98
// State functions of the two types: start, Exec0, Exec1, draw
static FlyingModelState g_flyingModelStarts[2] = {
	&CFlyingModel::AllocCurvePoints,
	&CFlyingModel::LaunchFromPlayer,
};
// Address: 0x0021FFA0
static FlyingModelState g_flyingModelUpdates[2] = {
	&CFlyingModel::MoveAlongCurve,
	&CFlyingModel::UpdateLaunch,
};
// Address: 0x0021FFA8
static FlyingModelState g_flyingModelExec1[2] = {
	&CFlyingModel::Nop0Arg,
	&CFlyingModel::EndWhenOutOfView,
};
// Address: 0x0021FFB0
static FlyingModelDraw g_flyingModelDraws[2] = {
	&CFlyingModel::DrawOnCurve,
	&CFlyingModel::DrawLaunch,
};

// Address: 0x00100F40
// modelKind is 1 to 4 (4 has a second model), throwAngle is the angle of the throw
CFlyingModel::CFlyingModel(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId, int type, int modelKind, float throwAngle) :
	CActBase(lpParent, ActID, ActFlag) {
	memset(&this->buffer, 0, sizeof(this->buffer) + sizeof(this->unused_0x190));
	this->model = NULL;
	this->animation = NULL;
	this->animFrame = 0.0f;
	this->model2 = NULL;
	this->unused_0x68 = 0;
	this->unused_0x6C = 0;
	this->curve = NULL;
	this->points = NULL;
	this->t = 0.0f;
	this->inView = 1;
	this->ownerId = ownerId;
	this->type = type;
	this->throwAngle = throwAngle;
	this->player = 0;
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(ownerId);
	if (owner != NULL) {
		this->player = owner->GetViewportIndex();
	}
	this->state = STATE_START;
	this->radius = 1.0f;
	this->unused_0x12C = 0;
	this->alpha = 1.0f;
	this->counter = 0;
	this->flags = 0;
	this->speed = 0x1555;
	switch (modelKind) {
	case 1:
		this->model = (CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, 1);
		break;
	case 2:
		this->model = (CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, 3);
		break;
	case 3:
		this->model = (CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, 0xB);
		break;
	case 4:
		this->model = (CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, 0xC);
		this->model2 = (CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, 0xD);
		break;
	default:
		this->model = (CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, 0);
		break;
	}
	if (this->model != NULL) {
		SET_MODEL_FLAG(this->model, eMODELFLAG_CULLED, FALSE);
		this->radius = this->model->meshes->sphere.radius;
	}
	if (this->model2 != NULL) {
		SET_MODEL_FLAG(this->model2, eMODELFLAG_CULLED, FALSE);
	}
	(this->*g_flyingModelStarts[this->type])();
	this->scale[0] = 1.0f;
	this->scale[1] = 1.0f;
	this->scale[2] = 1.0f;
	this->rotation[0] = 0;
	this->rotation[1] = 0;
	this->rotation[2] = 0;
}

// Address: 0x00101100
CFlyingModel::~CFlyingModel() {
	if (this->buffer != NULL) {
		delete[] this->buffer;
	}
	if (this->points != NULL) {
		FreeAligned16(this->points);
	}
	if (this->curve != NULL) {
		this->curve->Release();
	}
}

// Address: 0x00101180
void CFlyingModel::Exec0Default() {
	TICK_EVERY(this);
	(this->*g_flyingModelUpdates[this->type])();
}

// Address: 0x00101190
void CFlyingModel::Exec1Default() {
	(this->*g_flyingModelExec1[this->type])();
}

// Address: 0x001011A0
void CFlyingModel::DrawListDefault(unsigned phase) {
	(this->*g_flyingModelDraws[this->type])(phase);
}

// Address: 0x001011B0
// Type 0 start: sets the curve's four points and the model's start position
void CFlyingModel::AllocCurvePoints() {
	this->points = (CurvePoint *)AllocAligned16(4 * sizeof(CurvePoint));
	this->offset.x = -32.0f;
	this->offset.y = 24.0f;
	this->offset.z = 0.0f;
	this->unused_0x124 = 0;
}

// Address: 0x001011E0
// Type 1 start: takes the camera target of the owner's player as position, with a velocity from the player's
// direction and the throw angle. Ends at once without a target.
void CFlyingModel::LaunchFromPlayer() {
	D3DVECTOR origin;
	origin.x = 0.0f;
	origin.y = 0.0f;
	origin.z = 0.0f;
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	CActBase * parent = g_lpActMan->GetAction(owner->cameraId)->m_lpParent;
	if (parent != NULL) {
		PushMatrix();
		TranslateCoord(&((CPlayer *)parent)->attachPointsWorld[3]);
		TransformVertex(&this->position, &origin);
		this->lastPosition = this->position;
		this->launchPosition = this->position;
		PopMatrix();
		this->velocity = ((CPlayer *)parent)->moveVector;
		if (*(int *)&this->velocity.x == FLOAT_INDEFINITE) {
			this->velocity.x = 0.0f;
		}
		if (*(int *)&this->velocity.y == FLOAT_INDEFINITE) {
			this->velocity.y = 0.0f;
		}
		if (*(int *)&this->velocity.z == FLOAT_INDEFINITE) {
			this->velocity.z = 0.0f;
		}
		vNegate(&this->velocity, &this->velocity);
		this->velocity.x = this->velocity.x + (Sin((int)(this->throwAngle * 182.04444885f)) + 0.5f);
		this->velocity.y = Cos((int)(this->throwAngle * 182.04444885f)) * 0.5f;
		this->velocity.z = this->velocity.z + (Sin((int)(this->throwAngle * 182.04444885f)) + 0.5f);
		vNormalized(&this->velocity, &this->velocity);
	} else {
		this->state = STATE_FINISH;
	}
}

// Address: 0x00101370
// Type 0: state 0 sets the turning speed, 3 advances t (0.0167 per frame, 60 frames) while the model turns and grows,
// 6 deletes
void CFlyingModel::MoveAlongCurve() {
	switch (this->state) {
	case STATE_FINISH:
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		break;
	case STATE_FLY:
		this->t += (1.0f / 60.0f) * g_step;
		if (this->t >= 1.0f) {
			this->t = 1.0f;
			this->state = STATE_FINISH;
		}
		this->angle += TickWhole(TickRest(this, 0), (float)this->speed);
		this->scale[0] = this->t + 1.0f;
		this->scale[1] = this->t + 1.0f;
		this->scale[2] = this->t + 1.0f;
		break;
	case STATE_START:
		this->speed = 0x1555;
		break;
	}
}

// Address: 0x00101410
// Type 1: states 0 and 1 count 39 frames, 3 moves the model (gravity 0.1 per frame, speed capped at its radius) and
// turns it, 5 fades it out, 6 deletes
void CFlyingModel::UpdateLaunch() {
	switch (this->state) {
	case STATE_START:
		this->inView = 3;
		this->flags = 0;
		this->counter = 0;
		this->state = STATE_COUNT_DOWN;
	case STATE_COUNT_DOWN:
		this->inView = 3;   // set both bits so any tick's Exec1 sees it (see Seen)
		if (g_frame) {
			this->counter++;
			if (this->counter >= 39.0) {
				this->counter = 0;
				this->flags |= FLAG_PLACED;
				this->LaunchFromPlayer();
				this->state = STATE_FLY;
			}
		}
		break;
	case STATE_FLY: {
		this->position.x += this->velocity.x * g_step;
		this->position.y += this->velocity.y * g_step;
		this->position.z += this->velocity.z * g_step;
		this->velocity.y -= 0.1f * g_step;
		float fall = -this->radius;
		if (this->velocity.y < fall) {
			this->velocity.y = fall;
		}
		float turnX = rint(this->velocity.z) * 5.0f;
		this->rotation[0] += TickWhole(TickRest(this, 1), turnX * 182.04444885f);
		float turnZ = rint(this->velocity.x) * -5.0f;
		this->rotation[2] += TickWhole(TickRest(this, 2), turnZ * 182.04444885f);
		this->lastPosition = this->position;
		break;
	}
	case STATE_FADE_OUT:
		this->alpha -= (1.0f / 30.0f) * g_step;
		if (this->alpha <= 0.0f) {
			this->alpha = 0.0f;
			this->state = STATE_FINISH;
		}
		break;
	case STATE_FINISH:
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		break;
	}
}

// Address: 0x001015E0
// Type 1: ends if Exec0 hasn't run since the last Exec1
void CFlyingModel::EndWhenOutOfView() {
	if (!Seen(this->inView)) {
		this->state = STATE_FINISH;
	}
	SeenFrameEnd(&this->inView);
}

// Address: 0x00101600
// Type 0 draw (passes 0, 3, 5 and 8): the model on its curve, from the camera target to the end point in the table by
// player and camera count, while the owner shows it (bit 0x400000 of its word at 0x16AC). Passes 2 and 7 sort it in
// front.
void CFlyingModel::DrawOnCurve(unsigned phase) {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	if (owner->partFlags & eWINDOWPART_ITEMFLIGHT) {
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(owner->cameraId);
		D3DVECTOR origin;
		float screen[2];
		origin.x = 0.0f;
		origin.y = 0.0f;
		origin.z = 0.0f;
		switch (phase) {
		case eDRAWPHASE_OPAQUE1:
		case eDRAWPHASE_SORTED1:
		case eDRAWPHASE_OPAQUE2:
		case eDRAWPHASE_SORTED2:
			switch (this->state) {
			case STATE_START: {
				CActBase * parent = g_lpActMan->GetAction(owner->cameraId)->m_lpParent;
				if (parent == NULL) {
					this->state = STATE_FINISH;
					return;
				}
				PushIdentityMatrix();
				g_pMGameGLInterface->SetProjection(camera->finalFov, 1.0f, 4000.0f);
				LookAt(&camera->cameraPosition, &camera->cameraTarget, camera->cameraRoll);
				TranslateCoord(&((CPlayer *)parent)->attachPointsWorld[3]);
				TransformVertex(&this->position, &origin);
				g_pMGameGLInterface->ProjectToScreen(screen, &this->position);
				PopMatrix();
				g_pMGameGLInterface->SetProjection(0x222, 1.0f, 4000.0f);
				float dir[2];
				dir[0] = Cos((int)(this->throwAngle * 182.04444885f)) * 50.0f;
				dir[1] = Sin((int)(this->throwAngle * 182.04444885f)) * 50.0f;
				this->points[0].x = screen[0] + g_curveOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][0];
				this->points[0].y = screen[1] + g_curveOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][1];
				this->points[0].z = 80.0f;
				this->points[1].x = dir[0] + g_curveOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][2];
				this->points[1].y = dir[1] + g_curveOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][3];
				this->points[1].z = 100.0f;
				this->points[2].x = dir[0] + g_curveOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][4];
				this->points[2].y = dir[1] + g_curveOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][5];
				this->points[2].z = 80.0f;
				this->points[3].x = dir[0] + g_curveOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][6];
				this->points[3].y = dir[1] + g_curveOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][7];
				this->points[3].z = 0.0f;
				if (MakeCubicCurve(this->points, 0x10, 4, &this->curve) < 0) {
					this->state = STATE_FINISH;
					return;
				}
				this->state = STATE_FLY;
			}
			case STATE_FLY:
				if (this->model != NULL) {
					__declspec(align(16)) D3DVECTOR4 point;
					D3DMATRIX matrix;
					this->curve->GetPoint(&point, this->t);
					g_pMGameGLInterface->SetProjection(0x2AAA, 1.0f, 4000.0f);
					PushIdentityMatrix();
					TranslateCoord(&this->offset);
					origin.x = point.x * 0.1f;
					origin.z = point.z;
					origin.y = point.y * -0.1f;
					TranslateCoord(&origin);
					TranslateCoord(&this->model->meshes->sphere.centre);
					RotateX(this->angle);
					TranslateNegativeCoord(&this->model->meshes->sphere.centre);
					ScaleCoord(this->scale);
					StoreMatrix(&matrix);
					owner->AddModel(this->model, &matrix, 0, -23.0f, -1);
					if (this->model2 != NULL) {
						owner->AddModel(this->model2, &matrix, 0, -23.0f, -1);
					}
					g_pMGameGLInterface->SetProjection(0x222, 1.0f, 4000.0f);
					PopMatrix();
				}
			}
			break;
		case eDRAWPHASE_DEPTH1:
		case eDRAWPHASE_DEPTH2:
			this->m_fZ = 0.9f;
			break;
		}
	}
}

// Address: 0x00101A70
// Type 1 draw: the model at its position once placed (passes 0, 3, 5 and 8), faded by alpha. Passes 2 and 7 store its
// matrix and depth.
void CFlyingModel::DrawLaunch(unsigned phase) {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	if (owner->partFlags & eWINDOWPART_THROWNMODEL) {
		switch (phase) {
		case eDRAWPHASE_OPAQUE1:
		case eDRAWPHASE_SORTED1:
		case eDRAWPHASE_OPAQUE2:
		case eDRAWPHASE_SORTED2:
			if ((this->flags & FLAG_PLACED) && this->alpha > 0.0f && this->model != NULL) {
				PushMatrix();
				LoadMatrix(&this->matrix);
				if (this->alpha < 1.0f) {
					this->model->alphaOverride = this->alpha;
				}
				this->model->Draw(this->animation, this->animFrame);
				if (this->alpha < 1.0f) {
					this->model->alphaOverride = 1.0f;
				}
				PopMatrix();
			}
			break;
		case eDRAWPHASE_DEPTH1:
		case eDRAWPHASE_DEPTH2:
			PushMatrix();
			TranslateCoord(&this->position);
			RotateCoord(this->rotation, 0);
			ScaleCoord(this->scale);
			StoreMatrix(&this->matrix);
			if ((UINT)GetModelVisibility(this->model, &this->depth) <= eMODELVISIBILITY_FADES) {
				this->inView |= 1;
			}
			PopMatrix();
			this->m_fZ = this->depth;
			break;
		}
	}
}

// Address: 0x0021FFB8
float g_curveOffsets[20][8] = { { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, { 50.0f, 0.0f, 450.0f, 200.0f, 600.0f, 140.0f, 300.0f, 130.0f }, { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, { 200.0f, 0.0f, 450.0f, 200.0f, 600.0f, 140.0f, 300.0f, 100.0f }, { -100.0f, 0.0f, 500.0f, 200.0f, 550.0f, 140.0f, 300.0f, 130.0f }, { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, { 240.0f, 150.0f, 450.0f, 300.0f, 600.0f, 200.0f, 300.0f, 180.0f }, { -100.0f, 150.0f, 500.0f, 300.0f, 550.0f, 200.0f, 300.0f, 180.0f }, { 240.0f, -50.0f, 500.0f, 300.0f, 600.0f, 200.0f, 300.0f, 180.0f }, { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, { 240.0f, 150.0f, 450.0f, 300.0f, 600.0f, 200.0f, 300.0f, 180.0f }, { -100.0f, 150.0f, 500.0f, 300.0f, 550.0f, 200.0f, 300.0f, 180.0f }, { 240.0f, -50.0f, 500.0f, 300.0f, 600.0f, 200.0f, 300.0f, 180.0f }, { -100.0f, -50.0f, 500.0f, 300.0f, 550.0f, 200.0f, 300.0f, 180.0f } };
