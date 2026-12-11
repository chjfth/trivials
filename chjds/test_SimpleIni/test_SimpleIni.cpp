#include <CHHI_DEBUG.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <ps_TCHAR.h>
#include <commdefs.h>
#include <locale.h>
#include <msvc_extras.h>
#include <vaDbgTs.h>
#include <snTprintf.h>
#include <sdring.h>
#include <makeTsdring.h>
#include <chj_mishmash.h>
#include <fsapi.h>
using namespace fsapi;
#include <ospath.h>
using namespace ospath;

#include <SimpleIni.h>
#include <SimpleIniEx.h>

bool IsEqual(const TCHAR *s1, const TCHAR *s2)
{
	return _tcscmp(s1, s2)==0 ? true : false;
}

void test_sample1()
{
	TCHAR sbuf[800] = {};
	sdring<wchar_t> bigstrW; // in order to do exact compare no matter on Unicode or ANSI build

	const TCHAR *inifilename = _T("sample1.ini");

	_tprintf(_T("Test {%s} in test_sample1() ...\n\n"), inifilename);

	SimpleIni ini;
	SimpleIni::ReCode_et err = ini.load(inifilename);
	assert(!err);

	Sdrings ssSections = ini.sections();
	int nsections = ssSections.count();
	assert(nsections==5);
	assert(ssSections[0]==_T("global"));
	assert(ssSections[nsections-1]==_T("section_end"));

	SimpleIni ini_copy = ini; // test for copy-ctor memleak

	int i, DiffAt=-1;
	const TCHAR *secname = nullptr;

	//
	// Test ini.sections() & section_keys().
	// Enumerate all sections, and for each section, enumerate all key-value pairs.
	//

	Sdring bigstr;

	Sdrings section_names = ini.sections();
	for(i=0; i<section_names.count(); i++)
	{
		secname = section_names[i];

		snTprintf(sbuf, _T("Section#%d [%s]\n"), i+1, secname);
		bigstr.append_self(sbuf);
//		_tprintf(_T("%s"), sbuf);

		Sdrings seckeys = ini.section_keys(secname);
		for(int j=0; j<seckeys.count(); j++)
		{
			const TCHAR *keyname = seckeys[j];

			Sdring sval = ini.get(secname, keyname);

			snTprintf(sbuf, _T("'%s' = '%s'\n"), keyname, sval.getptr());
			bigstr.append_self(sbuf);
//			_tprintf(_T("%s"), sbuf);
		}

		// Add an extra line between sections.
		bigstr.append_self(_T("\n"));
//		_tprintf(_T("\n"));
	}

	bigstrW = makeWsdring(bigstr, mTs_UTF8);

	const wchar_t *answerW = L"\
Section#1 [global]\n\
'basedir' = 'd:/testdir'\n\
\n\
Section#2 [section1]\n\
'key1' = '11'\n\
'key2' = '12'\n\
'keym' = 'val first line\n\
val second line'\n\
'greet words' = 'Hello, my friend!'\n\
\n\
Section#3 [section2]\n\
'key1' = '21'\n\
'key2' = '22'\n\
'keym' = '\n\
val line one\n\
val line two\n\
val line three'\n\
'emptykey' = ''\n\
'endkey' = 'endval'\n\
\n\
Section#4 [unicodes]\n\
'key1' = 'ABC\x7535'\n\
\n\
Section#5 [section_end]\n\
'multiline_key_at_file_end' = '001.wav\n\
002.wav\n\
003.mp3'\n\
\n"; //Note: \x7535 (in [unicodes]) is a Unicode code-point(GBK dian).
	assert( sdring<wchar_t>::str_match(bigstrW, answerW, &DiffAt) );

	assert( ini.has_key(_T("section1"), _T("key2")) );
	assert(!ini.has_key(_T("section1"), _T("keyZ")) );

	Sdring val;
	bool haskey = false;
	const TCHAR *sverify = _T("\n")
		_T("val line one\n")
		_T("val line two\n")
		_T("val line three");

	val = ini.get(_T("section2"), _T("keym"));
	assert( IsEqual(val, sverify) );

	val = ini.get(_T("section0"), _T("foo"));
	assert(val.is_empty());

	val = ini.get(_T("section2"), _T("no-such"));
	assert(val.is_empty());
	haskey = ini.has_key(_T("section2"), _T("no-such"));
	assert(!haskey);

	val = ini.get(_T("section2"), _T("emptykey"));
	assert(val.is_empty());
	haskey = ini.has_key(_T("section2"), _T("emptykey"));
	assert(haskey);

	// Test internal virtual keyname "_blanklines_", should not crash.
	val = ini.get(_T("section1"), _T("_blanklines_"));
	assert(IsEqual(val, _T("1"))); // "1" means [section1] has 1 headup blank lines.
	val = ini.get(_T("unicodes"), _T("_blanklines_"));
	assert(IsEqual(val, _T("2"))); // "2" means [unicodes] has 2 headup blank lines.

	//
	// Set some new key-value pairs, then verify
	//

	const TCHAR *key2val = _T("New value \nwith second line");
	const TCHAR *endkeyval = _T("new endval");

	ini.set(_T("section2"), _T("key2"), key2val);
	Sdring newval1 = ini.get(_T("section2"), _T("key2"));

	ini.set(_T("section2"), _T("endkey"), endkeyval);
	Sdring newval2 = ini.get(_T("section2"), _T("endkey"));

	assert( Sdring::str_match(newval1, key2val, &DiffAt) );
	assert( Sdring::str_match(newval2, endkeyval, &DiffAt) );

	const TCHAR *in_newsec = _T("Fruits");
	const TCHAR *in_newkey1 = _T("Apple");
	const TCHAR *in_newkey2 = _T("Pear");
	ini.set(in_newsec, in_newkey1, _T("1"));
	ini.set(in_newsec, in_newkey2, _T("2"));

	Sdring retval1 = ini.get(in_newsec, in_newkey1);
	assert( Sdring::str_match(retval1, _T("1"), &DiffAt) );

	//
	// Add some new key-value pairs, they should appear above 
	// 'next-section headup blank lines'.
	//

	const TCHAR *newkey = _T("newkey");
	const TCHAR *newval = _T("newval");
	ini.set(_T("section1"), newkey, newval);
	Sdring ret_newval = ini.get(_T("section1"), _T("newkey"));
	assert( Sdring::str_match(newval, ret_newval, &DiffAt) );

	ini.set(_T("section2"), newkey, newval);

	// Save whole INI content.

	Sdring initext_gen1 = ini.save_ini_as_string(_T("\n"));

	const TCHAR *saved_inifile = _T("sample1.output.ini");

	err = ini.save(saved_inifile, _T("\r\n")); // Let disk file use \r\n, even on Linux.
	assert(!err);

	ini_copy = ini; // test for copy-assign memleak

	// Read back the saved ini to verify it's content preserves.

	SimpleIni ini2 ;
	err = ini2.load(saved_inifile);
	assert(!err);

	Sdring initext_gen2 = ini2.save_ini_as_string(_T("\n"));

	assert( Sdring::str_match(initext_gen1, initext_gen2, &DiffAt) );

	// Final verify with stock answer file.
	
	const TCHAR *std_answer_file = _T("sample1.modverify.ini");
	assert( binfile_is_match(saved_inifile, std_answer_file, &DiffAt) );

//	_tprintf(_T("\n"));

	ini_copy = std::move(ini2); // test for move-assign memleak
}

void test_iniEx_fallback_save()
{
	const TCHAR * const ar_inifiles[] =
	{
		_T("tier0.ini"), _T("tier1.ini"), _T("tier2fallback.ini")
	};

	bool is_fail = false;
	const TCHAR *ini_need_exist = ar_inifiles[1];
	const TCHAR *ini_output_new = ar_inifiles[2];

	_tprintf(_T("Test {%s} in test_iniEx_fallback_save() ...\n\n"), ini_need_exist);

	// First delete ini_output_new.

	file_delete(ini_output_new);
	assert( !file_exists(ini_output_new) );

	SimpleIniEx ini;
	bool succ = ini.load_cascade(ar_inifiles, ARRAY_SIZE(ar_inifiles), SimpleIniEx::LoadMerge);
	if(!succ) {
		_tprintf(_T("[ERROR]Test input-file %s SHOULD exist for the test to run.\n"), ini_need_exist);
	}
	assert(succ);

	// Here, we temporarily TURN-ON readonly for tier1.ini, so that later 
	// save_cascade() will write to tier2fallback.ini.

	succ = file_mark_readonly(ini_need_exist, true);
	if(!succ) {
		_tprintf(_T("[ERROR]Test input-file %s marking readonly -- fail!\n"), ini_need_exist);
	}
	assert(succ);

	// Write current-time as key-value.
	TCHAR sznowtime[40];
	va_now_ymdhms(sznowtime, ARRAY_SIZE(sznowtime));

	SimpleIni::ReCode_et err = ini.set(_T("foosec"), _T("nowtime"), sznowtime);
	if(err) {
		_tprintf(_T("[ERROR]Unexpected! In test_iniEx(), ini.set() fail!\n"));
		is_fail = true;
	}
	
	Sdring sout_inifile;
	succ = ini.save_cascade(&sout_inifile);
	if(!succ) {
		_tprintf(_T("[ERROR] ini.save_cascade() fail!\n"));
		is_fail = true;
	}

	// TURN-OFF readonly for tier1.ini (back to normal)
	assert( file_mark_readonly(ini_need_exist, false) );

	assert(!is_fail);
	
	Sdring ini_output_fullpath = fullpath_from_rela(ini_output_new);
	assert( Sdring::str_match(ini_output_fullpath, sout_inifile) );

	// Verify the written content.

	SimpleIni iniout;
	err = iniout.load(ini_output_new);
	assert(!err);

	Sdring rs_nowtime = iniout.get(_T("foosec"), _T("nowtime"));
	assert( Sdring::str_match(sznowtime, rs_nowtime) );
}

void test_iniEx_merge()
{
	const TCHAR * const ar_ini_tiers[] =
	{
		_T("tier1.ini"), _T("tier2.ini")
	};

	const TCHAR *ini_need_exist1 = ar_ini_tiers[0];
	const TCHAR *ini_need_exist2 = ar_ini_tiers[1];
	const TCHAR *ini_output_new    = _T("merged.output.ini");
	const TCHAR *ini_output_verify = _T("merged.verify.ini");

	_tprintf(_T("Test {%s,%s} test_iniEx_merge() ...\n\n"), ini_need_exist1, ini_need_exist2);


	Sdring initext_append = fsapi::load_textfile_simple(ini_need_exist2);
	// verify the input is as expected.
	const TCHAR *strfound = _tcsstr(initext_append, _T("This INI overlays tierl.ini"));
	assert(strfound);

	// First delete ini_output_new.

	file_delete(ini_output_new);
	assert(!file_exists(ini_output_new));

	// Check input file existence.
	bool exist1 = fsapi::file_exists(ini_need_exist1);
	bool exist2 = fsapi::file_exists(ini_need_exist2);
	if (!(exist1 && exist2)) {
		_tprintf(_T("[ERROR]Test input-file %s and %s SHOULD exist for the test to run.\n"),
			ini_need_exist1, ini_need_exist2);
		assert(exist1 && exist2);
		return;
	}

	SimpleIniEx ini;
	bool succ = ini.load_cascade(ar_ini_tiers, ARRAY_SIZE(ar_ini_tiers), SimpleIniEx::LoadMerge);
	assert(succ);

	ini.save(ini_output_new, _T("\r\n"));

	// Verify ini_output_new as text file .

	int DiffAt = -1;
	Sdring initext_new = fsapi::load_textfile_simple(ini_output_new);
	strfound = _tcsstr(initext_new, 
		_T("tier1 comment1") // this sub-string appears in tier1.ini[foosec], must vanish in output
	);
	assert(!strfound);
	strfound = _tcsstr(initext_new,
		_T("tier1 comment2") // this sub-string appears in tier1.ini[foosec], must vanish in output
	);
	assert(!strfound);
	strfound = _tcsstr(initext_new,
		_T("tier1 [barsec] comments") // this appears in tier1.ini[barsec], whole section should migrate to merged output.
	);
	assert(strfound);
	//
	assert(binfile_is_match(ini_output_new, ini_output_verify, &DiffAt));
}

void test_dupkeys_and_dupsectoins()
{
	const TCHAR *inifileload = _T("dupkey.ini");
	const TCHAR *inifilesave = _T("dupkey.output.ini");
	const TCHAR *inifileverify = _T("dupkey.modverify.ini");

	_tprintf(_T("Test {%s} in test_dupkeys_and_dupsectoins() ...\n\n"), inifileload);

	SimpleIni ini;
	SimpleIni::ReCode_et err = ini.load(inifileload);
	assert(!err);

	Sdring fookey1 = ini.get(_T("foosec"), _T("key1"));
	assert(fookey1==_T("13"));
	
	Sdring fookey2 = ini.get(_T("foosec"), _T("key2"));
	assert(fookey2 == _T("22"));

	Sdring barkey1 = ini.get(_T("barsec"), _T("key1"));
	assert(barkey1 == _T(""));

	Sdring barkey2 = ini.get(_T("barsec"), _T("key2"));
	assert(barkey2 == _T("200"));

	err = ini.save(inifilesave, _T("\r\n"));

	int DiffAt = -1;
	assert(binfile_is_match(inifilesave, inifileverify, &DiffAt));

	// Check that the duplication-marked key should exist in output INI.
	SimpleIniEx ini2;
	SimpleIni::ReCode_et err2 = ini2.load(inifileverify);
	Sdring key1n2 = ini2.get(_T("foosec"), _T("key1#2"));
	assert(key1n2 == _T("12"));
}

void do_test0()
{
	SimpleIni ini;
//	SimpleIni::ReCode_et err = ini.load(_T("test.ini"));
//	assert(!err);
}

int _tmain(int argc, TCHAR* argv[])
{
	setlocale(LC_ALL, "");

	MSVCRT_MemCheckStart(foo);

	const TCHAR *inisample =_T("sample1.ini");
	if(!file_exists(inisample))
	{
		_tprintf(_T("CWD to EXE dir due to '%s' not found in current dir.\n"), inisample);
		bool succ = switch_to_exedir();
		assert(succ);
	}

	do_test0();

	test_sample1();

	test_iniEx_fallback_save();

	test_iniEx_merge();

	test_dupkeys_and_dupsectoins();

	bool isleak = MSVCRT_MemCheckEnd_IsLeak(foo);
	if (isleak) {
		printf("Memleak in my C++ code.\n");
		return 4;
	}
	else {
		printf("(No mem-leak.)\n");
		return 0;
	}
}
