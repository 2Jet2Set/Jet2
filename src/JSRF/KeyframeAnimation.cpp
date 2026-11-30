/* JSRF Decompilation: JSRF/KeyframeAnimation.cpp
Object 0x0005D3B0- (provisional name; this file covers 0x0005D3B0-0x0005E02F):
keyframe animation of bone trees and of camera paths. A bone has up to three
channels (translation and scale as vectors, rotation as three 16-bit angles)
with a key per frame (BoneKeys, Motion); a cursor (AnimCursor)
names two frames and a weight between them.

Edges. BlendAngles is only called from higher addresses (0x5D6F0, 0x5D900,
0x5DAB0, 0x5E110, 0x5E270, 0x5E880, 0x5E9B0), the helpers from 0x5D5C0 to
0x5D900 only from 0x5E480 and 0x5E620, AllocAnimation from 0x5E790. The
compiler gives these functions register arguments (as it does any static
function), so they are static functions of one translation unit with their
callers, which lie past this range (the object runs to 0x5F17C: MoveCollisionTree
(calls TransformCollisionBones) and DrawAnimated (calls DrawMeshTreeAtKeys, whose only other
caller is itself) belong to it; CMusashi::CMusashi starts at 0x5F180). SampleCameraAnim and AdvanceFrame are not called inside the
object and follow the others without a break. Whether this object starts at
0x5D3B0 or continues ProgressMeshDraw has no evidence either way: no function of
the two calls the other and nothing between them is shared.
*/

#include <string.h>
#include <math.h>
#include "KeyframeAnimation.hpp"

void * __cdecl operator new(unsigned size);

// Address: 0x0005D3B0
// Status: matching
// out is the first parameter, as in vSubScaleAdd: VC7 evaluates the arguments
// of a call from the last parameter to the first, the register ones (from in
// edx, to in ecx) included, and only this order gives the callers' scheduling.
// The target is turned into the difference where it stands (tx -= fx) before
// the other triple is: with tx overwritten in between, the compiler cannot
// fold the half turn into the difference.
// Moves the angle triple from towards to by the weight t (out gets from at 0
// and to at 1; the triples are 16 bits per angle, 0x10000 a turn). With wrap
// the shorter way round is taken: (x + half a turn, half a turn - y, z + half
// a turn) is the same rotation as (x, y, z), and of the two the one whose
// differences to from sum up smaller is the target.
static void BlendAngles(int * out, AngleTriple * from, AngleTriple * to, float t, int wrap) {
	if (t == 0.0f) {
		out[0] = from->x;
		out[1] = from->y;
		out[2] = from->z;
		return;
	}
	if (t == 1.0f) {
		out[0] = to->x;
		out[1] = to->y;
		out[2] = to->z;
		return;
	}
	short fx = from->x;
	short fy = from->y;
	short fz = from->z;
	short tx = to->x;
	short ty = to->y;
	short tz = to->z;
	short dx;
	short dy;
	short dz;
	if (wrap == 0) {
		dx = (short)(tx - fx) * t;
		dy = (short)(ty - fy) * t;
		dz = (short)(tz - fz) * t;
	} else {
		short ox = tx + 0x8000;
		short oy = 0x8000 - ty;
		short oz = tz + 0x8000;
		tx -= fx;
		ty -= fy;
		tz -= fz;
		ox -= fx;
		oy -= fy;
		oz -= fz;
		UINT direct = max(tx, -tx) + max(ty, -ty) + max(tz, -tz);
		UINT other = max(ox, -ox) + max(oy, -oy) + max(oz, -oz);
		if (direct <= other) {
			dx = tx * t;
			dy = ty * t;
			dz = tz * t;
		} else {
			dx = ox * t;
			dy = oy * t;
			dz = oz * t;
		}
	}
	out[0] = (short)dx + fx;
	out[1] = (short)dy + fy;
	out[2] = (short)dz + fz;
}

// Address: 0x0005D5C0
// Status: matching
// The order of the parameters is read from the caller: PoseBlended loads
// its arguments from the last to the first, and the same order fits the
// scale and the rotation helper.
// Translation of a bone between two poses: each cursor gives the keys of a
// pose at its frame (zero when the pose has no translation), blended by t.
// node is not read.
static void BlendBoneTranslation(D3DVECTOR * aKeys, AnimCursor * a, D3DVECTOR * bKeys, AnimCursor * b, ProgressMesh * node, D3DVECTOR * out, float t) {
	D3DVECTOR fromA;
	D3DVECTOR fromB;
	if (a->keys->channels & eANIMCHANNEL_TRANSLATION) {
		vSubScaleAdd(&fromA, &aKeys[a->from], &aKeys[a->to], a->t);
	} else {
		memset(&fromA, 0, sizeof(fromA));
	}
	if (b->keys->channels & eANIMCHANNEL_TRANSLATION) {
		vSubScaleAdd(&fromB, &bKeys[b->from], &bKeys[b->to], b->t);
	} else {
		memset(&fromB, 0, sizeof(fromB));
	}
	vSubScaleAdd(out, &fromA, &fromB, t);
}

// Address: 0x0005D650
// Status: matching
// Scale of a bone between two poses, as BlendBoneTranslation (a missing scale is 1).
static void BoneScaleBlend(D3DVECTOR * aKeys, AnimCursor * a, D3DVECTOR * bKeys, AnimCursor * b, ProgressMesh * node, D3DVECTOR * out, float t) {
	D3DVECTOR fromA;
	D3DVECTOR fromB;
	if (a->keys->channels & eANIMCHANNEL_SCALE) {
		vSubScaleAdd(&fromA, &aKeys[a->from], &aKeys[a->to], a->t);
	} else {
		fromA.x = fromA.y = fromA.z = 1.0f;
	}
	if (b->keys->channels & eANIMCHANNEL_SCALE) {
		vSubScaleAdd(&fromB, &bKeys[b->from], &bKeys[b->to], b->t);
	} else {
		fromB.x = fromB.y = fromB.z = 1.0f;
	}
	vSubScaleAdd(out, &fromA, &fromB, t);
}

// Address: 0x0005D6F0
// Status: matching
// The cleared poses are memsets (the third word stays in a register, as in
// the original); matched once BlendAngles took out first.
// Rotation of a bone between two poses (out gets three angles in the low 16
// bits of three ints), as BlendBoneTranslation but through the angle blend.
static void BlendBoneRotation(AngleTriple * aKeys, AnimCursor * a, AngleTriple * bKeys, AnimCursor * b, ProgressMesh * node, int * out, float t) {
	int fromA[3];
	int fromB[3];
	if (a->keys->channels & eANIMCHANNEL_ROTATION) {
		if (a->from <= a->to) {
			BlendAngles(fromA, &aKeys[a->from], &aKeys[a->to], a->t, 0);
		} else {
			BlendAngles(fromA, &aKeys[a->from], &aKeys[a->to], a->t, 1);
		}
	} else {
		memset(fromA, 0, sizeof(fromA));
	}
	if (b->keys->channels & eANIMCHANNEL_ROTATION) {
		if (b->from <= b->to) {
			BlendAngles(fromB, &bKeys[b->from], &bKeys[b->to], b->t, 0);
		} else {
			BlendAngles(fromB, &bKeys[b->from], &bKeys[b->to], b->t, 1);
		}
	} else {
		memset(fromB, 0, sizeof(fromB));
	}
	AngleTriple angleA = { (short)fromA[0], (short)fromA[1], (short)fromA[2] };
	AngleTriple angleB = { (short)fromB[0], (short)fromB[1], (short)fromB[2] };
	BlendAngles(out, &angleA, &angleB, t, 1);
}

// Address: 0x0005D800
// Status: matching
// node is the second parameter here and in the scale helper and the last in
// the rotation helper: PoseAdded pushes it between the register arguments
// accordingly.
// Translation of a bone with a second pose added on top (a missing one is zero).
static void BoneTranslationAdded(AnimCursor * base, ProgressMesh * node, D3DVECTOR * out, AnimCursor * layer) {
	if (base->keys->channels & eANIMCHANNEL_TRANSLATION) {
		D3DVECTOR * keys = base->keys->translation;
		vSubScaleAdd(out, &keys[base->from], &keys[base->to], base->t);
	} else {
		memset(out, 0, sizeof(*out));
	}
	if (layer->keys->channels & eANIMCHANNEL_TRANSLATION) {
		D3DVECTOR * keys = layer->keys->translation;
		D3DVECTOR   add;
		vSubScaleAdd(&add, &keys[layer->from], &keys[layer->to], layer->t);
		vSum(out, out, &add);
	}
}

// Address: 0x0005D880
// Status: matching
// Scale of a bone with a second pose added on top (a missing base is 1).
static void BoneScaleAdded(AnimCursor * base, ProgressMesh * node, D3DVECTOR * out, AnimCursor * layer) {
	if (base->keys->channels & eANIMCHANNEL_SCALE) {
		D3DVECTOR * keys = base->keys->scale;
		vSubScaleAdd(out, &keys[base->from], &keys[base->to], base->t);
	} else {
		out->x = out->y = out->z = 1.0f;
	}
	if (layer->keys->channels & eANIMCHANNEL_SCALE) {
		D3DVECTOR * keys = layer->keys->scale;
		D3DVECTOR   add;
		vSubScaleAdd(&add, &keys[layer->from], &keys[layer->to], layer->t);
		vSum(out, out, &add);
	}
}

// Address: 0x0005D900
// Status: matching
// Rotation of a bone with a second pose added on top (angles in three ints).
static void BoneRotationAdded(int * out, AnimCursor * base, AnimCursor * layer, ProgressMesh * node) {
	if (base->keys->channels & eANIMCHANNEL_ROTATION) {
		AngleTriple * keys = base->keys->rotation;
		if (base->from <= base->to) {
			BlendAngles(out, &keys[base->from], &keys[base->to], base->t, 0);
		} else {
			BlendAngles(out, &keys[base->from], &keys[base->to], base->t, 1);
		}
	} else {
		memset(out, 0, 3 * sizeof(int));
	}
	if (layer->keys->channels & eANIMCHANNEL_ROTATION) {
		int add[3];
		AngleTriple * keys = layer->keys->rotation;
		if (layer->from <= layer->to) {
			BlendAngles(add, &keys[layer->from], &keys[layer->to], layer->t, 0);
		} else {
			BlendAngles(add, &keys[layer->from], &keys[layer->to], layer->t, 1);
		}
		out[0] += add[0];
		out[1] += add[1];
		out[2] += add[2];
	}
}

// Address: 0x0005D9C0
// Status: matching
// The channel store right after the memset, the scales written z first
// (x = y = z = 1) and indexed by frame decide the original's registers.
// Makes an animation of bones bones with frames frames each: every bone
// gets room for a translation, a rotation and a scale per frame, and the
// scales start at 1. Returns NULL when there is no memory.
static Motion * AllocAnimation(UINT frames, UINT bones) {
	UINT keysSize = bones * sizeof(BoneKeys);
	UINT size = keysSize + sizeof(Motion);
	if (bones > 0) {
		size += (frames * 15 + (frames & 1)) * bones * 2;
	}
	Motion * data = (Motion *)operator new(size);
	if (data == NULL) {
		return NULL;
	}
	memset(data, 0, size);
	data->channels = 0x15;
	BYTE * next = (BYTE *)(data + 1);
	data->keys = (BoneKeys *)next;
	BoneKeys * keys = (BoneKeys *)next;
	next += keysSize;
	data->frames = frames;
	data->bones = bones;
	if (bones > 0) {
		for (UINT i = bones; i != 0; i--) {
			keys->translation = (D3DVECTOR *)next;
			next += frames * sizeof(D3DVECTOR);
			keys->rotation = (AngleTriple *)next;
			next += (frames * 3 + (frames & 1)) * sizeof(short); // a whole number of dwords
			keys->scale = (D3DVECTOR *)next;
			next += frames * sizeof(D3DVECTOR);
			keys++;
		}
		for (UINT i = 0; i < bones; i++) {
			D3DVECTOR * scale = data->keys[i].scale;
			for (int j = 0; j < data->frames; j++) {
				scale[j].x = scale[j].y = scale[j].z = 1.0f;
			}
		}
	}
	return data;
}

// Address: 0x0005DAA0
// Status: matching
// Frees memory made by operator new (the original is a jump to it).
void operator_delete_wrapper(void * ptr) {
	operator delete(ptr);
}

// Address: 0x0005DAB0
// Status: matching
// The translation pointer is declared first (before the rotation): that gives
// the original's frame * 6 in ebp, its stride slots and its load order. The
// wrap test reads the cursor's two frames through a local pair: with the
// fields compared directly (or through scalar locals, a pointer, a BOOL) the
// two loop-invariant strides (frame * 6, frame * 12, spilled and reloaded at
// the back edge, equal reference counts) take each other's slot; the array
// renumbers VC7's temporaries and decides the tie as the original.
// Pose of a bone tree at a frame, one pose per keys record: the channels
// that the input record has are blended at the weight of the cursor into
// frame index of the output record, whose channel bit is set, or cleared when
// the input has none. out and in advance by a record per bone.
void PoseFromCursor(ProgressMesh * node, BoneKeys ** out, int frame, BoneKeys ** in, AnimCursor * cursor) {
	for (; node != NULL; node = node->sibling) {
		BoneKeys * dst = *out;
		BoneKeys * src = *in;
		D3DVECTOR * dstTranslation = &dst->translation[frame];
		AngleTriple * dstRotation = &dst->rotation[frame];
		D3DVECTOR * dstScale = &dst->scale[frame];
		if (src->channels & eANIMCHANNEL_TRANSLATION) {
			D3DVECTOR v;
			vSubScaleAdd(&v, &src->translation[cursor->from], &src->translation[cursor->to], cursor->t);
			dst->channels |= eANIMCHANNEL_TRANSLATION;
			*dstTranslation = v;
		} else {
			dst->channels &= ~eANIMCHANNEL_TRANSLATION;
			dstTranslation->z = dstTranslation->y = dstTranslation->x = 0.0f;
		}
		if (src->channels & eANIMCHANNEL_ROTATION) {
			int angles[3];
			int frames[2] = { cursor->from, cursor->to };
			if (frames[0] <= frames[1]) {
				BlendAngles(angles, &src->rotation[cursor->from], &src->rotation[cursor->to], cursor->t, 0);
			} else {
				BlendAngles(angles, &src->rotation[cursor->from], &src->rotation[cursor->to], cursor->t, 1);
			}
			dst->channels |= eANIMCHANNEL_ROTATION;
			AngleTriple packed;
			packed.x = (short)angles[0];
			packed.y = (short)angles[1];
			packed.z = (short)angles[2];
			*dstRotation = packed;
		} else {
			dst->channels &= ~eANIMCHANNEL_ROTATION;
			memset(dstRotation, 0, sizeof(*dstRotation));
		}
		if (src->channels & eANIMCHANNEL_SCALE) {
			D3DVECTOR v;
			vSubScaleAdd(&v, &src->scale[cursor->from], &src->scale[cursor->to], cursor->t);
			dst->channels |= eANIMCHANNEL_SCALE;
			*dstScale = v;
		} else {
			dst->channels &= ~eANIMCHANNEL_SCALE;
			dstScale->x = dstScale->y = dstScale->z = 1.0f;
		}
		*out += 1;
		*in += 1;
		if (node->child != NULL) {
			PoseFromCursor(node->child, out, frame, in, cursor);
		}
	}
}

// Address: 0x0005DC90
// Status: matching
// The key searches run a UINT index down with the test `i >= 0`, always
// true (the original's own defect; VC7 folds it away): that keeps the loops
// unrotated as in the original (test at the top, jmp at the bottom). The
// last index is written out again at its test, and the vector sections move
// the key pointer itself to the key found.
// Camera of an animation at a frame: out is in with the position and the
// direction (transformed by the current matrix), and the two values, set
// from the keys that the frame reaches. A vector is interpolated between its
// key and the next, a value moves the short way round a turn (0x10000).
void SampleCameraAnim(const CameraBlock * in, CameraAnim * anim, float frame, CameraBlock * out) {
	CameraPath * path = anim->path;
	*out = *in;
	CameraKeyVector * keys;
	keys = path->position;
	if (keys != NULL) {
		UINT first = keys[0].time;
		UINT i;
		for (i = path->positionCount - 1; i >= 0; i--) {
			if ((float)(keys[i].time - first) <= frame) {
				break;
			}
		}
		keys += i;
		D3DVECTOR * v;
		D3DVECTOR   blend;
		if (i == path->positionCount - 1) {
			v = &keys->value;
		} else {
			vSubScaleAdd(&blend, &keys->value, &keys[1].value, frame - (float)(keys->time - first));
			v = &blend;
		}
		TransformVertex(&out->position.x, &v->x);
	}
	keys = path->direction;
	if (keys != NULL) {
		UINT first = keys[0].time;
		UINT i;
		for (i = path->directionCount - 1; i >= 0; i--) {
			if ((float)(keys[i].time - first) <= frame) {
				break;
			}
		}
		keys += i;
		D3DVECTOR * v;
		D3DVECTOR   blend;
		if (i == path->directionCount - 1) {
			v = &keys->value;
		} else {
			vSubScaleAdd(&blend, &keys->value, &keys[1].value, frame - (float)(keys->time - first));
			v = &blend;
		}
		TransformVertex(&out->direction.x, &v->x);
	}
	CameraKeyValue * values = path->angleA_MAYBE;
	if (values != NULL) {
		UINT first = values[0].time;
		UINT i;
		for (i = path->angleACount_MAYBE - 1; i >= 0; i--) {
			if ((float)(values[i].time - first) <= frame) {
				break;
			}
		}
		if (i == path->angleACount_MAYBE - 1) {
			out->roll = values[i].value;
		} else {
			float t = frame - (float)(values[i].time - first);
			int   from = values[i].value;
			int   delta = values[i + 1].value - from;
			if (delta > 0x8000) {
				delta -= 0x10000;
			} else if (delta < -0x8000) {
				delta += 0x10000;
			}
			out->roll = rint(delta * t + from);
		}
	}
	values = path->angleB_MAYBE;
	if (values != NULL) {
		UINT first = values[0].time;
		UINT i;
		for (i = path->angleBCount_MAYBE - 1; i >= 0; i--) {
			if ((float)(values[i].time - first) <= frame) {
				break;
			}
		}
		if (i == path->angleBCount_MAYBE - 1) {
			out->fov = values[i].value;
		} else {
			float t = frame - (float)(values[i].time - first);
			int   from = values[i].value;
			int   delta = values[i + 1].value - from;
			if (delta > 0x8000) {
				delta -= 0x10000;
			} else if (delta < -0x8000) {
				delta += 0x10000;
			}
			out->fov = rint(delta * t + from);
		}
	}
}

// Address: 0x0005DF50
// Status: matching
// The stepped frame is copied to *frame as a dword through its stack slot
// (fstp, mov eax, mov [ecx]), and each branch converts the frame count itself.
// Advances frame by step. Without clamp it wraps into 0 to frames and returns
// FALSE. With clamp it stops at the last frame or at 0 and returns TRUE then.
BOOL AdvanceFrame(CameraAnim * anim, float * frame, float step, BOOL clamp) {
	step += *frame;
	*(DWORD *)frame = *(DWORD *)&step;
	if (clamp == 0) {
		float length = (float)anim->frames;
		if (step >= length) {
			do {
				*frame -= length;
				length = (float)anim->frames;
			} while (length <= *frame);
		}
		while (*frame < 0.0f) {
			*frame = (float)anim->frames + *frame;
		}
		return FALSE;
	}
	float last = (float)anim->frames - 1.0f;
	if (step > last) {
		*frame = last;
		return TRUE;
	}
	if (step < 0.0f) {
		*frame = 0.0f;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0005E030
// Status: matching
// Adds increment to *out and keeps the sum in 0 to limit[1] (the frame count
// of an animation): without clamp it wraps round (subtracting or adding the
// length), with clamp it stops at the last frame (length - 1) or at 0 and
// returns TRUE then.
BOOL addModOrClamp(Motion * anim, float * out, float increment, BOOL clamp) {
	increment += *out;
	*out = increment;
	if (clamp == 0) {
		float length = anim->frames;
		if (increment >= length) {
			do {
				*out -= length;
				length = anim->frames;
			} while (length <= *out);
		}
		while (*out < 0.0f) {
			*out = anim->frames + *out;
		}
		return FALSE;
	}
	float last = anim->frames - 1.0f;
	if (increment > last) {
		*out = last;
		return TRUE;
	}
	if (increment < 0.0f) {
		*out = 0.0f;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0005E110
// Status: matching
// The translation and the rotation are cleared with memset (each gets its
// own zero register, the rotation through a pointer local that the original
// keeps in the dead `out` slot and passes to BlendAngles), the scale z, y,
// x. The rotation keys go through a local of their own: with
// keys->rotation[from] written in both calls VC7 kept bone in ebx (pushed at
// entry) and computed the record address in place; the local gives the
// original's anim->keys in ebx, the address in eax and a copy, with ebx
// pushed after the range test. (Before it was found, a rotation memset made
// out leave ebp, and two permute.py runs reached 21 only by storing the
// record address to a static.)
// Pose of one bone at a frame (translation, rotation, scale of the keys, the
// channels the bone lacks stay at 0, 0 and 1). Returns FALSE when the frame
// or the bone is out of range.
BOOL SampleBonePose(Motion * anim, float frame, UINT bone, AnimPose * out) {
	memset(&out->translation, 0, sizeof(out->translation));
	int * rotation = out->rotation;
	memset(rotation, 0, sizeof(out->rotation));
	out->scale.z = 1.0f;
	out->scale.y = 1.0f;
	out->scale.x = 1.0f;
	if (frame >= 0.0f && (float)anim->frames > frame && bone < anim->bones) {
		BoneKeys * keys = &anim->keys[bone];
		int from = rint((float)floor(frame));
		int to = rint((float)ceil(frame));
		float t = frame - (float)from;
		if (keys->channels & eANIMCHANNEL_TRANSLATION) {
			vSubScaleAdd(&out->translation, &keys->translation[from], &keys->translation[to], t);
		}
		if (keys->channels & eANIMCHANNEL_ROTATION) {
			AngleTriple * keyRotation = keys->rotation;
			if (from <= to) {
				BlendAngles(rotation, &keyRotation[from], &keyRotation[to], t, 0);
			} else {
				BlendAngles(rotation, &keyRotation[from], &keyRotation[to], t, 1);
			}
		}
		if (keys->channels & eANIMCHANNEL_SCALE) {
			vSubScaleAdd(&out->scale, &keys->scale[from], &keys->scale[to], t);
		}
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0005E270
// Status: matching
// Pose of a bone tree at a frame, taken from one of two poses (the channels
// of the second cursor win, then those of the first; a channel that neither
// has is cleared in the output). out and the cursors advance by a record per
// bone. A matrix level is pushed per bone, as in PoseAdded.
void PoseFromTwo(ProgressMesh * node, BoneKeys ** out, int frame, AnimCursor * a, AnimCursor * b) {
	for (; node != NULL; node = node->sibling) {
		BoneKeys * dst = *out;
		AngleTriple * dstRotation = dst->rotation;
		D3DVECTOR * dstScale = dst->scale;
		D3DVECTOR * dstTranslation = dst->translation;
		PushMatrix();
		if (!(a->keys->channels & eANIMCHANNEL_TRANSLATION) && !(b->keys->channels & eANIMCHANNEL_TRANSLATION)) {
			(*out)->channels &= ~eANIMCHANNEL_TRANSLATION;
		} else {
			D3DVECTOR * to = &dstTranslation[frame];
			if (b->keys->channels & eANIMCHANNEL_TRANSLATION) {
				D3DVECTOR * keys = b->keys->translation;
				vSubScaleAdd(to, &keys[b->from], &keys[b->to], b->t);
			} else if (a->keys->channels & eANIMCHANNEL_TRANSLATION) {
				D3DVECTOR * keys = a->keys->translation;
				vSubScaleAdd(to, &keys[a->from], &keys[a->to], a->t);
			}
			(*out)->channels |= eANIMCHANNEL_TRANSLATION;
		}
		if (!(a->keys->channels & eANIMCHANNEL_ROTATION) && !(b->keys->channels & eANIMCHANNEL_ROTATION)) {
			(*out)->channels &= ~eANIMCHANNEL_ROTATION;
		} else {
			int angles[3];
			if (b->keys->channels & eANIMCHANNEL_ROTATION) {
				AngleTriple * keys = b->keys->rotation;
				if (b->from <= b->to) {
					BlendAngles(angles, &keys[b->from], &keys[b->to], b->t, 0);
				} else {
					BlendAngles(angles, &keys[b->from], &keys[b->to], b->t, 1);
				}
			} else if (a->keys->channels & eANIMCHANNEL_ROTATION) {
				AngleTriple * keys = a->keys->rotation;
				if (a->from <= a->to) {
					BlendAngles(angles, &keys[a->from], &keys[a->to], a->t, 0);
				} else {
					BlendAngles(angles, &keys[a->from], &keys[a->to], a->t, 1);
				}
			}
			dstRotation[frame].x = (short)angles[0];
			dstRotation[frame].y = (short)angles[1];
			dstRotation[frame].z = (short)angles[2];
			(*out)->channels |= eANIMCHANNEL_ROTATION;
		}
		if (!(a->keys->channels & eANIMCHANNEL_SCALE) && !(b->keys->channels & eANIMCHANNEL_SCALE)) {
			(*out)->channels &= ~eANIMCHANNEL_SCALE;
		} else {
			D3DVECTOR * to = &dstScale[frame];
			if (b->keys->channels & eANIMCHANNEL_SCALE) {
				D3DVECTOR * keys = b->keys->scale;
				vSubScaleAdd(to, &keys[b->from], &keys[b->to], b->t);
			} else if (a->keys->channels & eANIMCHANNEL_SCALE) {
				D3DVECTOR * keys = a->keys->scale;
				vSubScaleAdd(to, &keys[a->from], &keys[a->to], a->t);
			}
			(*out)->channels |= eANIMCHANNEL_SCALE;
		}
		*out += 1;
		a->keys += 1;
		b->keys += 1;
		if (node->child != NULL) {
			PoseFromTwo(node->child, out, frame, a, b);
		}
		PopMatrix();
	}
}

// Address: 0x0005E480
// Status: matching
// a->keys and b->keys are taken once at the top, ahead of the arrays of the
// output record, for the call arguments, while the channel tests reread
// them after each call.
// Pose of a bone tree at a frame, blended between the poses of two cursors
// by t (the channels both poses lack are cleared in the output). out and the
// cursors advance by a record per bone.
void PoseBlended(ProgressMesh * node, BoneKeys ** out, int frame, AnimCursor * a, AnimCursor * b, float t) {
	for (; node != NULL; node = node->sibling) {
		BoneKeys * dst = *out;
		BoneKeys * aKeys = a->keys;
		BoneKeys * bKeys = b->keys;
		AngleTriple * dstRotation = dst->rotation;
		D3DVECTOR * dstTranslation = dst->translation;
		D3DVECTOR * dstScale = dst->scale;
		if (!(a->keys->channels & eANIMCHANNEL_TRANSLATION) && !(b->keys->channels & eANIMCHANNEL_TRANSLATION)) {
			dst->channels &= ~eANIMCHANNEL_TRANSLATION;
		} else {
			BlendBoneTranslation(aKeys->translation, a, bKeys->translation, b, node, &dstTranslation[frame], t);
			dst->channels |= eANIMCHANNEL_TRANSLATION;
		}
		if (!(a->keys->channels & eANIMCHANNEL_ROTATION) && !(b->keys->channels & eANIMCHANNEL_ROTATION)) {
			dst->channels &= ~eANIMCHANNEL_ROTATION;
		} else {
			int angles[3];
			BlendBoneRotation(aKeys->rotation, a, bKeys->rotation, b, node, angles, t);
			dstRotation[frame].x = (short)angles[0];
			dstRotation[frame].y = (short)angles[1];
			dstRotation[frame].z = (short)angles[2];
			dst->channels |= eANIMCHANNEL_ROTATION;
		}
		if (!(a->keys->channels & eANIMCHANNEL_SCALE) && !(b->keys->channels & eANIMCHANNEL_SCALE)) {
			dst->channels &= ~eANIMCHANNEL_SCALE;
		} else {
			BoneScaleBlend(aKeys->scale, a, bKeys->scale, b, node, &dstScale[frame], t);
			dst->channels |= eANIMCHANNEL_SCALE;
		}
		*out += 1;
		a->keys += 1;
		b->keys += 1;
		if (node->child != NULL) {
			PoseBlended(node->child, out, frame, a, b, t);
		}
	}
}

// Address: 0x0005E620
// Status: matching
// Pose of a bone tree at a frame as PoseBlended but adding the second pose
// on top of the first, with a matrix level per bone.
void PoseAdded(ProgressMesh * node, BoneKeys ** out, int frame, AnimCursor * a, AnimCursor * b) {
	for (; node != NULL; node = node->sibling) {
		AngleTriple * dstRotation = (*out)->rotation;
		D3DVECTOR * dstScale = (*out)->scale;
		D3DVECTOR * dstTranslation = (*out)->translation;
		PushMatrix();
		if (!(a->keys->channels & eANIMCHANNEL_TRANSLATION) && !(b->keys->channels & eANIMCHANNEL_TRANSLATION)) {
			(*out)->channels &= ~eANIMCHANNEL_TRANSLATION;
		} else {
			BoneTranslationAdded(a, node, &dstTranslation[frame], b);
			(*out)->channels |= eANIMCHANNEL_TRANSLATION;
		}
		if (!(a->keys->channels & eANIMCHANNEL_ROTATION) && !(b->keys->channels & eANIMCHANNEL_ROTATION)) {
			(*out)->channels &= ~eANIMCHANNEL_ROTATION;
		} else {
			int angles[3];
			BoneRotationAdded(angles, a, b, node);
			dstRotation[frame].x = (short)angles[0];
			dstRotation[frame].y = (short)angles[1];
			dstRotation[frame].z = (short)angles[2];
			(*out)->channels |= eANIMCHANNEL_ROTATION;
		}
		if (!(a->keys->channels & eANIMCHANNEL_SCALE) && !(b->keys->channels & eANIMCHANNEL_SCALE)) {
			(*out)->channels &= ~eANIMCHANNEL_SCALE;
		} else {
			BoneScaleAdded(a, node, &dstScale[frame], b);
			(*out)->channels |= eANIMCHANNEL_SCALE;
		}
		*out += 1;
		a->keys += 1;
		b->keys += 1;
		if (node->child != NULL) {
			PoseAdded(node->child, out, frame, a, b);
		}
		PopMatrix();
	}
}

// Address: 0x0005E790
// Status: matching
// A new animation with the bones of anim and frames frames.
Motion * NewAnimation(Motion * anim, UINT frames) {
	return AllocAnimation(frames, anim->bones);
}

// Address: 0x0005E7B0
// Status: matching
// The keys are passed through their own local (in the dead src slot), not
// cursor.keys. The parentheses around the weight are needed: without them
// VC7 stores it before the last argument pushes instead of after them.
// Poses the bone tree root into frame frame of dst from the animation src at
// the time time (between two of its frames).
BOOL PoseTreeAtTime(ProgressMesh * root, Motion * dst, int frame, Motion * src, float time) {
	BoneKeys * out = dst->keys;
	BoneKeys * in = src->keys;
	AnimCursor cursor;
	cursor.from = rint((float)floor(time));
	cursor.to = rint((float)ceil(time));
	if (cursor.from >= src->frames) {
		cursor.from = 0;
	}
	if (cursor.to >= src->frames) {
		cursor.to = 0;
	}
	cursor.t = (time - (float)rint((float)floor(time)));
	PoseFromCursor(root, &out, frame, &in, &cursor);
	return TRUE;
}

// Address: 0x0005E880
// Status: matching
// The three arrays are read through AnimKeyArrays: the original loads
// the scale through (rec + 4) + 8.
// Moves the matrix stack along a collision bone tree for the keys at a
// cursor (translation, rotation and scale of each bone on top of its own),
// and hands the collision model of each bone to the collision manager. The
// cursor advances by a record per bone.
void TransformCollisionBones(CollisionBone * bone, AnimCursor * cursor) {
	for (; bone != NULL; bone = bone->next) {
		AnimKeyArrays * arrays = (AnimKeyArrays *)&cursor->keys->translation;
		D3DVECTOR * translation = arrays->translation;
		AngleTriple * rotation = arrays->rotation;
		D3DVECTOR * scale = arrays->scale;
		PushMatrix();
		SetTranslateTransformedCoord(&bone->position.x);
		if (cursor->keys->channels & eANIMCHANNEL_TRANSLATION) {
			D3DVECTOR v;
			vSubScaleAdd(&v, &translation[cursor->from], &translation[cursor->to], cursor->t);
			SetTranslateTransformedCoord(&v.x);
		}
		RotateCoord(bone->angles, 0);
		if (cursor->keys->channels & eANIMCHANNEL_ROTATION) {
			int angles[3];
			if (cursor->from <= cursor->to) {
				BlendAngles(angles, &rotation[cursor->from], &rotation[cursor->to], cursor->t, 0);
			} else {
				BlendAngles(angles, &rotation[cursor->from], &rotation[cursor->to], cursor->t, 1);
			}
			RotateCoord(angles, 0);
		}
		ScaleCoord(&bone->scale.x);
		if (cursor->keys->channels & eANIMCHANNEL_SCALE) {
			D3DVECTOR v;
			vSubScaleAdd(&v, &scale[cursor->from], &scale[cursor->to], cursor->t);
			ScaleCoord(&v.x);
		}
		g_collisionManager.TransformModel(bone->model);
		cursor->keys += 1;
		if (bone->child != NULL) {
			TransformCollisionBones(bone->child, cursor);
		}
		PopMatrix();
	}
}

// Address: 0x0005E9B0
// Status: matching
// Draws a mesh tree at the keys of a cursor: each mesh gets its matrix
// (the keys on top of its position) stored in the matrix slot it names, and
// the function of g_meshDrawFuncs for the cursor's kind is called for the
// meshes that have one. The cursor advances by a record per mesh.
void DrawMeshTreeAtKeys(Progress * drawer, ProgressMesh * mesh, AnimCursor * cursor) {
	for (; mesh != NULL; mesh = mesh->sibling) {
		D3DVECTOR * translation = cursor->keys->translation;
		AngleTriple * rotation = cursor->keys->rotation;
		D3DVECTOR * scale = cursor->keys->scale;
		PushMatrix();
		SetTranslateTransformedCoord(mesh->nodeMatrix.m);
		if (cursor->keys->channels & eANIMCHANNEL_TRANSLATION) {
			D3DVECTOR v;
			vSubScaleAdd(&v, &translation[cursor->from], &translation[cursor->to], cursor->t);
			SetTranslateTransformedCoord(&v.x);
		}
		if (cursor->keys->channels & eANIMCHANNEL_ROTATION) {
			int angles[3];
			if (cursor->from <= cursor->to) {
				BlendAngles(angles, &rotation[cursor->from], &rotation[cursor->to], cursor->t, 0);
			} else {
				BlendAngles(angles, &rotation[cursor->from], &rotation[cursor->to], cursor->t, 1);
			}
			RotateCoord(angles, 0);
		}
		if (cursor->keys->channels & eANIMCHANNEL_SCALE) {
			D3DVECTOR v;
			vSubScaleAdd(&v, &scale[cursor->from], &scale[cursor->to], cursor->t);
			ScaleCoord(&v.x);
		}
		TranslateTransformed(mesh->nodeMatrix.m);
		StoreMatrix(drawer->matrices[mesh->matrix].m);
		if (mesh->entry != 0) {
			g_meshDrawFuncs[cursor->kind](drawer, mesh);
		}
		cursor->keys += 1;
		if (mesh->child != NULL) {
			DrawMeshTreeAtKeys(drawer, mesh->child, cursor);
		}
		PopMatrix();
	}
}

// Address: 0x0005EAF0
// Status: matching
// The parentheses around the second weight place its store after the
// argument pushes, as in PoseTreeAtTime.
// Poses the bone tree root into frame frame of dst from two animations at
// their times, PoseFromTwo choosing the channels.
void PoseTree(ProgressMesh * root, Motion * dst, int frame, Motion * a, float timeA, Motion * b, float timeB) {
	AnimCursor cursorA;
	AnimCursor cursorB;
	int fromA = rint((float)floor(timeA));
	int toA = rint((float)ceil(timeA));
	if (toA >= a->frames) {
		toA = 0;
	}
	cursorA.keys = a->keys;
	cursorA.from = fromA;
	cursorA.to = toA;
	cursorA.t = timeA - (float)rint((float)floor(timeA));
	int fromB = rint((float)floor(timeB));
	int toB = rint((float)ceil(timeB));
	if (toB >= b->frames) {
		toB = 0;
	}
	cursorB.keys = b->keys;
	cursorB.from = fromB;
	cursorB.to = toB;
	cursorB.t = (timeB - (float)rint((float)floor(timeB)));
	BoneKeys * out = dst->keys;
	PoseFromTwo(root, &out, frame, &cursorA, &cursorB);
}

// The blend of PoseTreeBlend between two animations (no address of its own:
// expanded there). VC7 turns a call of a function to itself in a return into
// a jump only when the function has no address-taken local; with the cursors
// written in PoseTreeBlend the two retries stay calls, in a __forceinline
// helper they become the original's loop.
// Quality: stand-in (forced inline; plain inline does not give the bytes)
__forceinline void blendPoses(ProgressMesh * root, Motion * dst, int frame, Motion * a, float timeA, Motion * b, float timeB, float blend) {
	AnimCursor cursorA;
	AnimCursor cursorB;
	int fromA = rint((float)floor(timeA));
	int toA = rint((float)ceil(timeA));
	if (fromA >= a->frames) {
		fromA = 0;
	}
	if (toA >= a->frames) {
		toA = 0;
	}
	cursorA.keys = a->keys;
	cursorA.from = fromA;
	cursorA.to = toA;
	cursorA.t = timeA - (float)rint((float)floor(timeA));
	int fromB = rint((float)floor(timeB));
	int toB = rint((float)ceil(timeB));
	if (fromB >= b->frames) {
		fromB = 0;
	}
	if (toB >= b->frames) {
		toB = 0;
	}
	cursorB.keys = b->keys;
	cursorB.from = fromB;
	cursorB.to = toB;
	cursorB.t = (timeB - (float)rint((float)floor(timeB)));
	BoneKeys * out = dst->keys;
	PoseBlended(root, &out, frame, &cursorA, &cursorB, blend);
}

// Address: 0x0005EC20
// Status: matching
// Poses the bone tree root into frame frame of dst from two animations at
// their times, blended by the weight blend. A weight of 0 or 1 poses with one
// animation only (a time between two frames then blends those two frames,
// through a call of itself that VC7 turns into a loop: the arguments are
// evaluated from the last, which orders the stores of the retry);
// otherwise PoseBlended blends the two poses.
BOOL PoseTreeBlend(ProgressMesh * root, Motion * dst, int frame, Motion * a, float timeA, Motion * b, float timeB, float blend) {
	if (blend == 0.0f) {
		float t = timeA - (float)rint((float)floor(timeA));
		if (!(t > 0.0f)) {
			return PoseTreeAtTime(root, dst, frame, a, (float)rint((float)floor(timeA)));
		}
		return PoseTreeBlend(root, dst, frame, a, (float)rint((float)floor(timeA)), a, (float)rint((float)ceil(timeA)), t);
	}
	if (blend == 1.0f) {
		float t = timeB - (float)rint((float)floor(timeB));
		if (!(t > 0.0f)) {
			return PoseTreeAtTime(root, dst, frame, b, (float)rint((float)floor(timeB)));
		}
		return PoseTreeBlend(root, dst, frame, b, (float)rint((float)floor(timeB)), b, (float)rint((float)ceil(timeB)), t);
	}
	blendPoses(root, dst, frame, a, timeA, b, timeB, blend);
	return TRUE;
}

// Address: 0x0005EF30
// Status: matching
// As PoseTree but adding the second animation on top of the first
// (PoseAdded).
void PoseTreeAdded(ProgressMesh * root, Motion * dst, int frame, Motion * a, float timeA, Motion * b, float timeB) {
	AnimCursor cursorA;
	AnimCursor cursorB;
	int fromA = rint((float)floor(timeA));
	int toA = rint((float)ceil(timeA));
	if (toA >= a->frames) {
		toA = 0;
	}
	cursorA.keys = a->keys;
	cursorA.from = fromA;
	cursorA.to = toA;
	cursorA.t = timeA - (float)rint((float)floor(timeA));
	int fromB = rint((float)floor(timeB));
	int toB = rint((float)ceil(timeB));
	if (toB >= b->frames) {
		toB = 0;
	}
	cursorB.keys = b->keys;
	cursorB.from = fromB;
	cursorB.to = toB;
	cursorB.t = (timeB - (float)rint((float)floor(timeB)));
	BoneKeys * out = dst->keys;
	PoseAdded(root, &out, frame, &cursorA, &cursorB);
}

// Address: 0x0005F060
// Status: matching
// Moves the matrix stack along the collision bone tree below root for the
// animation anim at the time time.
void MoveCollisionTree(CollisionBone * root, Motion * anim, float time) {
	AnimCursor cursor;
	int from = rint((float)floor(time));
	int to = rint((float)ceil(time));
	if (to >= anim->frames) {
		to = 0;
	}
	cursor.keys = anim->keys;
	cursor.from = from;
	cursor.to = to;
	cursor.t = time - (float)from;
	TransformCollisionBones(root->child, &cursor);
}

// Address: 0x0005F0F0
// Status: matching
// Draws the mesh tree root with the animation anim at the time time; kind
// selects the function of g_meshDrawFuncs the meshes call.
void DrawAnimated(Progress * drawer, ProgressMesh * root, Motion * anim, float time, int kind) {
	AnimCursor cursor;
	int from = rint((float)floor(time));
	int to = rint((float)ceil(time));
	if (to >= anim->frames) {
		to = 0;
	}
	cursor.keys = anim->keys;
	cursor.from = from;
	cursor.to = to;
	cursor.t = time - (float)from;
	cursor.kind = kind;
	DrawMeshTreeAtKeys(drawer, root, &cursor);
}
