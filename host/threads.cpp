// Threads the game creates suspended. Windows starts a thread by running the DLLs' thread attach code under the
// loader lock; CRI's ADX suspends and resumes its threads from outside at any time, which the Xbox allows, and a
// thread suspended there holds the loader lock for good. Such a thread here runs its start first and stops itself
// after it, so a suspension always finds it in the game's code.
#include <windows.h>

namespace {

struct Start {
	LPTHREAD_START_ROUTINE routine;
	void * parameter;
	HANDLE started;
};

DWORD WINAPI Trampoline(void * data) {
	Start start = *(Start *)data;
	SetEvent(start.started);
	SuspendThread(GetCurrentThread());
	return start.routine(start.parameter);
}

}  // namespace

extern "C" HANDLE __stdcall HostCreateThread(SECURITY_ATTRIBUTES * security, SIZE_T stack, LPTHREAD_START_ROUTINE routine,
                                            void * parameter, DWORD flags, DWORD * id) {
	if (!(flags & CREATE_SUSPENDED)) return CreateThread(security, stack, routine, parameter, flags, id);
	Start start = { routine, parameter, CreateEventA(nullptr, TRUE, FALSE, nullptr) };
	HANDLE thread = CreateThread(security, stack, Trampoline, &start, flags & ~CREATE_SUSPENDED, id);
	if (!thread) {
		CloseHandle(start.started);
		return nullptr;
	}
	WaitForSingleObject(start.started, INFINITE);
	CloseHandle(start.started);
	// past SetEvent it holds no lock; wait until it has stopped itself, so the caller's ResumeThread starts it
	for (;;) {
		DWORD count = SuspendThread(thread);
		ResumeThread(thread);
		if (count >= 1) break;
		Sleep(0);
	}
	return thread;
}
