/* JSRF Decompilation: JSRF/Musashi.hpp
Types of the object at 0x0005F180: CMusashi, the graphics
and input host (Musashi.cpp), and the particle system behind it
(CParticleSystem.cpp).
CMusashi is declared in CMusashi.hpp.
*/

#ifndef MUSASHI_HPP
#define MUSASHI_HPP

#include <string.h>
#include "Mission/RacePathManager.hpp" // CRumble (rumble player), g_fogEnable
#include "Core/CBatchBuffer.hpp" // g_textureOps, g_texIndexPerStage
#include "Effect/EffectView.hpp" // g_effectKinds
#include "../MUSASHI/MMath.hpp"
#include "../MUSASHI/MMatrix.hpp"
#include "Effect/CEffectManager.hpp"

#include "../MUSASHI/MGLCLASS.hpp"

// The buffer of quads at g_effectQuads (CDrawFactory::CreateQuadBuffer makes it)
#include "../MUSASHI/CQuadBuffer.hpp"

#include "../MUSASHI/CSoundManager.hpp"
extern ISoundSystem * g_soundCOM_MAYBE;
HRESULT StartADX();
HRESULT __stdcall CreateSoundSystem(DWORD window, IUnknown * * out, IUnknown * outer);
int ShutdownAdx();

HRESULT __stdcall MGameGLCreate(CMGameGL * * out);
HRESULT __stdcall MGameGL_Initialize(MGLCLASS * settings, CMGameGL * * out);
HRESULT __stdcall CreateDrawFactory(CMGameGL * gameGL, CDrawFactory * * out);

void __fastcall RotateCoord(int * angles, int ignored);

// XAPI

// The font of the debug text (CMGameGLFont, MUSASHI/MGameGL.hpp)
#include "../MUSASHI/CMGameGLFont.hpp"

struct CQuadBatch;
extern CQuadBatch * g_quadBatch;
// The gamma ramp object
#include "../MUSASHI/GraphicsCOMChild.hpp"

// The buffer object createBuffer makes into CMusashi + 0x598 (COM style):
// slot 4 maps it, slot 5 unmaps
#include "../MUSASHI/CVertexBuffer.hpp"

// The input manager and its devices
#include "../MUSASHI/ControllerCOM_MAYBEInterface.hpp"
extern IInputManager * g_inputManager;
#include "Input/PadState.hpp"

// A vertex of kind 2 (0x20 bytes)
struct QuadVertex {
	D3DVECTOR position;
	int       angle;
	DWORD     colour;
	int       number;     // the index of the quad in the buffer
	float     width;
	float     height;
};

// Set to 0 while ReadControllers reads the controllers anew and to 1 when it had
// to make the manager again (g_texIndex + 0x50)
extern int g_controllerReconnected_MAYBE;

// The system after CMusashi ////////////////////////////////////////////////////

// A quad of the system: four vertices of position and texture coordinates
struct QuadCorner {
	float x;
	float y;
	float z;
	float u;
	float v;
};
// The corners of the unit quad (0x001CAFA8: (-0.5, 0.5), (0.5, 0.5), (-0.5,
// -0.5), (0.5, -0.5) with the texture coordinates (0,0), (1,0), (0,1), (1,1));
// the copy in the quad buffer gets its texture coordinates from the frame
extern const QuadCorner g_unitQuad[4];

// A point of kind 0 (0x10 bytes): position and colour
struct PointVertex {
	D3DVECTOR position;
	DWORD     colour;
};

// A quaternion (the order w, x, y, z)
struct Quat {
	float w;
	float x;
	float y;
	float z;
};

// A vertex of the triangle lists (0x18 bytes)
struct TriangleVertex {
	float x;
	float y;
	float z;
	DWORD colour;
	float u;
	float v;
};

// The object of CParticleSystem::mesh (only the fields used here)
struct ParticleFrames;
// Layout: stand-in (a view of another class by offset: unnamed virtual slots and byte arrays between the members used)
struct CParticleMesh {
	virtual void UnusedSlot_0x00();
	virtual void UnusedSlot_0x04();
	virtual void UnusedSlot_0x08();
	virtual void UnusedSlot_0x0C();
	virtual void UnusedSlot_0x10();
	virtual void draw(ParticleFrames * frames, float frame); // 0x14
	BYTE  pad_0x04_[0x20];
	DWORD flags;       // bit 3 is cleared before the particles are drawn
	BYTE  pad_0x28[0x1C];
	int   textureKey;       // texture stage key (TextureKeyForKind)
	BYTE  pad_0x48[0x10];
	float alpha;       // alpha of the particle being drawn
	float regionValue;
};

// Counter of the systems made (0x001FB7D0) and a sum of memorySize (0x00251DC0)
extern int g_systemCounter;
// The offsets of the corners of the unit quad (-0.5, 0.5, 0), (0.5, 0.5, 0), (-0.5, -0.5, 0), (0.5, -0.5, 0)
extern D3DVECTOR g_unitQuadOffsets[4];
// A scratch value of EmitParticle (the frame, the angle of a new particle)
extern USHORT g_particleRandom;

// The animation of the frames of the system (only the fields used here)
// Layout: stand-in (a view of two words of the animation; the type itself is not known)
struct ParticleFrames {
	SHORT unused_0x00;
	SHORT frameCount;   // number of frames
};

// What a slot of this->particles points at (0x88 bytes; only the fields used here)
// Layout: stand-in (the compiler's padding written as a member, and the size held by a typedef check)
struct Particle {
	D3DVECTOR position;
	D3DVECTOR direction;
	float  speed;
	float  accel;
	D3DVECTOR velocity;     // speed times the direction at the start
	int    life;        // life, -1 for none
	int    age;        // age
	float  radius;
	float  angles[3];
	float  baseAngles[3];
	float  spin[3];
	float  spinAccel[3];
	int    yaw;        // yaw of the direction (DirectionYaw), for params.facing == 2
	int    pitch;        // pitch of the direction
	int    trailLength;        // length of the trail
	float  trailScale;
	D3DVECTOR * trail;   // the trail, trailLength positions
	USHORT trailNext;        // next slot of the trail
	USHORT trailCount;        // slots of the trail in use
	USHORT frameLength;        // frame length, 0: the frame does not advance
	BYTE   pad_0x82[2];
	float  frame;        // the frame
	Particle(D3DVECTOR pos, D3DVECTOR dir, float speed) {
		memset(this, 0, sizeof(Particle));
		this->speed = speed;
		this->position = pos;
		this->direction = dir;
		this->velocity.x = speed * this->direction.x;
		this->velocity.y = speed * this->direction.y;
		this->velocity.z = speed * this->direction.z;
	}
};
typedef char Particle_size_check[sizeof(Particle) == 0x88 ? 1 : -1];

// The settings the system copies in (0x66C bytes; SetParams gets them by
// value). Offsets are relative to the start of the block; this + 0x17C. The
// block exists three times in the system: the settings in force (0x17C) and,
// for a system that changes over time, the settings it starts from (0x7E8) and
// ends with (0xE54); BlendSettings blends the two into the first.
// Layout: stand-in (0x440 bytes of the settings held as byte arrays named by offset; what they are is not known)
struct ParticleParams {
	BYTE      pad_0x00[0x100];
	D3DVECTOR position;      // 0x27C in the object
	D3DVECTOR direction;      // 0x288, normalized by the copy
	float     wind[3];   // blended
	BYTE      pad_0x124[0x18];
	float     sizes[9];   // blended: [0], [1], [3], [4], [6] and [7]
	float     offsetRange[3];
	int       colours[12];  // blended
	int       times[4][3];    // 0x318: the keyframe times of the position, per axis
	int       modes[2][3];    // 0x348: how the position moves between them (0 linear, 1 sine, 2 cosine)
	int       colourTimes[4]; // 0x360: the keyframe times of the colour
	int       colourModes[2]; // 0x370: how the colour moves between them
	float     spawnRadius;      // blended
	float     spawnRange[3];   // 0x37C: two ranges (0x378-0x37C, 0x380-0x384)
	BYTE      pad_0x20C[4];
	int       emitRate;      // blended (with trailLength: the number of particles)
	int       emitDuration;      // 0x390
	float     spread;      // blended
	int       life;      // blended
	float     speed;      // blended
	float     speedRange;
	float     followEmitter_MAYBE;
	float     accel;
	float     gravity;
	float     bounce;
	float     windFactor;
	int       frameColumns;      // 0x3B8, columns of the frames in the texture
	int       frameRows;      // 0x3BC, rows
	int       frameLength;      // blended
	int       randomFrame;
	int       count;          // 0x24C -> 0x3C8, number of particles
	int       collide;
	int       blendMode;      // 0x3D0, index of the blend factors in g_blendFactors
	int       trailMode;      // 0x3D4, 0: the trail is a line from the last position, else the recorded trail
	int       trailLength;      // blended
	float     trailScale;      // blended
	int       kind;           // 0x264 -> 0x3E0, 0, 1 or 2: the way the quads are drawn
	float     floorFriction;      // blended
	int       randomAngle;
	float     rotationSpeed[4];   // 0x3EC
	float     rotationAccel[4];
	float     baseAngles[3];
	float     spin[3];
	float     spinAccel[3];
	float     directionTurnSpeed[3];   // 0x430
	float     directionTurnAccel[3];
	float     bounceRange;      // blended
	int       trailFade;      // blended
	float     windFactorRange;
	float     sizeScale;      // blended
	int       startDelay;      // 0x458
	BYTE      pad_0x2E0[0x300];
	int       loopFrames;      // 0x75C
	int       spreadByDistance;
	int       radialSpawn_MAYBE;      // 0x764
	int       facing;      // 0x768, 1: inverseRotation follows the position, 2: faces the direction
	int       alignToCamera_MAYBE;      // 0x76C, nonzero: inverseRotation is applied
	BYTE      pad_0x5F4[8];
	int       localSpace;      // 0x778
	int       loopMeshFrames;
	int       meshFlags;      // 0x780, lighting for the meshes
	UINT      lifeRange;
	UINT      emitDurationRange;      // 0x788
	float     accelRange;
	int       startDelayRange;      // 0x790
	UINT      trailLengthRange;
	float     trailScaleRange;
	UINT      frameLengthRange;
	float     spinRange[3];
	float     spinAccelRange[3];
	float     baseAnglesRange[3];
	int       uniformOffset;
	BYTE      pad_0x64C[0xC];
	UINT      textureKey;      // 0x7D4, texture key
	CParticleMesh * mesh;
	ParticleFrames * meshFrames;
	BYTE      pad_0x664[4];
	struct ParticleParams * next; // 0x668, the settings of the system linked after this one
};
typedef char ParticleParams_size_check[sizeof(ParticleParams) == 0x66C ? 1 : -1];

// A system of textured quads (a particle emitter). An action (vtable 0x001CB040, 0x1558 bytes plus the
// arrays of its particles) that CEffectManager keeps as its
// children, each with its own number.
// Layout: stand-in (three stretches of the object held as byte arrays named by offset; what they are is not known)
struct CParticleSystem : CActBase {
	BYTE      reserved_MAYBE[4];
	CVertexBuffer * vertexBuffer;       // 0x48: made by CMGameGL slot 0xD8
	int       aliveCount;            // 0x4C: particles alive
	int       startDelay;      // 0x50: frames to wait before the system starts, counted down by Exec0Default and DrawListDefault
	int       age;            // 0x54: frames
	float     targetBlend;            // 0x58: blend factor towards the positions at targetPositions
	D3DVECTOR * targetPositions;          // 0x5C: positions the particles move toward, by age (or NULL)
	D3DVECTOR startPosition; // 0x60
	PointVertex * points;      // 0x6C: kind 0: 0x10 bytes per particle
	QuadVertex * quadVertices;   // 0x70: kind 2: 0x20 bytes per particle
	QuadCorner * quadCorners;     // 0x74: kind 2: four vertices (0x50 bytes) per particle
	TriangleVertex * triangleVertices;   // 0x78: kind 1: six vertices (0x90 bytes) per particle
	float *   sortKeys;            // 0x7C: sort keys
	int *     sortOrder;            // 0x80: the particle numbers the keys belong to
	float *   windFactors;     // 0x84: per particle, times the wind of the settings
	float *   coordOffsets;            // 0x88: 0xC bytes per particle
	BYTE *    baseFrames;            // 0x8C: frame of each particle
	int       sortCount;            // 0x90: number of sort keys
	float     cameraMatrix[16];     // 0x94: the matrix of the camera, stored by DrawListDefault
	float     inverseRotation[16];     // 0xD4: its inverse without the position
	int       collideX;     // 0x114: the particles bounce off the walls of that axis (the table at walls)
	int       collideY;     // 0x118: the same for y
	int       collideZ;     // 0x11C: the same for z
	float     spawnAngle;           // 0x120: the random angle RandomPerpendicular turns by
	int       blendsSettings;           // 0x124: 1 when the system blends two settings
	int       wallCount;           // 0x128: number of entries of the table at 0x12C
	struct {
		int   id;
		float value;
	}         walls[6];      // 0x12C: id is the axis
	int       drawnSinceUpdate;     // 0x15C: -1 until the first draw, then counts the draws since the last update (0: Exec0Default only ages the particles)
	float     distanceFade;     // 0x160: 1 inside fadeNear to 0 at fadeFar (CameraDistance), scales the alpha
	int       state;           // 0x164: 0, 1 (set by Exec0Default; DrawListEvent does not draw) or 2 (set by Exec0Event)
	int       regionHandle;           // 0x168: -1, then the handle of CStageRegions::FindRegion
	int       savedFogEnable;           // 0x16C: g_fogEnable, saved by DrawListDefault
	int       handle;           // 0x170: number of the system
	int       linkedHandle;           // 0x174: number of the system it is linked to, 0 for none
	int       madeOnAction;           // 0x178: 1 for a system made by CreateEffectOn
	ParticleParams params;     // 0x17C
	ParticleParams paramsStart; // 0x7E8
	ParticleParams paramsEnd;   // 0xE54
	BYTE      pad_0x14C0[0xC];
	int       emitDuration;     // 0x14CC: frames the system emits for, -1 for ever (StopEmission sets 0)
	int       emitElapsed;     // 0x14D0: frames it has emitted
	Particle * * particles;     // 0x14D4: params.count slots, NULL when free
	D3DVECTOR * previousPositions;        // 0x14D8: 0xC bytes per particle
	float *   previousRadii;     // 0x14DC: the radius of each particle one frame ago
	float     rotation[4];     // 0x14E0: angles of the system (x, y, z and the turn about the normal)
	float     rotationSpeed[4];     // 0x14F0: grows by params.rotationAccel each frame
	float     directionTurn[3];     // 0x1500: angles EmitParticle turns the direction by
	float     directionTurnSpeed[3];     // 0x150C: grows by params.directionTurnAccel each frame
	int       enabled;          // 0x1518: 1 from the constructor on
	float     settingsBlend;          // 0x151C: blend factor between paramsStart and paramsEnd
	int       emissionStopped;     // 0x1520: nonzero: no new particles (RestartEffect)
	int       effectKind;          // 0x1524: index into g_effectKinds
	float     radius;                  // g_effectKinds[effectKind].radius
	int       agesOutOfView;          // 0x152C: 1 when bit 0 of the flags of that entry is set
	int       culledBySphere;          // 0x1530: the same for bit 1
	BYTE      pad_0x1534[0x10];
	float     fadeNear;     // 0x1544: distance up to which distanceFade is 1 (800 at the start)
	float     fadeFar;     // 0x1548: distance from which distanceFade is 0 (1200 at the start)
	CParticleMesh * mesh;     // 0x154C: kind 3: the object drawn per particle (params.mesh)
	ParticleFrames * meshFrames;     // 0x1550: its animation (params.meshFrames)
	int       memorySize;     // 0x1554: bytes the system counts in the total of CEffectManager::SystemSize

	CParticleSystem(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, ParticleParams * settings, ParticleParams * endSettings, int size);
	virtual ~CParticleSystem();
	virtual void Exec0Default();                       // 0x00062F50
	virtual void DrawListDefault(unsigned phase);      // 0x00064E30
	virtual void Exec0Event();                         // 0x0005FD70
	virtual void DrawListEvent(unsigned phase);        // 0x00060200
	virtual void Exec0FreezeCam();                     // 0x0005FD90
	virtual void DrawListFreezeCam(unsigned phase);    // inline, folded into 0x000B3DE0
	virtual void Exec0UncoveredPause();                // inline, folded into 0x000AECC0
	virtual void DrawListUncoveredPause(unsigned phase); // the same body as DrawListFreezeCam
	// Methods without a class of their own; they are thiscall on the system
	void Allocate();
	void SetParams(ParticleParams params);
	void SetQuad(int quad, int index);
	void SetTriangles(int quad, int index);
	int  CameraDistance();
	void SetMeshLight();
	int  EmitParticle();
	void MakeQuad(TriangleVertex * out, D3DVECTOR * center, D3DVECTOR * corners, float scale, float unused, DWORD colour);
	void MakeQuadFromAxes(TriangleVertex * out, D3DVECTOR * center, D3DVECTOR * axes, DWORD colour);
	void DrawKind0();
	void DrawKind1();
	void DrawKind2();
	void DrawKind3();
	int  FindEntryInRange(int axis, float lo, float hi, float * out, float radiusLo, float radiusHi);
	void Sort(int descending, int low, int high);
	void BlendSettings();
	void AgeParticles();
	DWORD ParticleColour(int index);
	float ParticleCoord(int index, int axis);
	D3DVECTOR RandomPerpendicular(D3DVECTOR direction);
	void CollectVisible();
	D3DVECTOR Perpendicular(D3DVECTOR v);
	Quat AxisAngle(D3DVECTOR axis, float angle);
};

UINT getMissionFlags5Inverted();

// Functions of the system that do not use it

// Wrappers that find the action 0xE8 first
void __cdecl SetEffectDirection(int handle, D3DVECTOR * direction);
void __cdecl SetEffectNormal(int handle, D3DVECTOR * direction);
void __cdecl StopEffectEmission(int handle);
void __cdecl EndEffect(int handle);
void __cdecl EndEffectGroup(int group);
void __cdecl EndAllEffects();
int __cdecl MakeQuadSystemKind84FromAction(struct ParticleParams * settings, D3DVECTOR * position, D3DVECTOR * normal);
int __cdecl MakeEffect(int kind, D3DVECTOR * position, int * angles);
int __cdecl MakeEffectOn(eACTID id, int kind, D3DVECTOR * position, int * angles);

// The pairs of blend factors DrawListDefault picks from by params.blendMode
// (source, destination): (0x302, 0x303), (0x302, 1), (0x306, 0)
extern const UINT g_blendFactors[3][2];

// The buffer of quads the action 0xE8 makes in its constructor and releases in its destructor
extern CQuadBuffer * g_effectQuads;
// Set by IsOver: 1 when no system has the handle
extern int g_effectOver;

#endif
