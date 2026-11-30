/* JSRF Decompilation: JSRF/Event/EventMapping.hpp
The table of the events (0x14 bytes a row, 301 rows up to the id -1, EventFiles): the file of each event id and
three words the event actors read. */

#ifndef EVENTMAPPING_HPP
#define EVENTMAPPING_HPP

struct EventMapping {
	int id;
	char * filename;
	DWORD values[3];   // [1] the frame the event starts on; [2] 0 when the text has no following page (StepSubtitles)
};
extern EventMapping g_eventMappings[];

#endif
