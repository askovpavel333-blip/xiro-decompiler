// Copyright (C) 2013-2015 Zeex

// Permission is hereby granted, free of charge, to any person obtaining a






// The above copyright notice and this permission notice shall be included in





// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER




#if defined JIT_INC
	#endinput
#endif
#define JIT_INC




public const bool:__JIT = false;





forward OnJITCompile();





forward OnJITError();





stock bool:IsJITPresent() {
	#emit zero.pri
	#emit lctrl 7
	#emit retn
	return false; 
}







stock bool:IsJITASMJumpCapable() {
	#emit lctrl 6
	#emit move.alt
	#emit lctrl 8
	#emit neq
	#emit retn
	return false; 
}

