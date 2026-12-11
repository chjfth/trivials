#if 0

// Actual developer can copy these to his own $prjdir/_devdbg/CHHI_DEBUG.h 
// (except that change `#if 0` to `#if 1`).

#undef NDEBUG // always enable assert()

// This dedicated CHHI_DEBUG.h ensures that all CHHI headers receive 
// these same macro values. Different CHHI debug macro values will
// cause different .cpp to see different C++ template code.

#pragma message( "CHHI Loaded: " __FILE__ ) 

// concrete xxx_DEBUG macros for various CHHI libraries/modules (examples):

#define IPlaySound_mswin_DEBUG 2


#endif
