#if 0

// Actual developer can copy these to his own $prjdir\_devdbg\CHHI_DEBUG.h 
// (and remember to change `#if 0` to `#if 1`)

#undef NDEBUG // always enable assert()

// This dedicated CHHI_DEBUG.h ensures that all CHHI headers receive 
// these same macro values. Different CHHI debug macro values will
// cause different .cpp to see different C++ template code.


// concrete xxx_DEBUG macros for various CHHI libraries/modules (examples):
#define MyLibname_DEBUG 3
#define Editbox_EnableKbdAdjustNumber_DEBUG 2
#define SimpleIni_DEBUG 2
#define SimpleIniEx_DEBUG 2
#define DataXIni_DEBUG 1

// User CHHI.cpp often needs this:
// #define CHHI_ALL_IMPL
// #include <CHHI_vaDBG_is_vaDbgTs.h>


#endif
