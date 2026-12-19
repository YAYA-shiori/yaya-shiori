/*
 * POSIX smoke test for yaya (libaya5.so / libyaya.bundle)
 *
 * Usage: posix_smoke <path to library> <empty directory>
 *
 * dlopen() the built library and run SHIORI load / request / unload.
 * Loading an empty directory makes yaya start in shell mode, which EVALs
 * the request text and returns the result, so no dictionary is needed.
 *
 * The directory may have a non-ASCII (UTF-8) name; the tests also create files
 * with Japanese names in it, and check character set conversions.
 *
 * The library path must contain '/' (otherwise dlopen searches the library path).
 * This file is ASCII only: non-ASCII text is written as UTF-8 \x escapes.
 * The expected values of the common cases are the results of yaya.exe on Windows.
 */
#include <dlfcn.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

typedef int (*load_fn)(char *h, long len);
typedef int (*unload_fn)(void);
typedef char *(*request_fn)(char *h, long *len);
typedef long (*multi_load_fn)(char *h, long len);
typedef int (*multi_unload_fn)(long id);

static request_fn p_request;
static int failures;

struct test_case {
	const char *label;
	const char *expr;
	const char *expected;
};

/*
 * Cases that behave the same on Windows.
 * "\xE6\x97\xA5\xE6\x9C\xAC" is "nihon" (2 kanji), "\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt" is "nihongo.txt",
 * "\xE3\x82\xB5\xE3\x83\x96" is "sabu" (a subdirectory), "\xEF\xBD\x9E" is FULLWIDTH TILDE.
 */
static const struct test_case common_cases[] = {
	{ "add/mul", "1+2*3", "7" },
	{ "string concat", "\"ab\"+\"cd\"", "abcd" },
	{ "REPLACE", "REPLACE(\"hello\",\"l\",\"L\")", "heLLo" },
	{ "RE_SEARCH", "RE_SEARCH(\"abc123def\",\"\\d+\")", "1" },
	{ "RE_MATCH exact", "RE_MATCH(\"ab\",\"a|ab\")", "1" },
	{ "RE_MATCH not exact", "RE_MATCH(\"123x\",\"\\d+\")", "0" },
	{ "RE_GREP", "RE_GREP(\"a1b22c333\",\"\\d+\")", "3" },
	{ "RE_REPLACE", "RE_REPLACE(\"a-b-c\",\"-\",\"+\",1)", "a+b-c" },
	{ "RE_REPLACEEX group", "RE_REPLACEEX(\"2024-05\",\"(\\d+)-(\\d+)\",\"$2/$1\")", "05/2024" },
	{ "RE_REPLACEEX count", "RE_REPLACEEX(\"aaaa\",\"a\",\"b\",2)", "bbaa" },
	{ "RE_SEARCH subroutine local var", "_d = \"\\d+\"\nRE_SEARCH(\"a12\",\"^a(?&d)$\")", "1" },
	{ "RE_SEARCH subroutine local var no match", "_d = \"\\d+\"\nRE_SEARCH(\"ax\",\"^a(?&d)$\")", "0" },
	{ "RE_SEARCH subroutine global var", "re_dd = \"\\d\\d\"\nRE_SEARCH(\"2024\",\"^(?&re_dd)(?&re_dd)$\")", "1" },
	{ "RE_SEARCH utf8", "RE_SEARCH(\"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E\",\"\xE6\x9C\xAC.\")", "1" },
	{ "while loop", "_s = 0\n_i = 0\nwhile _i < 5 {\n _s += _i\n _i++\n}\n_s", "10" },
	{ "THREADSTART/JOIN/RESULT", "_id = THREADSTART(\"request\", \"1+2\")\n_r = THREADJOIN(_id)\nTOSTR(_r) + \",\" + TOSTR(THREADRESULT(_id))", "1,3" },
	{ "THREADSTOP cancels SLEEP", "_id = THREADSTART(\"request\", \"SLEEP(60000)\")\n_r = THREADSTOP(_id)\n_r = THREADJOIN(_id, 5000)\nTOSTR(_r) + \",\" + TOSTR(THREADSTATE(_id))", "1,2" },
	{ "utf8 concat",
	  "\"\xE3\x81\x82\xE3\x81\x84\"+\"\xE3\x81\x86\"",
	  "\xE3\x81\x82\xE3\x81\x84\xE3\x81\x86" },
	{ "STRLEN",
	  "STRLEN(\"\xE3\x81\x82\xE3\x81\x84\xE3\x81\x86\")",
	  "3" },
	{ "enc sjis",
	  "STRENCODE(\"\xE6\x97\xA5\xE6\x9C\xAC\",\"Shift_JIS\")",
	  "%93%FA%96%7B" },
	{ "enc eucjp",
	  "STRENCODE(\"\xE6\x97\xA5\xE6\x9C\xAC\",\"EUC-JP\")",
	  "%C6%FC%CB%DC" },
	{ "enc jis",
	  "STRENCODE(\"\xE6\x97\xA5\xE6\x9C\xAC\",\"ISO-2022-JP\")",
	  "%1B%24BF%7CK%5C%1B%28B" },
	{ "enc tilde",
	  "STRENCODE(\"\xEF\xBD\x9E\",\"Shift_JIS\")",
	  "%81%60" },
	{ "enc big5",
	  "STRENCODE(\"\xE4\xB8\xAD\xE6\x96\x87\",\"BIG5\")",
	  "%A4%A4%A4%E5" },
	{ "enc gb",
	  "STRENCODE(\"\xE4\xB8\xAD\xE6\x96\x87\",\"GB2312\")",
	  "%D6%D0%CE%C4" },
	{ "enc kr",
	  "STRENCODE(\"\xED\x95\x9C\xEA\xB8\x80\",\"EUC-KR\")",
	  "%C7%D1%B1%DB" },
	{ "enc unconv",
	  "STRENCODE(\"A\xED\x95\x9C" "B\",\"Shift_JIS\")",
	  "A%3FB" },
	{ "dec sjis",
	  "STRDECODE(\"%93%FA%96%7B\",\"Shift_JIS\")",
	  "\xE6\x97\xA5\xE6\x9C\xAC" },
	{ "dec tilde",
	  "STRDECODE(\"%81%60\",\"Shift_JIS\")",
	  "\xEF\xBD\x9E" },
	{ "dec jis",
	  "STRDECODE(STRENCODE(\"\xE6\x97\xA5\xE6\x9C\xAC\",\"ISO-2022-JP\"),\"ISO-2022-JP\")",
	  "\xE6\x97\xA5\xE6\x9C\xAC" },
	{ "fwrite sjis",
	  "_d = FCHARSET(\"Shift_JIS\")\n_d = FOPEN(\"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\",\"w\")\n_d = FWRITE2(\"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\",\"\xE6\x97\xA5\xE6\x9C\xAC\")\n_d = FCLOSE(\"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\")\nFSIZE(\"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\")",
	  "4" },
	{ "fread sjis",
	  "_d = FCHARSET(\"Shift_JIS\")\n_d = FOPEN(\"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\",\"r\")\n_s = FREAD(\"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\")\n_d = FCLOSE(\"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\")\n_s",
	  "\xE6\x97\xA5\xE6\x9C\xAC" },
	{ "MKDIR",
	  "MKDIR(\"\xE3\x82\xB5\xE3\x83\x96\")",
	  "1" },
	{ "FENUM dir",
	  "ASEARCH(\"\\\xE3\x82\xB5\xE3\x83\x96\",SPLIT(FENUM(\".\"), \",\")) >= 0",
	  "1" },
	{ "FENUM file",
	  "ASEARCH(\"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\", SPLIT(FENUM(\".\"), \",\")) >= 0",
	  "1" },
	{ "FCOPY to dir",
	  "FCOPY(\"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\",\"\xE3\x82\xB5\xE3\x83\x96\")",
	  "1" },
	{ "FCOPY result",
	  "FSIZE(\"\xE3\x82\xB5\xE3\x83\x96/\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\")",
	  "4" },
	{ "FCOPY self",
	  "FCOPY(\"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\",\".\")",
	  "0" },
	{ "FCOPY self kept",
	  "FSIZE(\"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\")",
	  "4" },
	{ "FMOVE exists",
	  "FMOVE(\"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\",\"\xE3\x82\xB5\xE3\x83\x96\")",
	  "0" },
	{ "FMOVE to dir",
	  "_d = FDEL(\"\xE3\x82\xB5\xE3\x83\x96/\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\")\nFMOVE(\"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\",\"\xE3\x82\xB5\xE3\x83\x96\")",
	  "1" },
	{ "FMOVE result",
	  "FSIZE(\"\xE3\x82\xB5\xE3\x83\x96/\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\")",
	  "4" },
	{ "FMOVE back",
	  "FMOVE(\"\xE3\x82\xB5\xE3\x83\x96/\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\",\".\")",
	  "1" },
	{ "FMOVE back result",
	  "FSIZE(\"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\")",
	  "4" },
	{ "FDEL dir",
	  "FDEL(\"\xE3\x82\xB5\xE3\x83\x96\")",
	  "0" },
	{ "RMDIR file",
	  "RMDIR(\"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\")",
	  "0" },
	{ "RMDIR not empty",
	  "_d = FCOPY(\"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\",\"\xE3\x82\xB5\xE3\x83\x96\")\nRMDIR(\"\xE3\x82\xB5\xE3\x83\x96\")",
	  "0" },
	{ "FDEL file",
	  "FDEL(\"\xE3\x82\xB5\xE3\x83\x96/\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\")",
	  "1" },
	{ "RMDIR dir",
	  "RMDIR(\"\xE3\x82\xB5\xE3\x83\x96\")",
	  "1" },
	{ "FATTRIB file",
	  "_a = FATTRIB(\"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\")\n_a[2] + _a[3] * 10 + _a[6] * 100",
	  "0" },
	{ "FATTRIB dir",
	  "_a = FATTRIB(\".\")\n_a[2]",
	  "1" },
	{ "FATTRIB ctime",
	  "_a = FATTRIB(\"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\")\n_a[9] > 0 && _a[10] > 0",
	  "1" },
	{ "GETMEMINFO",
	  "_a = GETMEMINFO()\nARRAYSIZE(_a) == 5 && _a[0] >= 0 && _a[0] <= 100 && _a[1] > 0 && _a[2] > 0 && _a[2] <= _a[1] && _a[3] > 0 && _a[4] > 0 && _a[4] <= _a[3]",
	  "1" },
	{ "GETTICKCOUNT",
	  "_a = GETTICKCOUNT()\n_b = GETTICKCOUNT()\n_a > 0 && _b >= _a",
	  "1" },
	{ "real to string and back",
	  "TOREAL(\"1.5\")*2",
	  "3.000000" },
	{ "STRFORM real",
	  "STRFORM(\"v=$.2f x\",1.5)",
	  "v=1.50 x" },
	{ "TOUPPER C mode keeps non-ASCII",
	  "TOUPPER(\"a\xC3\xA9\",\"C\")",
	  "A\xC3\xA9" },
	{ "TOUPPER unknown locale falls back to C",
	  "TOUPPER(\"abc\",\"xx-ZZ\")",
	  "ABC" },
	{ "GETSETTING locale",
	  "_a = GETSETTING(\"coreinfo.locale\") + GETSETTING(\"coreinfo.uilocale\")\nSTRLEN(_a) >= 0",
	  "1" },
	{ "GETTIME UTC",
	  "GETTIME(0,\"UTC\")",
	  "1970,1,1,4,0,0,0,0,0" },
	{ "GETTIME fixed offset",
	  "GETTIME(1704067200,\"-05:00\")",
	  "2023,12,31,0,19,0,0,364,0" },
	{ "GETTIME offset seconds",
	  "GETTIME(0,19800)",
	  "1970,1,1,4,5,30,0,0,0" },
	{ "GETTIME yday is 0-based",
	  "GETTIME(1719792000,\"UTC\")",
	  "2024,7,1,1,0,0,0,182,0" },
	{ "GETSECCOUNT UTC",
	  "GETSECCOUNT(2024,1,1,0,0,0,0,\"UTC\")",
	  "1704067200" },
	{ "GETSECCOUNT fixed offset",
	  "GETSECCOUNT(2024,1,1,0,0,0,0,\"+09:00\")",
	  "1704034800" },
	{ "GETSECCOUNT takes GETTIME result as is",
	  "GETSECCOUNT(GETTIME(1704067200))",
	  "1704067200" },
	{ "GETSECCOUNT takes modified GETTIME result",
	  "_a = GETTIME(1704067200)\n_a[2] = _a[2] + 10\nGETSECCOUNT(_a) - 1704067200",
	  "864000" },
	{ "GETSECCOUNT 2100 is not a leap year",
	  "GETSECCOUNT(2100,3,1,0,0,0,0,\"UTC\")",
	  "4107542400" },
	{ "GETSECCOUNT text GMT",
	  "GETSECCOUNT(\"Sun, 06 Nov 1994 08:49:37 GMT\")",
	  "784111777" },
	{ "GETSECCOUNT text offset",
	  "GETSECCOUNT(\"Sun, 06 Nov 1994 14:19:37 +05:30\")",
	  "784111777" },
	{ "GETSECCOUNT text RFC850 minus offset",
	  "GETSECCOUNT(\"Sunday, 06-Nov-94 03:49:37 -0500\")",
	  "784111777" },
	{ "GETSECCOUNT text invalid",
	  "GETSECCOUNT(\"garbage\")",
	  "-1" },
	{ "GETTIME out of range",
	  "GETTIME(99999999999999999)",
	  "-1" },
	{ "GETSECCOUNT ISO 8601 Z",
	  "GETSECCOUNT(\"2024-01-01T00:00:00Z\")",
	  "1704067200" },
	{ "GETSECCOUNT ISO 8601 offset",
	  "GETSECCOUNT(\"2024-01-01T09:00:00+09:00\")",
	  "1704067200" },
	{ "GETSECCOUNT ISO 8601 minus offset",
	  "GETSECCOUNT(\"2023-12-31T19:00:00-05:00\")",
	  "1704067200" },
	{ "GETSECCOUNT ISO 8601 fraction and lowercase",
	  "GETSECCOUNT(\"2024-01-01t00:00:00.999z\")",
	  "1704067200" },
	{ "GETSECCOUNT ISO 8601 basic format",
	  "GETSECCOUNT(\"20240101T000000Z\")",
	  "1704067200" },
	{ "GETSECCOUNT ISO 8601 24:00",
	  "GETSECCOUNT(\"2024-02-29T24:00:00Z\")",
	  "1709251200" },
	{ "GETSECCOUNT ISO 8601 no such day",
	  "GETSECCOUNT(\"2024-02-30T00:00:00Z\")",
	  "-1" },
	{ "GETSECCOUNT ISO 8601 trailing garbage",
	  "GETSECCOUNT(\"2024-01-01T00:00:00Zjunk\")",
	  "-1" },
	{ "GETTIMEZONE size",
	  "ARRAYSIZE(GETTIMEZONE())",
	  "4" },
	{ "GETTIMEZONE out of range",
	  "GETTIMEZONE(99999999999999999)",
	  "-1" },
	{ "GETSETTING timezone",
	  "STRLEN(GETSETTING(\"coreinfo.timezone\")) >= 0",
	  "1" },
	{ "SERIALIZEVAR scalars",
	  "sv_i = -5\nsv_d = 2.5\nSERIALIZEVAR(\"sv_i\") + \"|\" + SERIALIZEVAR(\"sv_d\")",
	  "-5|2.5" },
	{ "SERIALIZEVAR string",
	  "sv_s = \"a,b:c\"\nSERIALIZEVAR(\"sv_s\")",
	  "\"a,b:c\"" },
	{ "SERIALIZEVAR array",
	  "sv_a = (1, \"x\", 2.5)\nSERIALIZEVAR(\"sv_a\")",
	  "1:\"x\":2.5" },
	{ "DESERIALIZEVAR hash roundtrip",
	  "_h = IHASH(\"a\", 1, \"b\", \"x\")\n_r = DESERIALIZEVAR(\"sv_h\", SERIALIZEVAR(\"_h\"))\nSERIALIZEVAR(\"sv_h\")",
	  "\"a\"=1:\"b\"=\"x\"" },
	{ "DESERIALIZEVAR local nested",
	  "_x = IARRAY\n_x[0] = IHASH(\"k\", 1)\n_x[1] = \"s\"\n_r = DESERIALIZEVAR(\"_y\", SERIALIZEVAR(\"_x\"))\nSERIALIZEVAR(\"_y\")",
	  "IHASH{\"k\"=1:IHASH=IHASH}:\"s\"" },
	{ "DESERIALIZEVAR type",
	  "_r = DESERIALIZEVAR(\"sv_t\", \"0.5\")\nGETTYPE(sv_t)",
	  "2" },
	{ "DESERIALIZEVAR -inf",
	  "_r = DESERIALIZEVAR(\"sv_inf\", \"-inf\")\nSERIALIZEVAR(\"sv_inf\")",
	  "-inf" },
	{ "DESERIALIZEVAR bad text",
	  "DESERIALIZEVAR(\"sv_bad\", \"abc\")",
	  "0" },
	{ "DESERIALIZEVAR bad text leaves variable",
	  "_r = DESERIALIZEVAR(\"sv_bad\", \"abc\")\nISVAR(\"sv_bad\")",
	  "0" },
	{ "SERIALIZEVAR missing",
	  "\"[\" + SERIALIZEVAR(\"sv_none\") + \"]\"",
	  "[]" },
};

/*
 * Cases that depend on the host's time zone. The test sets TZ itself
 * (US Eastern with explicit rules, so it does not need zoneinfo files).
 * Windows ignores TZ, so these are POSIX only.
 */
static const struct test_case tz_cases[] = {
	{ "GETTIME local summer",
	  "GETTIME(1719792000)",
	  "2024,6,30,0,20,0,0,181,1" },
	{ "GETTIME local winter",
	  "GETTIME(1704067200)",
	  "2023,12,31,0,19,0,0,364,0" },
	{ "GETSECCOUNT local summer",
	  "GETSECCOUNT(2024,7,1,0,8,0,0)",
	  "1719835200" },
	{ "GETSECCOUNT local winter",
	  "GETSECCOUNT(2024,1,1,0,0,0,0)",
	  "1704085200" },
	{ "GETSECCOUNT local, time zone given",
	  "GETSECCOUNT(2024,7,1,0,12,0,0,\"local\")",
	  "1719849600" },
	{ "GETSECCOUNT ISO 8601 without zone is local",
	  "GETSECCOUNT(\"2024-07-01T08:00:00\")",
	  "1719835200" },
	{ "GETTIMEZONE summer offset",
	  "GETTIMEZONE(1719792000)[0]",
	  "-14400" },
	{ "GETTIMEZONE summer isdst",
	  "GETTIMEZONE(1719792000)[1]",
	  "1" },
	{ "GETTIMEZONE summer name",
	  "GETTIMEZONE(1719792000)[2]",
	  "EDT" },
	{ "GETTIMEZONE winter offset",
	  "GETTIMEZONE(1704067200)[0]",
	  "-18000" },
	{ "GETTIMEZONE winter name",
	  "GETTIMEZONE(1704067200)[2]",
	  "EST" },
	{ "GETSETTING timezone is TZ",
	  "GETSETTING(\"coreinfo.timezone\")",
	  "EST5EDT,M3.2.0,M11.1.0" },
};

/* Cases for POSIX only (files made by setup_dir(), processes, signals) */
static const struct test_case posix_cases[] = {
	{ "FATTRIB normal", "_a = FATTRIB(\"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt\")\n_a[4]", "1" },
	{ "FATTRIB hidden", "_a = FATTRIB(\".hidden\")\n_a[3] * 10 + _a[4]", "10" },
	{ "FENUM symlink to dir", "ASEARCH(\"\\link\", SPLIT(FENUM(\".\"), \",\")) >= 0", "1" },
	{ "EXECUTE_WAIT exit code", "EXECUTE_WAIT(\"sh\", \"-c 'exit 3'\")", "3" },
	{ "EXECUTE_WAIT full path", "EXECUTE_WAIT(\"/bin/sh\", \"-c 'exit 4'\")", "4" },
	{ "EXECUTE_WAIT dir and UTF-8 args", "EXECUTE_WAIT(\"sh\", \"-c 'test -f \xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt'\", \".\")", "0" },
	/* EXECUTE_CAPTURE */
	{ "EXECUTE_CAPTURE stdout", "_r = EXECUTE_CAPTURE(\"echo\", \"hello\")\n_r['stdout'] == 'hello' + CHR(10)", "1" },
	{ "EXECUTE_CAPTURE status and exit code", "_r = EXECUTE_CAPTURE(\"sh\", \"-c 'exit 3'\")\n_r['status'] + ',' + _r['exitcode']", "ok,3" },
	{ "EXECUTE_CAPTURE stderr separate", "_r = EXECUTE_CAPTURE(\"sh\", \"-c 'echo err 1>&2'\")\nSTRLEN(_r['stdout']) + ',' + STRLEN(_r['stderr'])", "0,4" },
	{ "EXECUTE_CAPTURE stderr merge", "_r = EXECUTE_CAPTURE(\"sh\", \"-c 'echo err 1>&2'\", \"\", IHASH(\"stderr\", \"merge\"))\nSTRLEN(_r['stdout']) + ',' + STRLEN(_r['stderr'])", "4,0" },
	{ "EXECUTE_CAPTURE stderr discard", "_r = EXECUTE_CAPTURE(\"sh\", \"-c 'echo out; echo err 1>&2'\", \"\", IHASH(\"stderr\", \"discard\"))\nSTRLEN(_r['stdout']) + ',' + STRLEN(_r['stderr'])", "4,0" },
	{ "EXECUTE_CAPTURE stdin", "_r = EXECUTE_CAPTURE(\"cat\", \"\", \"\", IHASH(\"stdin\", \"abc\"))\n_r['stdout'] == 'abc'", "1" },
	{ "EXECUTE_CAPTURE stdin UTF-8", "_r = EXECUTE_CAPTURE(\"cat\", \"\", \"\", IHASH(\"stdin\", CHR(12354)))\n_r['stdout'] == CHR(12354)", "1" },
	{ "EXECUTE_CAPTURE no stdin gives EOF", "_r = EXECUTE_CAPTURE(\"cat\")\n_r['status'] + ',' + STRLEN(_r['stdout'])", "ok,0" },
	{ "EXECUTE_CAPTURE SIGPIPE is not ignored in the command", "_r = EXECUTE_CAPTURE(\"sh\", \"-c 'yes | head -n 3'\")\n_r['status'] + ',' + _r['exitcode'] + ',' + STRLEN(_r['stdout']) + ',' + STRLEN(_r['stderr'])", "ok,0,6,0" },
	{ "EXECUTE_CAPTURE dir and UTF-8 args", "_r = EXECUTE_CAPTURE(\"sh\", \"-c 'test -f \xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt'\", \".\")\n_r['exitcode']", "0" },
	{ "EXECUTE_CAPTURE missing dir", "_r = EXECUTE_CAPTURE(\"echo\", \"x\", \"no_such_dir_xyz\")\n_r['status'] + ',' + _r['exitcode']", "failed,-1" },
	{ "EXECUTE_CAPTURE timeout", "_r = EXECUTE_CAPTURE(\"sleep\", \"20\", \"\", IHASH(\"timeout\", 500))\n_r['status'] + ',' + _r['exitcode']", "timeout,-1" },
	{ "EXECUTE_CAPTURE timeout kills the process group", "_r = EXECUTE_CAPTURE(\"sh\", \"-c 'sleep 20 & wait'\", \"\", IHASH(\"timeout\", 500))\n_r['status']", "timeout" },
	{ "EXECUTE_CAPTURE output limit", "_r = EXECUTE_CAPTURE(\"sh\", \"-c 'yes | head -c 100000'\", \"\", IHASH(\"maxsize\", 1000))\n_r['status'] + ',' + STRLEN(_r['stdout'])", "truncated,1000" },
	{ "EXECUTE_CAPTURE large stdin and stdout", "_s = 'abcdefghi' + CHR(10)\n_i = 0\nwhile _i < 18 { _s = _s + _s; _i = _i + 1 }\n_r = EXECUTE_CAPTURE(\"cat\", \"\", \"\", IHASH(\"stdin\", _s))\n_r['status'] + ',' + (_r['stdout'] == _s)", "ok,1" },
	{ "EXECUTE_CAPTURE large stderr only", "_r = EXECUTE_CAPTURE(\"sh\", \"-c 'yes yyyyyyyyy | head -c 3000000 1>&2'\")\n_r['status'] + ',' + STRLEN(_r['stdout']) + ',' + STRLEN(_r['stderr'])", "ok,0,3000000" },
	{ "EXECUTE_CAPTURE invalid option", "_r = EXECUTE_CAPTURE(\"echo\", \"x\", \"\", IHASH(\"stderr\", \"bogus\"))\n_r['status']", "failed" },
	/* the command exits at once but a background process keeps writing (every 0.2s, shorter than the 500ms drain idle time) */
	{ "EXECUTE_CAPTURE timeout while reading after exit", "_r = EXECUTE_CAPTURE(\"sh\", \"-c '(while :; do echo xxxxxxxxxx; sleep 0.2; done) & exit 0'\", \"\", IHASH(\"timeout\", 700))\n_r['status'] + ',' + _r['exitcode']", "timeout,0" },
	/* SAORI-basic (an executable without a library extension) runs through the same code as EXECUTE_CAPTURE */
	{ "SAORI-basic echo", "_l = LOADLIB(\"/bin/echo\")\n_r = REQUESTLIB(\"/bin/echo\", \"EXECUTE SAORI/1.0\" + CHR(13,10) + \"Charset: UTF-8\" + CHR(13,10) + \"SecurityLevel: Local\" + CHR(13,10) + \"Argument0: hello\" + CHR(13,10) + \"Argument1: a b\" + CHR(13,10) + CHR(13,10))\n(STRSTR(_r, 'SAORI/1.0 200 OK', 0) == 0) + ',' + (STRSTR(_r, 'Result: hello a b', 0) > 0)", "1,1" },
};

/* Send one request and compare the response with the expected string. */
static void check(const char *label, const char *expr, const char *expected)
{
	size_t n = strlen(expr);
	char *h = (char *)malloc(n + 1);
	long len = (long)n;
	char *res;

	if (h == NULL) {
		fprintf(stderr, "out of memory\n");
		exit(2);
	}
	memcpy(h, expr, n + 1);

	/* yaya does not free the request buffer on success, so it is not freed here either */
	res = p_request(h, &len);

	if (res == NULL) {
		printf("NG  %s: request returned NULL (expected \"%s\")\n", label, expected);
		failures++;
		return;
	}
	if ((size_t)len == strlen(expected) && memcmp(res, expected, (size_t)len) == 0) {
		printf("OK  %s: \"%s\"\n", label, expected);
	}
	else {
		printf("NG  %s: got \"%.*s\" (expected \"%s\")\n", label, (int)len, res, expected);
		failures++;
	}
	free(res);
}

static void check_cases(const struct test_case *cases, size_t count)
{
	size_t i;
	for (i = 0; i < count; i++) {
		check(cases[i].label, cases[i].expr, cases[i].expected);
	}
}

static void ok_or_ng(const char *label, int ok)
{
	printf("%s  %s\n", ok ? "OK" : "NG", label);
	if (!ok) {
		failures++;
	}
}

static char *join_path(const char *dir, const char *name)
{
	size_t n = strlen(dir) + strlen(name) + 2;
	char *p = (char *)malloc(n);
	if (p == NULL) {
		fprintf(stderr, "out of memory\n");
		exit(2);
	}
	snprintf(p, n, "%s/%s", dir, name);
	return p;
}

static void write_file(const char *path, const char *text)
{
	FILE *fp = fopen(path, "w");
	if (fp == NULL) {
		perror(path);
		exit(2);
	}
	fputs(text, fp);
	fclose(fp);
}

/* Files used by posix_cases: a hidden file, and a symbolic link to a directory */
static void setup_dir(const char *dir)
{
	char *p;

	p = join_path(dir, ".hidden");
	write_file(p, "x");
	free(p);

	p = join_path(dir, "real");
	if (mkdir(p, 0755) != 0) {
		perror(p);
		exit(2);
	}
	free(p);

	p = join_path(dir, "link");
	if (symlink("real", p) != 0) {
		perror(p);
		exit(2);
	}
	free(p);
}

/* The file written with FCHARSET("Shift_JIS") must contain Shift_JIS bytes */
static void check_sjis_file(const char *dir)
{
	static const char expected[] = "\x93\xFA\x96\x7B";
	char buf[16];
	size_t n = 0;
	char *p = join_path(dir, "\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E.txt");
	FILE *fp = fopen(p, "rb");

	if (fp != NULL) {
		n = fread(buf, 1, sizeof(buf), fp);
		fclose(fp);
	}
	free(p);
	ok_or_ng("file written in Shift_JIS", fp != NULL && n == 4 && memcmp(buf, expected, 4) == 0);
}

static char *dup_buffer(const char *s)
{
	size_t n = strlen(s);
	char *p = (char *)malloc(n + 1);
	if (p == NULL) {
		fprintf(stderr, "out of memory\n");
		exit(2);
	}
	memcpy(p, s, n + 1);
	return p;
}

int main(int argc, char **argv)
{
	void *lib;
	load_fn p_load;
	unload_fn p_unload;
	multi_load_fn p_multi_load;
	multi_unload_fn p_multi_unload;
	char *path;
	char *missing;
	long id;

	if (argc != 3) {
		fprintf(stderr, "usage: %s <library> <empty directory>\n", argv[0]);
		return 2;
	}

	setup_dir(argv[2]);

	lib = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
	if (lib == NULL) {
		fprintf(stderr, "dlopen failed: %s\n", dlerror());
		return 1;
	}
	printf("OK  dlopen: %s\n", argv[1]);

	p_load = (load_fn)dlsym(lib, "load");
	p_unload = (unload_fn)dlsym(lib, "unload");
	p_request = (request_fn)dlsym(lib, "request");
	p_multi_load = (multi_load_fn)dlsym(lib, "multi_load");
	p_multi_unload = (multi_unload_fn)dlsym(lib, "multi_unload");
	if (p_load == NULL || p_unload == NULL || p_request == NULL || p_multi_load == NULL || p_multi_unload == NULL) {
		fprintf(stderr, "dlsym failed: %s\n", dlerror());
		return 1;
	}

	/* Internal functions must not be exported (built with -fvisibility=hidden) */
	ok_or_ng("sqlite3_open is not exported", dlsym(lib, "sqlite3_open") == NULL);
	ok_or_ng("json_parse_string is not exported", dlsym(lib, "json_parse_string") == NULL);
	ok_or_ng("gumbo_parse is not exported", dlsym(lib, "gumbo_parse") == NULL);

	/* load() takes ownership of the buffer and frees it */
	path = dup_buffer(argv[2]);
	if (!p_load(path, (long)strlen(argv[2]))) {
		fprintf(stderr, "load failed\n");
		return 1;
	}
	printf("OK  load: %s\n", argv[2]);

	check_cases(common_cases, sizeof(common_cases) / sizeof(common_cases[0]));
	check_sjis_file(argv[2]);
	check_cases(posix_cases, sizeof(posix_cases) / sizeof(posix_cases[0]));

	setenv("TZ", "EST5EDT,M3.2.0,M11.1.0", 1);
	tzset();
	check_cases(tz_cases, sizeof(tz_cases) / sizeof(tz_cases[0]));
	unsetenv("TZ");
	tzset();

	/* The exit code must be returned even if the host ignores SIGCHLD */
	signal(SIGCHLD, SIG_IGN);
	check("EXECUTE_WAIT with SIGCHLD ignored", "EXECUTE_WAIT(\"sh\", \"-c 'exit 3'\")", "3");
	check("EXECUTE_CAPTURE with SIGCHLD ignored", "_r = EXECUTE_CAPTURE(\"sh\", \"-c 'echo hi; exit 3'\")\n_r['status'] + ',' + _r['exitcode'] + ',' + STRLEN(_r['stdout'])", "ok,3,3");
	check("SAORI-basic with SIGCHLD ignored", "_l = LOADLIB(\"/bin/echo\")\n_r = REQUESTLIB(\"/bin/echo\", \"EXECUTE SAORI/1.0\" + CHR(13,10) + \"Charset: UTF-8\" + CHR(13,10) + \"SecurityLevel: Local\" + CHR(13,10) + \"Argument0: hi\" + CHR(13,10) + CHR(13,10))\nSTRSTR(_r, 'Result: hi', 0) > 0", "1");
	signal(SIGCHLD, SIG_DFL);

	/* A worker left running is cancelled by the unload below (Shutdown under pthreads).
	   Keep this last: while a worker runs, DICLOAD and friends are refused with W0032 */
	check("THREADSTART left running for unload", "THREADSTART(\"request\", \"SLEEP(60000)\") > 0", "1");

	p_unload();
	printf("OK  unload\n");

	/* A directory that does not exist must not terminate the host */
	missing = join_path(argv[2], "missing/");
	id = p_multi_load(missing, (long)strlen(missing));
	ok_or_ng("multi_load with a missing directory", id > 0);
	ok_or_ng("multi_unload out of range", p_multi_unload(id + 1) == 0);
	ok_or_ng("multi_unload", id <= 0 || p_multi_unload(id) == 1);

	if (dlclose(lib) != 0) {
		fprintf(stderr, "dlclose failed: %s\n", dlerror());
		return 1;
	}
	printf("OK  dlclose\n");

	if (failures != 0) {
		printf("%d check(s) failed\n", failures);
		return 1;
	}
	printf("smoke test passed\n");
	return 0;
}
