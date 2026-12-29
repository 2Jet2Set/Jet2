/* Particle effects: CParticleSystem is one emitter, CEffectManager (action 0xE8) keeps the systems as its children,
and the free functions reach both from outside */

#include "../Musashi.hpp"
#include "../Core/DrawDistance.hpp"
#include "../Mission/CModel.hpp"
#include "../Stage/CStageRegions.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Core/FRNG.hpp"
#include "../../MUSASHI/MMatrix.hpp"
#include "../Core/TickRate.hpp"
#include <math.h>

// Per-tick state (Core/TickRate.hpp), stored in the unused pad_0x1534. Ages, lives and counts are in whole frames and
// change on the first tick of a frame. The ticks between only move things.
struct ParticleTick {
	float phase;     // part of a frame since the ages were last counted (0 on a frame's first tick)
	int   running;   // the system was drawn last frame, so the ticks between move its particles
	int   batch;     // particles to make this frame, spread over its ticks
	int   made;      // of those, made so far
};
static inline ParticleTick * tickOf(CParticleSystem * system) {
	return (ParticleTick *)system->pad_0x1534;
}

// Address: 0x00251DC0
// Total memorySize of all systems
static int s_systemsSize = 0;

// Address: 0x00251DC4
// Scratch for EmitParticle's random row or angle
USHORT g_particleRandom = 0;

static float blend(float t, float start, float end);
static int blendInt(float t, int start, int end);
static int angleOf(float t, float range);
static inline void freeParticle(Particle * particle);

extern CMGameGL * g_pMGameGLInterface;
extern CDrawFactory * g_drawFactory;
extern CQuadBatch * g_quadBatch;

inline void CParticleSystem::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}
inline void CParticleSystem::Exec0UncoveredPause() {
	this->Exec0Default();
}
inline void CParticleSystem::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Store the start and end settings of a blending system, with the direction normalized
static inline void setStartParams(CParticleSystem * system, ParticleParams params) {
	system->paramsStart = params;
	vNormalized(&system->paramsStart.direction, &system->paramsStart.direction);
	system->blendsSettings = 1;
}

static inline void setEndParams(CParticleSystem * system, ParticleParams params) {
	system->paramsEnd = params;
	vNormalized(&system->paramsEnd.direction, &system->paramsEnd.direction);
	system->blendsSettings = 1;
}

// Address: 0x00060CB0
// With endSettings the system blends from settings to them (BlendSettings). Changes *settings: kind 1 becomes kind 2.
// The particle count is capped at what the settings can need.
CParticleSystem::CParticleSystem(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, ParticleParams * settings, ParticleParams * endSettings, int size) : CActBase(lpParent, ActID, ActFlag) {
	memset(&unused_0x44, 0, sizeof *this - sizeof(CActBase));
	int count = settings->count;
	params.count = count;
	int needed = ((settings->trailLength + 1) * settings->life * settings->emitRate) / 60 + 1;
	if (endSettings) {
		int neededEnd = ((endSettings->trailLength + 1) * (endSettings->life + 1) * endSettings->emitRate) / 60 + 1;
		if (needed <= neededEnd) {
			needed = neededEnd;
		}
	}
	if (count > needed) {
		params.count = needed;
	}
	params.kind = settings->kind;
	memorySize = size;
	if (params.kind == 1) {
		settings->kind = 2;
		params.kind = 2;
	}
	Allocate();
	SetParams(*settings);
	if (endSettings) {
		setStartParams(this, *settings);
		setEndParams(this, *endSettings);
	}
	enabled = 1;
	drawnSinceUpdate = -1;
}

// Address: 0x00060E80
// Blends the start and end settings into params by settingsBlend (0 start, 1 end). Counts are truncated.
void CParticleSystem::BlendSettings() {
	int i = 0;
	do {
		this->params.sizes[i * 3] = blend(this->settingsBlend, this->paramsStart.sizes[i * 3], this->paramsEnd.sizes[i * 3]);
		this->params.sizes[i * 3 + 1] = blend(this->settingsBlend, this->paramsStart.sizes[i * 3 + 1], this->paramsEnd.sizes[i * 3 + 1]);
		this->params.colours[i * 4] = blendInt(this->settingsBlend, this->paramsStart.colours[i * 4], this->paramsEnd.colours[i * 4]);
		this->params.colours[i * 4 + 1] = blendInt(this->settingsBlend, this->paramsStart.colours[i * 4 + 1], this->paramsEnd.colours[i * 4 + 1]);
		this->params.colours[i * 4 + 2] = blendInt(this->settingsBlend, this->paramsStart.colours[i * 4 + 2], this->paramsEnd.colours[i * 4 + 2]);
		this->params.colours[i * 4 + 3] = blendInt(this->settingsBlend, this->paramsStart.colours[i * 4 + 3], this->paramsEnd.colours[i * 4 + 3]);
		i++;
	} while (i < 3);
	this->params.wind[0] = blend(this->settingsBlend, this->paramsStart.wind[0], this->paramsEnd.wind[0]);
	this->params.wind[1] = blend(this->settingsBlend, this->paramsStart.wind[1], this->paramsEnd.wind[1]);
	this->params.wind[2] = blend(this->settingsBlend, this->paramsStart.wind[2], this->paramsEnd.wind[2]);
	this->params.spawnRadius = blend(this->settingsBlend, this->paramsStart.spawnRadius, this->paramsEnd.spawnRadius);
	this->params.emitRate = blendInt(this->settingsBlend, this->paramsStart.emitRate, this->paramsEnd.emitRate);
	this->params.spread = blend(this->settingsBlend, this->paramsStart.spread, this->paramsEnd.spread);
	this->params.life = blendInt(this->settingsBlend, this->paramsStart.life, this->paramsEnd.life);
	this->params.speed = blend(this->settingsBlend, this->paramsStart.speed, this->paramsEnd.speed);
	this->params.speedRange = blend(this->settingsBlend, this->paramsStart.speedRange, this->paramsEnd.speedRange);
	this->params.inheritMotion = blend(this->settingsBlend, this->paramsStart.inheritMotion, this->paramsEnd.inheritMotion);
	this->params.gravity = blend(this->settingsBlend, this->paramsStart.gravity, this->paramsEnd.gravity);
	this->params.bounce = blend(this->settingsBlend, this->paramsStart.bounce, this->paramsEnd.bounce);
	this->params.windFactor = blend(this->settingsBlend, this->paramsStart.windFactor, this->paramsEnd.windFactor);
	this->params.frameLength = blendInt(this->settingsBlend, this->paramsStart.frameLength, this->paramsEnd.frameLength);
	this->params.trailLength = blendInt(this->settingsBlend, this->paramsStart.trailLength, this->paramsEnd.trailLength);
	this->params.trailScale = blend(this->settingsBlend, this->paramsStart.trailScale, this->paramsEnd.trailScale);
	this->params.floorFriction = blend(this->settingsBlend, this->paramsStart.floorFriction, this->paramsEnd.floorFriction);
	this->params.bounceRange = blend(this->settingsBlend, this->paramsStart.bounceRange, this->paramsEnd.bounceRange);
	this->params.trailFade = blendInt(this->settingsBlend, this->paramsStart.trailFade, this->paramsEnd.trailFade);
	this->params.sizeScale = blend(this->settingsBlend, this->paramsStart.sizeScale, this->paramsEnd.sizeScale);
	float t = this->settingsBlend;
	this->params.startDelay = blendInt(t, this->paramsStart.startDelay, this->paramsEnd.startDelay);
}

// Address: 0x000612D0
// Runs instead of the full update when the system wasn't drawn: ages the particles if agesOutOfView is set. Kinds
// with flag 4 delete themselves once all particles have been made and none are left.
void CParticleSystem::AgeParticles() {
	if (this->agesOutOfView) {
		for (int i = 0; i < (int)this->params.count; i++) {
			Particle * particle = this->particles[i];
			if (particle) {
				particle->age++;
				if (particle->life >= 0 && particle->age >= particle->life) {
					freeParticle(particle);
					this->particles[i] = NULL;
					this->aliveCount--;
					if ((g_effectKinds[this->effectKind].flags & 4) && this->aliveCount <= 0 && this->emitDuration >= 0 && this->emitElapsed >= this->emitDuration) {
						this->SetDelete(this);
						this->SetDeleteChild(this->m_lpChild);
						return;
					}
				}
			}
		}
	}
	int made = this->emitDuration;
	if (made < 0) {
		this->emitElapsed = this->emitElapsed + 1;
	} else if (this->emitElapsed < made) {
		this->emitElapsed = this->emitElapsed + 1;
	}
	if ((g_effectKinds[this->effectKind].flags & 4) && this->emissionStopped == 0 && this->aliveCount <= 0 && made >= 0 && this->emitElapsed >= made) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		return;
	}
	this->age++;
}

// Address: 0x000613F0
// ARGB colour of a particle by its age: colour 0 until colourTimes[0], blend to colour 1 until [1], hold until [2],
// blend to colour 2 until [3], then hold. colourModes: 0 linear, 1 sine, 2 cosine. Any other mode leaves the channels
// uninitialized (original bug). distanceFade scales the alpha.
DWORD CParticleSystem::ParticleColour(int index) {
	Particle * particle = this->particles[index];
	USHORT a;
	USHORT b;
	USHORT c_;
	USHORT d;
	DWORD colour;
	// Between frames, test with the next whole age and blend with the fractional one
	float part = tickOf(this)->phase;
	int age = particle->age;
	if (part > 0.0f) {
		age++;
		part -= 1.0f;
	}
	if (age <= this->params.colourTimes[0]) {
		colour = ((this->params.colours[0] << 8 | this->params.colours[1]) << 8 | this->params.colours[2]) << 8 | this->params.colours[3];
	} else if (age <= this->params.colourTimes[1]) {
		float t = ((float)(age - this->params.colourTimes[0]) + part) / (this->params.colourTimes[1] - this->params.colourTimes[0]);
		switch (this->params.colourModes[0]) {
		case 0:
			a = (int)(this->params.colours[0] * (1.0f - t) + this->params.colours[4] * t);
			b = (int)(this->params.colours[1] * (1.0f - t) + this->params.colours[5] * t);
			c_ = (int)(this->params.colours[2] * (1.0f - t) + this->params.colours[6] * t);
			d = (int)(this->params.colours[3] * (1.0f - t) + this->params.colours[7] * t);
			break;
		case 1:
			a = (int)(Sin(angleOf(t, 90.0f)) * (this->params.colours[4] - this->params.colours[0]) + this->params.colours[0]);
			b = (int)(Sin(angleOf(t, 90.0f)) * (this->params.colours[5] - this->params.colours[1]) + this->params.colours[1]);
			c_ = (int)(Sin(angleOf(t, 90.0f)) * (this->params.colours[6] - this->params.colours[2]) + this->params.colours[2]);
			d = (int)(Sin(angleOf(t, 90.0f)) * (this->params.colours[7] - this->params.colours[3]) + this->params.colours[3]);
			break;
		case 2:
			a = (int)((1.0f - Cos(angleOf(t, 90.0f))) * (this->params.colours[4] - this->params.colours[0]) + this->params.colours[0]);
			b = (int)((1.0f - Cos(angleOf(t, 90.0f))) * (this->params.colours[5] - this->params.colours[1]) + this->params.colours[1]);
			c_ = (int)((1.0f - Cos(angleOf(t, 90.0f))) * (this->params.colours[6] - this->params.colours[2]) + this->params.colours[2]);
			d = (int)((1.0f - Cos(angleOf(t, 90.0f))) * (this->params.colours[7] - this->params.colours[3]) + this->params.colours[3]);
			break;
		}
		colour = ((a << 8 | b) << 8 | c_) << 8 | d;
	} else if (age <= this->params.colourTimes[2]) {
		colour = ((this->params.colours[4] << 8 | this->params.colours[5]) << 8 | this->params.colours[6]) << 8 | this->params.colours[7];
	} else if (age <= this->params.colourTimes[3]) {
		float t = ((float)(age - this->params.colourTimes[2]) + part) / (this->params.colourTimes[3] - this->params.colourTimes[2]);
		switch (this->params.colourModes[1]) {
		case 0:
			a = (int)(this->params.colours[4] * (1.0f - t) + this->params.colours[8] * t);
			b = (int)(this->params.colours[5] * (1.0f - t) + this->params.colours[9] * t);
			c_ = (int)(this->params.colours[6] * (1.0f - t) + this->params.colours[10] * t);
			d = (int)(this->params.colours[7] * (1.0f - t) + this->params.colours[11] * t);
			break;
		case 1:
			a = (int)(Sin(angleOf(t, 90.0f)) * (this->params.colours[8] - this->params.colours[4]) + this->params.colours[4]);
			b = (int)(Sin(angleOf(t, 90.0f)) * (this->params.colours[9] - this->params.colours[5]) + this->params.colours[5]);
			c_ = (int)(Sin(angleOf(t, 90.0f)) * (this->params.colours[10] - this->params.colours[6]) + this->params.colours[6]);
			d = (int)(Sin(angleOf(t, 90.0f)) * (this->params.colours[11] - this->params.colours[7]) + this->params.colours[7]);
			break;
		case 2:
			a = (int)((1.0f - Cos(angleOf(t, 90.0f))) * (this->params.colours[8] - this->params.colours[4]) + this->params.colours[4]);
			b = (int)((1.0f - Cos(angleOf(t, 90.0f))) * (this->params.colours[9] - this->params.colours[5]) + this->params.colours[5]);
			c_ = (int)((1.0f - Cos(angleOf(t, 90.0f))) * (this->params.colours[10] - this->params.colours[6]) + this->params.colours[6]);
			d = (int)((1.0f - Cos(angleOf(t, 90.0f))) * (this->params.colours[11] - this->params.colours[7]) + this->params.colours[7]);
			break;
		}
		colour = ((a << 8 | b) << 8 | c_) << 8 | d;
	} else {
		colour = ((this->params.colours[8] << 8 | this->params.colours[9]) << 8 | this->params.colours[10]) << 8 | this->params.colours[11];
	}
	if (this->distanceFade != 1.0f) {
		colour = ((USHORT)(int)((float)(colour >> 24) * this->distanceFade) << 24) + (colour & 0xFFFFFF);
	}
	return colour;
}

// Address: 0x000619D0
// One axis of a particle's size by its age, plus sizeOffsets: sizes 0, 1 and 2 blended over times[0..3], then back
// to size 0. modes: 0 linear, 1 sine, 2 cosine.
float CParticleSystem::ParticleSize(int index, int axis) {
	float result = 0.0f;
	Particle * particle = this->particles[index];
	// as in ParticleColour
	float part = tickOf(this)->phase;
	int age = particle->age;
	if (part > 0.0f) {
		age++;
		part -= 1.0f;
	}
	if (age <= this->params.sizeTimes[0][axis]) {
		result = this->params.sizes[axis];
	} else if (age <= this->params.sizeTimes[1][axis]) {
		float t = ((float)(age - this->params.sizeTimes[0][axis]) + part) / (this->params.sizeTimes[1][axis] - this->params.sizeTimes[0][axis]);
		switch (this->params.sizeModes[0][axis]) {
		case 0:
			result = (1.0f - t) * this->params.sizes[axis] + t * this->params.sizes[3 + axis];
			break;
		case 1:
			result = (this->params.sizes[3 + axis] - this->params.sizes[axis]) * Sin(angleOf(t, 90.0f)) + this->params.sizes[axis];
			break;
		case 2:
			result = (this->params.sizes[3 + axis] - this->params.sizes[axis]) * (1.0f - Cos(angleOf(t, 90.0f))) + this->params.sizes[axis];
			break;
		}
	} else if (age <= this->params.sizeTimes[2][axis]) {
		result = this->params.sizes[3 + axis];
	} else if (age <= this->params.sizeTimes[3][axis]) {
		float t = ((float)(age - this->params.sizeTimes[2][axis]) + part) / (this->params.sizeTimes[3][axis] - this->params.sizeTimes[2][axis]);
		switch (this->params.sizeModes[1][axis]) {
		case 0:
			result = (1.0f - t) * this->params.sizes[3 + axis] + t * this->params.sizes[6 + axis];
			break;
		case 1:
			result = (this->params.sizes[6 + axis] - this->params.sizes[3 + axis]) * Sin(angleOf(t, 90.0f)) + this->params.sizes[3 + axis];
			break;
		case 2:
			result = (this->params.sizes[6 + axis] - this->params.sizes[3 + axis]) * (1.0f - Cos(angleOf(t, 90.0f))) + this->params.sizes[3 + axis];
			break;
		}
	} else {
		result = this->params.sizes[axis];
	}
	result += this->sizeOffsets[axis + index * 3];
	return result;
}

// Address: 0x00061C10
// Random spawn offset: perpendicular to direction, with a random length within the spawn range, turned about it by a
// random angle (kept in spawnAngle). radialSpawn turns it again about a perpendicular axis. Adds the system's
// position unless localSpace is set.
D3DVECTOR CParticleSystem::RandomSpawnPosition(D3DVECTOR direction) {
	D3DVECTOR result;
	result.x = 0.0f;
	result.y = 0.0f;
	result.z = 0.0f;
	float length = (this->params.spawnRadius - this->params.spawnRange[0]) * g_fRng.get() + this->params.spawnRange[0];
	if (direction.y != 0.0f) {
		float squared = length * length;
		float divisor = direction.y * direction.y;
		result.x = FSqrt(squared * direction.y * direction.y / (divisor + direction.x * direction.x));
		result.z = 0.0f;
		result.y = direction.x / direction.y * result.x * -1.0f;
	} else if (direction.z != 0.0f) {
		float squared = length * length;
		result.x = FSqrt(squared * direction.z * direction.z / (direction.z * direction.z + direction.x * direction.x));
		result.y = 0.0f;
		result.z = direction.x / direction.z * result.x * -1.0f;
	} else if (direction.x != 0.0f) {
		float squared = length * length;
		float divisor = direction.y * direction.y;
		result.y = FSqrt(squared * direction.x * direction.x / (divisor + direction.x * direction.x));
		result.z = 0.0f;
		result.x = direction.y / direction.x * result.y * -1.0f;
	}
	float angle = (this->params.spawnRange[2] - this->params.spawnRange[1]) * g_fRng.get() + this->params.spawnRange[1];
	Quat q;
	q = AxisAngle(direction, angle);
	this->spawnAngle = angle;
	PushIdentityMatrix();
	RotateQuaternion((MGLQUATERNION *)&q);
	TransformNormal(&result.x, &result.x);
	PopMatrix();
	if (this->params.radialSpawn) {
		D3DVECTOR other;
		other = Perpendicular(direction);
		angle = g_fRng.get() * 360.0f;
		q = AxisAngle(other, angle);
		PushIdentityMatrix();
		RotateQuaternion((MGLQUATERNION *)&q);
		TransformNormal(&result.x, &result.x);
		PopMatrix();
	}
	if (this->params.localSpace == 0) {
		result.x = result.x + this->params.position.x;
		result.y = result.y + this->params.position.y;
		result.z = result.z + this->params.position.z;
	}
	return result;
}

// Address: 0x00061F10
// Collects the particles in front of the camera and sorts them far to near
void CParticleSystem::CollectVisible() {
	this->sortCount = 0;
	for (int i = 0; i < (int)this->params.count; i++) {
		Particle * particle = this->particles[i];
		if (particle) {
			D3DVECTOR p = particle->position;
			if (this->params.localSpace == 1) {
				p.x = p.x + this->params.position.x;
				p.y = p.y + this->params.position.y;
				p.z = p.z + this->params.position.z;
			}
			float depth = p.z * this->cameraMatrix[10] + p.y * this->cameraMatrix[6] + p.x * this->cameraMatrix[2] + this->cameraMatrix[14];
			if (!(depth < 0.0f)) {
				this->sortKeys[this->sortCount] = depth;
				this->sortOrder[this->sortCount] = i;
				this->sortCount++;
			}
		}
	}
	if (this->sortCount > 1) {
		Sort(1, 0, this->sortCount - 1);
	}
}

// Address: 0x0005F6B0
// Gives the system its handle and allocates its zeroed arrays, which depend on the kind
void CParticleSystem::Allocate() {
	s_systemsSize += this->memorySize;
	int id = g_systemCounter;
	this->handle = id;
	g_systemCounter = ++id;
	if (id < 0) {
		g_systemCounter = 0;
	}
	this->particles = (Particle * *)operator new(this->params.count * sizeof(Particle *));
	memset(this->particles, 0, this->params.count * sizeof(Particle *));
	this->previousPositions = (D3DVECTOR *)operator new(this->params.count * sizeof(D3DVECTOR));
	memset(this->previousPositions, 0, this->params.count * sizeof(D3DVECTOR));
	this->previousRadii = (float *)operator new(this->params.count * sizeof(float));
	memset(this->previousRadii, 0, this->params.count * sizeof(float));
	switch (this->params.kind) {
	case 0:
		g_pMGameGLInterface->CreateBuffers(0x42, this->params.count, 0, 0, &this->vertexBuffer);
		this->points = (PointVertex *)operator new(this->params.count * sizeof(PointVertex));
		memset(this->points, 0, this->params.count * sizeof(PointVertex));
		break;
	case 1:
		g_pMGameGLInterface->CreateBuffers(0x142, this->params.count * 6, 0, 0, &this->vertexBuffer);
		this->triangleVertices = (TriangleVertex *)operator new(this->params.count * 6 * sizeof(TriangleVertex));
		memset(this->triangleVertices, 0, this->params.count * 6 * sizeof(TriangleVertex));
		break;
	case 2:
		this->quadVertices = (QuadVertex *)operator new(this->params.count * sizeof(QuadVertex));
		memset(this->quadVertices, 0, this->params.count * sizeof(QuadVertex));
		this->quadCorners = (QuadCorner *)operator new(this->params.count * 4 * sizeof(QuadCorner));
		break;
	}
	this->sortKeys = (float *)operator new(this->params.count * sizeof(float));
	memset(this->sortKeys, 0, this->params.count * sizeof(float));
	this->sortOrder = (int *)operator new(this->params.count * sizeof(int));
	memset(this->sortOrder, 0, this->params.count * sizeof(int));
	this->windFactors = (float *)operator new(this->params.count * sizeof(float));
	memset(this->windFactors, 0, this->params.count * sizeof(float));
	this->sizeOffsets = (float *)operator new(this->params.count * sizeof(D3DVECTOR));
	this->baseFrames = (BYTE *)operator new(this->params.count);
	memset(this->baseFrames, 0, this->params.count);
	this->fadeNear = 800.0f * DrawScale();
	this->fadeFar = 1200.0f * DrawScale();
	this->regionHandle = -1;
}

// Address: 0x0005F970
// Copies the settings except the particle count, normalizes the direction, and randomizes emitDuration and startDelay
// by plus or minus half their range
void CParticleSystem::SetParams(ParticleParams params) {
	UINT count = this->params.count;
	this->params = params;
	this->params.count = count;
	vNormalized(&this->params.direction, &this->params.direction);
	this->startPosition = this->params.position;
	if (this->params.emitDuration == -1 || this->params.emitDurationRange == 0) {
		this->emitDuration = this->params.emitDuration;
	} else {
		this->emitDuration = (int)(g_fRng.get() * this->params.emitDurationRange + this->params.emitDuration - (this->params.emitDurationRange >> 1));
		if (this->emitDuration < 1) {
			this->emitDuration = 1;
		}
	}
	if (this->params.startDelayRange != 0) {
		this->startDelay = (int)(g_fRng.get() * (float)(UINT)this->params.startDelayRange + this->params.startDelay - (float)(UINT)this->params.startDelayRange * 0.5f);
		if (this->startDelay < 0) {
			this->startDelay = 0;
		}
	} else {
		this->startDelay = this->params.startDelay;
	}
	for (int i = 0; i < 4; i++) {
		this->rotationSpeed[i] = this->params.rotationSpeed[i];
	}
	for (int i = 0; i < 3; i++) {
		this->directionTurnSpeed[i] = this->params.directionTurnSpeed[i];
	}
}

// Address: 0x0005FAF0
// Sets the four corners of a quad with the texture coordinates of the particle's current frame
void CParticleSystem::SetQuad(int quad, int index) {
	Particle * particle = this->particles[index];
	UINT frameLength = particle->frameLength;
	if (frameLength == 0) {
		frameLength = 1;
	}
	int columns = this->params.frameColumns;
	if (columns == 0) {
		columns = 1;
	}
	int rows = this->params.frameRows;
	if (rows == 0) {
		rows = 1;
	}
	float step = 1.0f / columns;
	BYTE frame;
	if (particle->frameLength == 0) {
		frame = this->baseFrames[index];
	} else {
		frame = particle->age / (int)frameLength + this->baseFrames[index];
		if (this->params.loopFrames != 0) {
			frame = frame % rows;
		} else if (frame >= rows) {
			frame = rows - 1;
		}
	}
	float u = (frame % columns) * step;
	float v = (frame / columns) * step;
	QuadCorner * vertex = this->quadCorners + quad * 4;
	*vertex = g_unitQuad[0];
	vertex->u = u;
	vertex->v = v;
	vertex++;
	*vertex = g_unitQuad[1];
	vertex->u = step + u;
	vertex->v = v;
	vertex++;
	*vertex = g_unitQuad[2];
	vertex->u = u;
	vertex->v = v + step;
	vertex++;
	*vertex = g_unitQuad[3];
	vertex->u = step + u;
	vertex->v = v + step;
}

// Address: 0x0005FC40
// Sets the texture coordinates of the quad's six vertices (kind 1)
void CParticleSystem::SetTriangleUVs(int quad, int index) {
	Particle * particle = this->particles[index];
	UINT frameLength = particle->frameLength;
	if (frameLength == 0) {
		frameLength = 1;
	}
	int columns = this->params.frameColumns;
	if (columns == 0) {
		columns = 1;
	}
	int rows = this->params.frameRows;
	if (rows == 0) {
		rows = 1;
	}
	float step = 1.0f / columns;
	BYTE frame;
	if (particle->frameLength == 0) {
		frame = this->baseFrames[index];
	} else {
		frame = particle->age / (int)frameLength + this->baseFrames[index];
		if (this->params.loopFrames != 0) {
			frame = frame % rows;
		} else if (frame >= rows) {
			frame = rows - 1;
		}
	}
	float u = (frame % columns) * step;
	float v = (frame / columns) * step;
	TriangleVertex * vertex = this->triangleVertices + quad * 6;
	vertex->u = u;
	vertex->v = step + v;
	vertex++;
	vertex->u = u;
	vertex->v = v;
	vertex++;
	vertex->u = u + step;
	vertex->v = v;
	vertex++;
	vertex->u = u;
	vertex->v = step + v;
	vertex++;
	vertex->u = u + step;
	vertex->v = v;
	vertex++;
	vertex->u = u + step;
	vertex->v = step + v;
}

// Address: 0x0005FD70
void CParticleSystem::Exec0Event() {
	if (this->state == 0) {
		this->state = 2;
	}
	this->Exec0Default();
}

// Address: 0x0005FD90
// Only runs for kinds with flag 8
void CParticleSystem::Exec0FreezeCam() {
	if (g_effectKinds[this->effectKind].flags & 8) {
		this->Exec0Default();
	}
}

// Address: 0x0005FDB0
// A unit vector perpendicular to v
D3DVECTOR CParticleSystem::Perpendicular(D3DVECTOR v) {
	D3DVECTOR result;
	result.x = 0.0f;
	result.y = 0.0f;
	result.z = 0.0f;
	if (v.y != 0.0f) {
		result.x = 1.0f;
		result.y = v.x / v.y * -1.0f;
		result.z = 0.0f;
	} else if (v.z != 0.0f) {
		result.y = 0.0f;
		result.x = 1.0f;
		result.z = v.x / v.z * -1.0f;
	} else if (v.x != 0.0f) {
		result.y = 1.0f;
		result.x = v.y / v.x * (result.z * -1.0f); // result.z is still 0 here, so this multiplies by -0.0
		result.z = 0.0f;
	}
	vNormalized(&result, &result);
	return result;
}

// Address: 0x0005FE80
// Sets distanceFade from the camera's xz distance: 1 inside fadeNear, 0 outside fadeFar. Returns 0 when outside.
int CParticleSystem::UpdateDistanceFade() {
	float position[3];
	PushMatrix();
	LoadMatrix(this->cameraMatrix);
	TransformVertex(position, &this->params.position.x);
	PopMatrix();
	float distance = FSqrt(position[0] * position[0] + position[2] * position[2]);
	if (distance > this->fadeFar) {
		this->distanceFade = 0.0f;
		return 0;
	}
	this->drawnSinceUpdate++;
	if (distance <= this->fadeNear) {
		this->distanceFade = 1.0f;
		return 1;
	}
	this->distanceFade = 1.0f - (distance - this->fadeNear) / (this->fadeFar - this->fadeNear);
	return 1;
}

// Address: 0x0005FF50
void CParticleSystem::SetMeshLight() {
	if (this->mesh) {
		D3DVECTOR cameraPosition;
		PushMatrix();
		LoadMatrix(this->cameraMatrix);
		GetTranslate(&cameraPosition.x);
		LoadMatrix(this->inverseRotation);
		TransformNormal(&cameraPosition.x, &cameraPosition.x);
		vProd(&cameraPosition, &cameraPosition, -1.0f);
		PopMatrix();
		this->mesh->stage1Key = TextureKeyForKind(g_effectKinds[this->effectKind].kind);
		this->regionHandle = g_stageRegions.FindRegion(&cameraPosition, this->regionHandle);
		this->mesh->stage1VOffset = g_stageRegions.GetLightValue(&cameraPosition, this->regionHandle);
	}
}

// Address: 0x00060010
// Six vertices of a quad around center from four scaled corner offsets
void CParticleSystem::MakeQuad(TriangleVertex * out, D3DVECTOR * center, D3DVECTOR * corners, float scale, float unused, DWORD colour) {
	TriangleVertex * vertex = out;
	vertex->x = scale * corners[2].x + center->x;
	vertex->y = scale * corners[2].y + center->y;
	vertex->z = scale * corners[2].z + center->z;
	vertex->colour = colour;
	vertex->u = 0.0f;
	vertex->v = 1.0f;
	vertex++;
	vertex->x = scale * corners[0].x + center->x;
	vertex->y = scale * corners[0].y + center->y;
	vertex->z = scale * corners[0].z + center->z;
	vertex->colour = colour;
	vertex->u = 0.0f;
	vertex->v = 0.0f;
	vertex++;
	vertex->x = scale * corners[1].x + center->x;
	vertex->y = scale * corners[1].y + center->y;
	vertex->z = scale * corners[1].z + center->z;
	vertex->colour = colour;
	vertex->u = 1.0f;
	vertex->v = 0.0f;
	vertex++;
	*vertex = vertex[-3];
	vertex++;
	*vertex = vertex[-2];
	vertex++;
	vertex->x = scale * corners[3].x + center->x;
	vertex->y = scale * corners[3].y + center->y;
	vertex->z = scale * corners[3].z + center->z;
	vertex->colour = colour;
	vertex->u = 1.0f;
	vertex->v = 1.0f;
}

// Address: 0x00060120
// Six vertices of a quad around center, with axes[2] and axes[3] as its half diagonals
void CParticleSystem::MakeQuadFromAxes(TriangleVertex * out, D3DVECTOR * center, D3DVECTOR * axes, DWORD colour) {
	TriangleVertex * vertex = out;
	vertex->x = center->x + axes[2].x;
	vertex->y = axes[2].y + center->y;
	vertex->z = center->z + axes[2].z;
	vertex->colour = colour;
	vertex->u = 0.0f;
	vertex->v = 1.0f;
	vertex++;
	vertex->x = center->x - axes[3].x;
	vertex->y = center->y - axes[3].y;
	vertex->z = center->z - axes[3].z;
	vertex->colour = colour;
	vertex->u = 0.0f;
	vertex->v = 0.0f;
	vertex++;
	vertex->x = center->x - axes[2].x;
	vertex->y = center->y - axes[2].y;
	vertex->z = center->z - axes[2].z;
	vertex->colour = colour;
	vertex->u = 1.0f;
	vertex->v = 0.0f;
	vertex++;
	*vertex = vertex[-3];
	vertex++;
	*vertex = vertex[-2];
	vertex++;
	vertex->x = center->x + axes[3].x;
	vertex->y = axes[3].y + center->y;
	vertex->z = axes[3].z + center->z;
	vertex->colour = colour;
	vertex->u = 1.0f;
	vertex->v = 1.0f;
}

// Address: 0x00060200
void CParticleSystem::DrawListEvent(unsigned phase) {
	if (this->state != 1) {
		this->DrawListDefault(phase);
	}
}

// Address: 0x00060220
// Quaternion (w, x, y, z) from an axis and an angle in degrees
Quat CParticleSystem::AxisAngle(D3DVECTOR axis, float angle) {
	Quat q;
	float halfAngle = angle * 0.5f;
	int half = (int)(halfAngle * 182.04445f);
	q.w = Cos(half);
	q.x = Sin(half) * axis.x;
	q.y = Sin(half) * axis.y;
	q.z = Sin(half) * axis.z;
	float scale = 1.0f / FSqrt(q.z * q.z + q.y * q.y + q.x * q.x + q.w * q.w);
	q.w = q.w * scale;
	q.x = q.x * scale;
	q.y = q.y * scale;
	q.z = scale * q.z;
	return q;
}

// Address: 0x00060300
// Finds a wall on the axis that the particle crosses. Returns -1 if it lies in [lo - radius, hi - previousRadius], 1 if
// in [hi + previousRadius, lo + radius], else 0. Its value goes to *out, relative to the system if localSpace is 1.
int CParticleSystem::FindWallHit(int axis, float current, float previous, float * out, float radius, float previousRadius) {
	int i;
	if (this->params.localSpace == 1) {
		current = current + (&this->params.position.x)[axis];
		previous = previous + (&this->params.position.x)[axis];
		for (i = 0; i < this->wallCount; i++) {
			if (axis == this->walls[i].id) {
				*out = this->walls[i].value;
				if (current - radius <= *out && *out <= previous - previousRadius) {
					*out = *out - (&this->params.position.x)[axis];
					return -1;
				}
				if (previous + previousRadius <= *out && *out <= current + radius) {
					*out = *out - (&this->params.position.x)[axis];
					return 1;
				}
			}
		}
	} else {
		for (i = 0; i < this->wallCount; i++) {
			if (axis == this->walls[i].id) {
				*out = this->walls[i].value;
				if (current - radius <= *out && *out <= previous - previousRadius) {
					return -1;
				}
				if (previous + previousRadius <= *out && *out <= current + radius) {
					return 1;
				}
			}
		}
	}
	return 0;
}

// Address: 0x00060470
// Quicksort of sortKeys, moving sortOrder along
void CParticleSystem::Sort(int descending, int low, int high) {
	for (;;) {
		float pivot = (this->sortKeys[low] + this->sortKeys[high]) * 0.5f;
		int i = low;
		int j = high;
		if (low < high) {
			do {
				if (descending == 0) {
					while (this->sortKeys[i] < pivot) {
						i++;
					}
					while (this->sortKeys[j] > pivot) {
						j--;
					}
				} else {
					while (this->sortKeys[i] > pivot) {
						i++;
					}
					while (this->sortKeys[j] < pivot) {
						j--;
					}
				}
				if (i >= j) {
					break;
				}
				float key = this->sortKeys[i];
				int number = this->sortOrder[i];
				this->sortKeys[i] = this->sortKeys[j];
				this->sortOrder[i] = this->sortOrder[j];
				this->sortKeys[j] = key;
				this->sortOrder[j] = number;
				i++;
				j--;
				if (i == j) {
					j++;
				}
			} while (i < j);
		}
		if (low < i - 1) {
			Sort(descending, low, i - 1);
		}
		if (high <= j + 1) {
			return;
		}
		low = j + 1;
	}
}

// Address: 0x000605B0
// Creates the quad buffer that all effects share the first time
CEffectManager::CEffectManager(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int unused) : CActBase(lpParent, ActID, ActFlag) {
	g_lpActMan->GetAction(eACTID_MISSION);
	if (g_effectQuads == NULL) {
		g_drawFactory->CreateQuadBuffer(3000, 3000, 0x100, &g_effectQuads);
	}
	this->waitingForFile = 1;
}

// Address: 0x00060650
CEffectManager::~CEffectManager() {
	if (g_effectQuads) {
		while (g_effectQuads->Release()) {}
		g_effectQuads = NULL;
	}
}

inline void CEffectManager::Exec0Event() {
	this->Exec0Default();
}

// The child system with the handle, or NULL
static inline CParticleSystem * findSystem(CEffectManager * manager, int handle) {
	for (CParticleSystem * system = (CParticleSystem *)manager->m_lpChild; system; system = (CParticleSystem *)system->m_lpSiblingNext) {
		if (system->handle == handle) {
			return system;
		}
	}
	return NULL;
}

// Address: 0x000606C0
// Sets the position of the system and those linked after it, despite the name
void CEffectManager::SetPosition(int handle, D3DVECTOR * position) {
	do {
		CParticleSystem * system = findSystem(this, handle);
		if (!system) {
			return;
		}
		system->params.position.x = position->x;
		system->params.position.y = position->y;
		system->params.position.z = position->z;
		int next = system->linkedHandle;
		if (!next || !findSystem(this, next)) {
			return;
		}
		handle = next;
	} while (true);
}

// Address: 0x00060730
// The same for the direction, which is normalized first
void CEffectManager::SetDirection(int handle, D3DVECTOR * direction) {
	do {
		CParticleSystem * system = findSystem(this, handle);
		if (!system) {
			return;
		}
		vNormalized(direction, direction);
		system->params.direction.x = direction->x;
		system->params.direction.y = direction->y;
		system->params.direction.z = direction->z;
		int next = system->linkedHandle;
		if (!next || !findSystem(this, next)) {
			return;
		}
		handle = next;
	} while (true);
}

// Address: 0x000607B0
void CEffectManager::StopEmission(int handle) {
	do {
		CParticleSystem * system = findSystem(this, handle);
		if (!system) {
			return;
		}
		system->emitDuration = 0;
		int next = system->linkedHandle;
		if (!next || !findSystem(this, next)) {
			return;
		}
		handle = next;
	} while (true);
}

// Address: 0x00060810
// Deletes the system after the one it links to
void CEffectManager::DeleteEffect(int handle) {
	CParticleSystem * system = findSystem(this, handle);
	if (system) {
		int linked = system->linkedHandle;
		if (linked && findSystem(this, linked)) {
			DeleteEffect(linked);
		}
		system->SetDelete(system);
		system->SetDeleteChild(system->m_lpChild);
	}
}

// Address: 0x00060870
// Deletes every system of this effectKind
void CEffectManager::DeleteGroup(int group) {
	CParticleSystem * system = (CParticleSystem *)m_lpChild;
	while (system) {
		CParticleSystem * next = (CParticleSystem *)system->m_lpSiblingNext;
		if (system->effectKind == group) {
			DeleteEffect(system->handle);
		}
		system = next;
	}
}

// Address: 0x000608B0
void CEffectManager::DeleteChildren() {
	for (CParticleSystem * system = (CParticleSystem *)m_lpChild; system; system = (CParticleSystem *)system->m_lpSiblingNext) {
		int handle = system->handle;
		CParticleSystem * found = findSystem(this, handle);
		if (found) {
			int linked = found->linkedHandle;
			if (linked && findSystem(this, linked)) {
				DeleteEffect(linked);
			}
			found->SetDelete(found);
			found->SetDeleteChild(found->m_lpChild);
		}
	}
}

// Address: 0x00060930
void CEffectManager::SetEmissionStopped(int handle, int stopped) {
	do {
		CParticleSystem * system = findSystem(this, handle);
		if (!system) {
			return;
		}
		system->emissionStopped = stopped;
		system->emitElapsed = 0;
		int next = system->linkedHandle;
		if (!next || !findSystem(this, next)) {
			return;
		}
		handle = next;
	} while (true);
}

// Address: 0x000609A0
// TRUE once no system has the handle
int CEffectManager::IsOver(int handle) {
	int over;
	if (findSystem(this, handle)) {
		over = 0;
	} else {
		over = 1;
	}
	g_effectOver = over;
	return over;
}

// Address: 0x000609E0
void CEffectManager::SetBlend(int handle, float factor) {
	do {
		CParticleSystem * system = findSystem(this, handle);
		if (!system) {
			return;
		}
		system->settingsBlend = factor;
		int next = system->linkedHandle;
		if (!next || !findSystem(this, next)) {
			return;
		}
		handle = next;
	} while (true);
}

// Address: 0x00060A40
// Memory a system with these settings uses, with the particle count capped as in the constructor
int CEffectManager::SystemSize(ParticleParams * settings) {
	int n = (settings->trailLength + 1) * settings->life * settings->emitRate;
	n = n / 60 + 1;
	if ((int)settings->count < n) {
		n = settings->count;
	}
	int size = n * (sizeof(Particle *) + sizeof(Particle) + 2 * sizeof(D3DVECTOR) + 3 * sizeof(float) + sizeof(int) + sizeof(BYTE)) + sizeof(CParticleSystem) + settings->trailLength * sizeof(D3DVECTOR);
	switch (settings->kind) {
	case 0:
		size += n * sizeof(PointVertex);
		break;
	case 1:
		size += n * sizeof(TriangleVertex);
		break;
	case 2:
		size += n * (sizeof(QuadVertex) + 4 * sizeof(QuadCorner));
		break;
	}
	return size;
}

// Address: 0x00060AC0
// Waits until one of the six effect files is loaded
void CEffectManager::Exec0Default() {
	g_lpActMan->GetAction(eACTID_MISSION);
	if (this->waitingForFile) {
		UINT id;
		for (id = 0; id <= 5; id++) {
			if (FileCheck(eFILETYPE_EFFECT, id)) {
				break;
			}
		}
		if (id <= 5) {
			this->effectFile = id;
			this->waitingForFile = 0;
		}
	}
}

// Address: 0x00060B10
void __cdecl SetEffectPosition(int handle, D3DVECTOR * position) {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects) {
		effects->SetPosition(handle, position);
	}
}

inline void CEffectManager::Exec0FreezeCam() {
	this->Exec0Default();
}

// Address: 0x00060B40
void __cdecl SetEffectDirection(int handle, D3DVECTOR * direction) {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects) {
		effects->SetDirection(handle, direction);
	}
}

// Address: 0x00060B70
void __cdecl StopEffectEmission(int handle) {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects) {
		effects->StopEmission(handle);
	}
}

// Address: 0x00060BA0
void __cdecl EndEffect(int handle) {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects) {
		effects->DeleteEffect(handle);
	}
}

// Address: 0x00060BD0
// Yaw of a direction in 16-bit angle units, measured from (0, 0, -1)
static int DirectionYaw(D3DVECTOR * direction) {
	D3DVECTOR forward;
	forward.x = 0.0f;
	forward.y = 0.0f;
	forward.z = -1.0f;
	D3DVECTOR flat = *direction;
	flat.y = 0.0f;
	vNormalized(&flat, &flat);
	float dot = vDot(&flat, &forward);
	int angle = ACos(dot);
	if (flat.x > 0.0f) {
		return 0x10000 - angle;
	}
	return angle;
}

// Address: 0x00060C60
void __cdecl EndEffectGroup(int group) {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects) {
		effects->DeleteGroup(group);
	}
}

// Address: 0x00060C90
void __cdecl EndAllEffects() {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects) {
		effects->DeleteChildren();
	}
}

// Address: 0x00062030
// Makes a system from settings (blending to endSettings) as a child of parent, or of this if NULL, along with the
// systems it links to. Kind 7 is made as 9. Returns its handle, or -1 if kind 6 is unavailable or all systems would
// exceed 0x200000 bytes. Kind flags: 1 ages particles out of view, 2 culls by sphere.
int CEffectManager::MakeSystem(int kind, CActBase * parent, ParticleParams * settings, ParticleParams * endSettings, D3DVECTOR * position, D3DVECTOR * direction) {
	if (kind == 6) {
		if ((getMissionFlags5Inverted() & 0x80) == 0) {
			return -1;
		}
	} else if (kind == 7) {
		kind = 9;
	}
	int size = SystemSize(settings);
	if ((UINT)(s_systemsSize + size) > 0x200000) {
		return -1;
	}
	CParticleSystem * system;
	if (parent) {
		system = new CParticleSystem(parent, (eACTID)-1, (eACTFLAG)0x1000, settings, endSettings, size);
	} else {
		system = new CParticleSystem(this, (eACTID)-1, (eACTFLAG)0x1000, settings, endSettings, size);
	}
	system->effectKind = kind;
	if (position) {
		system->params.position.x = position->x;
		system->params.position.y = position->y;
		system->params.position.z = position->z;
	}
	if (direction) {
		system->params.direction.x = direction->x;
		system->params.direction.y = direction->y;
		system->params.direction.z = direction->z;
		vNormalized(&system->params.direction, &system->params.direction);
	}
	system->radius = g_effectKinds[kind].radius;
	if (g_effectKinds[kind].flags & 1) {
		system->agesOutOfView = 1;
	}
	if (g_effectKinds[kind].flags & 2) {
		system->culledBySphere = 1;
	}
	if (settings->next) {
		if (parent) {
			if (endSettings == NULL) {
				system->linkedHandle = MakeSystem(kind, parent, settings->next, NULL, position, direction);
			} else {
				system->linkedHandle = MakeSystem(kind, parent, settings->next, endSettings->next, position, direction);
			}
		} else {
			if (endSettings == NULL) {
				system->linkedHandle = MakeSystem(kind, this, settings->next, NULL, position, direction);
			} else {
				system->linkedHandle = MakeSystem(kind, this, settings->next, endSettings->next, position, direction);
			}
		}
	}
	return system->handle;
}

// Address: 0x00062230
// As MakeSystem for kind 0x84, without a parent, end settings or size check
int CEffectManager::MakeEventSystem(ParticleParams * settings, D3DVECTOR * position, D3DVECTOR * direction) {
	int size = SystemSize(settings);
	CParticleSystem * system = new CParticleSystem(this, (eACTID)-1, (eACTFLAG)0x1000, settings, NULL, size);
	system->effectKind = 0x84;
	if (position) {
		system->params.position.x = position->x;
		system->params.position.y = position->y;
		system->params.position.z = position->z;
	}
	if (direction) {
		D3DVECTOR * out = &system->params.direction;
		out->x = direction->x;
		system->params.direction.y = direction->y;
		system->params.direction.z = direction->z;
		vNormalized(out, out);
	}
	system->radius = g_effectKinds[0x84].radius;
	if (g_effectKinds[0x84].flags & 1) {
		system->agesOutOfView = 1;
	}
	if (g_effectKinds[0x84].flags & 2) {
		system->culledBySphere = 1;
	}
	if (settings->next) {
		system->linkedHandle = MakeEventSystem(settings->next, position, direction);
	}
	return system->handle;
}

// Address: 0x00062360
// Finds the effect manager and makes the system. Returns 0 if there is no manager.
int __cdecl MakeEventEffect(ParticleParams * settings, D3DVECTOR * position, D3DVECTOR * direction) {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (!effects) {
		return 0;
	}
	return effects->MakeEventSystem(settings, position, direction);
}

// Address: 0x00062390
CParticleSystem::~CParticleSystem() {
	for (int i = 0; i < (int)this->params.count; i++) {
		Particle * particle = this->particles[i];
		if (particle) {
			freeParticle(particle);
		}
	}
	if (this->particles) {
		delete this->particles;
	}
	if (this->previousPositions) {
		delete this->previousPositions;
	}
	if (this->previousRadii) {
		delete this->previousRadii;
	}
	if (this->points) {
		delete this->points;
	}
	if (this->quadVertices) {
		delete this->quadVertices;
	}
	if (this->quadCorners) {
		delete this->quadCorners;
	}
	if (this->triangleVertices) {
		delete this->triangleVertices;
	}
	if (this->sortKeys) {
		delete this->sortKeys;
	}
	if (this->sortOrder) {
		delete this->sortOrder;
	}
	if (this->windFactors) {
		delete this->windFactors;
	}
	if (this->sizeOffsets) {
		delete this->sizeOffsets;
	}
	if (this->baseFrames) {
		delete this->baseFrames;
	}
	if (this->vertexBuffer) {
		while (this->vertexBuffer->Release()) {}
	}
	s_systemsSize -= this->memorySize;
}

// Address: 0x00062520
// Makes a particle in the first free slot and returns its index, or -1 if full. Position and direction are random
// around the emitter's direction. Most settings vary by plus or minus half their range.
int CParticleSystem::EmitParticle() {
	int index = 0;
	D3DVECTOR origin;
	origin.x = 0.0f;
	origin.y = 0.0f;
	origin.z = 0.0f;
	D3DVECTOR position;
	position.x = 0.0f;
	position.y = 0.0f;
	position.z = 0.0f;
	for (index = 0; index < this->params.count; index++) {
		if (this->particles[index] == NULL) {
			break;
		}
	}
	if (index >= this->params.count) {
		return -1;
	}
	D3DVECTOR direction = this->params.direction;
	PushIdentityMatrix();
	int angles[3];
	int i = 0;
	do {
		angles[i] = (int)(this->directionTurn[i] * 182.04445f);
		i++;
	} while (i <= 2);
	RotateCoord(angles, 0);
	TransformNormal(&direction.x, &direction.x);
	PopMatrix();
	position = RandomSpawnPosition(direction);
	this->previousPositions[index] = position;
	D3DVECTOR velocity;
	if (this->params.radialSpawn == 0) {
		D3DVECTOR perpendicular;
		perpendicular = Perpendicular(direction);
		Quat q;
		float angle;
		if (this->params.spreadByDistance == 0) {
			angle = g_fRng.get() * this->params.spread * 0.5f;
		} else {
			float dist;
			if (this->params.localSpace == 0) {
				dist = vDist(&position, &this->params.position);
			} else {
				dist = vDist(&position, &origin);
			}
			angle = (this->params.spread * 0.5f) * (dist / this->params.spawnRadius);
		}
		q = AxisAngle(perpendicular, angle);
		PushIdentityMatrix();
		RotateQuaternion((MGLQUATERNION *)&q);
		D3DVECTOR turned;
		TransformNormal(&turned.x, &direction.x);
		PopMatrix();
		if (this->params.spreadByDistance == 0) {
			q = AxisAngle(direction, g_fRng.get() * 360.0f);
		} else {
			q = AxisAngle(direction, this->spawnAngle + 90.0f);
		}
		PushIdentityMatrix();
		RotateQuaternion((MGLQUATERNION *)&q);
		TransformNormal(&velocity.x, &turned.x);
		PopMatrix();
		vNormalized(&velocity, &velocity);
	} else if (this->params.localSpace == 0) {
		vDiff(&velocity, &position, &this->params.position);
		vNormalized(&velocity, &velocity);
	} else {
		velocity = position;
		vNormalized(&velocity, &velocity);
	}
	this->previousRadii[index] = this->params.sizeScale * this->params.sizes[0] * 0.5f;
	for (int i = 0; i < 3; i++) {
		if (this->params.sizeRange[i] != 0.0f) {
			this->sizeOffsets[index * 3 + i] = g_fRng.get() * this->params.sizeRange[i] - this->params.sizeRange[i] * 0.5f;
		} else {
			this->sizeOffsets[index * 3 + i] = 0.0f;
		}
	}
	if (this->params.uniformSize) {
		this->sizeOffsets[index * 3 + 1] = this->sizeOffsets[index * 3];
		this->sizeOffsets[index * 3 + 2] = this->sizeOffsets[index * 3];
	}
	this->particles[index] = new Particle(position, velocity, g_fRng.get() * this->params.speedRange + this->params.speed - this->params.speedRange * 0.5f);
	this->particles[index]->accel = g_fRng.get() * this->params.accelRange + this->params.accel - this->params.accelRange * 0.5f;
	if (this->params.trailLengthRange != 0) {
		this->particles[index]->trailLength = (int)(g_fRng.get() * (float)this->params.trailLengthRange + (float)this->params.trailLength - (float)this->params.trailLengthRange * 0.5f);
		if (this->particles[index]->trailLength < 0) {
			this->particles[index]->trailLength = 0;
		}
	} else {
		this->particles[index]->trailLength = this->params.trailLength;
	}
	if (this->params.trailScaleRange != 0.0f) {
		this->particles[index]->trailScale = g_fRng.get() * this->params.trailScaleRange + this->params.trailScale - this->params.trailScaleRange * 0.5f;
		if (this->particles[index]->trailScale < 0.0f) {
			this->particles[index]->trailScale = 0.0f;
		}
	} else {
		this->particles[index]->trailScale = this->params.trailScale;
	}
	if (this->params.frameLengthRange != 0) {
		this->particles[index]->frameLength = (int)(g_fRng.get() * (float)this->params.frameLengthRange + (float)this->params.frameLength - (float)this->params.frameLengthRange * 0.5f);
	} else {
		this->particles[index]->frameLength = (USHORT)this->params.frameLength;
	}
	if (this->params.inheritMotion > 0.0f) {
		this->particles[index]->velocity.x = this->params.position.x - this->startPosition.x + this->particles[index]->velocity.x;
		this->particles[index]->velocity.y = this->params.position.y - this->startPosition.y + this->particles[index]->velocity.y;
		this->particles[index]->velocity.z = this->params.position.z - this->startPosition.z + this->particles[index]->velocity.z;
	}
	if (this->params.lifeRange != 0) {
		this->particles[index]->life = (int)(g_fRng.get() * (float)this->params.lifeRange + (float)this->params.life - (float)(this->params.lifeRange >> 1));
		if (this->particles[index]->life < 1) {
			this->particles[index]->life = 1;
		}
	} else {
		this->particles[index]->life = this->params.life;
	}
	if (this->particles[index]->trailLength > 0) {
		this->particles[index]->trail = (D3DVECTOR *)operator new(this->particles[index]->trailLength * sizeof(D3DVECTOR));
		for (int i = 0; i < this->particles[index]->trailLength; i++) {
			this->particles[index]->trail[i] = position;
		}
	}
	this->aliveCount++;
	if (this->params.kind == 2 || this->params.kind == 1) {
		if (this->params.randomFrame != 0) {
			USHORT rows = (USHORT)this->params.frameRows;
			g_particleRandom = (USHORT)(int)(g_fRng.get() * (float)rows);
			if (g_particleRandom >= rows) {
				g_particleRandom = rows - 1;
			}
			this->baseFrames[index] = (BYTE)g_particleRandom;
		} else {
			this->baseFrames[index] = 0;
		}
	}
	for (int i = 0; i <= 2; i++) {
		if (this->params.randomAngle != 0) {
			g_particleRandom = (USHORT)(int)(g_fRng.get() * 360.0f);
			if (g_particleRandom >= 0x168) {
				g_particleRandom = 0x167;
			}
			this->particles[index]->angles[i] = (float)g_particleRandom;
		} else {
			this->particles[index]->angles[i] = 0.0f;
		}
	}
	for (int i = 0; i < 3; i++) {
		if (this->params.baseAnglesRange[i] != 0.0f) {
			this->particles[index]->baseAngles[i] = g_fRng.get() * this->params.baseAnglesRange[i] + this->params.baseAngles[i] - this->params.baseAnglesRange[i] * 0.5f;
		} else {
			this->particles[index]->baseAngles[i] = this->params.baseAngles[i];
		}
	}
	for (int i = 0; i < 3; i++) {
		if (this->params.spinRange) {
			this->particles[index]->spin[i] = g_fRng.get() * this->params.spinRange[i] + this->params.spin[i] - this->params.spinRange[i] * 0.5f;
		} else {
			this->particles[index]->spin[i] = this->params.spin[i];
		}
	}
	for (int i = 0; i < 3; i++) {
		if (this->params.spinAccelRange) {
			this->particles[index]->spinAccel[i] = g_fRng.get() * this->params.spinAccelRange[i] + this->params.spinAccel[i] - this->params.spinAccelRange[i] * 0.5f;
		} else {
			this->particles[index]->spinAccel[i] = this->params.spinAccel[i];
		}
	}
	if (this->params.windFactorRange != 0.0f) {
		this->windFactors[index] = g_fRng.get() * this->params.windFactorRange + this->params.windFactor - this->params.windFactorRange * 0.5f;
	} else {
		this->windFactors[index] = this->params.windFactor;
	}
	return index;
}

// Address: 0x00062F50
// Updates the system once the effect files are loaded: advances its own drift, moves, bounces and ages the particles,
// frees the dead ones and makes new ones. Deletes the system when all particles have been made and the last is gone.
void CParticleSystem::Exec0Default() {
	TICK_EVERY(this);
	if (!FileCheck(eFILETYPE_EFFECT, ((CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER))->effectFile)) {
		return;
	}
	if (!FileCheck(eFILETYPE_EFFECT, 6)) {
		return;
	}
	if (this->state == 0) {
		this->state = 1;
	}
	this->mesh = this->params.mesh;
	this->meshFrames = this->params.meshFrames;
	if (this->drawnSinceUpdate == -1) {
		return;
	}
	// The first tick of a frame checks whether the system was drawn (if not it only ages), counts ages, and frees and
	// makes particles. Every tick moves the particles by step, but only if that first tick ran the system.
	ParticleTick * tick = tickOf(this);
	float step = g_step;
	if (this->startDelay > 0) {
		if (g_frame) {
			this->startDelay--;
		}
		return;
	}
	if (g_frame) {
		tick->phase = 0.0f;
		tick->running = 0;
		// make up what the last frame didn't get to, if the tick rate changed
		for (; tick->made < tick->batch; tick->made++) {
			EmitParticle();
		}
		tick->batch = 0;
		tick->made = 0;
		if (this->drawnSinceUpdate == 0) {
			AgeParticles();
			return;
		}
		if (this->enabled == 0) {
			return;
		}
		tick->running = 1;
	} else {
		if (!tick->running) {
			return;
		}
		tick->phase += step;
	}
	if (this->blendsSettings) {
		BlendSettings();
	}
	int k = 0;
	do {
		this->directionTurn[k] = this->directionTurn[k] + this->directionTurnSpeed[k] * step;
		this->directionTurnSpeed[k] = this->params.directionTurnAccel[k] * step + this->directionTurnSpeed[k];
		k++;
	} while (k < 3);
	k = 0;
	do {
		this->rotation[k] = this->rotationSpeed[k] * step + this->rotation[k];
		this->rotationSpeed[k] = this->params.rotationAccel[k] * step + this->rotationSpeed[k];
		k++;
	} while (k < 4);
	float gravity = this->params.gravity * (1.0f / 60.0f);
	// floorFriction is the speed kept per frame
	float floorFriction = step == 1.0f ? this->params.floorFriction : (float)pow((double)this->params.floorFriction, (double)step);
	D3DVECTOR direction;
	for (int i = 0; i < this->params.count; i++) {
		Particle * p = this->particles[i];
		if (p == NULL) {
			continue;
		}
		if (this->meshFrames) {
			p->frame = p->frame + 0.5f * step;
			if (this->params.loopMeshFrames) {
				if (p->frame >= (float)this->meshFrames->frames) {
					p->frame = 0.0f;
				}
			} else {
				float last = (float)this->meshFrames->frames - 1.0f;
				if (p->frame >= last) {
					p->frame = last;
				}
			}
		}
		int j = 0;
		do {
			float * angle = &p->angles[j];
			*angle = p->spin[j] * step + *angle;
			if (*angle >= 360.0f) {
				*angle = *angle - (float)(int)(*angle * (1.0f / 360.0f)) * 360.0f;
			}
			p->spin[j] = p->spinAccel[j] * step + p->spin[j];
			j++;
		} while (j < 3);
		if (p->velocity.x != 0.0f || p->velocity.y != 0.0f || p->velocity.z != 0.0f) {
			direction = p->velocity;
			vNormalized(&direction, &direction);
			p->velocity.x = direction.x * p->accel * step + p->velocity.x;
			p->velocity.y = direction.y * p->accel * step + p->velocity.y;
			p->velocity.z = direction.z * p->accel * step + p->velocity.z;
			if (direction.x * p->velocity.x < 0.0f || direction.y * p->velocity.y < 0.0f || p->velocity.z * direction.z < 0.0f) {
				p->accel = 0.0f;
				p->velocity.z = 0.0f;
				p->velocity.y = 0.0f;
				p->velocity.x = 0.0f;
			}
		}
		p->velocity.y = p->velocity.y - gravity * step;
		// for the walls (previousPositions is for drawing, below)
		D3DVECTOR before = p->position;
		this->previousRadii[i] = p->radius;
		// the trail takes one point per frame
		if (p->trailLength > 0 && g_frame) {
			p->trail[p->trailNext] = p->position;
			p->trailCount++;
			if (p->trailCount > p->trailLength) {
				p->trailCount = (USHORT)p->trailLength;
			}
			p->trailNext++;
			if (p->trailNext >= p->trailLength) {
				p->trailNext = 0;
			}
		}
		float value = ((this->params.kind == 0 ? this->params.sizes[0] : ParticleSize(i, 0)) * 0.5f) * this->params.sizeScale;
		p->radius = value;
		p->position.y = (this->windFactors[i] * this->params.wind[1] + p->velocity.y) * step + p->position.y;
		p->position.x = (this->windFactors[i] * this->params.wind[0] + p->velocity.x) * step + p->position.x;
		p->position.z = (this->windFactors[i] * this->params.wind[2] + p->velocity.z) * step + p->position.z;
		if (this->params.collide) {
			float margin = value + 0.001f;
			if (this->collideY) {
				float hit;
				int side = FindWallHit(1, p->position.y, before.y, &hit, value, this->previousRadii[i]);
				float gap = (before.y - this->previousRadii[i]) - hit;
				if (this->params.floorFriction != 1.0f && gap < 0.01f && gap > -0.01f) {
					p->velocity.x = floorFriction * p->velocity.x;
					p->velocity.z = floorFriction * p->velocity.z;
				}
				if (side == -1) {
					float bounce = -((g_fRng.get() * this->params.bounceRange + this->params.bounce - this->params.bounceRange * 0.5f) * p->velocity.y);
					p->velocity.y = bounce;
					if (bounce < 1.0f && bounce > -1.0f) {
						p->velocity.y = 0.0f;
					}
					p->position.y = hit + margin;
				} else if (side == 1) {
					float bounce = -((g_fRng.get() * this->params.bounceRange + this->params.bounce - this->params.bounceRange * 0.5f) * p->velocity.y);
					p->velocity.y = bounce;
					if (bounce < 1.0f && bounce > -1.0f) {
						p->velocity.y = 0.0f;
					}
					p->position.y = hit - margin;
				}
			}
			if (this->collideX) {
				float hit;
				int side = FindWallHit(0, p->position.x, before.x, &hit, value, this->previousRadii[i]);
				if (side == -1) {
					p->velocity.x = p->velocity.x * -1.0f;
					p->position.x = hit + margin;
				} else if (side == 1) {
					p->velocity.x = p->velocity.x * -1.0f;
					p->position.x = hit - margin;
				}
			}
			if (this->collideZ) {
				float hit;
				int side = FindWallHit(2, p->position.z, before.z, &hit, value, this->previousRadii[i]);
				if (side == -1) {
					p->velocity.z = p->velocity.z * -1.0f;
					p->position.z = hit + margin;
				} else if (side == 1) {
					p->velocity.z = p->velocity.z * -1.0f;
					p->position.z = hit - margin;
				}
			}
		}
		// The draw makes a streak from position minus previousPositions, so scale this tick's move to a full frame
		if (step == 1.0f) {
			this->previousPositions[i] = before;
		} else {
			this->previousPositions[i].x = p->position.x - (p->position.x - before.x) / step;
			this->previousPositions[i].y = p->position.y - (p->position.y - before.y) / step;
			this->previousPositions[i].z = p->position.z - (p->position.z - before.z) / step;
		}
		if (!g_frame) {
			continue;
		}
		p->age++;
		if (p->life >= 0 && p->age >= p->life) {
			if (p->trail) {
				delete p->trail;
			}
			delete p;
			this->particles[i] = NULL;
			this->aliveCount--;
			if ((g_effectKinds[this->effectKind].flags & 4) && this->aliveCount <= 0 && this->emitDuration >= 0 && this->emitElapsed >= this->emitDuration) {
				this->SetDelete(this);
				this->SetDeleteChild(this->m_lpChild);
				return;
			}
		}
	}
	if (!g_frame) {
		// this tick's share of the frame's particles
		int due = (int)ceil((double)((float)tick->batch * (tick->phase + step)) - 0.001);
		if (due > tick->batch) {
			due = tick->batch;
		}
		for (; tick->made < due; tick->made++) {
			EmitParticle();
		}
		return;
	}
	int perSecond = this->params.emitRate;
	if (perSecond > 0 && this->emissionStopped == 0 && (this->emitDuration < 0 || this->emitElapsed < this->emitDuration)) {
		if ((float)perSecond * (1.0f / 60.0f) >= 1.0f) {
			int count = (int)((float)perSecond * (1.0f / 60.0f));
			if (step != 1.0f && this->emitDuration != 1) {
				// Spread the frame's particles over its ticks. Make at least one now, or a system that ends when
				// empty would end here. A system that emits for a single frame makes them all at once to keep a burst
				// together.
				tick->batch = count;
				count = (int)ceil((double)((float)count * step) - 0.001);
				tick->made = count;
			}
			for (; count > 0; count--) {
				EmitParticle();
			}
		} else if (this->emitElapsed % (60 / perSecond) == 0) {
			EmitParticle();
		}
	}
	if ((g_effectKinds[this->effectKind].flags & 4) && this->aliveCount <= 0 && this->emitDuration >= 0 && this->emitElapsed >= this->emitDuration) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		return;
	}
	if (this->emitDuration < 0) {
		this->emitElapsed = this->emitElapsed + 1;
	} else if (this->emitElapsed < this->emitDuration) {
		this->emitElapsed = this->emitElapsed + 1;
	}
	this->age++;
	this->drawnSinceUpdate = 0;
}

// Address: 0x00063760
// Kind 0: draws a point sprite per particle and trail point, sorted far to near. targetBlend blends the position with
// targetPositions[age]. Trails fade along their length.
void CParticleSystem::DrawPointSprites() {
	D3DVECTOR * other = this->targetPositions;
	float * data = NULL;
	int n = 0;
	CollectVisible();
	if (this->sortCount != 0) {
		int s;
		for (s = 0; s < this->sortCount; s++) {
			int index = this->sortOrder[s];
			Particle * p = this->particles[index];
			if (this->targetBlend > 0.0f && this->targetPositions) {
				this->points[n].position.x = other[p->age].x * this->targetBlend + (1.0f - this->targetBlend) * p->position.x;
				this->points[n].position.y = other[p->age].y * this->targetBlend + (1.0f - this->targetBlend) * p->position.y;
				this->points[n].position.z = other[p->age].z * this->targetBlend + (1.0f - this->targetBlend) * p->position.z;
			} else {
				this->points[n].position.x = p->position.x;
				this->points[n].position.y = p->position.y;
				this->points[n].position.z = p->position.z;
			}
			DWORD colour = ParticleColour(index);
			int alpha = colour >> 24;
			this->points[n].colour = colour;
			n++;
			if (n >= this->params.count) {
				break;
			}
			if (p->trailLength != 0) {
				int t = 0;
				if (this->params.trailMode == 0) {
					float stepX = ((p->position.x - this->previousPositions[index].x) * p->trailScale) / (float)this->params.trailLength;
					float stepY = ((p->position.y - this->previousPositions[index].y) * p->trailScale) / (float)this->params.trailLength;
					float stepZ = ((p->position.z - this->previousPositions[index].z) * p->trailScale) / (float)this->params.trailLength;
					if (p->trailLength > 0) {
						do {
							this->points[n].position.x = p->position.x - stepX * (float)(t + 1);
							this->points[n].position.y = p->position.y - stepY * (float)(t + 1);
							this->points[n].position.z = p->position.z - stepZ * (float)(t + 1);
							DWORD faded = ((int)((1.0f - (1.0f - (float)this->params.trailFade * 0.01f) * (float)(t + 1) / p->trailLength) * (float)alpha) << 24) | (colour & 0xFFFFFF);
							this->points[n].colour = faded;
							n++;
							if (n >= this->params.count) {
								break;
							}
							t++;
						} while (t < p->trailLength);
					}
					if (t < this->params.trailLength) {
						break;
					}
				} else {
					if (0 < p->trailLength) {
						do {
							int slot = t + p->trailNext >= p->trailLength ? p->trailNext - p->trailLength + t : t + p->trailNext;
							this->points[n].position.x = p->trail[slot].x;
							this->points[n].position.y = p->trail[slot].y;
							this->points[n].position.z = p->trail[slot].z;
							this->points[n].colour = ((int)((1.0f - (1.0f - (float)this->params.trailFade * 0.01f) * (t + 1) / p->trailLength) * (float)alpha) << 24) | (colour & 0xFFFFFF);
							n++;
							if (n >= this->params.count) {
								break;
							}
							t++;
						} while (t < p->trailLength);
					}
					if (t < this->params.trailLength) {
						break;
					}
				}
			}
		}
		this->vertexBuffer->LockVertices((BYTE * *)&data, 0x20);
		memcpy(data, this->points, n * sizeof(PointVertex));
		this->vertexBuffer->UnlockVertices();
		if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(this->params.textureKey)) {
			g_texIndexPerStage[0] = g_textureSlots.getTexIndex(this->params.textureKey);
			g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(this->params.textureKey));
		}
		g_pMGameGLInterface->setWorldTransform(0, (D3DMATRIX *)-1);
		if (this->params.alignToCamera) {
			MultiMatrix(this->inverseRotation);
		}
		this->vertexBuffer->SelectVertexShader();
		this->vertexBuffer->SetStreamSource(0);
		g_pMGameGLInterface->EnablePointSprites(this->params.sizes[0]);
		this->vertexBuffer->DrawPointList(n);
		g_pMGameGLInterface->DisablePointSprites();
	}
}

// One trail vertex of a kind 2 particle
static inline void setTrailVertex(CParticleSystem * system, int n, D3DVECTOR * point, float width, float height, int angle, DWORD colour) {
	system->quadVertices[n].position.x = point->x;
	system->quadVertices[n].position.y = point->y;
	system->quadVertices[n].position.z = point->z;
	system->quadVertices[n].width = width;
	system->quadVertices[n].height = height;
	system->quadVertices[n].angle = angle;
	system->quadVertices[n].colour = colour;
	system->quadVertices[n].number = n;
}

// Address: 0x00063BA0
// Kind 2: draws a quad per particle and trail point, turned by the system's angle
void CParticleSystem::DrawQuads() {
	D3DVECTOR * other = this->targetPositions;
	D3DVECTOR point;
	CollectVisible();
	int n = 0;
	if (this->sortCount != 0) {
		if (this->params.alignToCamera) {
			MultiMatrix(this->inverseRotation);
		}
		int angles[4];
		int i;
		for (i = 0; i < 4; i++) {
			angles[i] = (int)(this->rotation[i] * 182.04445f);
		}
		RotateCoord(angles, 0);
		Quat q;
		q = AxisAngle(this->params.direction, this->rotation[3]);
		RotateQuaternion((MGLQUATERNION *)&q);
		int s;
		for (s = 0; s < this->sortCount; s++) {
			QuadVertex * vertex = &this->quadVertices[n];
			int index = this->sortOrder[s];
			Particle * p = this->particles[index];
			D3DVECTOR pos;
			if (!(this->targetBlend > 0.0f) || this->targetPositions == NULL) {
				pos.x = p->position.x;
				pos.y = p->position.y;
				pos.z = p->position.z;
			} else {
				float inverse = 1.0f - this->targetBlend;
				D3DVECTOR * target = &other[p->age];
				pos.x = inverse * p->position.x + target->x * this->targetBlend;
				pos.y = inverse * p->position.y + target->y * this->targetBlend;
				pos.z = inverse * p->position.z + target->z * this->targetBlend;
			}
			vertex->position.x = pos.x;
			vertex->position.y = pos.y;
			vertex->position.z = pos.z;
			DWORD colour = ParticleColour(index);
			int alpha = colour >> 24;
			vertex->angle = (int)(p->angles[2] * 182.04445f);
			vertex->width = ParticleSize(index, 0);
			vertex->height = ParticleSize(index, 1);
			vertex->colour = colour;
			vertex->number = n;
			SetQuad(n, index);
			n++;
			if (n >= this->params.count) {
				break;
			}
			if (p->trailLength > 0) {
				DWORD trailColour;
				int t;
				if (this->params.trailMode == 0) {
					float stepX = ((p->position.x - this->previousPositions[index].x) * p->trailScale) / (float)this->params.trailLength;
					float stepY = ((p->position.y - this->previousPositions[index].y) * p->trailScale) / (float)this->params.trailLength;
					float stepZ = ((p->position.z - this->previousPositions[index].z) * p->trailScale) / (float)this->params.trailLength;
					for (t = 0; t < p->trailLength; t++) {
						point.x = pos.x - stepX * (float)(t + 1);
						point.y = pos.y - stepY * (float)(t + 1);
						point.z = pos.z - stepZ * (float)(t + 1);
						trailColour = ((int)((1.0f - (1.0f - (float)this->params.trailFade * 0.01f) * (float)(t + 1) / p->trailLength) * (float)alpha) << 24) | (colour & 0xFFFFFF);
						setTrailVertex(this, n, &point, ParticleSize(index, 0), ParticleSize(index, 1), (int)(p->angles[2] * 182.04445f), trailColour);
						SetQuad(n, index);
						n++;
						if (n >= this->params.count) {
							break;
						}
					}
					if (t < this->params.trailLength) {
						break;
					}
				} else {
					for (t = 0; t < p->trailLength; t++) {
						int slot = t + p->trailNext >= p->trailLength ? p->trailNext - p->trailLength + t : t + p->trailNext;
						D3DVECTOR * from = &p->trail[slot];
						point = *from;
						trailColour = ((int)((1.0f - (1.0f - (float)this->params.trailFade * 0.01f) * (t + 1) / p->trailLength) * (float)alpha) << 24) | (colour & 0xFFFFFF);
						setTrailVertex(this, n, &point, ParticleSize(index, 0), ParticleSize(index, 1), (int)(p->angles[2] * 182.04445f), trailColour);
						SetQuad(n, index);
						n++;
						if (n >= this->params.count) {
							break;
						}
					}
					if (t < this->params.trailLength) {
						break;
					}
				}
			}
		}
		g_effectQuads->RefillCopy((const DWORD *)this->quadCorners, n);
		g_effectQuads->FillQuads((const QuadDesc *)this->quadVertices, n, sizeof(QuadVertex));
		if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(this->params.textureKey)) {
			g_texIndexPerStage[0] = g_textureSlots.getTexIndex(this->params.textureKey);
			g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(this->params.textureKey));
		}
		g_effectQuads->DrawQuads(n);
	}
}

// Address: 0x00064170
// Kind 1: draws two triangles per particle and trail point, facing the camera and turned by the particle's angles[2]
void CParticleSystem::DrawTriangles() {
	float inverse[16];
	Quat q;
	float m[16];
	int angles[4];
	D3DVECTOR corners[4];
	D3DVECTOR t[4];
	D3DVECTOR point;
	CollectVisible();
	int n = 0;
	if (this->sortCount != 0) {
		PushMatrix();
		LoadMatrix(this->cameraMatrix);
		if (this->params.alignToCamera) {
			MultiMatrix(this->inverseRotation);
		}
		int i;
		for (i = 0; i < 4; i++) {
			angles[i] = (int)(this->rotation[i] * 182.04445f);
		}
		RotateCoord(angles, 0);
		q = AxisAngle(this->params.direction, this->rotation[3]);
		RotateQuaternion((MGLQUATERNION *)&q);
		StoreMatrix(m);
		if (m[0] <= 0.001f && m[0] >= 0.0f) {
			m[0] = 0.001f;
		} else if (m[0] >= -0.001f && m[0] <= 0.0f) {
			m[0] = -0.001f;
		}
		if (m[5] <= 0.001f && m[5] >= 0.0f) {
			m[5] = 0.001f;
		} else if (m[5] >= -0.001f && m[5] <= 0.0f) {
			m[5] = -0.001f;
		}
		if (m[10] <= 0.001f && m[10] >= 0.0f) {
			m[10] = 0.001f;
		} else if (m[10] >= -0.001f && m[10] <= 0.0f) {
			m[10] = -0.001f;
		}
		LoadMatrix(m);
		InverseMatrix();
		StoreMatrix(inverse);
		TransformNormal(&t[0].x, &g_unitQuadOffsets[0].x);
		TransformNormal(&t[1].x, &g_unitQuadOffsets[1].x);
		TransformNormal(&t[2].x, &g_unitQuadOffsets[2].x);
		TransformNormal(&t[3].x, &g_unitQuadOffsets[3].x);
		PopMatrix();
		corners[0] = t[0];
		corners[1] = t[1];
		corners[2] = t[2];
		corners[3] = t[3];
		if (this->params.alignToCamera) {
			MultiMatrix(this->inverseRotation);
		}
		PushMatrix();
		int s;
		for (s = 0; s < this->sortCount; s++) {
			int index = this->sortOrder[s];
			Particle * p = this->particles[index];
			DWORD colour = ParticleColour(index);
			DWORD alpha = colour >> 24;
			float size[3]; // only two are used
			i = 0;
			do {
				size[i] = ParticleSize(index, i);
				i++;
			} while (i <= 1);
			if (p->angles[2] != 0.0f) {
				LoadMatrix(inverse);
				RotateZ((int)(p->angles[2] * 182.04445f));
				ScaleX(size[0]);
				ScaleY(size[1]);
				TransformNormal(&corners[2].x, &g_unitQuadOffsets[2].x);
				TransformNormal(&corners[3].x, &g_unitQuadOffsets[3].x);
				MakeQuadFromAxes(this->triangleVertices + n * 6, &p->position, corners, colour);
			} else {
				MakeQuad(this->triangleVertices + n * 6, &p->position, t, size[0], size[1], colour);
			}
			if (this->params.frameColumns) {
				SetTriangleUVs(n, index);
			}
			n++;
			if (n >= this->params.count) {
				break;
			}
			if (p->trailLength != 0) {
				int j;
				if (this->params.trailMode == 0) {
					j = 0;
					float stepX = ((p->position.x - this->previousPositions[index].x) * p->trailScale) / (float)this->params.trailLength;
					float stepY = ((p->position.y - this->previousPositions[index].y) * p->trailScale) / (float)this->params.trailLength;
					float stepZ = ((p->position.z - this->previousPositions[index].z) * p->trailScale) / (float)this->params.trailLength;
					if (p->trailLength > 0) {
						do {
							point.x = p->position.x - stepX * (float)(j + 1);
							point.y = p->position.y - stepY * (float)(j + 1);
							point.z = p->position.z - stepZ * (float)(j + 1);
							DWORD faded = ((int)((1.0f - (1.0f - (float)this->params.trailFade * 0.01f) * (float)(j + 1) / p->trailLength) * (float)alpha) << 24) | (colour & 0xFFFFFF);
							if (p->angles[2] != 0.0f) {
								MakeQuadFromAxes(this->triangleVertices + n * 6, &point, corners, faded);
							} else {
								MakeQuad(this->triangleVertices + n * 6, &point, t, size[0], size[1], faded);
							}
							if (this->params.frameColumns) {
								SetTriangleUVs(n, index);
							}
							n++;
							if (n >= this->params.count) {
								break;
							}
							j++;
						} while (j < p->trailLength);
					}
					if (j < p->trailLength) {
						break;
					}
				} else {
					j = 0;
					if (p->trailLength > 0) {
						do {
							int slot = j + p->trailNext >= p->trailLength ? p->trailNext - p->trailLength + j : j + p->trailNext;
							point = p->trail[slot];
							DWORD faded = ((int)((1.0f - (1.0f - (float)this->params.trailFade * 0.01f) * (j + 1) / p->trailLength) * (float)alpha) << 24) | (colour & 0xFFFFFF);
							if (p->angles[2] != 0.0f) {
								MakeQuadFromAxes(this->triangleVertices + n * 6, &point, corners, faded);
							} else {
								MakeQuad(this->triangleVertices + n * 6, &point, t, size[0], size[1], faded);
							}
							if (this->params.frameColumns) {
								SetTriangleUVs(n, index);
							}
							n++;
							if (n >= this->params.count) {
								break;
							}
							j++;
						} while (j < p->trailLength);
					}
					if (j < p->trailLength) {
						break;
					}
				}
			}
		}
		PopMatrix();
		float * data;
		this->vertexBuffer->LockVertices((BYTE * *)&data, 0x20);
		memcpy(data, this->triangleVertices, n * 6 * sizeof(TriangleVertex));
		this->vertexBuffer->UnlockVertices();
		if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(this->params.textureKey)) {
			g_texIndexPerStage[0] = g_textureSlots.getTexIndex(this->params.textureKey);
			g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(this->params.textureKey));
		}
		g_pMGameGLInterface->setWorldTransform(0, (D3DMATRIX *)-1);
		this->vertexBuffer->SelectVertexShader();
		this->vertexBuffer->SetStreamSource(0);
		this->vertexBuffer->DrawTriangleList(n * 2);
	}
}

// Address: 0x00251DC8
// Scratch normal for CreateEffectTurned
static D3DVECTOR s_effectDirection = {0};

// Address: 0x00251DD4
// The last result of IsOver
int g_effectOver = 0;

// Address: 0x000649D0
// Kind 3: draws a mesh per particle and trail point. The trail counter is also used by the size loop, so the trail
// advances by 4 and short trails end the drawing (original bug).
void CParticleSystem::DrawMeshes() {
	D3DVECTOR flat;
	g_lpActMan->GetAction(eACTID_FILEMANAGER);
	CollectVisible();
	if (this->sortCount != 0) {
		this->mesh->flags &= ~8;
		if (this->params.meshFlags) {
			if (g_lighting != 1) {
				g_lighting = 1;
				g_pMGameGLInterface->setLighting(TRUE);
			}
		} else if (g_lighting != 0) {
			g_lighting = 0;
			g_pMGameGLInterface->setLighting(FALSE);
		}
		int n = 0;
		int s;
		for (s = 0; s < this->sortCount; s++) {
			int index = this->sortOrder[s];
			Particle * p = this->particles[index];
			DWORD colour = ParticleColour(index);
			this->mesh->alphaOverride = (float)(int)(colour >> 24) * 0.003921569f;
			PushMatrix();
			if (this->params.alignToCamera) {
				MultiMatrix(this->inverseRotation);
			}
			TranslateCoord(&p->position.x);
			if (this->params.facing == 1 && this->params.alignToCamera == 0) {
				MultiMatrix(this->inverseRotation);
			}
			if (this->params.facing == 2) {
				D3DVECTOR * direction = &p->direction;
				p->yaw = DirectionYaw(direction);
				flat.x = direction->x;
				flat.y = direction->y;
				flat.z = direction->z;
				vNormalized(&flat, &flat);
				p->pitch = ASin(flat.y);
				RotateY(p->yaw);
				RotateX(p->pitch);
			}
			int angles[3];
			angles[0] = (int)(p->baseAngles[0] * 182.04445f);
			angles[1] = (int)(p->baseAngles[1] * 182.04445f);
			angles[2] = (int)(p->baseAngles[2] * 182.04445f);
			RotateCoord(angles, 0);
			angles[0] = (int)(p->angles[0] * 182.04445f);
			angles[1] = (int)(p->angles[1] * 182.04445f);
			angles[2] = (int)(p->angles[2] * 182.04445f);
			RotateCoord(angles, 0);
			float size[3];
			int i = 0;
			do {
				size[i] = ParticleSize(index, i);
				i++;
			} while (i <= 2);
			ScaleCoord(size);
			if (this->meshFrames == NULL) {
				this->mesh->Draw(NULL, 0.0f);
			} else {
				this->mesh->Draw(this->meshFrames, p->frame);
			}
			PopMatrix();
			n++;
			if (n >= this->params.count) {
				return;
			}
			if (p->trailLength != 0) {
				float stepX = ((p->position.x - this->previousPositions[index].x) * p->trailScale) / (float)this->params.trailLength;
				float stepY = ((p->position.y - this->previousPositions[index].y) * p->trailScale) / (float)this->params.trailLength;
				float stepZ = ((p->position.z - this->previousPositions[index].z) * p->trailScale) / (float)this->params.trailLength;
				i = 0;
				if (p->trailLength > 0) {
					do {
						i++;
						D3DVECTOR point;
						point.x = p->position.x - stepX * (float)i;
						point.y = p->position.y - stepY * (float)i;
						point.z = p->position.z - stepZ * (float)i;
						PushMatrix();
						TranslateCoord(&point.x);
						if (this->params.facing == 1 && this->params.alignToCamera == 0) {
							MultiMatrix(this->inverseRotation);
						}
						if (this->params.facing == 2) {
							D3DVECTOR * direction = &p->direction;
							p->yaw = DirectionYaw(direction);
							flat.x = direction->x;
							flat.y = direction->y;
							flat.z = direction->z;
							vNormalized(&flat, &flat);
							p->pitch = ASin(flat.y);
							RotateY(p->yaw);
							RotateX(p->pitch);
						}
						angles[0] = (int)(p->baseAngles[0] * 182.04445f);
						angles[1] = (int)(p->baseAngles[1] * 182.04445f);
						angles[2] = (int)(p->baseAngles[2] * 182.04445f);
						RotateCoord(angles, 0);
						angles[0] = (int)(p->angles[0] * 182.04445f);
						angles[1] = (int)(p->angles[1] * 182.04445f);
						angles[2] = (int)(p->angles[2] * 182.04445f);
						RotateCoord(angles, 0);
						i = 0;
						do {
							size[i] = ParticleSize(index, i);
							i++;
						} while (i <= 2);
						ScaleCoord(size);
						if (this->meshFrames == NULL) {
							this->mesh->Draw(NULL, 0.0f);
						} else {
							this->mesh->Draw(this->meshFrames, p->frame);
						}
						PopMatrix();
						n++;
						if (n >= this->params.count) {
							break;
						}
						i++;
					} while (i < p->trailLength);
				}
				if (i < p->trailLength) {
					return;
				}
			}
		}
	}
}

// Address: 0x00064E30
// Draws the system by its kind, or counts down startDelay first. Passes 2, 7 and 12 don't draw. culledBySphere
// systems are skipped when their sphere is out of view.
void CParticleSystem::DrawListDefault(unsigned phase) {
	D3DVECTOR4 sphere;
	Quat q;
	int angles[4];
	if (this->startDelay > 0) {
		{ extern BOOL g_draw60; if (g_draw60) this->startDelay--; }
		return;
	}
	StoreMatrix(this->cameraMatrix);
	PushMatrix();
	InverseMatrix();
	StoreMatrix(this->inverseRotation);
	this->inverseRotation[14] = 0.0f;
	this->inverseRotation[13] = 0.0f;
	this->inverseRotation[12] = 0.0f;
	PopMatrix();
	if (phase == 2 || phase == 7 || phase == 0xC) {
		this->m_fZ = 0.0f;
		SetMeshLight();
		return;
	}
	if (this->culledBySphere != 0) {
		TransformVertex(&sphere.x, &this->params.position.x);
		sphere.w = this->radius;
		if (g_pMGameGLInterface->SphereVisibility(&sphere) == 0) {
			return;
		}
	}
	this->drawnSinceUpdate++;
	if (UpdateDistanceFade() == 0) {
		return;
	}
	if (this->aliveCount <= 0) {
		return;
	}
	if (this->enabled == 0) {
		return;
	}
	if (g_alphaBlendEnabled != 1) {
		g_alphaBlendEnabled = 1;
		g_pMGameGLInterface->setAlphaBlendEnabled(TRUE);
	}
	this->savedFogEnable = g_fogEnable;
	if (g_fogEnable != FALSE) {
		g_fogEnable = FALSE;
		g_pMGameGLInterface->setFogEnable(FALSE);
	}
	g_pMGameGLInterface->SetBlendFunc(g_blendFactors[this->params.blendMode][0], g_blendFactors[this->params.blendMode][1]);
	g_pMGameGLInterface->SetDepthWriteEnable(FALSE);
	PushMatrix();
	if (this->params.localSpace == 1) {
		TranslateCoord(&this->params.position.x);
	}
	angles[0] = (int)(this->rotation[0] * 182.04445f);
	angles[1] = (int)(this->rotation[1] * 182.04445f);
	angles[2] = (int)(this->rotation[2] * 182.04445f);
	angles[3] = (int)(this->rotation[3] * 182.04445f);
	RotateCoord(angles, 0);
	q = AxisAngle(this->params.direction, this->rotation[3]);
	RotateQuaternion((MGLQUATERNION *)&q);
	switch (this->params.kind) {
	case 0:
		g_pMGameGLInterface->SetCullMode(0);
		if (g_lighting != 0) {
			g_lighting = 0;
			g_pMGameGLInterface->setLighting(FALSE);
		}
		DrawPointSprites();
		g_pMGameGLInterface->SetCullMode(1);
		break;
	case 1:
		if (g_lighting != 0) {
			g_lighting = 0;
			g_pMGameGLInterface->setLighting(FALSE);
		}
		DrawTriangles();
		break;
	case 3:
		if (this->params.meshFlags & 2) {
			g_pMGameGLInterface->SetCullMode(0);
		} else {
			g_pMGameGLInterface->SetCullMode(1);
		}
		DrawMeshes();
		if (this->params.meshFlags & 2) {
			g_pMGameGLInterface->SetCullMode(1);
		}
		break;
	case 2:
		g_pMGameGLInterface->SetCullMode(0);
		if (g_lighting != 0) {
			g_lighting = 0;
			g_pMGameGLInterface->setLighting(FALSE);
		}
		DrawQuads();
		g_pMGameGLInterface->SetCullMode(1);
		break;
	}
	PopMatrix();
	g_pMGameGLInterface->SetDepthWriteEnable(TRUE);
	g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
	if (g_fogEnable != this->savedFogEnable) {
		g_fogEnable = this->savedFogEnable;
		g_pMGameGLInterface->setFogEnable(this->savedFogEnable);
	}
}

// Address: 0x000651E0
// Makes an effect kind from its g_effectKinds settings as a child of this action. Kind 7 is made as 9. Returns its
// handle, or -1 if the kind has no settings, kind 6 is unavailable or all systems would exceed 0x200000 bytes.
int CEffectManager::CreateEffect(int kind, D3DVECTOR * position, D3DVECTOR * direction) {
	ParticleParams * settings = g_effectKinds[kind].settings;
	ParticleParams * endSettings = g_effectKinds[kind].endSettings;
	if (kind >= 0x84) {
		return -1;
	}
	if (settings == NULL) {
		return -1;
	}
	if (kind == 6) {
		if ((getMissionFlags5Inverted() & 0x80) == 0) {
			return -1;
		}
	}
	int size = SystemSize(settings);
	if ((UINT)(s_systemsSize + size) > 0x200000) {
		return -1;
	}
	if (kind == 7) {
		kind = 9;
	}
	CParticleSystem * system = new CParticleSystem(this, (eACTID)-1, (eACTFLAG)0x1000, settings, endSettings, size);
	system->effectKind = kind;
	if (position) {
		system->params.position = *position;
	} else {
		memset(&system->params.position, 0, sizeof(D3DVECTOR));
	}
	if (direction) {
		system->params.direction = *direction;
		vNormalized(&system->params.direction, &system->params.direction);
	} else {
		memset(&system->params.direction, 0, sizeof(D3DVECTOR));
		system->params.direction.y = 1.0f;
	}
	system->radius = g_effectKinds[kind].radius;
	if (g_effectKinds[kind].flags & 1) {
		system->agesOutOfView = 1;
	}
	if (g_effectKinds[kind].flags & 2) {
		system->culledBySphere = 1;
	}
	if (settings->next) {
		if (endSettings == NULL) {
			system->linkedHandle = MakeSystem(kind, NULL, settings->next, NULL, position, direction);
		} else {
			system->linkedHandle = MakeSystem(kind, NULL, settings->next, endSettings->next, position, direction);
		}
	}
	return system->handle;
}

// Address: 0x000653D0
// As CreateEffect, with the action id as the parent and madeOnAction set
int CEffectManager::CreateEffectOn(eACTID id, int kind, D3DVECTOR * position, D3DVECTOR * direction) {
	ParticleParams * settings = g_effectKinds[kind].settings;
	ParticleParams * endSettings = g_effectKinds[kind].endSettings;
	if (kind >= 0x84 || settings == NULL) {
		return -1;
	}
	if (kind == 6) {
		if ((getMissionFlags5Inverted() & 0x80) == 0) {
			return -1;
		}
	} else if (kind == 7) {
		kind = 9;
	}
	int size = SystemSize(settings);
	if ((UINT)(s_systemsSize + size) > 0x200000) {
		return -1;
	}
	CParticleSystem * system = new CParticleSystem(this, id, (eACTFLAG)0x1000, settings, endSettings, size);
	CActBase * parent = g_lpActMan->GetAction(id);
	system->effectKind = kind;
	system->madeOnAction = 1;
	if (position) {
		system->params.position = *position;
	} else {
		memset(&system->params.position, 0, sizeof(D3DVECTOR));
	}
	if (direction) {
		system->params.direction = *direction;
		vNormalized(&system->params.direction, &system->params.direction);
	} else {
		memset(&system->params.direction, 0, sizeof(D3DVECTOR));
		system->params.direction.y = 1.0f;
	}
	system->radius = g_effectKinds[kind].radius;
	if (g_effectKinds[kind].flags & 1) {
		system->agesOutOfView = 1;
	}
	if (g_effectKinds[kind].flags & 2) {
		system->culledBySphere = 1;
	}
	if (settings->next) {
		if (endSettings == NULL) {
			system->linkedHandle = MakeSystem(kind, parent, settings->next, NULL, position, direction);
		} else {
			system->linkedHandle = MakeSystem(kind, parent, settings->next, endSettings->next, position, direction);
		}
	}
	return system->handle;
}

// Address: 0x000655D0
// As CreateEffectOn, with the kind's normal turned by angles
int CEffectManager::CreateEffectTurned(eACTID id, int kind, D3DVECTOR * position, int * angles) {
	if (g_effectKinds[kind].settings == NULL) {
		return -1;
	}
	PushMatrix();
	IdentityMatrix();
	RotateCoord(angles, 0);
	TransformNormal(&s_effectDirection.x, &g_effectKinds[kind].settings->direction.x);
	PopMatrix();
	return CreateEffectOn(id, kind, position, &s_effectDirection);
}

// Address: 0x00065640
// Makes an effect without a parent action
int __cdecl MakeEffect(int kind, D3DVECTOR * position, int * angles) {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (!effects) {
		return 0;
	}
	return effects->CreateEffectTurned((eACTID)-1, kind, position, angles);
}

// Address: 0x00065670
// Makes an effect with the action id as its parent
int __cdecl MakeEffectOn(eACTID id, int kind, D3DVECTOR * position, int * angles) {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (!effects) {
		return 0;
	}
	return effects->CreateEffectTurned(id, kind, position, angles);
}

static inline float blend(float t, float start, float end) {
	return (1.0f - t) * start + t * end;
}
static inline int blendInt(float t, int start, int end) {
	return (int)(start * (1.0f - t) + end * t);
}

// 16-bit angle of t (0 to 1) times range degrees
static inline int angleOf(float t, float range) {
	float degrees = t * range;
	return (int)(degrees * 182.04445f);
}

// Frees a particle and its trail
static inline void freeParticle(Particle * particle) {
	if (particle->trail) {
		delete particle->trail;
	}
	delete particle;
}

extern const UINT g_blendFactors[3][2];
// Address: 0x001CAF90
const UINT g_blendFactors[3][2] = { { 0x302, 0x303 }, { 0x302, 1 }, { 0x306, 0 } };

// Address: 0x001CAFA8
const QuadCorner g_unitQuad[4] = {
	{ -0.5f, 0.5f, 0.0f, 0.0f, 0.0f },
	{ 0.5f, 0.5f, 0.0f, 1.0f, 0.0f },
	{ -0.5f, -0.5f, 0.0f, 0.0f, 1.0f },
	{ 0.5f, -0.5f, 0.0f, 1.0f, 1.0f }
};

// A place of an effect, in lists that end with -1; no code reads them
struct UnusedEffectPlacement {
	int   kind;
	float unused_0x04[3];
	float unused_0x10[3];
	float unused_0x1C[3];
};

// Address: 0x001FA1D8
int g_unusedEffectParams[4] = {
	1, 0, 0, 0
};

// Address: 0x001FA1E8
EffectKind g_effectKinds[133] = {
	{ 0, 1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 2, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 3, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 3, 0, { 0, 0, 0 }, 0.25f },
	{ 4, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 5, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 6, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 7, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 3, 0, { 0, 0, 0 }, 0.25f },
	{ 8, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 1, 0, { 0, 0, 0 }, 0.25f },
	{ 9, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0xa, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0xb, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 3, 0, { 0, 0, 0 }, 0.25f },
	{ 0xc, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 3, 0, { 0, 0, 0 }, 0.25f },
	{ 0xd, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0xe, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0xf, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x10, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x11, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x12, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x13, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x14, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x15, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x16, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x17, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 0xf, 0, { 0, 0, 0 }, 0.25f },
	{ 0x18, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x19, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 1, { 0, 0, 0 }, 0.05f },
	{ 0x1a, 0x1b, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 1, { 0, 0, 0 }, 0.05f },
	{ 0x1c, 0x1d, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 1, { 0, 0, 0 }, 0.05f },
	{ 0x1e, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x1f, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x20, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x21, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x22, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x23, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x24, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x25, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x26, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x27, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x28, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x29, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x2a, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x2b, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x2c, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x2d, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x2e, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x2f, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x30, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x31, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x32, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x47, 0x46, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x49, 0x47, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x4a, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x33, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x34, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x35, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x36, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x37, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x38, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x39, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x3a, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x3b, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x3c, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x3d, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x3e, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x3f, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x40, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x41, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x42, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x43, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x44, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x45, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x4b, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x4c, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x4d, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x4e, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x4f, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x50, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x51, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x52, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x53, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x54, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x55, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x56, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x57, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x58, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x59, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x5a, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x5b, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x5c, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x5d, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x5e, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x5f, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x60, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x61, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x62, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x63, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x64, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x65, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x66, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x67, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x68, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x69, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x6a, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x6b, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x6c, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x6d, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x6e, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x6f, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x70, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x71, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 1, { 0, 0, 0 }, 0.05f },
	{ 0x72, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 1, { 0, 0, 0 }, 0.05f },
	{ 0x73, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 1, { 0, 0, 0 }, 0.05f },
	{ 0x74, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x75, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x76, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x77, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x78, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x79, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x7a, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x7b, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x7c, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x7d, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x7e, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x7f, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 7, 0, { 0, 0, 0 }, 0.25f },
	{ 0x80, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x81, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x82, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x83, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x84, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x85, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x86, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x87, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ 0x88, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 5, 0, { 0, 0, 0 }, 0.25f },
	{ -1, -1, 0, 0, 1, g_unusedEffectParams, 10.0f, 1, 0, { 0, 0, 0 }, 0.25f }
};

// Address: 0x001FB6B0
UnusedEffectPlacement g_unusedEffectPlacements[7] = {
	{ 96, { 1954.6401f, -923.712f, -1462.9868f }, { -1.400007f, 1.4f, -1.4f }, { -45.00001f, -35.725006f, 0.0f } },
	{ 96, { 3354.3484f, -1039.923f, 274.5505f }, { 1.400007f, 1.4f, 0.0f }, { -60.000008f, -47.555508f, 0.0f } },
	{ 96, { 2493.7563f, -814.18396f, -901.2685f }, { 1.400007f, 1.4f, 0.0f }, { -45.000008f, 11.275002f, 0.0f } },
	{ 96, { 2998.2446f, -1087.8807f, -1411.0687f }, { -1.400007f, 1.4f, 0.5f }, { 0.0f, 0.0f, 0.0f } },
	{ 96, { 3003.0566f, -1062.7803f, -1313.6753f }, { -1.400007f, 1.4f, 0.0f }, { 30.000004f, 44.117733f, 0.0f } },
	{ 96, { 1271.3195f, -645.5798f, -2150.3418f }, { 7e-06f, 1.4f, 1.4f }, { 40.000008f, 95.112144f, 0.0f } },
	{ -1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } }
};

// Address: 0x001FB7C8
UnusedEffectPlacement * g_unusedEffectPlacementLists[2] = { g_unusedEffectPlacements, g_unusedEffectPlacements };

// Address: 0x001FB7D0
int g_systemCounter = 1;

// Address: 0x001FB7D4
D3DVECTOR g_unitQuadOffsets[4] = { { -0.5f, 0.5f, 0.0f }, { 0.5f, 0.5f, 0.0f }, { -0.5f, -0.5f, 0.0f }, { 0.5f, -0.5f, 0.0f } };
