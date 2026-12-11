#if 0

#undef NDEBUG // always enable assert()

#pragma message( "CHHI Loaded: " __FILE__ ) 

// This dedicated CHHI_DEBUG.h ensures that all CHHI headers receive 
// these same macro values. Different CHHI debug macro values will
// cause different .cpp to see different C++ template code.

#define InterpretConst_DEBUG 2

#endif
