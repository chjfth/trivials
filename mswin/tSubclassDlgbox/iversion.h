#ifndef __tSubclassDlgbox_iversion_h_
#define __tSubclassDlgbox_iversion_h_

#define tSubclassDlgbox_VMAJOR 1
#define tSubclassDlgbox_VMINOR 0
#define tSubclassDlgbox_VPATCH 0
#define tSubclassDlgbox_VTAIL  1

#define tSubclassDlgboxstr__(n) #n
#define tSubclassDlgboxstr(n) tSubclassDlgboxstr__(n)

// The following 4 are used in .rc
#define tSubclassDlgbox_VMAJORs tSubclassDlgboxstr(tSubclassDlgbox_VMAJOR)
#define tSubclassDlgbox_VMINORs tSubclassDlgboxstr(tSubclassDlgbox_VMINOR)
#define tSubclassDlgbox_VPATCHs tSubclassDlgboxstr(tSubclassDlgbox_VPATCH)
#define tSubclassDlgbox_VTAILs  tSubclassDlgboxstr(tSubclassDlgbox_VTAIL)

#define tSubclassDlgbox_NAME "tSubclassDlgbox"

enum {
	tSubclassDlgbox_vmajor = tSubclassDlgbox_VMAJOR,
	tSubclassDlgbox_vminor = tSubclassDlgbox_VMINOR,
	tSubclassDlgbox_vpatch = tSubclassDlgbox_VPATCH,
	tSubclassDlgbox_vtail = tSubclassDlgbox_VTAIL,
};


#endif
