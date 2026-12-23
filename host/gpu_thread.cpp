// A Device that queues the game's draws and runs them on the real device in its own thread, up to a frame behind.
// Calls that create or read things wait for it, then run on the caller's thread.
#include <atomic>
#include <thread>
#include <string.h>
#include "gpu.h"
#include "host.h"
#ifdef __APPLE__
#include <pthread/qos.h>
#endif

namespace gpu {
namespace {

// About a microsecond
#if defined(__x86_64__)
constexpr int SPINS = 50;
inline void Pause() { __builtin_ia32_pause(); }
#else
constexpr int SPINS = 2000;
inline void Pause() { __asm__ volatile("yield"); }
#endif

// A position in the queue, in bytes since the start. One thread advances it, the other waits for it and is woken
// once.
struct alignas(128) Mark {
	std::atomic<uint64_t> at { 0 }, wanted { ~0ull };
	void Set(uint64_t to) {
		at.store(to);
		if (to >= wanted.load()) at.notify_one();
	}
	uint64_t Reach(uint64_t least) {
		uint64_t now;
		for (int n = 0; n < SPINS; n++, Pause())
			if ((now = at.load(std::memory_order_acquire)) >= least) return now;
		wanted.store(least);
		while ((now = at.load()) < least) at.wait(now);
		wanted.store(~0ull);
		return now;
	}
};

enum Kind : uint32_t { SKIP, DRAW, CLEAR_COLOUR, CLEAR_DEPTH, COPY, RELEASE_TEXTURE, RELEASE_GEOMETRY, END_FRAME, PRESENT, METADATA };
struct Command {
	uint32_t bytes;
	Kind kind;
	Texture * a, * b;
	Geometry * geometry;
	float f[4];
	UINT n[3];
};
struct DrawCommand {
	Command head;
	Draw draw;
};
constexpr uint64_t QUEUE = 16 << 20, AHEAD = QUEUE / 2, BATCH = 16 << 10;   // in bytes. The drawing thread is told after
																			// each BATCH.
constexpr size_t Round(size_t n) { return (n + 15) & ~(size_t)15; }

class Threaded : public Device {
	Device * const to;
	uint8_t * const queue = (uint8_t *)operator new(QUEUE, std::align_val_t(64));
	Mark written, done;
	std::atomic<bool> held { false };   // the last frame waited for the screen or the GPU
	uint64_t head = 0, told = 0, presented = 0, free = AHEAD;   // game thread only: written, announced, and the limit
	// The last constants written and where they are in the queue. Draws with the same constants reuse them. They are
	// written again before the queue wraps onto them (AHEAD keeps them safe for the drawing thread too).
	struct Sent { const uint8_t * data = nullptr; UINT bytes = 0; uint64_t at = 0; } vertex, pixel;

	void Tell() {
		if (told != head) written.Set(told = head);
	}
	void Wait() {
		Tell();
		done.Reach(head);
	}
	uint8_t * Room(size_t bytes) {
		uint64_t left = QUEUE - head % QUEUE, need = bytes > left ? left + bytes : bytes;
		if (head + need > free) {
			Tell();
			free = done.Reach(head + need > AHEAD ? head + need - AHEAD : 0) + AHEAD;
		}
		if (bytes > left) {
			Command * c = (Command *)(queue + head % QUEUE);
			c->bytes = (uint32_t)left;
			c->kind = SKIP;
			head += left;
		}
		return queue + head % QUEUE;
	}
	void Written(size_t bytes) {
		head += bytes;
		if (head - told >= BATCH) Tell();
	}
	Command * Add(Kind kind, size_t more = 0) {
		size_t bytes = Round(sizeof(Command) + more);
		Command * c = (Command *)Room(bytes);
		c->bytes = (uint32_t)bytes;
		c->kind = kind;
		return c;
	}

	void Run() {
#ifdef __APPLE__
		pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
		pthread_setname_np("draw");
#endif
		double shown = 0;   // seconds the frame took to show
		for (uint64_t at = 0;;) {
			uint64_t end = written.Reach(at + 1);
			while (at != end) {
				Command & c = *(Command *)(queue + at % QUEUE);
				switch (c.kind) {
				case SKIP: break;
				case DRAW: to->Submit(((DrawCommand &)c).draw); break;
				case CLEAR_COLOUR: to->ClearColour(c.a, c.f, c.n[0] ? (const RECT *)(&c + 1) : nullptr, c.n[0]); break;
				case CLEAR_DEPTH: to->ClearDepth(c.a, c.n[0] & 1, c.n[0] & 2, c.f[0], (uint8_t)c.n[1]); break;
				case COPY: to->Copy(c.a, c.b); break;
				case RELEASE_TEXTURE: to->Release(c.a); break;
				case RELEASE_GEOMETRY: to->Release(c.geometry); break;
				case END_FRAME:
					shown = -HostSeconds();
					to->EndFrame(c.a, c.n[0], c.n[1]);
					shown += HostSeconds();
					break;
				case PRESENT:
					shown -= HostSeconds();
					to->Present();
					held = shown + HostSeconds() > 0.001;
					break;
				case METADATA: to->SetHdrMetadata(c.f[0], c.f[1]); break;
				}
				at += c.bytes;
				done.Set(at);
			}
		}
	}

	// Reuses the last draw's constants, or writes them at data
	const void * Constants(const void * now, UINT bytes, Sent & sent, uint8_t *& data) {
		if (bytes != sent.bytes || head - sent.at > QUEUE / 4 || memcmp(now, sent.data, bytes)) {
			memcpy(data, now, bytes);
			sent = { data, bytes, head };
			data += Round(bytes);
		}
		return sent.data;
	}

public:
	Threaded(Device * device) : to(device) { std::thread(&Threaded::Run, this).detach(); }

	void Submit(const Draw & r) override {
		size_t vertices = !r.geometry && r.vertices ? (size_t)r.stride * r.vertexCount : 0, indices = r.geometry ? 0 : (size_t)r.indexCount * 4;
		size_t most = Round(sizeof(DrawCommand)) + Round(r.vertexConstantBytes) + Round(r.pixelConstantBytes) + Round(vertices) + Round(indices);
		if (most > QUEUE / 4) {
			Wait();
			to->Submit(r);
			return;
		}
		DrawCommand & c = *(DrawCommand *)Room(most);
		c.head.kind = DRAW;
		c.draw = r;
		c.draw.kept = true;
		uint8_t * data = (uint8_t *)&c + Round(sizeof c);
		c.draw.vertexConstants = Constants(r.vertexConstants, r.vertexConstantBytes, vertex, data);
		c.draw.pixelConstants = Constants(r.pixelConstants, r.pixelConstantBytes, pixel, data);
		auto put = [&](const void * from, size_t bytes) { void * at = memcpy(data, from, bytes); data += Round(bytes); return at; };
		if (vertices) c.draw.vertices = (const float *)put(r.vertices, vertices);
		if (indices) c.draw.indices = (const uint32_t *)put(r.indices, indices);
		c.head.bytes = (uint32_t)(data - (uint8_t *)&c);
		Written(c.head.bytes);
	}
	void ClearColour(Texture * target, const float rgba[4], const RECT * rects, UINT count) override {
		Command * c = Add(CLEAR_COLOUR, rects ? count * sizeof(RECT) : 0);
		c->a = target;
		memcpy(c->f, rgba, 16);
		c->n[0] = rects ? count : 0;
		if (rects) memcpy(c + 1, rects, count * sizeof(RECT));
		Written(c->bytes);
	}
	void ClearDepth(Texture * target, bool depth, bool stencil, float z, uint8_t s) override {
		Command * c = Add(CLEAR_DEPTH);
		c->a = target;
		c->f[0] = z;
		c->n[0] = depth | stencil << 1;
		c->n[1] = s;
		Written(c->bytes);
	}
	void Copy(Texture * a, Texture * from) override {
		Command * c = Add(COPY);
		c->a = a;
		c->b = from;
		Written(c->bytes);
	}
	void Release(Texture * texture) override {
		Command * c = Add(RELEASE_TEXTURE);
		c->a = texture;
		Written(c->bytes);
	}
	void Release(Geometry * geometry) override {
		Command * c = Add(RELEASE_GEOMETRY);
		c->geometry = geometry;
		Written(c->bytes);
	}
	void EndFrame(Texture * back, UINT width, UINT height) override {
		Command * c = Add(END_FRAME);
		c->a = back;
		c->n[0] = width;
		c->n[1] = height;
		Written(c->bytes);
		Tell();
	}
	void SetHdrMetadata(float most, float average) override {
		Command * c = Add(METADATA);
		c->f[0] = most;
		c->f[1] = average;
		Written(c->bytes);
	}

	const char * Name() override { return to->Name(); }
	float GpuTime() override { return to->GpuTime(); }
	UINT Samples(UINT wanted) override { return to->Samples(wanted); }
	bool HdrLinear() override { return to->HdrLinear(); }
	// called from any thread
	Shader * CreateShader(Stage stage, const std::string & source, uint16_t attributes) override { return to->CreateShader(stage, source, attributes); }
	bool ShaderCached(Stage stage, const std::string & source) override { return to->ShaderCached(stage, source); }

	Texture * CreateTexture(const TextureDesc & desc, const SubData * initial) override { Wait(); return to->CreateTexture(desc, initial); }
	Geometry * CreateGeometry(const float * vertices, UINT stride, UINT vertexCount, const uint32_t * indices, UINT indexCount) override {
		Wait();
		return to->CreateGeometry(vertices, stride, vertexCount, indices, indexCount);
	}
	bool Read(Texture * texture, std::vector<uint8_t> & pixels, UINT & width, UINT & height) override { Wait(); return to->Read(texture, pixels, width, height); }
	// Goes on while the frame is drawn, unless the screen or the GPU is what's slow: that would only add delay
	void Present() override {
		Command * c = Add(PRESENT);
		Written(c->bytes);
		Tell();
		done.Reach(held ? head : presented);
		presented = head;
	}
	void Finish() override { Wait(); }
	void Prepare(const Draw * draws, int count) override { Wait(); to->Prepare(draws, count); }
	void SetVSync(bool on) override { Wait(); to->SetVSync(on); }
	bool SetHdr(bool on) override { Wait(); return to->SetHdr(on); }
	void Resize(UINT width, UINT height) override { Wait(); to->Resize(width, height); }
};

}  // namespace

Device * CreateThreaded(Device * device) {
	static const char * off = getenv("JSRF_DRAWTHREAD");   // 0 turns it off
	if (!device || (off && !atoi(off))) return device;
	return new Threaded(device);
}

}
