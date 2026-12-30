// Copyright (C) 2014-2015 Zeex
// All rights reserved.

// Redistribution and use in source and binary forms, with or without


// 1. Redistributions of source code must retain the above copyright notice,

// 2. Redistributions in binary form must reproduce the above copyright notice,



// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"


// ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE








#if defined PROFILER_PROFILER_INC
	#endinput
#endif
#define PROFILER_PROFILER_INC

enum ProfilerState {
  PROFILER_DISABLED,
  PROFILER_ATTACHING,
  PROFILER_ATTACHED,
  PROFILER_STARTING,
  PROFILER_STARTED,
  PROFILER_STOPPING,
  PROFILER_STOPPED
};

native ProfilerState:Profiler_GetState();
native Profiler_Start();
native Profiler_Stop();
native Profiler_Dump();
