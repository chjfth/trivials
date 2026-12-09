#ifndef __tEditSeeESC_iversion_h_
#define __tEditSeeESC_iversion_h_

#define tEditSeeESC_VMAJOR 1
#define tEditSeeESC_VMINOR 0
#define tEditSeeESC_VPATCH 2
#define tEditSeeESC_VTAIL  0

#define tEditSeeESCstr__(n) #n
#define tEditSeeESCstr(n) tEditSeeESCstr__(n)

// The following 4 are used in .rc
#define tEditSeeESC_VMAJORs tEditSeeESCstr(tEditSeeESC_VMAJOR)
#define tEditSeeESC_VMINORs tEditSeeESCstr(tEditSeeESC_VMINOR)
#define tEditSeeESC_VPATCHs tEditSeeESCstr(tEditSeeESC_VPATCH)
#define tEditSeeESC_VTAILs  tEditSeeESCstr(tEditSeeESC_VTAIL)

#define tEditSeeESC_NAME "tEditSeeESC"

enum {
	tEditSeeESC_vmajor = tEditSeeESC_VMAJOR,
	tEditSeeESC_vminor = tEditSeeESC_VMINOR,
	tEditSeeESC_vpatch = tEditSeeESC_VPATCH,
	tEditSeeESC_vtail = tEditSeeESC_VTAIL,
};


#endif
