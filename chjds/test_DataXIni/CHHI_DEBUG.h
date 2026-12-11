#if 0

// Actual developer can copy these to his own $prjdir/devdbg/CHHI_DEBUG.h 
// (except that change `#if 0` to `#if 1`).

#undef NDEBUG // always enable assert()

// This dedicated CHHI_DEBUG.h ensures that all CHHI headers receive 
// these same macro values. Different CHHI debug macro values will
// cause different .cpp to see different C++ template code.

#define Editbox_EnableKbdAdjustNumber_DEBUG 1
#define SimpleIni_DEBUG 1
#define SimpleIniEx_DEBUG 1
#define DataXIni_DEBUG 1

#endif
