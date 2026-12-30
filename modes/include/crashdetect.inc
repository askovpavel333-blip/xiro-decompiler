// Copyright (c) 2013-2015 Zeex
// All rights reserved.

// Redistribution and use in source and binary forms, with or without


// 1. Redistributions of source code must retain the above copyright notice,

// 2. Redistributions in binary form must reproduce the above copyright notice,



// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"


// ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE








#if defined CRASHDETECT_INC
	#endinput
#endif
#define CRASHDETECT_INC


#define PrintAmxBacktrace PrintBacktrace
#define GetAmxBacktrace GetBacktrace

native PrintBacktrace();
native PrintNativeBacktrace();

native GetBacktrace(string[], size = sizeof(string));
native GetNativeBacktrace(string[], size = sizeof(string));

forward OnRuntimeError(code, &bool:suppress);

stock bool:IsCrashDetectPresent() {
	#emit zero.pri
	#emit lctrl 0xFF
	#emit retn
	return false;
}
