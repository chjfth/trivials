#if 0

// Actual developer can copy these to his own $prjdir\_devdbg\CHHI_DEBUG.h 
// (except that change `#if 0` to `#if 1`).

#undef NDEBUG // always enable assert()

// This dedicated CHHI_DEBUG.h ensures that all CHHI headers receive 
// these same macro values. Different CHHI debug macro values will
// cause different .cpp to see different C++ template code.

#define Editbox_EnableKbdAdjustIntnum_DEBUG   2
#define Editbox_EnableKbdAdjustFloatnum_DEBUG 2

#define JULayout2_DEBUG 1


#endif
