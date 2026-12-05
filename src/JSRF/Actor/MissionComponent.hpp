/* JSRF Decompilation: JSRF/Actor/MissionComponent.hpp
The abstract base of the walks and machines a mission object (CFlock) runs as its walker.
*/

#ifndef MISSIONCOMPONENT_HPP
#define MISSIONCOMPONENT_HPP

// The abstract base: slot 0 is pure, 1 to 3 do nothing
struct CMissionComponent_MAYBE {
	CMissionComponent_MAYBE() {}
	virtual void Update() = 0;
	virtual void LateUpdate_MAYBE();
	virtual void Draw(unsigned phase) {}
	virtual void DrawEvent_MAYBE(unsigned phase);
	virtual ~CMissionComponent_MAYBE();                                       // scalar deleting destructor 0x000CC600
};

inline CMissionComponent_MAYBE::~CMissionComponent_MAYBE() {
}

#endif
