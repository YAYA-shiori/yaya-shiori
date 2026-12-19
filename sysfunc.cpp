//
// AYA version 5
//
// システム関数を実行するクラス　CSystemFunction
// written by umeici. 2004
//

#if defined(WIN32) || defined(_WIN32_WCE)
# include "stdafx.h"
# include <shellapi.h>
#else
#define TRUE 1
#define FALSE 0
#endif

#include <algorithm>
#include <functional>
#include <exception>
#if defined(POSIX)
# include <fstream>
#define stricmp strcasecmp
#define strnicmp strncasecmp
#define wcsnicmp wcsncasecmp
#endif
#include <string>
#include <vector>
#include <map>
#include <set>
#include <ctime>
#include <iterator>

#include <cstring>
#include <stdexcept>

#include "fix_unistd.h"

#include <math.h>
#include <stdio.h>
#include <locale.h>
#if defined(POSIX)
# include <sys/stat.h>
# include <sys/time.h>
# include <sys/errno.h>
#endif

#if defined(POSIX)
# include <climits>
# include <cstdint>
# include <cstring>
# include <fcntl.h>
# include <memory>
# include <semaphore.h>
# include <signal.h>
# include <sstream>
# include <time.h>
# include <sys/mman.h>
# include <sys/socket.h>
# include <sys/un.h>
# include <sys/wait.h>
# include <unistd.h>

struct shm_t {
	uint32_t size;
	sem_t sem;
	char buf[PATH_MAX];
};

const int BUFFER_SIZE = 1024;
#endif // POSIX

#include "sysfunc.h"
#include "ayavm.h"

#include "basis.h"
#include "ccct.h"
#include "cell.h"
#include "file.h"
#include "sqlitedb.h"
#include "function.h"
#include "lib.h"
#include "log.h"
#include "logexcode.h"
#include "messages.h"
#include "misc.h"
#include "parser0.h"
#include "proccapture.h"
#if defined(POSIX)
#include "posix_utils.h"
#endif
#include "globaldef.h"
#include "value.h"
#include "variable.h"
#include "workthread.h"
#include "wsex.h"
#include "dir_enum.h"
#include "jsonxml.h"
#include "yamltoml.h"
#include "html.h"

extern "C" {
#define PROTOTYPES 1
#include "digest.h"
}

//////////DEBUG/////////////////////////
#ifdef _WINDOWS
#ifdef _DEBUG
#include <crtdbg.h>
#define new new( _NORMAL_BLOCK, __FILE__, __LINE__)
#endif
#endif
////////////////////////////////////////

/* -----------------------------------------------------------------------
 *  システム関数テーブル
 * -----------------------------------------------------------------------
 */

#ifdef POSIX
#define wcsicmp wcscasecmp
#ifndef TRUE
#define TRUE	1
#endif
#endif

#define SYSFUNC_HIS_NAME L"EmBeD_HiStOrY"

constexpr CSF_FUNCTABLE CSystemFunction::sysfunc[] = {
	// 型取得/変換
	{ &CSystemFunction::TOINT , L"TOINT" } ,
	{ &CSystemFunction::TOREAL , L"TOREAL" } ,
	{ &CSystemFunction::TOSTR , L"TOSTR" } ,
	{ &CSystemFunction::GETTYPE , L"GETTYPE" } ,
	{ &CSystemFunction::ISFUNC , L"ISFUNC" } ,
	{ &CSystemFunction::ISVAR , L"ISVAR" } ,
	// デバッグ
	{ &CSystemFunction::LOGGING , L"LOGGING" } ,
	{ &CSystemFunction::GETLASTERROR , L"GETLASTERROR" } ,
	// 外部ライブラリ
	{ &CSystemFunction::LOADLIB , L"LOADLIB" } ,
	{ &CSystemFunction::UNLOADLIB , L"UNLOADLIB" } ,
	{ &CSystemFunction::REQUESTLIB , L"REQUESTLIB" } ,
	{ &CSystemFunction::CHARSETLIB , L"CHARSETLIB" } ,
	// 数値
	{ &CSystemFunction::RAND , L"RAND" } ,
	{ &CSystemFunction::FLOOR , L"FLOOR" } ,
	{ &CSystemFunction::CEIL , L"CEIL" } ,
	{ &CSystemFunction::ROUND , L"ROUND" } ,
	{ &CSystemFunction::SIN , L"SIN" } ,
	{ &CSystemFunction::COS , L"COS" } ,
	{ &CSystemFunction::TAN , L"TAN" } ,
	{ &CSystemFunction::LOG , L"LOG" } ,
	{ &CSystemFunction::LOG10 , L"LOG10" } ,
	{ &CSystemFunction::POW , L"POW" } ,
	{ &CSystemFunction::SQRT , L"SQRT" } ,
	// 文字列操作
	{ &CSystemFunction::STRSTR , L"STRSTR" } ,
	{ &CSystemFunction::STRLEN , L"STRLEN" } ,
	{ &CSystemFunction::REPLACE , L"REPLACE" } ,
	{ &CSystemFunction::SUBSTR , L"SUBSTR" } ,
	{ &CSystemFunction::ERASE , L"ERASE" } ,
	{ &CSystemFunction::INSERT , L"INSERT" } ,
	{ &CSystemFunction::TOUPPER , L"TOUPPER" } ,
	{ &CSystemFunction::TOLOWER , L"TOLOWER" } ,
	{ &CSystemFunction::CUTSPACE , L"CUTSPACE" } ,
	{ &CSystemFunction::TOBINSTR , L"TOBINSTR" } ,
	{ &CSystemFunction::TOHEXSTR , L"TOHEXSTR" } ,
	{ &CSystemFunction::BINSTRTOI , L"BINSTRTOI" } ,
	{ &CSystemFunction::HEXSTRTOI , L"HEXSTRTOI" } ,
	{ &CSystemFunction::CHR , L"CHR" } ,
	// ファイル操作
	{ &CSystemFunction::FOPEN , L"FOPEN" } ,
	{ &CSystemFunction::FCLOSE , L"FCLOSE" } ,
	{ &CSystemFunction::FREAD , L"FREAD" } ,
	{ &CSystemFunction::FWRITE , L"FWRITE" } ,
	{ &CSystemFunction::FWRITE2 , L"FWRITE2" } ,
	{ &CSystemFunction::FCOPY , L"FCOPY" } ,
	{ &CSystemFunction::FMOVE , L"FMOVE" } ,
	{ &CSystemFunction::MKDIR , L"MKDIR" } ,
	{ &CSystemFunction::RMDIR , L"RMDIR" } ,
	{ &CSystemFunction::FDEL , L"FDEL" } ,
	{ &CSystemFunction::FRENAME , L"FRENAME" } ,
	{ &CSystemFunction::FSIZE , L"FSIZE" } ,
	{ &CSystemFunction::FENUM , L"FENUM" } ,
	{ &CSystemFunction::FCHARSET , L"FCHARSET" } ,
	// 配列
	{ &CSystemFunction::ArraySize , L"ARRAYSIZE" } ,
	{ &CSystemFunction::SETDELIM , L"SETDELIM" } ,
	// 特殊
	{ &CSystemFunction::EVAL , L"EVAL" } ,
	{ &CSystemFunction::ERASEVAR , L"ERASEVAR" } ,
	// システム時刻/メモリ情報
	{ &CSystemFunction::GETTIME , L"GETTIME" } ,
	{ &CSystemFunction::GETTIMEZONE , L"GETTIMEZONE" } ,
	{ &CSystemFunction::GETTICKCOUNT , L"GETTICKCOUNT" } ,
	{ &CSystemFunction::GETMEMINFO , L"GETMEMINFO" } ,
	// 正規表現
	{ &CSystemFunction::RE_SEARCH , L"RE_SEARCH" } ,
	{ &CSystemFunction::RE_MATCH , L"RE_MATCH" } ,
	{ &CSystemFunction::RE_GREP , L"RE_GREP" } ,
	// システムで使用
	{ &CSystemFunction::EmBeD_HiStOrY , L"EmBeD_HiStOrY" } ,	// %[n]（置換済の値の再利用）処理用
	// デバッグ用(2)
	{ &CSystemFunction::SETLASTERROR , L"SETLASTERROR" } ,
	// 正規表現(2)
	{ &CSystemFunction::RE_REPLACE , L"RE_REPLACE" } ,
	{ &CSystemFunction::RE_SPLIT , L"RE_SPLIT" } ,
	{ &CSystemFunction::RE_GETSTR , L"RE_GETSTR" } ,
	{ &CSystemFunction::RE_GETPOS , L"RE_GETPOS" } ,
	{ &CSystemFunction::RE_GETLEN , L"RE_GETLEN" } ,
	// 文字列操作(2)
	{ &CSystemFunction::CHRCODE , L"CHRCODE" } ,
	{ &CSystemFunction::ISINTSTR , L"ISINTSTR" } ,
	{ &CSystemFunction::ISREALSTR , L"ISREALSTR" } ,
	// 配列(2)
	{ &CSystemFunction::IARRAY , L"IARRAY" } ,
	// 文字列操作(3)
	{ &CSystemFunction::SPLITPATH , L"SPLITPATH" } ,
	// 型取得/変換(2)
	{ &CSystemFunction::CVINT , L"CVINT" } ,
	{ &CSystemFunction::CVSTR , L"CVSTR" } ,
	{ &CSystemFunction::CVREAL , L"CVREAL" } ,
	// 特殊(2)
	{ &CSystemFunction::LETTONAME , L"LETTONAME" } ,
	{ &CSystemFunction::LSO , L"LSO" } ,
	// 文字列操作(4)
	{ &CSystemFunction::STRFORM , L"STRFORM" } ,
	{ &CSystemFunction::ANY , L"ANY" } ,
	// 特殊(3)
	{ &CSystemFunction::SAVEVAR , L"SAVEVAR" } ,
	// 文字列操作(5)
	{ &CSystemFunction::GETSTRBYTES , L"GETSTRBYTES" } ,
	// 配列(3)
	{ &CSystemFunction::ASEARCH , L"ASEARCH" } ,
	{ &CSystemFunction::ASEARCHEX , L"ASEARCHEX" } ,
	// 配列(4)
	{ &CSystemFunction::GETDELIM , L"GETDELIM" } ,
	// 特殊(4)
	{ &CSystemFunction::GETSETTING , L"GETSETTING" } ,
	// 数値(2)
	{ &CSystemFunction::ASIN , L"ASIN" } ,
	{ &CSystemFunction::ACOS , L"ACOS" } ,
	{ &CSystemFunction::ATAN , L"ATAN" } ,
	// 文字列操作(6)
	{ &CSystemFunction::SPLIT , L"SPLIT" } ,
	{ &CSystemFunction::ARRAYDEDUP , L"ARRAYDEDUP" },
	// ファイル操作(2)
	{ &CSystemFunction::FATTRIB , L"FATTRIB" } ,
	// 型取得/変換(3)
	{ &CSystemFunction::GETFUNCLIST , L"GETFUNCLIST" } ,
	{ &CSystemFunction::GETVARLIST , L"GETVARLIST" } ,
	// 正規表現(3)
	{ &CSystemFunction::RE_REPLACEEX , L"RE_REPLACEEX" } ,
	// 外部ライブラリ(2)
	{ &CSystemFunction::CHARSETLIBEX , L"CHARSETLIBEX" } ,
	// 文字コード
	{ &CSystemFunction::CHARSETTEXTTOID , L"CHARSETTEXTTOID" } ,
	{ &CSystemFunction::CHARSETIDTOTEXT , L"CHARSETIDTOTEXT" } ,
	// ビット演算
	{ &CSystemFunction::BITWISE_AND , L"BITWISE_AND" } ,
	{ &CSystemFunction::BITWISE_OR , L"BITWISE_OR" } ,
	{ &CSystemFunction::BITWISE_XOR , L"BITWISE_XOR" } ,
	{ &CSystemFunction::BITWISE_NOT , L"BITWISE_NOT" } ,
	{ &CSystemFunction::BITWISE_SHIFT , L"BITWISE_SHIFT" } ,
	// 半角<->全角
	{ &CSystemFunction::ZEN2HAN , L"ZEN2HAN" } ,
	{ &CSystemFunction::HAN2ZEN , L"HAN2ZEN" } ,
	// 型取得/変換(3)
	{ &CSystemFunction::CVAUTO , L"CVAUTO" } ,
	{ &CSystemFunction::TOAUTO , L"TOAUTO" } ,
	// ファイル操作(3)
	{ &CSystemFunction::FREADBIN , L"FREADBIN" } ,
	{ &CSystemFunction::FWRITEBIN , L"FWRITEBIN" } ,
	// 特殊(5)
	{ &CSystemFunction::RESTOREVAR , L"RESTOREVAR" } ,
	{ &CSystemFunction::SERIALIZEVAR , L"SERIALIZEVAR" } ,
	{ &CSystemFunction::DESERIALIZEVAR , L"DESERIALIZEVAR" } ,
	{ &CSystemFunction::GETCALLSTACK , L"GETCALLSTACK" } ,
	// 文字列操作(7) 互換用
	{ &CSystemFunction::STRENCODE , L"GETSTRURLENCODE" } ,
	{ &CSystemFunction::STRDECODE , L"GETSTRURLDECODE" } ,
	// 数値(3)
	{ &CSystemFunction::SINH , L"SINH" } ,
	{ &CSystemFunction::COSH , L"COSH" } ,
	{ &CSystemFunction::TANH , L"TANH" } ,
	// システム時刻/メモリ情報(2)
	{ &CSystemFunction::GETSECCOUNT , L"GETSECCOUNT" } ,
	// FMO(1)
	{ &CSystemFunction::READFMO , L"READFMO" } ,
	// ファイル操作(4)
	{ &CSystemFunction::FDIGEST , L"FDIGEST" } ,
	{ &CSystemFunction::STRDIGEST , L"STRDIGEST" } ,
	// 特殊(6)
	{ &CSystemFunction::EXECUTE , L"EXECUTE" } ,
	{ &CSystemFunction::SETSETTING , L"SETSETTING" } ,
	// デバッグ用(3)
	{ &CSystemFunction::DUMPVAR , L"DUMPVAR" } ,
    // ハッシュ
    { &CSystemFunction::IHASH , L"IHASH" } ,
	{ &CSystemFunction::HASH_KEYS , L"HASH_KEYS" } ,
	{ &CSystemFunction::HASH_VALUES , L"HASH_VALUES" } ,
	{ &CSystemFunction::HASH_SPLIT , L"HASH_SPLIT" } ,
	{ &CSystemFunction::HASH_EXIST , L"HASH_EXIST" } ,
	{ &CSystemFunction::HASH_SIZE , L"HASH_SIZE" } ,
	// ファイル操作(5)
	{ &CSystemFunction::FSEEK , L"FSEEK" } ,
	{ &CSystemFunction::FTELL , L"FTELL" } ,
	//ライセンス
	{ &CSystemFunction::LICENSE , L"LICENSE" } ,
	// 文字列操作(8)
	{ &CSystemFunction::STRENCODE , L"STRENCODE" } ,
	{ &CSystemFunction::STRDECODE , L"STRDECODE" } ,
	// 特殊(7)
	{ &CSystemFunction::EXECUTE_WAIT , L"EXECUTE_WAIT" } ,
	// 正規表現(4)
	{ &CSystemFunction::RE_OPTION , L"RE_OPTION" } ,
	// ファイル操作(6)
	{ &CSystemFunction::FREADENCODE , L"FREADENCODE" } ,
	// 型取得/変換(4)
	{ &CSystemFunction::GETTYPEEX , L"GETTYPEEX" } ,
	// 正規表現(5)
	{ &CSystemFunction::RE_ASEARCHEX , L"RE_ASEARCHEX" } ,
	{ &CSystemFunction::RE_ASEARCH , L"RE_ASEARCH" } ,
	// 配列(5)
	{ &CSystemFunction::ASORT , L"ASORT" } ,
	// 文字列操作(9)
	{ &CSystemFunction::TRANSLATE , L"TRANSLATE" } ,
	// 数値(4)
	{ &CSystemFunction::SRAND , L"SRAND" } ,
	// 特殊(8)
	{ &CSystemFunction::GETENV , L"GETENV" } ,
	// ファイル操作(7)
	{ &CSystemFunction::FWRITEDECODE , L"FWRITEDECODE" } ,
	// デバッグ用(4)
	{ &CSystemFunction::GETERRORLOG , L"GETERRORLOG" } ,
	{ &CSystemFunction::CLEARERRORLOG , L"CLEARERRORLOG" },
	// 特殊(9)
	{ &CSystemFunction::DICLOAD , L"DICLOAD" } ,
	{ &CSystemFunction::GETSYSTEMFUNCLIST , L"GETSYSTEMFUNCLIST" } ,
	{ &CSystemFunction::GETFUNCINFO , L"GETFUNCINFO" } ,
	{ &CSystemFunction::PROCESSGLOBALDEFINE , L"PROCESSGLOBALDEFINE" } ,
	{ &CSystemFunction::UNDEFFUNC , L"UNDEFFUNC" } ,
	{ &CSystemFunction::UNDEFGLOBALDEFINE , L"UNDEFGLOBALDEFINE" } ,
	{ &CSystemFunction::DICUNLOAD , L"DICUNLOAD" } ,
	{ &CSystemFunction::ISEVALUABLE , L"ISEVALUABLE" } ,
	{ &CSystemFunction::SETTAMAHWND , L"SETTAMAHWND" } ,
	{ &CSystemFunction::ISGLOBALDEFINE , L"ISGLOBALDEFINE" } ,
	{ &CSystemFunction::SETGLOBALDEFINE , L"SETGLOBALDEFINE" } ,
	{ &CSystemFunction::APPEND_RUNTIME_DIC , L"APPEND_RUNTIME_DIC" } ,
	{ &CSystemFunction::SLEEP , L"SLEEP" } ,
	{ &CSystemFunction::FUNCDECL_READ , L"FUNCDECL_READ" },
	{ &CSystemFunction::FUNCDECL_WRITE , L"FUNCDECL_WRITE" },
	{ &CSystemFunction::FUNCDECL_ERASE , L"FUNCDECL_ERASE" },
	{ &CSystemFunction::OUTPUTNUM , L"OUTPUTNUM" },
	//LINT
	{ &CSystemFunction::LINT_GetFuncUsedBy , L"LINT.GetFuncUsedBy" },
	{ &CSystemFunction::LINT_GetUserDefFuncUsedBy , L"LINT.GetUserDefFuncUsedBy" },
	{ &CSystemFunction::LINT_GetGlobalVarUsedBy , L"LINT.GetGlobalVarUsedBy" },
	{ &CSystemFunction::LINT_GetLocalVarUsedBy , L"LINT.GetLocalVarUsedBy" },
	{ &CSystemFunction::LINT_GetGlobalVarLetted , L"LINT.GetGlobalVarLetted" },
	{ &CSystemFunction::LINT_GetLocalVarLetted , L"LINT.GetLocalVarLetted" },
	// 型取得/変換(5)
	{ &CSystemFunction::CVAUTOEX , L"CVAUTOEX" } ,
	{ &CSystemFunction::TOAUTOEX , L"TOAUTOEX" } ,
	// 特殊(9)
	{ &CSystemFunction::DIRECTSSTP , L"DIRECTSSTP" } ,
	// ファイル操作(9)
	{ &CSystemFunction::FSTATUS , L"FSTATUS" } ,
	//LINT(2)
	{ &CSystemFunction::LINT_GetVarRefs , L"LINT.GetVarRefs" } ,
	// JSON/XML
	{ &CSystemFunction::FREADJSON , L"FREADJSON" } ,
	{ &CSystemFunction::FREADXML , L"FREADXML" } ,
	{ &CSystemFunction::PARSEJSON , L"PARSEJSON" } ,
	{ &CSystemFunction::PARSEXML , L"PARSEXML" } ,
	// JSON/XML(2)
	{ &CSystemFunction::FWRITEJSON , L"FWRITEJSON" } ,
	{ &CSystemFunction::FWRITEXML , L"FWRITEXML" } ,
	{ &CSystemFunction::DUMPJSON , L"DUMPJSON" } ,
	{ &CSystemFunction::DUMPXML , L"DUMPXML" } ,
	// ヘッダ解析
	{ &CSystemFunction::PARSEHEADER , L"PARSEHEADER" } ,
	// YAML/TOML
	{ &CSystemFunction::FREADYAML , L"FREADYAML" } ,
	{ &CSystemFunction::FREADTOML , L"FREADTOML" } ,
	{ &CSystemFunction::PARSEYAML , L"PARSEYAML" } ,
	{ &CSystemFunction::PARSETOML , L"PARSETOML" } ,
	{ &CSystemFunction::FWRITEYAML , L"FWRITEYAML" } ,
	{ &CSystemFunction::FWRITETOML , L"FWRITETOML" } ,
	{ &CSystemFunction::DUMPYAML , L"DUMPYAML" } ,
	{ &CSystemFunction::DUMPTOML , L"DUMPTOML" } ,
	// HTML
	{ &CSystemFunction::FREADHTML , L"FREADHTML" } ,
	{ &CSystemFunction::PARSEHTML , L"PARSEHTML" } ,
	// SQLite
	{ &CSystemFunction::SQLOPEN , L"SQLOPEN" } ,
	{ &CSystemFunction::SQLCLOSE , L"SQLCLOSE" } ,
	{ &CSystemFunction::SQLEXEC , L"SQLEXEC" } ,
	{ &CSystemFunction::SQLQUERY , L"SQLQUERY" } ,
	// スレッド
	{ &CSystemFunction::THREADSTART , L"THREADSTART" } ,
	{ &CSystemFunction::THREADSTATE , L"THREADSTATE" } ,
	{ &CSystemFunction::THREADSTOP , L"THREADSTOP" } ,
	{ &CSystemFunction::THREADJOIN , L"THREADJOIN" } ,
	{ &CSystemFunction::THREADRESULT , L"THREADRESULT" } ,
	{ &CSystemFunction::THREADCLOSE , L"THREADCLOSE" } ,
	// 特殊(9)
	{ &CSystemFunction::EXECUTE_CAPTURE , L"EXECUTE_CAPTURE" } ,
	// JSON Lines(1)
	{ &CSystemFunction::FREADJSONL , L"FREADJSONL" } ,
};

#define SYSFUNC_NUM (sizeof(CSystemFunction::sysfunc)/sizeof(CSystemFunction::sysfunc[0]))

//このグローバル変数はマルチインスタンスでも共通
class CSystemFunctionInit {
public:
	size_t sysfunc_len[SYSFUNC_NUM];
	size_t sysfunc_len_max;
	size_t sysfunc_len_min;
	size_t sysfunc_his_pos;
	yaya::indexmap sysfunc_map;

	CSystemFunctionInit(void) {
		sysfunc_len_max = 0;
		sysfunc_len_min = 65536;
		sysfunc_his_pos = 0;

		for(size_t i = 0; i < SYSFUNC_NUM; i++) {
			if ( ::wcscmp(CSystemFunction::sysfunc[i].name,SYSFUNC_HIS_NAME) == 0 ) {
				sysfunc_his_pos = i;
			}
			sysfunc_len[i] = ::wcslen(CSystemFunction::sysfunc[i].name);
			sysfunc_map.insert(yaya::indexmap::value_type(CSystemFunction::sysfunc[i].name,i));

			if ( sysfunc_len_max < sysfunc_len[i] ) {
				sysfunc_len_max = sysfunc_len[i];
			}
			if ( sysfunc_len_min > sysfunc_len[i] ) {
				sysfunc_len_min = sysfunc_len[i];
			}
		}
	}
};

CSystemFunctionInit sysfuncinit;

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::CSystemFunction
 * -----------------------------------------------------------------------
 */
CSystemFunction::CSystemFunction(CAyaVM &vmr)
	: vm(vmr)
{
	lasterror   = 0;
	lso         = -1;

	re_option   = 0;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::GetMaxNameLength
 *  機能概要：  システム関数の名前の最大値を返します
 * -----------------------------------------------------------------------
 */
size_t CSystemFunction::GetMaxNameLength(void)
{
	return sysfuncinit.sysfunc_len_max;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FindIndex
 *  機能概要：  システム関数を探索します
 * -----------------------------------------------------------------------
 */
ptrdiff_t CSystemFunction::FindIndex(const yaya::string_t &str)
{
	if ( str.size() == 0 ) { return -1; }

	yaya::indexmap::const_iterator it = sysfuncinit.sysfunc_map.find(str);
	if ( it == sysfuncinit.sysfunc_map.end() ) { return -1; }

	return it->second;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FindIndexLongestMatch
 *  機能概要：  いちばん長くマッチするシステム関数を探索します
 * -----------------------------------------------------------------------
 */
size_t CSystemFunction::FindIndexLongestMatch(const yaya::string_t &str, size_t max_len)
{
	size_t found_len = 0;
	for(size_t i = 0; i < SYSFUNC_NUM; i++) {
		if ( sysfuncinit.sysfunc_len[i] <= max_len ) { continue; }

		if ( wcsncmp(str.c_str(),sysfunc[i].name,sysfuncinit.sysfunc_len[i]) == 0 ) {
			found_len = sysfuncinit.sysfunc_len[i];
			max_len = found_len;
		}
	}
	return found_len;
}


/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::GetNameFromIndex
 *  機能概要：  Index->名前
 * -----------------------------------------------------------------------
 */
const yaya::char_t* CSystemFunction::GetNameFromIndex(int idx)
{
	if ( idx < 0 || idx >= SYSFUNC_NUM ) { return L""; }
	return CSystemFunction::sysfunc[idx].name;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::HistoryIndex / HistoryFunctionName
 *  機能概要：  履歴系の定数を返します
 * -----------------------------------------------------------------------
 */
size_t CSystemFunction::HistoryIndex(void)
{
	return sysfuncinit.sysfunc_his_pos;
}

const yaya::char_t* CSystemFunction::HistoryFunctionName(void)
{
	return CSystemFunction::sysfunc[sysfuncinit.sysfunc_his_pos].name;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::Execute
 *  機能概要：  システム関数を実行します
 *
 *  thisfuncはこの関数を実行したCFunctionインスタンスです
 * -----------------------------------------------------------------------
 */
class CSF_FUNCPARAM
{
public:
	CSF_FUNCPARAM(ptrdiff_t pindex,const CValue &parg,const std::vector<CCell *> &ppcellarg,CValueArgArray &pvaluearg,CLocalVariable &plvar,int pline,CFunction *pthisfunc,const yaya::string_t &pdicname) :
		index(pindex) , arg(parg) , pcellarg(ppcellarg), valuearg(pvaluearg), lvar(plvar), line(pline), thisfunc(pthisfunc), dicname(pdicname) {
	}

	ptrdiff_t index;
	const CValue &arg;
	const std::vector<CCell *> &pcellarg;
	CValueArgArray &valuearg;
	CLocalVariable &lvar;
	const int line;
	CFunction *thisfunc;
	const yaya::string_t &dicname;
};

CValue	CSystemFunction::Execute(ptrdiff_t index, const CValue &arg, const std::vector<CCell *> &pcellarg,
			CValueArgArray &valuearg, CLocalVariable &lvar, int line, CFunction *thisfunc)
{
	CSF_FUNCPARAM p(index,arg,pcellarg,valuearg,lvar,line,thisfunc,thisfunc->dicfilename);

	if ( index >= 0 && index < SYSFUNC_NUM ) {
		return (this->*sysfunc[index].func)(p);
	}
	else {
		vm.logger().Error(E_E, 49, p.dicname, p.line);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}
}


/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::TOINT
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::TOINT(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"TOINT", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	return CValue(p.arg.array()[0].GetValueInt());
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::TOREAL
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::TOREAL(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"TOREAL", p.dicname, p.line);
		SetError(8);
		return CValue(0.0);
	}

	return CValue(p.arg.array()[0].GetValueDouble());
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::TOSTR
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::TOSTR(CSF_FUNCPARAM &p)
{
	if (p.valuearg.empty()) {
		vm.logger().Error(E_W, 8, L"TOSTR", p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	yaya::string_t str;

	for ( size_t i = 0; i < p.valuearg.size(); i++ ) {
		if(p.pcellarg[i]->value_GetType() == F_TAG_VARIABLE) {
			const CValue &var = vm.variable().GetValue(p.pcellarg[i]->index);

			if(var.GetType() == F_TAG_ARRAY) {
				yaya::string_t delimiter = vm.variable().GetDelimiter(p.pcellarg[i]->index);

				if(delimiter.empty()) {
					delimiter = VAR_DELIMITER;
				}
				for(CValueArray::const_iterator it =var.array().begin(); it != var.array().end(); it++) {
					if(it != var.array().begin()) {
						str += delimiter;
					}

					str += it->GetValueString();
				}
			}
			else {
				str += var.GetValueString();
			}
		}
		else if(p.pcellarg[i]->value_GetType() == F_TAG_LOCALVARIABLE) {
			const CValue &var = p.lvar.GetValue(p.pcellarg[i]->get_name());

			if(var.GetType() == F_TAG_ARRAY) {

				yaya::string_t delimiter = p.lvar.GetDelimiter(p.pcellarg[i]->get_name());

				if(delimiter.empty()) {
					delimiter = VAR_DELIMITER;
				}
				for(CValueArray::const_iterator it =var.array().begin(); it != var.array().end(); it++) {
					if(it != var.array().begin()) {
						str += delimiter;
					}

					str += it->GetValueString();
				}
			}
			else {
				str += var.GetValueString();
			}
		}	
		else {
			str += p.valuearg[i].GetValueString();
		}
	}
	return CValue(str);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::TOAUTO
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::TOAUTO(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"TOAUTO", p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[0].IsString()) {
		return CValue(p.arg.array()[0]);
	}

	yaya::string_t str = p.arg.array()[0].GetValueString();

	if ( IsIntString(str) ) {
		return CValue(p.arg.array()[0].GetValueInt());
	}
	else if ( IsDoubleButNotIntString(str) ) {
		return CValue(p.arg.array()[0].GetValueDouble());
	}
	else {
		return CValue(str);
	}
}

/* -----------------------------------------------------------------------
 *  関数名  ：  AutoConvertEx
 *  機能概要：  TOAUTOEXの本体　文字列を整数・実数に変換します
 *  　　　　　  変換した値を文字列に戻して元と一致しない場合は文字列のままにします
 * -----------------------------------------------------------------------
 */
static CValue AutoConvertEx(const yaya::string_t &str)
{
	CValue src(str);
	CValue val;

	if ( IsIntString(str) ) {
		val = src.GetValueInt();
	}
	else if ( IsDoubleButNotIntString(str) ) {
		val = src.GetValueDouble();
	}
	else {
		return src;
	}

	yaya::string_t str_result = val.GetValueString();

	if ( str == str_result ) {
		return val;
	}
	else {
		return src;
	}
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::TOAUTOEX
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::TOAUTOEX(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"TOAUTOEX", p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[0].IsString()) {
		return CValue(p.arg.array()[0]);
	}

	return AutoConvertEx(p.arg.array()[0].GetValueString());
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::GETTYPE
 *  返値　　：  0/1/2/3/4/5=エラー/整数/実数/文字列/配列/連想配列
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::GETTYPE(CSF_FUNCPARAM &p)
{
	if (p.valuearg.empty()) {
		vm.logger().Error(E_W, 8, L"GETTYPE", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	switch(p.valuearg[0].GetType()) {
	case F_TAG_VOID:
		return CValue(0);
	case F_TAG_INT:
		return CValue(1);
	case F_TAG_DOUBLE:
		return CValue(2);
	case F_TAG_STRING:
		return CValue(3);
	case F_TAG_ARRAY: //互換処理
		{
			if ( p.valuearg[0].array_size() == 1 ) {
				int t = p.valuearg[0].array()[0].GetType();
				if ( t == F_TAG_INT ) {
					return CValue(1);
				}
				else if ( t == F_TAG_DOUBLE ) {
					return CValue(2);
				}
				else if ( t == F_TAG_STRING ) {
					return CValue(3);
				}
				else if ( t == F_TAG_ARRAY ) {
					return CValue(4);
				}
				else if ( t == F_TAG_HASH ) {
					return CValue(5);
				}
				else {
					return CValue(0);
				}
			}
			else {
				return CValue(4);
			}
		}
	case F_TAG_HASH:
		return CValue(5);
	default:
		vm.logger().Error(E_E, 88, L"GETTYPE", p.dicname, p.line);
		return CValue(0);
	};
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::GETTYPEEX
 *  返値　　：  0/1/2/3/4=エラー/整数/実数/文字列/配列
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::GETTYPEEX(CSF_FUNCPARAM &p)
{
	size_t arg_size = p.arg.array_size();

	if (!arg_size) {
		vm.logger().Error(E_W, 8, L"GETTYPEEX", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	//文字列かどうかチェック - 警告は吐くが処理続行
	if ( ! p.arg.array()[0].IsString() ) {
		vm.logger().Error(E_W, 9, L"GETTYPEEX", p.dicname, p.line);
		SetError(9);
	}

	const yaya::string_t &arg0 = p.arg.array()[0].GetValueString();
	if (!arg0.size()) {
		return CValue(0);
	}

	int type = 0;
	if (arg0[0] == L'_') {
		const CValue *v = p.lvar.GetValuePtr(arg0);
		if ( v ) {
			type = v->GetType();
		}
	}
	else {
		int gidx = vm.variable().GetIndex(arg0);
		if ( gidx >= 0 ) {
			const CValue &v = vm.variable().GetValue(gidx);
			type = v.GetType();
		}
	}

	switch(type) {
	case F_TAG_INT:
		return CValue(1);
	case F_TAG_DOUBLE:
		return CValue(2);
	case F_TAG_STRING:
		return CValue(3);
	case F_TAG_ARRAY:
		return CValue(4);
	case F_TAG_HASH:
		return CValue(5);
	default:
		return CValue(0);
	}
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ISFUNC
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::ISFUNC(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"ISFUNC", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"ISFUNC", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	ptrdiff_t i = vm.function_exec().GetFunctionIndexFromName(p.arg.array()[0].s_value);
	if(i != -1)
		return CValue(1);

	if ( FindIndex(p.arg.array()[0].s_value) >= 0 ) {
		return CValue(2);
	}

	return CValue(0);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ISVAR
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::ISVAR(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"ISVAR", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"ISVAR", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	int	index = vm.variable().GetIndex(p.arg.array()[0].s_value);
	if (index >= 0)
		return CValue(1);

	int	depth = -1;
	p.lvar.GetIndex(p.arg.array()[0].s_value, index, depth);
	if (index >= 0)
		return CValue(2);

	return CValue(0);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::LOGGING
 *
 *  文字列の場合はダブルクォートします。
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::LOGGING(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size())
		vm.logger().Write(p.arg.GetValueStringForLogging());

	vm.logger().Write(L"\n");

	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::GETERRORLOG
 *
 *  エラーログを配列で返します
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::GETERRORLOG(CSF_FUNCPARAM &p)
{

	CValue result(F_TAG_ARRAY, 0/*dmy*/);

	//絞りこみ文字列がない場合
	std::deque<yaya::string_t> &log = vm.logger().GetErrorLogHistory();

	for(std::deque<yaya::string_t>::iterator it = log.begin(); it != log.end(); it++) {
		result.array().emplace_back(CValue(*it));
	}

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::CLEARERRORLOG
 *
 *  エラーログを消去します
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::CLEARERRORLOG(CSF_FUNCPARAM &p)
{

	CValue result(F_TAG_ARRAY, 0/*dmy*/);

	//絞りこみ文字列がない場合
	vm.logger().GetErrorLogHistory().clear();

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::LOADLIB
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::LOADLIB(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"LOADLIB", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"LOADLIB", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	int	excode = vm.libs().Add(vm.basis().ToFullPath(p.arg.array()[0].s_value));
	if (!excode) {
		vm.logger().Error(E_W, 13, L"LOADLIB", p.dicname, p.line);
		SetError(13);
	}

	return CValue(excode);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::UNLOADLIB
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::UNLOADLIB(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"UNLOADLIB", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"UNLOADLIB", p.dicname, p.line);
		SetError(9);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	int	result = vm.libs().Delete(vm.basis().ToFullPath(p.arg.array()[0].s_value));

	if (!result) {
		vm.logger().Error(E_W, 13, L"UNLOADLIB", p.dicname, p.line);
		SetError(13);
	}
	else if (result == 2) {
		vm.logger().Error(E_W, 14, p.dicname, p.line);
		SetError(14);
	}

	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::REQUESTLIB
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::REQUESTLIB(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"REQUESTLIB", p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsString()) {
		vm.logger().Error(E_W, 9, L"REQUESTLIB", p.dicname, p.line);
		SetError(9);
		return CValue();
	}

	yaya::string_t	result;
	if (!vm.libs().Request(vm.basis().ToFullPath(p.arg.array()[0].s_value), p.arg.array()[1].s_value, result)) {
		vm.logger().Error(E_W, 13, L"REQUESTLIB", p.dicname, p.line);
		SetError(13);
	}

	return CValue(result);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::CHARSETTEXTTOID
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::CHARSETTEXTTOID(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"CHARSETTEXTTOID", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"CHARSETTEXTTOID", p.dicname, p.line);
		SetError(9);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	int charset = Ccct::CharsetTextToIDStrict(p.arg.array()[0].s_value.c_str());
	if (charset < 0) {
		vm.logger().Error(E_W, 12, L"CHARSETTEXTTOID : " + p.arg.array()[0].s_value, p.dicname, p.line);
		SetError(12);
		return CValue(-1);
	}
	return CValue(charset);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::CHARSETIDTOTEXT
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::CHARSETIDTOTEXT(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"CHARSETIDTOTEXT", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (!p.arg.array()[0].IsNum()) {
		vm.logger().Error(E_W, 9, L"CHARSETIDTOTEXT", p.dicname, p.line);
		SetError(9);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	return CValue(Ccct::CharsetIDToTextW((const int)p.arg.array()[0].GetValueInt()));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::BITWISE_***
 *  ビット演算関連です
 * -----------------------------------------------------------------------
 */
CValue CSystemFunction::BITWISE_AND(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"BITWISE_AND", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	return CValue(p.arg.array()[0].GetValueInt() & p.arg.array()[1].GetValueInt());
}

CValue CSystemFunction::BITWISE_OR(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"BITWISE_OR", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	return CValue(p.arg.array()[0].GetValueInt() | p.arg.array()[1].GetValueInt());
}

CValue CSystemFunction::BITWISE_XOR(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"BITWISE_XOR", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	return CValue(p.arg.array()[0].GetValueInt() ^ p.arg.array()[1].GetValueInt());
}

CValue CSystemFunction::BITWISE_NOT(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"BITWISE_NOT", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	return CValue(~p.arg.array()[0].GetValueInt());
}

CValue CSystemFunction::BITWISE_SHIFT(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"BITWISE_SHIFT", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	// シフト量が値の幅（64ビット）以上のときは、左シフトは0、右シフトは符号で埋めた値になる
	yaya::int_t value = p.arg.array()[0].GetValueInt();
	yaya::int_t shiftValue = p.arg.array()[1].GetValueInt();
	if ( shiftValue > 0 ) {
		if ( shiftValue >= 64 ) {
			return CValue((yaya::int_t)0);
		}
		return CValue((yaya::int_t)((std::uint64_t)value << (int)shiftValue) );
	}
	else {
		int rshift = (shiftValue <= -64) ? 63 : (int)(-shiftValue);
		return CValue(value >> rshift );
	}
}
/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ZEN2HAN / HAN2ZEN
 *
 *  半角<->全角
 * -----------------------------------------------------------------------
 */

static const yaya::char_t zen_support_symbol[] =
	L"　！“”＃＄％＆‘’（）＝｜‘｛＋＊｝＜＞？＿ー＾￥＠；：・．［］";
static const yaya::char_t han_support_symbol[] =
	L" !\"\"#$%&''()=|`{+*}<>?_-^\\@;:･.[]";

static const yaya::char_t zen_support_kana[] =
	L"アイウエオカキクケコサシスセ\x30bdタチツテトナニヌネノハヒフヘホマミムメモヤユヨラリルレロワヲンァィゥェォャュョッ゛゜、。";
static const yaya::char_t han_support_kana[] =
	L"ｱｲｳｴｵｶｷｸｹｺｻｼｽｾｿﾀﾁﾂﾃﾄﾅﾆﾇﾈﾉﾊﾋﾌﾍﾎﾏﾐﾑﾒﾓﾔﾕﾖﾗﾘﾙﾚﾛﾜｦﾝｧｨｩｪｫｬｭｮｯﾞﾟ､｡";

static const yaya::char_t zen_support_kana2[] =
	L"ガギグゲゴザジズゼゾダヂヅデドバビブベボヴ";
static const yaya::char_t han_support_kana2[] =
	L"ｶｷｸｹｺｻｼｽｾｿﾀﾁﾂﾃﾄﾊﾋﾌﾍﾎｳ";

static const yaya::char_t zen_support_kana3[] =
	L"パピプペポ";
static const yaya::char_t han_support_kana3[] =
	L"ﾊﾋﾌﾍﾎ";


#define ZH_FLAG_NUMBER   0x1U
#define ZH_FLAG_ALPHABET 0x2U
#define ZH_FLAG_SYMBOL   0x4U
#define ZH_FLAG_KANA     0x8U

static unsigned int CSystemFunction_ZHFlag(const yaya::string_t &str);

static unsigned int CSystemFunction_ZHFlag(const yaya::string_t &str)
{
	unsigned int flag = 0;

	if ( str.find(L"num") != yaya::string_t::npos ) {
		flag |= ZH_FLAG_NUMBER;
	}
	if ( str.find(L"alpha") != yaya::string_t::npos ) {
		flag |= ZH_FLAG_ALPHABET;
	}
	if ( str.find(L"sym") != yaya::string_t::npos ) {
		flag |= ZH_FLAG_SYMBOL;
	}
	if ( str.find(L"kana") != yaya::string_t::npos ) {
		flag |= ZH_FLAG_KANA;
	}
	return flag;
}

static const yaya::char_t char_zen_0 = 0xff10;
static const yaya::char_t char_zen_9 = 0xff19;

static const yaya::char_t char_zen_upper_a = 0xff21;
static const yaya::char_t char_zen_upper_z = 0xff3a;

static const yaya::char_t char_zen_lower_a = 0xff41;
static const yaya::char_t char_zen_lower_z = 0xff5a;

static const yaya::char_t char_dakuten = 0xff9e;
static const yaya::char_t char_handakuten = 0xff9f;

CValue CSystemFunction::ZEN2HAN(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"ZEN2HAN", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	yaya::string_t str = p.arg.array()[0].GetValueString();

	unsigned int flag = 0xFFFFFFFFU;
	if ( p.arg.array_size() >= 2 ) {
		flag = CSystemFunction_ZHFlag(p.arg.array()[1].GetValueString());
	}

	for ( yaya::string_t::iterator it = str.begin() ; it < str.end(); ++it ) {
		if ( *it >= char_zen_0 && *it <= char_zen_9 ) {
			if ( flag & ZH_FLAG_NUMBER ) {
				*it = *it - char_zen_0 + L'0';
			}
		}
		else if ( *it >= char_zen_upper_a && *it <= char_zen_upper_z ) {
			if ( flag & ZH_FLAG_ALPHABET ) {
				*it = *it - char_zen_upper_a + L'A';
			}
		}
		else if ( *it >= char_zen_lower_a && *it <= char_zen_lower_z ) {
			if ( flag & ZH_FLAG_ALPHABET ) {
				*it = *it - char_zen_lower_a + L'a';
			}
		}
		else if ( *it == 0 ) {
			// 文字列中のNULは対象外（wcschrは終端のNULにも一致してしまう）
		}
		else {
			if ( flag & ZH_FLAG_SYMBOL ) {
				const yaya::char_t *found = wcschr(zen_support_symbol,*it);
				if ( found ) {
					*it = han_support_symbol[found - zen_support_symbol];
				}
			}
			if ( flag & ZH_FLAG_KANA ) {
				const yaya::char_t *found = wcschr(zen_support_kana,*it);
				if ( found ) {
					*it = han_support_kana[found - zen_support_kana];
				}

				found = wcschr(zen_support_kana2,*it);
				if ( found ) {
					*it = han_support_kana2[found - zen_support_kana2];
					it = str.insert(it+1,char_dakuten);
				}

				found = wcschr(zen_support_kana3,*it);
				if ( found ) {
					*it = han_support_kana3[found - zen_support_kana3];
					it = str.insert(it+1,char_handakuten);
				}
			}
		}
	}

	return CValue(str);
}

CValue CSystemFunction::HAN2ZEN(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"HAN2ZEN", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	yaya::string_t str = p.arg.array()[0].GetValueString();

	unsigned int flag = 0xFFFFFFFFU;
	if ( p.arg.array_size() >= 2 ) {
		flag = CSystemFunction_ZHFlag(p.arg.array()[1].GetValueString());
	}

	for ( yaya::string_t::iterator it = str.begin() ; it < str.end(); ++it ) {
		if ( *it >= L'0' && *it <= L'9' ) {
			if ( flag & ZH_FLAG_NUMBER ) {
				*it = *it - L'0' + char_zen_0;
			}
		}
		else if ( *it >= L'A' && *it <= L'Z' ) {
			if ( flag & ZH_FLAG_ALPHABET ) {
				*it = *it - L'A' + char_zen_upper_a;
			}
		}
		else if ( *it >= L'a' && *it <= L'z' ) {
			if ( flag & ZH_FLAG_ALPHABET ) {
				*it = *it - L'a' + char_zen_lower_a;
			}
		}
		else if ( *it == 0 ) {
			// 文字列中のNULは対象外（wcschrは終端のNULにも一致してしまう）
		}
		else {
			if ( flag & ZH_FLAG_SYMBOL ) {
				const yaya::char_t *found = wcschr(han_support_symbol,*it);
				if ( found ) {
					*it = zen_support_symbol[found - han_support_symbol];
				}
			}
			if ( flag & ZH_FLAG_KANA ) {
				const yaya::char_t *found = wcschr(han_support_kana,*it);
				if ( found ) {
					if ( it < str.end()-1 && ((*(it+1) == char_dakuten) || (*(it+1) == char_handakuten)) ) {
						if ( *(it+1) == char_dakuten ) {
							found = wcschr(han_support_kana2,*it);
							if ( found ) {
								*it = zen_support_kana2[found - han_support_kana2];
								it = str.erase(it+1) - 1;
							}
						}
						else /*if char_handakuten*/ {
							found = wcschr(han_support_kana3,*it);
							if ( found ) {
								*it = zen_support_kana3[found - han_support_kana3];
								it = str.erase(it+1) - 1;
							}
						}
					}
					else {
						*it = zen_support_kana[found - han_support_kana];
					}
				}
			}
		}
	}
	return CValue(str);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::CHARSETLIB
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::CHARSETLIB(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		return CValue(Ccct::CharsetIDToTextW(vm.libs().GetCharset()));
	}
	else {
		int	charset = GetCharset(p.arg.array()[0],L"CHARSETLIB",p.dicname,p.line);
		if ( charset < 0 ) {
			return CValue();
		}

		vm.libs().SetCharset(charset);
		return CValue();
	}
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::CHARSETLIBEX
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::CHARSETLIBEX(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 1) {
		vm.logger().Error(E_W, 8, L"CHARSETLIBEX", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"CHARSETLIBEX", p.dicname, p.line);
		SetError(9);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if ( p.arg.array_size() >= 2 ) {
		int	charset = GetCharset(p.arg.array()[1],L"CHARSETLIBEX", p.dicname, p.line);
		if ( charset < 0 ) {
			return CValue(F_TAG_NOP, 0/*dmy*/);
		}
		int result = vm.libs().SetCharsetDynamic(vm.basis().ToFullPath(p.arg.array()[0].s_value),charset);

		if (!result) {
			vm.logger().Error(E_W, 13, L"CHARSETLIBEX", p.dicname, p.line);
			SetError(13);
		}

		return CValue(F_TAG_NOP, 0/*dmy*/);
	}
	else {
		int result = vm.libs().GetCharsetDynamic(vm.basis().ToFullPath(p.arg.array()[0].s_value));
		if ( result < 0 ) {
			return CValue();
		}
		return CValue(Ccct::CharsetIDToTextW(result));
	}
}


/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::RAND
 *
 *  引数なしはRAND(100)扱いです。
 *  引数エラーでは0を返します。
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::RAND(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size())
		return vm.genrand_sysfunc_ll(100);

	if (!p.arg.array()[0].IsNum()) {
		vm.logger().Error(E_W, 9, L"RAND", p.dicname, p.line);
		SetError(9);
	}

	yaya::int_t num = p.arg.array()[0].GetValueInt();

	if ( num == 0 ) {
		vm.logger().Error(E_W, 19, L"RAND", p.dicname, p.line);
		SetError(19);
		return CValue(0);
	}

	return vm.genrand_sysfunc_ll(num);
}


/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SRAND
 *
 *  RANDのseed。パラメータは文字列も可。
 * -----------------------------------------------------------------------
 */

CValue	CSystemFunction::SRAND(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size()) {
		if (p.arg.array()[0].IsInt()) {
			yaya::int_t num = p.arg.array()[0].GetValueInt();
			vm.genrand_sysfunc_srand_ll(num);

			return CValue(1);
		}
		else if (p.arg.array()[0].IsDouble()) {
			union {
				double d;
				std::uint64_t i[1];
			} num;

			num.d = p.arg.array()[0].GetValueDouble();

			vm.genrand_sysfunc_srand_array(num.i,1);

			return CValue(1);
		}
		else if (p.arg.array()[0].IsString()) {
			yaya::string_t wstr = p.arg.array()[0].GetValueString();
			if ( wstr.length() == 0 ) { wstr = L"0"; }

			const size_t targetByteAlignment = 8;
			
			const size_t wcharSize = sizeof(yaya::char_t);
			
			size_t currentByteSize = wstr.length() * wcharSize;
			
			size_t remainder = currentByteSize % targetByteAlignment;
			
			if (remainder != 0) {
				size_t bytesToAdd = targetByteAlignment - remainder;
				size_t charsToAdd = bytesToAdd / wcharSize;
				
				wstr.append(charsToAdd, L'0');
			}

			vm.genrand_sysfunc_srand_array(reinterpret_cast<const std::uint64_t*>(wstr.c_str()),static_cast<int>(wstr.size()/(targetByteAlignment/wcharSize)));

			return CValue(1);
		}
	}

	unsigned int dwSeed;

#ifdef POSIX
	dwSeed = posix_random_seed();
#else
	dwSeed = ::GetTickCount();
#endif

	vm.genrand_sysfunc_srand_ll(dwSeed);

	return CValue(1);
}


/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FLOOR
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FLOOR(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"FLOOR", p.dicname, p.line);
		SetError(8);
		return CValue(0.0);
	}

	if (!p.arg.array()[0].IsNum()) {
		vm.logger().Error(E_W, 9, L"FLOOR", p.dicname, p.line);
		SetError(9);
	}
	return CValue(floor(p.arg.array()[0].GetValueDouble()));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::CEIL
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::CEIL(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"CEIL", p.dicname, p.line);
		SetError(8);
		return CValue(0.0);
	}

	if (!p.arg.array()[0].IsNum()) {
		vm.logger().Error(E_W, 9, L"CEIL", p.dicname, p.line);
		SetError(9);
	}
	return CValue(ceil(p.arg.array()[0].GetValueDouble()));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ROUND
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::ROUND(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"ROUND", p.dicname, p.line);
		SetError(8);
		return CValue(0.0);
	}

	if (p.arg.array()[0].IsInt()) {
		return CValue((double)p.arg.array()[0].GetValueInt());
	}
	else {
		if (!p.arg.array()[0].IsDouble()) {
			vm.logger().Error(E_W, 9, L"ROUND", p.dicname, p.line);
			SetError(9);
		}
		double	value = p.arg.array()[0].GetValueDouble();
		if (value - floor(value) >= 0.5)
			return CValue(ceil(value));
		else
			return CValue(floor(value));
	}
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SIN
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::SIN(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"SIN", p.dicname, p.line);
		SetError(8);
		return CValue(0.0);
	}

	if (!p.arg.array()[0].IsNum()) {
		vm.logger().Error(E_W, 9, L"SIN", p.dicname, p.line);
		SetError(9);
	}
	return CValue(sin(p.arg.array()[0].GetValueDouble()));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::COS
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::COS(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"COS", p.dicname, p.line);
		SetError(8);
		return CValue(0.0);
	}

	if (!p.arg.array()[0].IsNum()) {
		vm.logger().Error(E_W, 9, L"COS", p.dicname, p.line);
		SetError(9);
	}
	return CValue(cos(p.arg.array()[0].GetValueDouble()));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::TAN
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::TAN(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"TAN", p.dicname, p.line);
		SetError(8);
		return CValue(0.0);
	}

	if (!p.arg.array()[0].IsNum()) {
		vm.logger().Error(E_W, 9, L"TAN", p.dicname, p.line);
		SetError(9);
	}
	return CValue(tan(p.arg.array()[0].GetValueDouble()));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SINH
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::SINH(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"SINH", p.dicname, p.line);
		SetError(8);
		return CValue(0.0);
	}

	if (!p.arg.array()[0].IsNum()) {
		vm.logger().Error(E_W, 9, L"SINH", p.dicname, p.line);
		SetError(9);
	}
	return CValue(sinh(p.arg.array()[0].GetValueDouble()));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::COSH
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::COSH(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"COSH", p.dicname, p.line);
		SetError(8);
		return CValue(0.0);
	}

	if (!p.arg.array()[0].IsNum()) {
		vm.logger().Error(E_W, 9, L"COSH", p.dicname, p.line);
		SetError(9);
	}
	return CValue(cosh(p.arg.array()[0].GetValueDouble()));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::TANH
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::TANH(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"TANH", p.dicname, p.line);
		SetError(8);
		return CValue(0.0);
	}

	if (!p.arg.array()[0].IsNum()) {
		vm.logger().Error(E_W, 9, L"TANH", p.dicname, p.line);
		SetError(9);
	}
	return CValue(tanh(p.arg.array()[0].GetValueDouble()));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ASIN
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::ASIN(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"ASIN", p.dicname, p.line);
		SetError(8);
		return CValue(0.0);
	}

	if (!p.arg.array()[0].IsNum()) {
		vm.logger().Error(E_W, 9, L"ASIN", p.dicname, p.line);
		SetError(9);
	}
	return CValue(asin(p.arg.array()[0].GetValueDouble()));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ACOS
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::ACOS(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"ACOS", p.dicname, p.line);
		SetError(8);
		return CValue(0.0);
	}

	if (!p.arg.array()[0].IsNum()) {
		vm.logger().Error(E_W, 9, L"ACOS", p.dicname, p.line);
		SetError(9);
	}
	return CValue(acos(p.arg.array()[0].GetValueDouble()));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ATAN
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::ATAN(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"ATAN", p.dicname, p.line);
		SetError(8);
		return CValue(0.0);
	}

	if (!p.arg.array()[0].IsNum()) {
		vm.logger().Error(E_W, 9, L"ATAN", p.dicname, p.line);
		SetError(9);
	}
	return CValue(atan(p.arg.array()[0].GetValueDouble()));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::LOG
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::LOG(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"LOG", p.dicname, p.line);
		SetError(8);
		return CValue(0.0);
	}

	if (!p.arg.array()[0].IsNum()) {
		vm.logger().Error(E_W, 9, L"LOG", p.dicname, p.line);
		SetError(9);
	}
	return CValue(log(p.arg.array()[0].GetValueDouble()));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::LOG10
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::LOG10(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"LOG10", p.dicname, p.line);
		SetError(8);
		return CValue(0.0);
	}

	if (!p.arg.array()[0].IsNum()) {
		vm.logger().Error(E_W, 9, L"LOG10", p.dicname, p.line);
		SetError(9);
	}
	return CValue(log10(p.arg.array()[0].GetValueDouble()));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::POW
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::POW(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"POW", p.dicname, p.line);
		SetError(8);
		return CValue(0.0);
	}

	if (!p.arg.array()[0].IsNum() || !p.arg.array()[1].IsNum()) {
		vm.logger().Error(E_W, 9, L"POW", p.dicname, p.line);
		SetError(9);
	}
	return CValue(pow(p.arg.array()[0].GetValueDouble(), p.arg.array()[1].GetValueDouble()));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SQRT
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::SQRT(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"SQRT", p.dicname, p.line);
		SetError(8);
		return CValue(0.0);
	}

	if (!p.arg.array()[0].IsNum()) {
		vm.logger().Error(E_W, 9, L"SQRT", p.dicname, p.line);
		SetError(9);
	}

	double	value = p.arg.array()[0].GetValueDouble();

	if (value < 0.0)
		return CValue(-1);

	return CValue(sqrt(p.arg.array()[0].GetValueDouble()));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::STRSTR
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::STRSTR(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 3) {
		vm.logger().Error(E_W, 8, L"STRSTR", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[2].IsNum()) {
		vm.logger().Error(E_W, 9, L"STRSTR", p.dicname, p.line);
		SetError(9);
	}

	yaya::string_t str = p.arg.array()[0].GetValueString();
	yaya::string_t target = p.arg.array()[1].GetValueString();
	yaya::int_t start_tmp = p.arg.array()[2].GetValueInt();
	yaya::string_t::size_type start = start_tmp < 0 ? 0 : static_cast<yaya::string_t::size_type>(start_tmp);

	yaya::string_t::size_type found = str.find(target,start);

	return CValue(found == yaya::string_t::npos ? -1 : static_cast<yaya::int_t>(found) );
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::STRLEN
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::STRLEN(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"STRLEN", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"STRLEN", p.dicname, p.line);
		SetError(9);
	}

	return CValue((yaya::int_t)p.arg.array()[0].GetValueString().size());
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::REPLACE
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::REPLACE(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 3) {
		vm.logger().Error(E_W, 8, L"REPLACE", p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsString() ||
		!p.arg.array()[2].IsString()) {
		vm.logger().Error(E_W, 9, L"REPLACE", p.dicname, p.line);
		SetError(9);
	}

	yaya::int_t count = 0;
	if ( p.arg.array_size() >= 4 ) {
		if (!p.arg.array()[3].IsInt()) {
			vm.logger().Error(E_W, 9, L"REPLACE", p.dicname, p.line);
			SetError(9);
		}
		count = p.arg.array()[3].GetValueInt();
	}

	yaya::string_t	result = p.arg.array()[0].GetValueString();
	yaya::string_t  before = p.arg.array()[1].GetValueString();
	yaya::string_t  after  = p.arg.array()[2].GetValueString();
	//int	sz_before = before->size();
	//int	sz_after  = after->size();

	if (!before.empty()) {
		yaya::ws_replace(result, before.c_str(), after.c_str(), count);
	}

	return CValue(result);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SUBSTR
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::SUBSTR(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 3) {
		vm.logger().Error(E_W, 8, L"SUBSTR", p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[1].IsNum() ||
		!p.arg.array()[2].IsNum()) {
		vm.logger().Error(E_W, 9, L"SUBSTR", p.dicname, p.line);
		SetError(9);
	}

	const yaya::string_t& src = p.arg.array()[0].GetValueString();
	yaya::int_t pos = p.arg.array()[1].GetValueInt();
	yaya::int_t len = p.arg.array()[2].GetValueInt();

	if ( pos < 0 ) {
		pos += src.length();
		if ( pos < 0 ) { //まだ負なら強制補正
			len += pos; //負値なのでたしざんで引かれる
			pos = 0;
			if ( len <= 0 ) {
				return yaya::string_t();
			}
		}
	}

	if ( static_cast<size_t>(pos) >= src.length() || len <= 0 ) {
		return yaya::string_t();
	}
	if ( static_cast<size_t>(pos + len) >= src.length() ) {
		len = src.length() - pos;
	}

	return CValue(src.substr((size_t)pos, (size_t)len));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ERASE
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::ERASE(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 3) {
		vm.logger().Error(E_W, 8, L"ERASE", p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsNum() ||
		!p.arg.array()[2].IsNum()) {
		vm.logger().Error(E_W, 9, L"ERASE", p.dicname, p.line);
		SetError(9);
	}

	yaya::string_t src = p.arg.array()[0].GetValueString();
	yaya::int_t pos = p.arg.array()[1].GetValueInt();
	yaya::int_t len = p.arg.array()[2].GetValueInt();

	if ( pos < 0 ) {
		pos += src.length();
		if ( pos < 0 ) { //まだ負なら強制補正
			len += pos; //負値なのでたしざんで引かれる
			pos = 0;
			if ( len <= 0 ) {
				return yaya::string_t();
			}
		}
	}

	if ( static_cast<size_t>(pos) >= src.length() || len <= 0 ) {
		return yaya::string_t();
	}
	if ( static_cast<size_t>(pos + len) >= src.length() ) {
	    len = src.length() - pos;
	}

	return CValue(src.erase((size_t)pos, (size_t)len));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::INSERT
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::INSERT(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 3) {
		vm.logger().Error(E_W, 8, L"INSERT", p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsNum() ||
		!p.arg.array()[2].IsString()) {
		vm.logger().Error(E_W, 9, L"INSERT", p.dicname, p.line);
		SetError(9);
	}

	yaya::string_t str = p.arg.array()[0].GetValueString();
	yaya::int_t pos = p.arg.array()[1].GetValueInt();

	// 負の位置は末尾から数える　範囲外は先頭か末尾に寄せる
	if ( pos < 0 ) {
		pos += str.length();
		if ( pos < 0 ) {
			pos = 0;
		}
	}
	if ( pos > static_cast<yaya::int_t>(str.length()) ) {
		pos = str.length();
	}

	return CValue(str.insert(static_cast<size_t>(pos), p.arg.array()[2].GetValueString()));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::TOUPPER
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::TOUPPER(CSF_FUNCPARAM &p)
{
	return ToLowerOrUpper(p,L"TOUPPER",true);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::TOLOWER
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::TOLOWER(CSF_FUNCPARAM &p)
{
	return ToLowerOrUpper(p,L"TOLOWER",false);
}

/* -----------------------------------------------------------------------
 *  TOLOWER/TOUPPERの本体
 * -----------------------------------------------------------------------
 */
CValue CSystemFunction::ToLowerOrUpper(CSF_FUNCPARAM &p,const yaya::char_t *funcname,bool isUpper)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, funcname, p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, funcname, p.dicname, p.line);
		SetError(9);
	}

	std::string locale("C");

	if (p.arg.array_size() >= 2) {
		if (!p.arg.array()[1].IsString()) {
			vm.logger().Error(E_W, 9, funcname, p.dicname, p.line);
			SetError(9);
		}
		char *p_locale = Ccct::Ucs2ToMbcs(p.arg.array()[1].GetValueString(), CHARSET_UTF8);
		locale = p_locale;
		free(p_locale);
	}

	yaya::string_t result = p.arg.array()[0].GetValueString();

	// "C"（省略時）はA-Zとa-zだけ。それ以外はロケールに従う（setlocaleは使わず、プロセスのロケールは変えない）
	bool use_locale = (locale != "C" && locale != "POSIX");
	if ( use_locale && ! Ccct::MapCase(result, isUpper, locale.c_str()) ) {
		// 使えないロケールは警告して、Cモードで変換する
		vm.logger().Error(E_W, 12, yaya::string_t(funcname) + L" : " + p.arg.array()[1].GetValueString(), p.dicname, p.line);
		SetError(12);
		use_locale = false;
	}

	if ( ! use_locale ) {
		size_t len = result.size();
		if ( isUpper ) {
			for ( size_t i = 0; i < len; ++i ) {
				if (result[i] >= L'a' && result[i] <= L'z') {
					result[i] -= static_cast<yaya::string_t::value_type>(L'a' - L'A'); //小文字のほうがでかい
				}
			}
		}
		else {
			for ( size_t i = 0; i < len; ++i ) {
				if (result[i] >= L'A' && result[i] <= L'Z') {
					result[i] += static_cast<yaya::string_t::value_type>(L'a' - L'A');
				}
			}
		}
	}

	return CValue(result);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::CUTSPACE
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::CUTSPACE(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"CUTSPACE", p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"CUTSPACE", p.dicname, p.line);
		SetError(9);
	}

	yaya::string_t	result = p.arg.array()[0].GetValueString();
	CutSpace(result);

	return CValue(result);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::TOBINSTR
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::TOBINSTR(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"TOBINSTR", p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[0].IsNum()) {
		vm.logger().Error(E_W, 9, L"TOBINSTR", p.dicname, p.line);
		SetError(9);
	}

	return CValue(yaya::ws_lltoa(p.arg.array()[0].GetValueInt(), 2));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::TOHEXSTR
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::TOHEXSTR(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"TOHEXSTR", p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[0].IsInt()) {
		vm.logger().Error(E_W, 9, L"TOHEXSTR", p.dicname, p.line);
		SetError(9);
	}

	return CValue(yaya::ws_lltoa(p.arg.array()[0].GetValueInt(), 16));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::BINSTRTOI
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::BINSTRTOI(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"BINSTRTOI", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"BINSTRTOI", p.dicname, p.line);
		SetError(9);
	}

	if (!IsIntBinString(p.arg.array()[0].GetValueString(), 0)) {
		vm.logger().Error(E_W, 12, L"BINSTRTOI", p.dicname, p.line);
		SetError(12);
		return CValue(0);
	}

	return CValue(yaya::ws_atoll(p.arg.array()[0].GetValueString(), 2));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::HEXSTRTOI
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::HEXSTRTOI(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"HEXSTRTOI", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"HEXSTRTOI", p.dicname, p.line);
		SetError(9);
	}

	yaya::string_t str = p.arg.array()[0].GetValueString();

	if ( wcsnicmp(str.c_str(),L"0x",2) == 0 ) {
		str.erase(0,2);
	}

	if (!IsIntHexString(str, 0)) {
		vm.logger().Error(E_W, 12, L"HEXSTRTOI", p.dicname, p.line);
		SetError(12);
		return CValue(0);
	}

	return CValue(yaya::ws_atoll(str, 16));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::CHR
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::CHR(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"CHR", p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[0].IsNum()) {
		vm.logger().Error(E_W, 9, L"CHR", p.dicname, p.line);
		SetError(9);
	}

	yaya::string_t r_value(1, static_cast<yaya::char_t>(p.arg.array()[0].GetValueInt()));

	for ( CValueArray::const_iterator i = p.arg.array().begin() + 1 ;
		i < p.arg.array().end() ; ++i ) {
		r_value.append(1, static_cast<yaya::char_t>(i->GetValueInt()) );
	}

	return CValue(r_value);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FOPEN
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FOPEN(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"FOPEN", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsString()) {
		vm.logger().Error(E_W, 9, L"FOPEN", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	return CValue(vm.files().Add(vm.basis().ToFullPath(p.arg.array()[0].s_value), p.arg.array()[1].s_value));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FCLOSE
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FCLOSE(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"FCLOSE", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"FCLOSE", p.dicname, p.line);
		SetError(9);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	int	result = vm.files().Delete(vm.basis().ToFullPath(p.arg.array()[0].s_value));

	if (!result) {
		vm.logger().Error(E_W, 13, L"FCLOSE", p.dicname, p.line);
		SetError(13);
	}
	else if (result == 2) {
		vm.logger().Error(E_W, 15, p.dicname, p.line);
		SetError(15);
	}

	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FREAD
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FREAD(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"FREAD", p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"FREAD", p.dicname, p.line);
		SetError(9);
		return CValue();
	}

	yaya::string_t	r_value;
	int	result = vm.files().Read(vm.basis().ToFullPath(p.arg.array()[0].s_value), r_value);
	CutCrLf(r_value);

	if (!result) {
		vm.logger().Error(E_W, 13, L"FREAD", p.dicname, p.line);
		SetError(13);
		return CValue(-1);
	}
	if (result == -1) {
		return CValue(-1);
	}

	return CValue(r_value);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FREADBIN
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FREADBIN(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"FREADBIN", p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[0].IsString() || (p.arg.array_size() >= 2 && !p.arg.array()[1].IsInt()) ) {
		vm.logger().Error(E_W, 9, L"FREADBIN", p.dicname, p.line);
		SetError(9);
		return CValue();
	}

	size_t readsize = 0;
	if ( p.arg.array_size() >= 2 ) {
		readsize = static_cast<size_t>( p.arg.array()[1].GetValueInt() );
	}

	yaya::char_t alt = L' ';
	if (p.arg.array_size() >= 3) {
		if (!p.arg.array()[2].IsString()) {
			vm.logger().Error(E_W, 9, L"FREADBIN", p.dicname, p.line);
			SetError(9);
			return CValue(F_TAG_NOP, 0/*dmy*/);
		}
		alt = p.arg.array()[2].GetValueString()[0];
	}

	yaya::string_t	r_value;
	int	result = vm.files().ReadBin(vm.basis().ToFullPath(p.arg.array()[0].GetValueString()), r_value, readsize, alt);

	if (!result) {
		vm.logger().Error(E_W, 13, L"FREADBIN", p.dicname, p.line);
		SetError(13);
	}
	else if (result == -1)
		return CValue(-1);

	return CValue(r_value);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FREADENCODE
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FREADENCODE(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"FREADENCODE", p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[0].IsString() || (p.arg.array_size() >= 2 && !p.arg.array()[1].IsInt()) ) {
		vm.logger().Error(E_W, 9, L"FREADENCODE", p.dicname, p.line);
		SetError(9);
		return CValue();
	}

	size_t readsize = 0;
	if ( p.arg.array_size() >= 2 ) {
		readsize = static_cast<size_t>( p.arg.array()[1].GetValueInt() );
	}

	yaya::string_t type = L"base64";
	if ( p.arg.array_size() >= 3 ) {
		type = p.arg.array()[2].GetValueString();
	}

	yaya::string_t	r_value;
	int	result = vm.files().ReadEncode(vm.basis().ToFullPath(p.arg.array()[0].GetValueString()), r_value, readsize, type);

	if (!result) {
		vm.logger().Error(E_W, 13, L"FREADENCODE", p.dicname, p.line);
		SetError(13);
	}
	else if (result == -1)
		return CValue(-1);

	return CValue(r_value);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FWRITE
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FWRITE(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"FWRITE", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsString()) {
		vm.logger().Error(E_W, 9, L"FWRITE", p.dicname, p.line);
		SetError(9);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (!vm.files().Write(vm.basis().ToFullPath(p.arg.array()[0].s_value), p.arg.array()[1].s_value + yaya::string_t(L"\n"))) {
		vm.logger().Error(E_W, 13, L"FWRITE", p.dicname, p.line);
		SetError(13);
	}

	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FWRITEBIN
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FWRITEBIN(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"FWRITEBIN", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsString()) {
		vm.logger().Error(E_W, 9, L"FWRITEBIN", p.dicname, p.line);
		SetError(9);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	yaya::char_t alt = L' ';

	if (p.arg.array_size() >= 3) {
		if (!p.arg.array()[2].IsString()) {
			vm.logger().Error(E_W, 9, L"FWRITEBIN", p.dicname, p.line);
			SetError(9);
			return CValue(F_TAG_NOP, 0/*dmy*/);
		}
		alt = p.arg.array()[2].s_value[0];
	}

	if (!vm.files().WriteBin(vm.basis().ToFullPath(p.arg.array()[0].s_value), p.arg.array()[1].s_value, alt) ) {
		vm.logger().Error(E_W, 13, L"FWRITEBIN", p.dicname, p.line);
		SetError(13);
	}

	return CValue(F_TAG_NOP, 0/*dmy*/);
}


/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FWRITEDECODE
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FWRITEDECODE(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"FWRITEDECODE", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsString()) {
		vm.logger().Error(E_W, 9, L"FWRITEDECODE", p.dicname, p.line);
		SetError(9);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	yaya::string_t type = L"base64";

	if (p.arg.array_size() >= 3) {
		if (!p.arg.array()[2].IsString()) {
			vm.logger().Error(E_W, 9, L"FWRITEDECODE", p.dicname, p.line);
			SetError(9);
			return CValue(F_TAG_NOP, 0/*dmy*/);
		}
		type = p.arg.array()[2].s_value;
	}

	if (!vm.files().WriteDecode(vm.basis().ToFullPath(p.arg.array()[0].s_value), p.arg.array()[1].s_value, type) ) {
		vm.logger().Error(E_W, 13, L"FWRITEDECODE", p.dicname, p.line);
		SetError(13);
	}

	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FWRITE2
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FWRITE2(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"FWRITE2", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsString()) {
		vm.logger().Error(E_W, 9, L"FWRITE2", p.dicname, p.line);
		SetError(9);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (!vm.files().Write(vm.basis().ToFullPath(p.arg.array()[0].s_value), p.arg.array()[1].s_value)) {
		vm.logger().Error(E_W, 13, L"FWRITE2", p.dicname, p.line);
		SetError(13);
	}

	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FSEEK
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FSEEK(CSF_FUNCPARAM &p){
	if (p.arg.array_size() < 3) {
		vm.logger().Error(E_W, 8, L"FSEEK", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsInt()    ||
		!p.arg.array()[2].IsString()
		) {
		vm.logger().Error(E_W, 9, L"FSEEK", p.dicname, p.line);
		SetError(9);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	yaya::int_t result=vm.files().FSeek(vm.basis().ToFullPath(p.arg.array()[0].s_value), p.arg.array()[1].i_value ,p.arg.array()[2].s_value);
	return CValue(result);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FTELL
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FTELL(CSF_FUNCPARAM &p){
	if (p.arg.array_size() < 1) {
		vm.logger().Error(E_W, 8, L"FTELL", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"FTELL", p.dicname, p.line);
		SetError(9);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	yaya::int_t result=vm.files().FTell(vm.basis().ToFullPath(p.arg.array()[0].s_value));
	return CValue(result);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FSTATUS
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FSTATUS(CSF_FUNCPARAM &p){
	if (p.arg.array_size() < 1) {
		vm.logger().Error(E_W, 8, L"FSTATUS", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"FSTATUS", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	yaya::int_t result=vm.files().FStatus(vm.basis().ToFullPath(p.arg.array()[0].s_value));
	return CValue(result);
}


/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FCOPY
 * -----------------------------------------------------------------------
 */
#if defined(WIN32)
CValue	CSystemFunction::FCOPY(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"FCOPY", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsString()) {
		vm.logger().Error(E_W, 9, L"FCOPY", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	// 絶対パス化
	yaya::string_t	drive, dir, fname, ext, fname2, ext2;
	SplitPathParts(p.arg.array()[0].s_value, drive, dir, fname, ext);
	yaya::string_t	s_path = (drive.size() ? yaya::string_t() : vm.basis().base_path) + p.arg.array()[0].s_value;

	SplitPathParts(p.arg.array()[1].s_value, drive, dir, fname2, ext2);
	yaya::string_t	d_path = (drive.size() ?
						yaya::string_t() : vm.basis().base_path) + p.arg.array()[1].s_value + L"\\" + fname + ext;

	int result = ::CopyFileW(s_path.c_str(),d_path.c_str(),FALSE) ? 1 : 0;

	return CValue(result);
}
#elif defined(POSIX)
CValue CSystemFunction::FCOPY(CSF_FUNCPARAM &p) {
	if (p.arg.array_size() < 2) {
	vm.logger().Error(E_W, 8, L"FCOPY", p.dicname, p.line);
	SetError(8);
	return CValue(0);
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsString()) {
		vm.logger().Error(E_W, 9, L"FCOPY", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	// 絶対パス化
	std::string src = posix_path(vm.basis().ToFullPath(p.arg.array()[0].s_value));
	std::string dest = posix_path(vm.basis().ToFullPath(p.arg.array()[1].s_value));

	// srcは通常ファイルでなければならない。
	// FCOPY("/dev/zero", "/tmp/hoge") とかやられたら嫌過ぎ。
	struct stat sb;
	if (stat(src.c_str(), &sb) != 0) {
		return CValue(0);
	}
	if (!S_ISREG(sb.st_mode)) {
		return CValue(0);
	}

	// コピー先が既存のディレクトリなら、Windows 版と同じくその中に同じ名前で置く
	struct stat db;
	if (stat(dest.c_str(), &db) == 0 && S_ISDIR(db.st_mode)) {
		std::string::size_type pos = src.find_last_of('/');
		std::string name = (pos == std::string::npos) ? src : src.substr(pos + 1);
		if (dest.empty() || dest[dest.size() - 1] != '/') {
			dest += '/';
		}
		dest += name;
	}

	// コピー先がディレクトリ、またはコピー元と同じファイルなら何もしない
	if (stat(dest.c_str(), &db) == 0) {
		if (S_ISDIR(db.st_mode)) {
			return CValue(0);
		}
		if (db.st_dev == sb.st_dev && db.st_ino == sb.st_ino) {
			return CValue(0);
		}
	}

	// 実行
	std::ifstream is(src.c_str(), std::ios::in | std::ios::binary);
	if (!is.good()) {
		return CValue(0);
	}
	std::remove(dest.c_str()); // コピー先がシンボリックリンクとかだと嫌。
	std::ofstream os(dest.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
	if (!os.good()) {
		return CValue(0);
	}
	std::unique_ptr<char[]> buf(new char[65536]);
	while (is.good()) {
		is.read(buf.get(), 65536);
		std::streamsize len = is.gcount();
		if (len == 0) {
			break;
		}
		if (!os.write(buf.get(), len)) {
			break;
		}
	}
	bool ok = is.eof() && !is.bad();
	os.close();
	if (os.fail()) {
		ok = false;
	}

	return CValue(ok ? 1 : 0);
}
#endif

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FMOVE
 * -----------------------------------------------------------------------
 */
#if defined(WIN32)
CValue	CSystemFunction::FMOVE(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"FMOVE", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsString()) {
		vm.logger().Error(E_W, 9, L"FMOVE", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	// 絶対パス化
	yaya::string_t	drive, dir, fname, ext, fname2, ext2;
	SplitPathParts(p.arg.array()[0].s_value, drive, dir, fname, ext);
	yaya::string_t	s_path = (drive.size() ? yaya::string_t() : vm.basis().base_path) + p.arg.array()[0].s_value;

	SplitPathParts(p.arg.array()[1].s_value, drive, dir, fname2, ext2);
	yaya::string_t	d_path = (drive.size() ?
						yaya::string_t() : vm.basis().base_path) + p.arg.array()[1].s_value + L"\\" + fname + ext;

	int result = ::MoveFileW(s_path.c_str(),d_path.c_str()) ? 1 : 0;

	return CValue(result);
}
#elif defined(POSIX)
CValue CSystemFunction::FMOVE(CSF_FUNCPARAM &p) {
	if (p.arg.array_size() < 2) {
	vm.logger().Error(E_W, 8, L"FMOVE", p.dicname, p.line);
	SetError(8);
	return CValue(0);
	}

	if (!p.arg.array()[0].IsString() ||
	!p.arg.array()[1].IsString()) {
	vm.logger().Error(E_W, 9, L"FMOVE", p.dicname, p.line);
	SetError(9);
	return CValue(0);
	}

	// 絶対パス化
	std::string src = posix_path(vm.basis().ToFullPath(p.arg.array()[0].s_value));
	std::string dest = posix_path(vm.basis().ToFullPath(p.arg.array()[1].s_value));

	// 移動先が既存のディレクトリなら、Windows 版と同じくその中に同じ名前で置く
	struct stat db;
	if (stat(dest.c_str(), &db) == 0 && S_ISDIR(db.st_mode)) {
		std::string::size_type pos = src.find_last_of('/');
		std::string name = (pos == std::string::npos) ? src : src.substr(pos + 1);
		if (dest.empty() || dest[dest.size() - 1] != '/') {
			dest += '/';
		}
		dest += name;
	}

	// 実行（MoveFile と同じく、移動先が既にあれば失敗する）
	if (lstat(dest.c_str(), &db) == 0) {
		return CValue(0);
	}
	int result = rename(src.c_str(), dest.c_str()) ? 0 : 1;

	return CValue(result);
}
#endif

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::MKDIR
 * -----------------------------------------------------------------------
 */
#if defined(WIN32)
CValue	CSystemFunction::MKDIR(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"MKDIR", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"MKDIR", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	// パスをMBCSに変換
	char	*s_dirstr = Ccct::Ucs2ToMbcs(vm.basis().ToFullPath(p.arg.array()[0].s_value), CHARSET_DEFAULT);
	if (s_dirstr == NULL) {
		vm.logger().Error(E_E, 89, L"MKDIR", p.dicname, p.line);
		return CValue(0);
	}

	// 実行
	int	result = (::CreateDirectoryA(s_dirstr,NULL) ? 1 : 0); //mkdirと論理が逆
	free(s_dirstr);
	s_dirstr = NULL;

	return CValue(result);
}
#elif defined(POSIX)
CValue CSystemFunction::MKDIR(CSF_FUNCPARAM &p) {
	if (!p.arg.array_size()) {
	vm.logger().Error(E_W, 8, L"MKDIR", p.dicname, p.line);
	SetError(8);
	return CValue(0);
	}

	if (!p.arg.array()[0].IsString()) {
	vm.logger().Error(E_W, 9, L"MKDIR", p.dicname, p.line);
	SetError(9);
	return CValue(0);
	}

	std::string dirstr = posix_path(vm.basis().ToFullPath(p.arg.array()[0].s_value));

	// 実行
	int result = (mkdir(dirstr.c_str(), 0755) == 0 ? 1 : 0);

	return CValue(result);
}
#endif

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::RMDIR
 * -----------------------------------------------------------------------
 */
#if defined(WIN32)
CValue	CSystemFunction::RMDIR(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"RMDIR", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"RMDIR", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	// パスをMBCSに変換
	char	*s_dirstr = Ccct::Ucs2ToMbcs(vm.basis().ToFullPath(p.arg.array()[0].s_value), CHARSET_DEFAULT);
	if (s_dirstr == NULL) {
		vm.logger().Error(E_E, 89, L"RMDIR", p.dicname, p.line);
		return CValue(0);
	}

	// 実行
	int	result = (::RemoveDirectoryA(s_dirstr) == 0 ? 0 : 1);
	free(s_dirstr);
	s_dirstr = NULL;

	return CValue(result);
}
#elif defined(POSIX)
CValue CSystemFunction::RMDIR(CSF_FUNCPARAM &p) {
	if (!p.arg.array_size()) {
	vm.logger().Error(E_W, 8, L"RMDIR", p.dicname, p.line);
	SetError(8);
	return CValue(0);
	}

	if (!p.arg.array()[0].IsString()) {
	vm.logger().Error(E_W, 9, L"RMDIR", p.dicname, p.line);
	SetError(9);
	return CValue(0);
	}

	std::string dirstr = posix_path(vm.basis().ToFullPath(p.arg.array()[0].s_value));

	// 実行。RemoveDirectory と同じく、ディレクトリ以外は消さない
	int result = (rmdir(dirstr.c_str()) ? 0 : 1);

	return CValue(result);
}
#endif

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FDEL
 * -----------------------------------------------------------------------
 */
#if defined(WIN32)
CValue	CSystemFunction::FDEL(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"FDEL", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"FDEL", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	yaya::string_t fullpath = vm.basis().ToFullPath(p.arg.array()[0].s_value);

	int result = (::DeleteFileW(fullpath.c_str()) ? 1 : 0);

	return CValue(result);
}
#elif defined(POSIX)
CValue CSystemFunction::FDEL(CSF_FUNCPARAM &p) {
	if (!p.arg.array_size()) {
	vm.logger().Error(E_W, 8, L"FDEL", p.dicname, p.line);
	SetError(8);
	return CValue(0);
	}

	if (!p.arg.array()[0].IsString()) {
	vm.logger().Error(E_W, 9, L"FDEL", p.dicname, p.line);
	SetError(9);
	return CValue(0);
	}

	std::string filestr = posix_path(vm.basis().ToFullPath(p.arg.array()[0].s_value));

	// 実行。DeleteFile と同じく、ディレクトリは消さない
	int result = (unlink(filestr.c_str()) ? 0 : 1);

	return CValue(result);
}
#endif

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FRENAME
 * -----------------------------------------------------------------------
 */
#if defined(WIN32)
CValue	CSystemFunction::FRENAME(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"FRENAME", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsString()) {
		vm.logger().Error(E_W, 9, L"FRENAME", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	yaya::string_t s_file = vm.basis().ToFullPath(p.arg.array()[0].s_value);
	yaya::string_t d_file = vm.basis().ToFullPath(p.arg.array()[1].s_value);

	int result = ::MoveFileW(s_file.c_str(), d_file.c_str()) ? 1 : 0;

	return CValue(result);
}
#elif defined(POSIX)
CValue CSystemFunction::FRENAME(CSF_FUNCPARAM &p) {
	if (p.arg.array_size() < 2) {
	vm.logger().Error(E_W, 8, L"FRENAME", p.dicname, p.line);
	SetError(8);
	return CValue(0);
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsString()) {
		vm.logger().Error(E_W, 9, L"FRENAME", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	// 絶対パス化
	std::string src = posix_path(vm.basis().ToFullPath(p.arg.array()[0].s_value));
	std::string dest = posix_path(vm.basis().ToFullPath(p.arg.array()[1].s_value));

	// 実行
	int result = rename(src.c_str(), dest.c_str()) ? 0 : 1;

	return CValue(result);
}
#endif


/* -----------------------------------------------------------------------
 *  関数名  ：  DigestTypeFromName
 *  機能概要：  FDIGEST / STRDIGEST の種類名からダイジェストのアルゴリズムを決める
 *              大文字小文字と記号は無視する。未知の名前は従来どおり MD5 とみなす
 * -----------------------------------------------------------------------
 */
static const CDigest::Algo* DigestAlgoFromName(const yaya::string_t &name)
{
	const CDigest::Algo *algo = CDigest::Find(name.c_str());
	return algo ? algo : CDigest::Find(L"md5");
}

/* -----------------------------------------------------------------------
 *  関数名  ：  DigestToHexString
 *  機能概要：  計算を終えたダイジェストを大文字の16進数文字列にする
 * -----------------------------------------------------------------------
 */
static yaya::string_t DigestToHexString(CDigest &digest)
{
	unsigned char result[CDigest::MAX_SIZE];
	digest.Final(result);

	static const wchar_t hex[] = L"0123456789ABCDEF";

	yaya::string_t str;
	for ( size_t i = 0 ; i < digest.Size() ; ++i ) {
		str += hex[result[i] >> 4];
		str += hex[result[i] & 0x0F];
	}
	return str;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FDIGEST
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FDIGEST(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"FDIGEST", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"FDIGEST", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	yaya::string_t digest_type = L"md5";
	if (p.arg.array_size()>=2) {
		digest_type = p.arg.array()[1].GetValueString();
	}

	FILE *pF = NULL;

	yaya::string_t full_path = vm.basis().ToFullPath(p.arg.array()[0].s_value);

#if defined(WIN32)
	pF = _wfopen(full_path.c_str(),L"rb");
#elif defined(POSIX)
	std::string path = posix_path(full_path);

	pF = fopen(path.c_str(),"rb");
#endif

	if ( ! pF ) { return CValue(-1); }

	CDigest digest(DigestAlgoFromName(digest_type));

	const size_t buf_len = 32768;
	std::vector<unsigned char> buf(buf_len);

	for (;;) {
		size_t readsize = fread(&buf[0],sizeof(buf[0]),buf_len,pF);
		if ( readsize == 0 ) { break; }
		digest.Update(&buf[0],readsize);
	}

	fclose(pF);

	return CValue(DigestToHexString(digest));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::STRDIGEST
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::STRDIGEST(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"STRDIGEST", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"STRDIGEST", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	yaya::string_t digest_type = L"md5";
	if (p.arg.array_size()>=2) {
		digest_type = p.arg.array()[1].GetValueString();
	}
	yaya::string_t buf = p.arg.array()[0].GetValueString();

	// 内部表現(UTF-16/UTF-32)のバイト列を対象にするので、長さは文字数ではなくバイト数
	CDigest digest(DigestAlgoFromName(digest_type));
	digest.Update(buf.c_str(), buf.size() * sizeof(yaya::char_t));

	return CValue(DigestToHexString(digest));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::DICLOAD
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::DICLOAD(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"DICLOAD", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"DICLOAD", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	yaya::string_t fullpath = vm.basis().ToFullPath(p.arg.array()[0].s_value);
#ifdef POSIX
	fix_filepath(fullpath);
#endif
	char cset = vm.basis().GetDicCharset();

	// 文字コードは空文字列・空値なら省略扱い。defaultなら設定ファイルの辞書の文字コードのまま
	if ( p.arg.array_size() >= 2 && ! p.arg.array()[1].IsVoid() && ! (p.arg.array()[1].IsString() && p.arg.array()[1].s_value.empty()) ) {
		int cx = GetCharset(p.arg.array()[1], L"DICLOAD", p.dicname, p.line);
		if ( cx < 0 ) {
			return CValue(1);
		}
		if ( cx != CHARSET_DEFAULT ) {
			cset = static_cast<char>(cx);
		}
	}

	int err = vm.parser0().DynamicLoadDictionary(fullpath,cset);

	if ( err > 1 ) {
		SetError(err);
	}

	return CValue(err != 0 ? 1 : 0);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::DICUNLOAD
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::DICUNLOAD(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"DICUNLOAD", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"DICUNLOAD", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	int err = vm.parser0().DynamicUnloadDictionary(p.arg.array()[0].s_value);

	if ( err > 1 ) {
		SetError(err);
	}

	return CValue(err != 0 ? 1 : 0);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::UNDEFFUNC
 *  引数　　：　_argv[0] = 関数名
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::UNDEFFUNC(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"UNDEFFUNC", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"UNDEFFUNC", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	yaya::string_t funcname = p.arg.array()[0].s_value;

	int err = vm.parser0().DynamicUndefFunc(funcname);

	if ( err > 1 ) {
		SetError(err);
	}

	return CValue(err != 0 ? 1 : 0);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::UNDEFGLOBALDEFINE
 *  引数　　：　_argv[0] = GLOBALDEFINE name
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::UNDEFGLOBALDEFINE(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"UNDEFGLOBALDEFINE", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"UNDEFGLOBALDEFINE", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	yaya::string_t defname = p.arg.array()[0].s_value;

	std::vector<CDefine> &gdefines = vm.gdefines();
	std::vector<CDefine>::iterator itg = gdefines.begin();

	int delcount = 0;

	while (itg != gdefines.end()) {
		if ( itg->before == defname ) {
			itg = gdefines.erase(itg);
			delcount += 1;
		}
		else {
			++itg;
		}
	}

	return CValue(delcount);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ISGLOBALDEFINE
 *  引数　　：　_argv[0] = GLOBALDEFINE name
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::ISGLOBALDEFINE(CSF_FUNCPARAM &p)
{
	if(!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"ISGLOBALDEFINE", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if(!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"ISGLOBALDEFINE", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	yaya::string_t defname = p.arg.array()[0].s_value;

	std::vector<CDefine> &gdefines = vm.gdefines();
	std::vector<CDefine>::iterator itg = gdefines.begin();

	while (itg != gdefines.end()) {
		if( itg->before == defname ) {
			return CValue(1);
		}
		else {
			++itg;
		}
	}

	return CValue(0);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::APPEND_RUNTIME_DIC
 *  引数　　：　_argv[0] = temporary dictionary text
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::APPEND_RUNTIME_DIC(CSF_FUNCPARAM &p)
{
	if(!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"APPEND_RUNTIME_DIC", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if(!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"APPEND_RUNTIME_DIC", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	yaya::string_t def = p.arg.array()[0].s_value;

	int err = vm.parser0().DynamicAppendRuntimeDictionary(def);

	return CValue(err ? -1 : 0);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SETGLOBALDEFINE
 *  引数　　：　_argv[0] = GLOBALDEFINE name
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::SETGLOBALDEFINE(CSF_FUNCPARAM &p)
{
	if(p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"SETGLOBALDEFINE", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if(!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"SETGLOBALDEFINE", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	yaya::string_t defname = p.arg.array()[0].s_value;
	yaya::string_t defbody = p.arg.array()[1].GetValueString();

	std::vector<CDefine> &gdefines = vm.gdefines();
	std::vector<CDefine>::iterator itg = gdefines.begin();

	while (itg != gdefines.end()) {
		if( itg->before == defname ) {
			itg->after=defbody;
			itg->dicfilename=L"_RUNTIME_DIC_";
			return CValue(1);
		}
		else {
			++itg;
		}
	}

	gdefines.emplace_back(CDefine(vm, defname, defbody, L"_RUNTIME_DIC_"));
	return CValue(0);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::GETFUNCINFO
 * -----------------------------------------------------------------------
 */
CValue CSystemFunction::GETFUNCINFO(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"GETFUNCINFO", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"GETFUNCINFO", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	yaya::string_t name = p.arg.array()[0].GetValueString();

	ptrdiff_t index = vm.function_exec().GetFunctionIndexFromName(name);

	if ( index < 0 ) {
		vm.logger().Error(E_W, 12, L"GETFUNCINFO", p.dicname, p.line);
		SetError(12);
		return CValue(-1);
	}

	CValue result(F_TAG_ARRAY, 0/*dmy*/);
	const CFunction *it = &vm.function_exec().func[size_t(index)];

	result.array().emplace_back(CValue(it->GetFileName()));
	result.array().emplace_back(CValue((yaya::int_t)it->GetLineNumBegin()));
	result.array().emplace_back(CValue((yaya::int_t)it->GetLineNumEnd()));

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::PROCESSGLOBALDEFINE
 * -----------------------------------------------------------------------
 */
CValue CSystemFunction::PROCESSGLOBALDEFINE(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"PROCESSGLOBALDEFINE", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"PROCESSGLOBALDEFINE", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	yaya::string_t aret = p.arg.array()[0].GetValueString();
	vm.parser0().ExecDefinePreProcess(aret,vm.gdefines());

	return CValue(aret);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  FuncDeclGetVariable
 *  機能概要：  FUNCDECL_READ/WRITE/ERASEでフックを登録する変数を取得します
 *
 *  createがtrueなら、変数がまだ無いときは空の変数を作ります（あとで代入したときにもフックが働くように）
 *  名前が空ならNULLを返します
 * -----------------------------------------------------------------------
 */
static CVariable* FuncDeclGetVariable(CAyaVM &vm, CLocalVariable &lvar, const yaya::string_t &var_name, bool create)
{
	if ( var_name.empty() ) {
		return NULL;
	}

	if ( var_name[0] == L'_' ) {
		CVariable *pv = lvar.GetPtr(var_name);
		if ( ! pv && create ) {
			lvar.Make(var_name);
			pv = lvar.GetPtr(var_name);
		}
		return pv;
	}

	CVariable *pv = vm.variable().GetPtr(var_name);
	if ( ! pv && create ) {
		int index = vm.variable().Make(var_name, 0);
		vm.variable().EnableValue(index);
		pv = vm.variable().GetPtr(index);
	}
	return pv;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FUNCDECL_READ
 *  変数読み込みフック　FUNCDECL_READ(変数名,関数名)
 * -----------------------------------------------------------------------
 */
CValue CSystemFunction::FUNCDECL_READ(CSF_FUNCPARAM& p)
{
	size_t arg_size = p.arg.array_size();

	if (arg_size < 2) {
		vm.logger().Error(E_W, 8, L"FUNCDECL_READ", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	//文字列かどうかチェック
	if ( ! p.arg.array()[0].IsString() ) {
		vm.logger().Error(E_W, 9, L"FUNCDECL_READ", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}
	if ( ! p.arg.array()[1].IsString() ) {
		vm.logger().Error(E_W, 9, L"FUNCDECL_READ", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	const yaya::string_t &var_name = p.arg.array()[0].GetValueString();
	const yaya::string_t &func_name = p.arg.array()[1].GetValueString();

	if ( func_name.empty() ) {
		CVariable* pv = FuncDeclGetVariable(vm, p.lvar, var_name, false);
		if ( ! pv ) {
			return CValue(0);
		}
		pv->set_watcher(yaya::string_t());
		return CValue(1);
	}

	if ( vm.function_exec().GetFunctionIndexFromName(func_name) == -1 ) {
		vm.logger().Error(E_W, 9, L"FUNCDECL_READ", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	CVariable* pv = FuncDeclGetVariable(vm, p.lvar, var_name, true);
	if ( ! pv ) {
		vm.logger().Error(E_W, 9, L"FUNCDECL_READ", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}
	pv->set_watcher(func_name);
	return CValue(1);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FUNCDECL_WRITE
 *  変数書き込みフック　FUNCDECL_WRITE(変数名,関数名)
 * -----------------------------------------------------------------------
 */
CValue CSystemFunction::FUNCDECL_WRITE(CSF_FUNCPARAM& p)
{
	size_t arg_size = p.arg.array_size();

	if (arg_size < 2) {
		vm.logger().Error(E_W, 8, L"FUNCDECL_WRITE", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	//文字列かどうかチェック
	if ( ! p.arg.array()[0].IsString() ) {
		vm.logger().Error(E_W, 9, L"FUNCDECL_WRITE", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}
	if ( ! p.arg.array()[1].IsString() ) {
		vm.logger().Error(E_W, 9, L"FUNCDECL_WRITE", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	const yaya::string_t &var_name = p.arg.array()[0].GetValueString();
	const yaya::string_t &func_name = p.arg.array()[1].GetValueString();

	if ( func_name.empty() ) {
		CVariable* pv = FuncDeclGetVariable(vm, p.lvar, var_name, false);
		if ( ! pv ) {
			return CValue(0);
		}
		pv->set_setter(yaya::string_t());
		return CValue(1);
	}

	if ( vm.function_exec().GetFunctionIndexFromName(func_name) == -1 ) {
		vm.logger().Error(E_W, 9, L"FUNCDECL_WRITE", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	CVariable* pv = FuncDeclGetVariable(vm, p.lvar, var_name, true);
	if ( ! pv ) {
		vm.logger().Error(E_W, 9, L"FUNCDECL_WRITE", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}
	pv->set_setter(func_name);
	return CValue(1);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FUNCDECL_ERASE
 *  変数削除フック　FUNCDECL_ERASE(変数名,関数名)
 * -----------------------------------------------------------------------
 */
CValue CSystemFunction::FUNCDECL_ERASE(CSF_FUNCPARAM& p)
{
	size_t arg_size = p.arg.array_size();

	if (arg_size < 2) {
		vm.logger().Error(E_W, 8, L"FUNCDECL_ERASE", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	//文字列かどうかチェック
	if ( ! p.arg.array()[0].IsString() ) {
		vm.logger().Error(E_W, 9, L"FUNCDECL_ERASE", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}
	if ( ! p.arg.array()[1].IsString() ) {
		vm.logger().Error(E_W, 9, L"FUNCDECL_ERASE", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	const yaya::string_t &var_name = p.arg.array()[0].GetValueString();
	const yaya::string_t &func_name = p.arg.array()[1].GetValueString();

	if ( func_name.empty() ) {
		CVariable* pv = FuncDeclGetVariable(vm, p.lvar, var_name, false);
		if ( ! pv ) {
			return CValue(0);
		}
		pv->set_destorier(yaya::string_t());
		return CValue(1);
	}

	if ( vm.function_exec().GetFunctionIndexFromName(func_name) == -1 ) {
		vm.logger().Error(E_W, 9, L"FUNCDECL_ERASE", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	CVariable* pv = FuncDeclGetVariable(vm, p.lvar, var_name, true);
	if ( ! pv ) {
		vm.logger().Error(E_W, 9, L"FUNCDECL_ERASE", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}
	pv->set_destorier(func_name);
	return CValue(1);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::OUTPUTNUM
 *
 *  OUTPUTNUM("function_name") -> number of candidate element
 * -----------------------------------------------------------------------
 */
CValue CSystemFunction::OUTPUTNUM(CSF_FUNCPARAM& p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"OUTPUTNUM", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"OUTPUTNUM", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	yaya::string_t name = p.arg.array()[0].GetValueString();

	ptrdiff_t index = vm.function_exec().GetFunctionIndexFromName(name);

	if ( index < 0 ) {
		vm.logger().Error(E_W, 12, L"OUTPUTNUM", p.dicname, p.line);
		SetError(12);
		return CValue(-1);
	}

	CFunction *it = &vm.function_exec().func[size_t(index)];

	return (yaya::int_t)it->Execute().OutputNum();
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FSIZE
 * -----------------------------------------------------------------------
 */
#if defined(WIN32)
CValue	CSystemFunction::FSIZE(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"FSIZE", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"FSIZE", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	//すでに開いているファイルならそっちから情報をパクる
	yaya::string_t fullpath = vm.basis().ToFullPath(p.arg.array()[0].s_value);
	yaya::int_t size = vm.files().Size(fullpath);
	if ( size >= 0 ) { return CValue((yaya::int_t)size); }

	// ファイルを開かずに属性から大きさを取る。開くと1件あたり約30μsかかり、ウイルス対策ソフトの
	// オンアクセススキャン（初めて開くファイルで1件数ms）も受ける。他のプロセスが排他で開いていても取れる。
	// ディレクトリ・リパースポイント（シンボリックリンクなど）・属性が取れなかった場合は、従来どおり開いて調べる
	WIN32_FILE_ATTRIBUTE_DATA fad;
	if ( ::GetFileAttributesExW(fullpath.c_str(), GetFileExInfoStandard, &fad) ) {
		if ( ! (fad.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ) {
			return CValue((static_cast<yaya::int_t>(fad.nFileSizeHigh) << 32) | static_cast<yaya::int_t>(fad.nFileSizeLow));
		}
	}
	else {
		DWORD err = ::GetLastError();
		if ( err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND ) {
			return CValue(-1);
		}
	}

	HANDLE hFile = ::CreateFileW(fullpath.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

	if (hFile == INVALID_HANDLE_VALUE) {
		return CValue(-1);
	}
	
	LARGE_INTEGER result;

	if ( ! ::GetFileSizeEx(hFile, &result) ) {
		result.QuadPart=-1;
	}

	::CloseHandle(hFile);

	return CValue((yaya::int_t)result.QuadPart);
}
#elif defined(POSIX)
CValue CSystemFunction::FSIZE(CSF_FUNCPARAM &p) {
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"FSIZE", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"FSIZE", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	yaya::string_t fullpath = vm.basis().ToFullPath(p.arg.array()[0].s_value);
	yaya::int_t size = vm.files().Size(fullpath);
	if ( size >= 0 ) { return CValue((yaya::int_t)size); }

	std::string path = posix_path(fullpath);

	struct stat sb;
	if (stat(path.c_str(), &sb) != 0) {
	return CValue(-1);
	}
	return CValue(static_cast<yaya::int_t>(sb.st_size));
}
#endif

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FENUM
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FENUM(CSF_FUNCPARAM &p)
{
	int	sz = static_cast<int>(p.arg.array_size());

	if (!sz) {
		vm.logger().Error(E_W, 8, L"FENUM", p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"FENUM", p.dicname, p.line);
		SetError(9);
		return CValue();
	}

	// デリミタ取得
	yaya::string_t	delimiter = VAR_DELIMITER;
	if (sz >= 2) {
		if (p.arg.array()[1].IsString() &&
			p.arg.array()[1].s_value.size())
			delimiter = p.arg.array()[1].s_value;
		else {
			vm.logger().Error(E_W, 9, L"FENUM", p.dicname, p.line);
			SetError(9);
			return CValue();
		}
	}

	CDirEnum ef(vm.basis().ToFullPath(p.arg.array()[0].s_value));
	CDirEnumEntry entry;
	size_t count = 0;
	yaya::string_t result;

	while ( ef.next(entry) ) {
		if(count)
			result += delimiter;
		if(entry.isdir)
			result += L'\\';
		result += entry.name;

		count += 1;
	}

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FCHARSET
 *
 *  有効な値は、0/1/127=Shift_JIS/UTF-8/OSデフォルト　です。
 *  これ以外の値を与えた場合は無効で、warningとなります。
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FCHARSET(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"FCHARSET", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	int	charset = GetCharset(p.arg.array()[0],L"FCHARSET", p.dicname, p.line);
	if ( charset < 0 ) {
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	vm.files().SetCharset(charset);

	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ARRAYSIZE
 *
 *  文字列の場合は簡易配列の、汎用配列の場合はその要素数を返します。
 *
 *  winnt.h とマクロが被った。減点２。
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::ArraySize(CSF_FUNCPARAM &p)
{
	// 引数無しなら0
	size_t sz = p.valuearg.size();
	if (!sz) {
		return CValue(0);
	}

	if ( p.valuearg[0].IsArray() ) {
		return CValue(static_cast<yaya::int_t>(p.valuearg[0].array_size()));
	}
	else if ( p.valuearg[0].IsString() ) {
		if ( p.valuearg[0].GetValueString().size() == 0 ) {
			return CValue(0);
		}
		// 引数1つで文字列なら簡易配列の要素数を返す　変数の場合はそのデリミタで分割する
		yaya::string_t	delimiter = VAR_DELIMITER;
		if (p.pcellarg[0]->value_GetType() == F_TAG_VARIABLE)
			delimiter = vm.variable().GetDelimiter(p.pcellarg[0]->index);
		else if (p.pcellarg[0]->value_GetType() == F_TAG_LOCALVARIABLE)
			delimiter = p.lvar.GetDelimiter(p.pcellarg[0]->get_name());

		return CValue((yaya::int_t)SplitToMultiString(p.valuearg[0].s_value, NULL, delimiter));
	}
	else if ( p.valuearg[0].IsVoid() ) {
		return CValue(0);
	}
	else {
		return CValue(1);
	}
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SETDELIM
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::SETDELIM(CSF_FUNCPARAM &p)
{
	if (p.pcellarg.size() < 2) {
		vm.logger().Error(E_W, 8, L"SETDELIM", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	// 区切り文字は、即値・変数・式・関数の結果のどれでも、評価済みの引数の値から取る
	const CValue *delimiter = &(p.valuearg[1]);

	if (!delimiter->IsString()) {
		vm.logger().Error(E_W, 9, L"SETDELIM", p.dicname, p.line);
		SetError(9);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (!delimiter->s_value.size()) {
		vm.logger().Error(E_W, 10, L"SETDELIM", p.dicname, p.line);
		SetError(10);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (p.pcellarg[0]->value_GetType() == F_TAG_VARIABLE)
		vm.variable().SetDelimiter(p.pcellarg[0]->index, delimiter->s_value);
	else if (p.pcellarg[0]->value_GetType() == F_TAG_LOCALVARIABLE)
		p.lvar.SetDelimiter(p.pcellarg[0]->get_name(), delimiter->s_value);
	else {
		vm.logger().Error(E_W, 11, L"SETDELIM", p.dicname, p.line);
		SetError(11);
	}

	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::IHASH
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::IHASH(CSF_FUNCPARAM &p)
{
	if ( ! p.arg.array_size() ) {
		return CValue(F_TAG_HASH, 0);
	}

	if ( p.arg.array_size() % 2 ) {
		vm.logger().Error(E_W, 20, L"IHASH", p.dicname, p.line);
	}

	CValue result(F_TAG_HASH,0/*dmy*/);
	
	CValueArray::const_iterator itr = p.arg.array().begin();
	CValueArray::const_iterator ite = p.arg.array().end();

	while ( itr != ite ) {
		++itr;
		if ( itr != ite ) {
			result.hash().insert(std::pair<CValue,CValue>(*(itr-1),*(itr)));
			++itr;
		}
		else {
			result.hash().insert(std::pair<CValue,CValue>(*(itr-1),CValue()));
		}
	}

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::HASH_KEYS
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::HASH_KEYS(CSF_FUNCPARAM &p)
{
	if (p.valuearg.size() < 1) {
		vm.logger().Error(E_W, 8, L"HASH_KEYS", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if ( p.valuearg[0].GetType() != F_TAG_HASH ) {
		vm.logger().Error(E_W, 9, L"HASH_KEYS", p.dicname, p.line);
		SetError(9);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	const CValueHash &map = p.valuearg[0].hash();

	if ( map.empty() ) {
		return CValue(F_TAG_ARRAY,0/*dmy*/);
	}

	CValue result(F_TAG_ARRAY,0/*dmy*/);
	
	CValueHash::const_iterator itr = map.begin();
	CValueHash::const_iterator ite = map.end();

	for ( ; itr != ite ; ++itr ) {
		result.array().push_back(itr->first);
	}

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::HASH_VALUES
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::HASH_VALUES(CSF_FUNCPARAM &p)
{
	if (p.valuearg.size() < 1) {
		vm.logger().Error(E_W, 8, L"HASH_VALUES", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if ( p.valuearg[0].GetType() != F_TAG_HASH ) {
		vm.logger().Error(E_W, 9, L"HASH_VALUES", p.dicname, p.line);
		SetError(9);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	const CValueHash &map = p.valuearg[0].hash();

	if ( map.empty() ) {
		return CValue(F_TAG_ARRAY,0/*dmy*/);
	}

	CValue result(F_TAG_ARRAY,0/*dmy*/);
	
	CValueHash::const_iterator itr = map.begin();
	CValueHash::const_iterator ite = map.end();

	for ( ; itr != ite ; ++itr ) {
		result.array().push_back(itr->second);
	}

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::HASH_EXIST
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::HASH_EXIST(CSF_FUNCPARAM &p)
{
	if (p.valuearg.size() < 2) {
		vm.logger().Error(E_W, 8, L"HASH_EXIST", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if ( p.valuearg[0].GetType() == F_TAG_HASH || p.valuearg[0].GetType() == F_TAG_ARRAY ) {
		vm.logger().Error(E_W, 9, L"HASH_EXIST", p.dicname, p.line);
		SetError(9);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if ( p.valuearg[1].GetType() != F_TAG_HASH ) {
		vm.logger().Error(E_W, 9, L"HASH_EXIST", p.dicname, p.line);
		SetError(9);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	return CValue(p.valuearg[1].hash().find(CValue(p.valuearg[0])) != p.valuearg[1].hash().end() ? 1 : 0);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::HASH_SIZE
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::HASH_SIZE(CSF_FUNCPARAM &p)
{
	if (p.valuearg.size() < 1) {
		vm.logger().Error(E_W, 8, L"HASH_SIZE", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if ( p.valuearg[0].GetType() != F_TAG_HASH ) {
		vm.logger().Error(E_W, 9, L"HASH_SIZE", p.dicname, p.line);
		SetError(9);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	return CValue((int)p.valuearg[0].hash().size());
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ISEVALUABLE
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::ISEVALUABLE(CSF_FUNCPARAM &p)
{
	if(!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"ISEVALUABLE", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if(!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"ISEVALUABLE", p.dicname, p.line);
		SetError(9);
	}

	// 数式へ展開
	yaya::string_t	str = p.arg.array()[0].GetValueString();
	CStatement	t_state(ST_FORMULA, p.line);
	bool result;
	vm.logger().lock();
	try {
		// EVALと同じく、文の並びなら一時関数として解析する
		if (vm.parser0().IsEvalBlock(str)) {
			CFunction	t_func(vm, p.thisfunc->name + L".EVAL", p.dicname, (int)p.line);
			result = !vm.parser0().ParseEvalBlock(str, t_func, p.dicname, p.line);
		}
		else {
			result = !vm.parser0().ParseEmbedString(str, t_state, p.dicname, p.line);
		}
	}
	catch (...) {
		vm.logger().unlock();
		throw;
	}
	vm.logger().unlock();
	return CValue(result);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::EVAL
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::EVAL(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"EVAL", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"EVAL", p.dicname, p.line);
		SetError(9);
	}

	yaya::string_t	str = p.arg.array()[0].GetValueString();

	// 文の並びなら一時関数にして、呼び出し元のローカル変数のもとで実行する
	if (vm.parser0().IsEvalBlock(str)) {
		CFunction	t_func(vm, p.thisfunc->name + L".EVAL", p.dicname, (int)p.line);
		if (vm.parser0().ParseEvalBlock(str, t_func, p.dicname, p.line))
			return CValue(p.arg.array()[0].GetValueString());

		return t_func.ExecuteEval(p.lvar).Output();
	}

	// 数式へ展開
	CStatement	t_state(ST_FORMULA, p.line);
	if (vm.parser0().ParseEmbedString(str, t_state, p.dicname, p.line))
		return CValue(p.arg.array()[0].GetValueString());

	// 実行して結果を返す
	CValue	result = p.thisfunc->EvalTempStatement(p.lvar, t_state);
	if (t_state.type == ST_FORMULA_SUBST)
		return CValue(F_TAG_NOP, 0/*dmy*/);
	else
		return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ERASEVAR
 *
 *  ローカル変数では消去フラグを立てるだけです。
 *  グローバル変数では消去フラグを立て、さらにunload時にファイルへ値を保存しなくなります。
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::ERASEVAR(CSF_FUNCPARAM &p)
{
	size_t arg_size = p.arg.array_size();

	if (!arg_size) {
		vm.logger().Error(E_W, 8, L"ERASEVAR", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	for ( size_t i = 0 ; i < arg_size ; ++i ) {

		//文字列かどうかチェック - 警告は吐くが処理続行
		if ( ! p.arg.array()[i].IsString() ) {
			vm.logger().Error(E_W, 9, L"ERASEVAR", p.dicname, p.line);
			SetError(9);
		}

		const yaya::string_t &arg0 = p.arg.array()[i].GetValueString();
		if (!arg0.size()) {
			continue;
		}

		CVariable* pv;
		if (arg0[0] == L'_')
			pv=p.lvar.GetPtr(arg0);
		else
			pv=vm.variable().GetPtr(arg0);
		if (pv) {
			pv->call_destorier(vm);

			// destorierの中で変数が増えるとpvは無効になるので引き直す
			if (arg0[0] == L'_')
				pv=p.lvar.GetPtr(arg0);
			else
				pv=vm.variable().GetPtr(arg0);
			if (pv) {
				pv->Erase();
			}
		}
	}

	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  タイムゾーン指定の解釈（GETTIME / GETSECCOUNT 共通）
 * -----------------------------------------------------------------------
 */
static const char * const g_pWDayArray[] = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
static const char * const g_pMonthArray[] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};

// 月の英語名から 1-12 にする。該当なしは 0
static unsigned int Utils_HTTPToSystemTime_MonthConv(const char *pMon)
{
	static const unsigned int n = sizeof(g_pMonthArray) / sizeof(g_pMonthArray[0]);
	unsigned int i = 0;
	for ( i = 0 ; i < n ; ++i ) {
		if ( strnicmp(pMon,g_pMonthArray[i],3) == 0 ) {
			return i + 1;
		}
	}
	return 0;
}

static bool Utils_IsSpaceTab(char c)
{
	return c == ' ' || c == '\t';
}

// タイムゾーンを表す文字列を、UTC からの分（東が正）にする。解釈できなければ false
//   +09:00 / +0900 / +09 / -5 / UTC / GMT / Z / JST / EST ... など
static bool Utils_TimeZoneConvert(const char *pTZ, int &minutes)
{
	minutes = 0;

	if ( ! pTZ ) { return false; }
	while ( Utils_IsSpaceTab(*pTZ) ) { ++pTZ; }
	if ( ! *pTZ ) { return false; }

	// 数値形式: [+-]H / [+-]HH / [+-]HHMM / [+-]HH:MM
	if ( *pTZ == '+' || *pTZ == '-' || isdigit(static_cast<unsigned char>(*pTZ)) ) {
		int sign = 1;
		if ( *pTZ == '+' ) {
			++pTZ;
		}
		else if ( *pTZ == '-' ) {
			sign = -1;
			++pTZ;
		}

		int num = 0;
		int digits = 0;
		while ( isdigit(static_cast<unsigned char>(*pTZ)) && digits < 5 ) {
			num = num * 10 + (*pTZ - '0');
			++digits;
			++pTZ;
		}

		int hh = 0;
		int mm = 0;
		if ( digits == 1 || digits == 2 ) {
			hh = num;
			if ( *pTZ == ':' ) {
				++pTZ;
				int mdigits = 0;
				while ( isdigit(static_cast<unsigned char>(*pTZ)) && mdigits < 3 ) {
					mm = mm * 10 + (*pTZ - '0');
					++mdigits;
					++pTZ;
				}
				if ( mdigits != 2 ) { return false; }
			}
		}
		else if ( digits == 3 || digits == 4 ) {
			hh = num / 100;
			mm = num % 100;
		}
		else {
			return false;
		}

		while ( Utils_IsSpaceTab(*pTZ) ) { ++pTZ; }
		if ( *pTZ ) { return false; }
		if ( hh > 23 || mm > 59 ) { return false; }

		minutes = sign * (hh * 60 + mm);
		return true;
	}

	// 名前
	static const struct { const char *name; int minutes; } names[] = {
		{"ut",0}, {"utc",0}, {"gmt",0}, {"z",0},
		{"jst",9*60},
		{"est",-5*60}, {"edt",-4*60},
		{"cst",-6*60}, {"cdt",-5*60},
		{"mst",-7*60}, {"mdt",-6*60},
		{"pst",-8*60}, {"pdt",-7*60},
	};
	for ( size_t i = 0 ; i < sizeof(names) / sizeof(names[0]) ; ++i ) {
		if ( stricmp(pTZ,names[i].name) == 0 ) {
			minutes = names[i].minutes;
			return true;
		}
	}

	if ( pTZ[1] == 0 ) { //1文字アルファベット？
		int c = pTZ[0];
		if ( c >= 'A' && c <= 'Z' ) {
			c = c - 'A' + 'a';
		}
		if ( c >= 'a' && c <= 'm' ) {
			minutes = static_cast<int>(c - 'n' + 1)*-60;
			return true;
		}
		if ( c >= 'n' && c <= 'y' ) {
			minutes = static_cast<int>(c - 'n' + 1)*60;
			return true;
		}
	}

	return false;
}

// GETTIME / GETSECCOUNT のタイムゾーン引数
//   省略（空）・""・"local" : ローカルタイム
//   文字列                  : "UTC" "Z" "JST" "+09:00" "+0900" "-5" など
//   整数                    : UTC からの秒数（東が正）。±24時間未満
// 解釈できなければ false（tz はローカルタイムのまま）
static bool Utils_ParseTimeZoneArg(const CValue &v, CTimeZone &tz)
{
	tz = CTimeZone();

	if ( v.IsVoid() ) {
		return true;
	}

	if ( v.IsIntReal() ) {
		yaya::int_t sec = v.GetValueInt();
		if ( sec <= -86400 || sec >= 86400 ) {
			return false;
		}
		tz = CTimeZone::Fixed(static_cast<int>(sec));
		return true;
	}

	if ( v.IsStringReal() ) {
		std::string text;
		for ( size_t i = 0 ; i < v.s_value.size() ; ++i ) {
			if ( static_cast<unsigned long>(v.s_value[i]) >= 0x80UL ) {
				return false;
			}
			text += static_cast<char>(v.s_value[i]);
		}

		if ( text.empty() || stricmp(text.c_str(),"local") == 0 ) {
			return true;
		}

		int minutes;
		if ( ! Utils_TimeZoneConvert(text.c_str(),minutes) ) {
			return false;
		}
		tz = CTimeZone::Fixed(minutes * 60);
		return true;
	}

	return false;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::GETTIME
 *
 *  引数なしか、Epochからの秒数(GETSECCOUNT)、省略可能な2番目の引数でタイムゾーン
 *
 *  返値　　：  year,month,day,week(0-6),hour,minute,second,yday(0-),isdstの汎用配列
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::GETTIME(CSF_FUNCPARAM &p)
{
	yaya::time_t ltime;

	if (!p.arg.array_size()) {
		ltime = GetEpochTime();
	}
	else {
		ltime = p.arg.array()[0].GetValueInt();
	}

	CTimeZone tz;
	if ( p.arg.array_size() >= 2 && ! Utils_ParseTimeZoneArg(p.arg.array()[1],tz) ) {
		vm.logger().Error(E_W, 12, L"GETTIME : " + p.arg.array()[1].GetValueString(), p.dicname, p.line);
		SetError(12);
		tz = CTimeZone();
	}

	struct tm today;
	if ( ! EpochTimeToTM(ltime,tz,today) ) {
		vm.logger().Error(E_W, 12, L"GETTIME", p.dicname, p.line);
		SetError(12);
		return CValue(-1);
	}

	CValue	result(F_TAG_ARRAY, 0/*dmy*/);

	result.array().emplace_back(CValue(static_cast<yaya::int_t>(today.tm_year) + 1900));
	result.array().emplace_back(CValue(static_cast<yaya::int_t>(today.tm_mon) + 1));
	result.array().emplace_back(CValue(static_cast<yaya::int_t>(today.tm_mday)));
	result.array().emplace_back(CValue(static_cast<yaya::int_t>(today.tm_wday)));
	result.array().emplace_back(CValue(static_cast<yaya::int_t>(today.tm_hour)));
	result.array().emplace_back(CValue(static_cast<yaya::int_t>(today.tm_min)));
	result.array().emplace_back(CValue(static_cast<yaya::int_t>(today.tm_sec)));
	result.array().emplace_back(CValue(static_cast<yaya::int_t>(today.tm_yday)));
	result.array().emplace_back(CValue(static_cast<yaya::int_t>(today.tm_isdst)));

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::GETSECCOUNT
 *
 *  引数なしか、year,month,day,week(0-6),hour,minute,second,タイムゾーンの配列、
 *  または日時を表すテキスト
 *
 *  返値　　：  EPOCHからの秒数
 * -----------------------------------------------------------------------
 */
/*-----------------------------------------------------
	HTTP Date Conversion
------------------------------------------------------*/
// '-' は日付の区切り（06-Nov-94）にだけ使う。タイムゾーンの符号（-0500）は後で潰す
#define HTTP_DATE_TOKEN " \t,:;"

// 年のテキストを tm_year にする。2桁は 70-99 を 19xx、00-69 を 20xx とみなす
static int Utils_HTTPToTM_Year(const char *pYear)
{
	int year = static_cast<int>(strtoul(pYear,NULL,10));
	if ( year < 100 ) {
		year += (year < 70) ? 2000 : 1900;
	}
	return year - 1900;
}

// Sun, 06 Nov 1994 08:49:37 GMT  ; RFC 822, updated by RFC 1123
// Sunday, 06-Nov-94 08:49:37 GMT ; RFC 850, obsoleted by RFC 1036
// Sun Nov  6 08:49:37 1994       ; ANSI C's asctime() format
//
// outTime には書かれたままの日時を入れ、タイムゾーンが書かれていれば hasTZ を true にして
// tzMinutes（UTC からの分）に入れる。

static bool Utils_HTTPToTM(const char *pText,struct tm &outTime,bool &hasTZ,int &tzMinutes)
{
	hasTZ = false;
	tzMinutes = 0;

	if ( ! pText ) { return false; }

	memset(&outTime,0,sizeof(outTime));

	unsigned int len = static_cast<unsigned int>(strlen(pText) + 1);
	char *pData = (char*)malloc(len);
	if( ! pData ) { return false; }
	memcpy(pData,pText,len);

	// 英数字に続く '-' は日付の区切りなので空白にする
	for ( unsigned int i = 1 ; i < len ; ++i ) {
		if ( pData[i] == '-' && isalnum(static_cast<unsigned char>(pData[i-1])) ) {
			pData[i] = ' ';
		}
	}

	char *pTok = strtok(pData,HTTP_DATE_TOKEN);
	unsigned int num = 0;

	// [7] はタイムゾーン、[8] は +09:00 の分の部分
	char *pTokArray[9];
	memset(&pTokArray,0,sizeof(pTokArray));

	while ( pTok && (num <= 8) ) {
		pTokArray[num] = pTok;
		++num;
		pTok = strtok(NULL,HTTP_DATE_TOKEN);
	}

	if ( num < 6 ) {
		free(pData);
		return false;
	}

	unsigned int n,i = 0;
	bool isDayOfWeekFound = false;
	n = sizeof(g_pWDayArray) / sizeof(g_pWDayArray[0]);
	for ( i = 0 ; i < n ; ++i ) {
		if ( strnicmp(pTokArray[0],g_pWDayArray[i],3) == 0 ) {
			isDayOfWeekFound = true;
			break;
		}
	}

	if ( ! isDayOfWeekFound ) { //曜日省略形
		for ( int j = 8 ; j > 0 ; --j ) {
			pTokArray[j] = pTokArray[j-1];
		}
		pTokArray[0] = "";
		outTime.tm_wday = 0;
	}
	else {
		outTime.tm_wday = static_cast<unsigned short>(i);
	}

	// 曜日を省略した形式はトークンが1つ足りないので、日付と時刻の6要素が揃っているか確かめる
	for ( int j = 1 ; j <= 6 ; ++j ) {
		if ( ! pTokArray[j] ) {
			free(pData);
			return false;
		}
	}

	unsigned int mon = 0;

	if ( isdigit(static_cast<unsigned char>(pTokArray[1][0])) ) { //RFC Format
		mon = Utils_HTTPToSystemTime_MonthConv(pTokArray[2]);

		outTime.tm_mday = static_cast<unsigned short>(strtoul(pTokArray[1],NULL,10));
		outTime.tm_mon = static_cast<int>(mon) - 1;
		outTime.tm_year = Utils_HTTPToTM_Year(pTokArray[3]);
		outTime.tm_hour = static_cast<unsigned short>(strtoul(pTokArray[4],NULL,10));
		outTime.tm_min = static_cast<unsigned short>(strtoul(pTokArray[5],NULL,10));
		outTime.tm_sec = static_cast<unsigned short>(strtoul(pTokArray[6],NULL,10));

		if ( pTokArray[7] ) { //タイムゾーン
			std::string tzText = pTokArray[7];

			// +09:00 は ':' で分かれているので戻す
			if ( pTokArray[8] && (tzText[0] == '+' || tzText[0] == '-') && isdigit(static_cast<unsigned char>(pTokArray[8][0])) ) {
				tzText += ":";
				tzText += pTokArray[8];
			}

			int minutes = 0;
			if ( Utils_TimeZoneConvert(tzText.c_str(),minutes) ) {
				hasTZ = true;
				tzMinutes = minutes;
			}
		}
	}
	else { //C asctime
		mon = Utils_HTTPToSystemTime_MonthConv(pTokArray[1]);

		outTime.tm_mon = static_cast<int>(mon) - 1;
		outTime.tm_mday = static_cast<unsigned short>(strtoul(pTokArray[2],NULL,10));
		outTime.tm_hour = static_cast<unsigned short>(strtoul(pTokArray[3],NULL,10));
		outTime.tm_min = static_cast<unsigned short>(strtoul(pTokArray[4],NULL,10));
		outTime.tm_sec = static_cast<unsigned short>(strtoul(pTokArray[5],NULL,10));
		outTime.tm_year = Utils_HTTPToTM_Year(pTokArray[6]);
	}

	free(pData);
	return mon != 0; //月の名前が読めなければ失敗
}

// ISO 8601 の日付・日時を読む
//   2024-01-01 / 2024-01-01T09:30 / 2024-01-01T09:30:15 / 2024-01-01T09:30:15.123+09:00 / 2024-01-01T00:00:00Z
//   T は小文字や空白でもよい。区切りの無い基本形式（20240101T093015Z）も読む。小数秒は切り捨てる
// 返値: 0=ISO 8601 の形ではない / 1=読めた / -1=ISO 8601 の形だが値が不正（日付が存在しない、など）
// outTime にはそのまま書かれた日時を入れ、タイムゾーンが書かれていれば hasTZ を true にして tzMinutes に入れる
static bool Utils_ISOReadDigits(const char *&p, int count, int &value)
{
	value = 0;
	for ( int i = 0 ; i < count ; ++i ) {
		if ( ! isdigit(static_cast<unsigned char>(p[i])) ) {
			return false;
		}
		value = value * 10 + (p[i] - '0');
	}
	p += count;
	return true;
}

static void Utils_ISOSkipSpace(const char *&p)
{
	while ( Utils_IsSpaceTab(*p) ) { ++p; }
}

static int Utils_ISO8601ToTM(const char *pText,struct tm &outTime,bool &hasTZ,int &tzMinutes)
{
	hasTZ = false;
	tzMinutes = 0;

	if ( ! pText ) { return 0; }

	const char *p = pText;
	Utils_ISOSkipSpace(p);

	int digits = 0;
	while ( isdigit(static_cast<unsigned char>(p[digits])) ) { ++digits; }

	bool extended = true;
	if ( digits == 4 && p[4] == '-' ) {
		extended = true;
	}
	else if ( digits == 8 && (p[8] == 0 || p[8] == 'T' || p[8] == 't' || Utils_IsSpaceTab(p[8])) ) {
		extended = false;
	}
	else {
		return 0;
	}

	int year = 0, mon = 0, day = 0;
	if ( ! Utils_ISOReadDigits(p,4,year) ) { return -1; }
	if ( extended ) {
		if ( *p != '-' ) { return -1; }
		++p;
	}
	if ( ! Utils_ISOReadDigits(p,2,mon) ) { return -1; }
	if ( extended ) {
		if ( *p != '-' ) { return -1; }
		++p;
	}
	if ( ! Utils_ISOReadDigits(p,2,day) ) { return -1; }

	static const int mdays[] = {31,28,31,30,31,30,31,31,30,31,30,31};
	if ( mon < 1 || mon > 12 || day < 1 ) { return -1; }
	int maxday = mdays[mon-1];
	if ( mon == 2 && ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0) ) {
		maxday = 29;
	}
	if ( day > maxday ) { return -1; }

	int hour = 0, min = 0, sec = 0;

	const char *q = p;
	Utils_ISOSkipSpace(q);
	if ( *q ) { //時刻がある
		if ( *p == 'T' || *p == 't' ) {
			++p;
		}
		else if ( Utils_IsSpaceTab(*p) ) {
			Utils_ISOSkipSpace(p);
		}
		else {
			return -1;
		}

		if ( ! Utils_ISOReadDigits(p,2,hour) ) { return -1; }
		if ( extended ) {
			if ( *p != ':' ) { return -1; }
			++p;
		}
		if ( ! Utils_ISOReadDigits(p,2,min) ) { return -1; }

		bool hasSec = extended ? (*p == ':') : (isdigit(static_cast<unsigned char>(*p)) != 0);
		if ( hasSec ) {
			if ( extended ) { ++p; }
			if ( ! Utils_ISOReadDigits(p,2,sec) ) { return -1; }
			if ( *p == '.' || *p == ',' ) { //小数秒
				++p;
				if ( ! isdigit(static_cast<unsigned char>(*p)) ) { return -1; }
				while ( isdigit(static_cast<unsigned char>(*p)) ) { ++p; }
			}
		}

		// 24:00:00 は翌日の0時、秒の60は閏秒
		if ( hour > 24 || min > 59 || sec > 60 || (hour == 24 && (min != 0 || sec != 0)) ) {
			return -1;
		}

		Utils_ISOSkipSpace(p);
		if ( *p == 'Z' || *p == 'z' ) {
			++p;
			hasTZ = true;
		}
		else if ( *p == '+' || *p == '-' ) {
			int sign = (*p == '-') ? -1 : 1;
			++p;

			int zh = 0, zm = 0;
			if ( ! Utils_ISOReadDigits(p,2,zh) ) { return -1; }
			if ( *p == ':' ) {
				++p;
				if ( ! Utils_ISOReadDigits(p,2,zm) ) { return -1; }
			}
			else if ( isdigit(static_cast<unsigned char>(*p)) ) {
				if ( ! Utils_ISOReadDigits(p,2,zm) ) { return -1; }
			}
			if ( zh > 23 || zm > 59 ) { return -1; }

			hasTZ = true;
			tzMinutes = sign * (zh * 60 + zm);
		}
	}

	Utils_ISOSkipSpace(p);
	if ( *p ) { return -1; }

	memset(&outTime,0,sizeof(outTime));
	outTime.tm_year = year - 1900;
	outTime.tm_mon = mon - 1;
	outTime.tm_mday = day;
	outTime.tm_hour = hour;
	outTime.tm_min = min;
	outTime.tm_sec = sec;
	return 1;
}

CValue	CSystemFunction::GETSECCOUNT(CSF_FUNCPARAM &p)
{
	yaya::time_t ltime = GetEpochTime();

	if (!p.arg.array_size()) {
		return CValue(static_cast<yaya::int_t>(ltime));
	}

	unsigned int asize = static_cast<unsigned int>(p.arg.array_size());

	// 9個以上は、GETTIME の戻り値（9要素）をそのまま渡した書き方（GETSECCOUNT(GETTIME(...)) や、加工した配列）。
	// Tc606-1 で 8番目が timezone になり、年内経過日数が秒のオフセットとして読まれて値がずれたので、
	// 8番目以降は使わず、従来どおり7番目までをローカルタイムとして読む。timezone は 8個のときだけ有効
	if ( asize >= 9 ) {
		yaya::char_t	buf[64] = L"";
		yaya::snprintf(buf, 63, L" : arguments %u, using the first 7", asize);
		vm.logger().Error(E_W, 30, yaya::string_t(L"GETSECCOUNT") + buf, p.dicname, p.line);
		SetError(30);
		asize = 7;
	}

	// 8番目の引数はタイムゾーン
	CTimeZone tz;
	if ( asize >= 8 ) {
		if ( ! Utils_ParseTimeZoneArg(p.arg.array()[7],tz) ) {
			vm.logger().Error(E_W, 12, L"GETSECCOUNT : " + p.arg.array()[7].GetValueString(), p.dicname, p.line);
			SetError(12);
			tz = CTimeZone();
		}
		asize = 7;
	}

	// 省略された値は、そのタイムゾーンでの現在時刻で補う
	struct tm input_time;
	if ( ! EpochTimeToTM(ltime,tz,input_time) ) {
		memset(&input_time,0,sizeof(input_time));
	}
	input_time.tm_yday = 0;
	input_time.tm_wday = 0;
	input_time.tm_isdst = 0;

	if ( asize == 1 && p.arg.array()[0].IsString() ) { //文字列日付の可能性
		char* text = Ccct::Ucs2ToMbcs(p.arg.array()[0].GetValueString().c_str(),CHARSET_DEFAULT);
		bool hasTZ = false;
		int tzMinutes = 0;
		int iso = Utils_ISO8601ToTM(text,input_time,hasTZ,tzMinutes);
		bool ok = (iso != 0) ? (iso > 0) : Utils_HTTPToTM(text,input_time,hasTZ,tzMinutes);
		free(text);

		if ( ! ok ) {
			vm.logger().Error(E_W, 12, L"GETSECCOUNT : " + p.arg.array()[0].GetValueString(), p.dicname, p.line);
			SetError(12);
			return CValue(-1);
		}

		// 日付文字列にタイムゾーンが書かれていればそれに従い、無ければ指定（既定はローカルタイム）による
		if ( hasTZ ) {
			tz = CTimeZone::Fixed(tzMinutes * 60);
		}
	}
	else {
		switch ( asize ) {
		case 7:
			input_time.tm_sec = static_cast<int>(p.arg.array()[6].GetValueInt());
		case 6:
			input_time.tm_min = static_cast<int>(p.arg.array()[5].GetValueInt());
		case 5:
			input_time.tm_hour = static_cast<int>(p.arg.array()[4].GetValueInt());
		case 4:
			//input_time.tm_wday = static_cast<int>( p.arg.array()[3].GetValueInt()); //代入禁止
		case 3:
			input_time.tm_mday = static_cast<int>(p.arg.array()[2].GetValueInt());
		case 2:
			input_time.tm_mon = static_cast<int>(p.arg.array()[1].GetValueInt()-1);
		case 1:
			input_time.tm_year = static_cast<int>( p.arg.array()[0].GetValueInt()-1900);
		}
	}

	yaya::time_t result;
	if ( ! TMToEpochTime(input_time,tz,result) ) {
		vm.logger().Error(E_W, 12, L"GETSECCOUNT", p.dicname, p.line);
		SetError(12);
		return CValue(-1);
	}
	return CValue(static_cast<yaya::int_t>(result));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::GETTIMEZONE
 *
 *  引数なしか、Epochからの秒数(GETSECCOUNT)。その時点のローカルタイムゾーンの情報
 *
 *  返値　　：  UTCからのオフセット(秒、東が正),isdst,名前,IANAの名前の汎用配列
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::GETTIMEZONE(CSF_FUNCPARAM &p)
{
	yaya::time_t ltime;

	if (!p.arg.array_size()) {
		ltime = GetEpochTime();
	}
	else {
		ltime = p.arg.array()[0].GetValueInt();
	}

	int offset = 0;
	int isdst = 0;
	yaya::string_t name;
	if ( ! GetLocalTimeZoneInfo(ltime,offset,isdst,name) ) {
		vm.logger().Error(E_W, 12, L"GETTIMEZONE", p.dicname, p.line);
		SetError(12);
		return CValue(-1);
	}

	CValue	result(F_TAG_ARRAY, 0/*dmy*/);

	result.array().emplace_back(CValue(static_cast<yaya::int_t>(offset)));
	result.array().emplace_back(CValue(static_cast<yaya::int_t>(isdst)));
	result.array().emplace_back(CValue(name));
	result.array().emplace_back(CValue(GetLocalTimeZoneId()));

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::GETTICKCOUNT
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::GETTICKCOUNT(CSF_FUNCPARAM &p)
{
	//for compat (64bitになったのでいらなくなった)
	if (p.arg.array_size() > 0) {
		if (p.arg.array()[0].GetValueInt()) {
			return CValue(0);
		}
	}

#if defined(WIN32)
	typedef std::uint64_t (WINAPI *DefGetTickCount64)();

	static const DefGetTickCount64 pGetTickCount64 = (DefGetTickCount64)::GetProcAddress(::GetModuleHandleA("kernel32"),"GetTickCount64");

	if ( pGetTickCount64 ) {
		return CValue(static_cast<yaya::int_t>(pGetTickCount64()));
	}
	else {
		return CValue(static_cast<yaya::int_t>(::GetTickCount()));
	}

#elif defined(POSIX)
	// GetTickCount64 と同じく、時刻の調整で戻らない「起動からの経過時間」を返す
	struct timespec ts;
#if defined(CLOCK_BOOTTIME)
	if (clock_gettime(CLOCK_BOOTTIME, &ts) == 0 || clock_gettime(CLOCK_MONOTONIC, &ts) == 0) {
#else
	if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0) {
#endif
		return CValue(static_cast<yaya::int_t>(ts.tv_sec) * 1000 + static_cast<yaya::int_t>(ts.tv_nsec) / 1000000);
	}

	struct timeval tv;
	gettimeofday(&tv, NULL);
	return CValue(static_cast<yaya::int_t>(tv.tv_sec) * 1000 + static_cast<yaya::int_t>(tv.tv_usec) / 1000);
#endif
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::GETMEMINFO
 *
 *  返値　　：  memoryload,memorytotalphys,memoryavailphys,memorytotalvirtual,memoryavailvirtual
 *  　　　　　  の汎用配列
 * -----------------------------------------------------------------------
 */
#if defined(WIN32)
CValue	CSystemFunction::GETMEMINFO(CSF_FUNCPARAM &p)
{
	CValue	result(F_TAG_ARRAY, 0/*dmy*/);

	MEMORYSTATUSEX	meminfo = {0};
	meminfo.dwLength = sizeof(meminfo);
	::GlobalMemoryStatusEx(&meminfo);

	result.array().emplace_back(CValue((yaya::int_t)meminfo.dwMemoryLoad)   );
	result.array().emplace_back(CValue((yaya::int_t)meminfo.ullTotalPhys)   );
	result.array().emplace_back(CValue((yaya::int_t)meminfo.ullAvailPhys)   );
	result.array().emplace_back(CValue((yaya::int_t)meminfo.ullTotalVirtual));
	result.array().emplace_back(CValue((yaya::int_t)meminfo.ullAvailVirtual));

	return result;
}
#elif defined(POSIX)
CValue CSystemFunction::GETMEMINFO(CSF_FUNCPARAM &p) {
	// Linux は /proc、macOS は sysctl と Mach の API、それ以外は sysconf で取る（取れない値は 0）
	posix_meminfo mi;
	posix_get_meminfo(mi);

	yaya::int_t load = 0;
	if ( mi.total_phys > 0 ) {
		load = static_cast<yaya::int_t>((mi.total_phys - mi.avail_phys) * 100 / mi.total_phys);
	}

	CValue result(F_TAG_ARRAY, 0/*dmy*/);
	result.array().emplace_back(CValue(load));
	result.array().emplace_back(CValue(static_cast<yaya::int_t>(mi.total_phys)));
	result.array().emplace_back(CValue(static_cast<yaya::int_t>(mi.avail_phys)));
	result.array().emplace_back(CValue(static_cast<yaya::int_t>(mi.total_virtual)));
	result.array().emplace_back(CValue(static_cast<yaya::int_t>(mi.avail_virtual)));
	return result;
}
#endif

// 正規表現エンジンの例外から警告番号を決める（パターンの誤りはW0016、それ以外はW0017）
static int RegexErrorCode(const CRegexpException &e)
{
	return (e.GetCode() == CRegexpException::ERR_SYNTAX) ? 16 : 17;
}

// 正規表現のサブルーチン呼び出し (?&name) の名前解決に使う情報
struct ReResolveParam {
	CAyaVM *vm;
	CLocalVariable *lvar;
};

// 値を正規表現のパターン文字列として取り込む（文字列と数値のみ。VOID・配列・ハッシュは使えない）
static bool ReAppendPattern(const CValue &v, CRegexpString &pattern)
{
	if (!v.IsStringReal() && !v.IsIntReal() && !v.IsDoubleReal()) {
		return false;
	}
	yaya::string_t s = v.GetValueString();
	pattern.append(s.c_str(), static_cast<int>(s.size()));
	return true;
}

// パターンの中に定義が無いサブルーチン名を、ローカル変数 _name → グローバル変数 name → 関数 name の順に探す
// 関数は引数なしで実行し、その戻り値を使う（見つからない・使えない値なら次へ。全部だめなら未定義）
static bool ReResolveSubroutine(const yaya::char_t *name, CRegexpString &pattern, void *user)
{
	ReResolveParam *rp = static_cast<ReResolveParam*>(user);
	yaya::string_t n(name);
	yaya::string_t localname = (n.size() && n[0] == L'_') ? n : (L"_" + n);

	int	id = -1, dp = -1;
	rp->lvar->GetIndex(localname, id, dp);
	if (id >= 0 && ReAppendPattern(rp->lvar->GetValue(localname), pattern)) {
		return true;
	}

	int gindex = rp->vm->variable().GetIndex(n);
	if (gindex >= 0 && ReAppendPattern(rp->vm->variable().GetValue(gindex), pattern)) {
		return true;
	}

	ptrdiff_t findex = rp->vm->function_exec().GetFunctionIndexFromName(n);
	if (findex >= 0) {
		// 実行中に関数表が変わりうるので、参照を持ち越さない
		CValue result = rp->vm->function_exec().func[size_t(findex)].Execute().Output();
		if (ReAppendPattern(result, pattern)) {
			return true;
		}
	}

	return false;
}

// 正規表現をコンパイルする（サブルーチン名は ReResolveSubroutine で解決する）
static void ReCompile(CRegexpW &regex, CAyaVM &vm, CLocalVariable &lvar, const yaya::char_t *pattern, unsigned int flags)
{
	ReResolveParam rp;
	rp.vm = &vm;
	rp.lvar = &lvar;
	regex.Compile(pattern, flags, ReResolveSubroutine, &rp);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::RE_SEARCH
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::RE_SEARCH(CSF_FUNCPARAM &p)
{
	ClearReResultDetails();

	// 引数の数/型チェック
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"RE_SEARCH", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsString()) {
		vm.logger().Error(E_W, 9, L"RE_SEARCH", p.dicname, p.line);
		SetError(9);
	}
	const yaya::string_t &arg0 = p.arg.array()[0].GetValueString();
	const yaya::string_t &arg1 = p.arg.array()[1].GetValueString();

	if (!arg0.size() || !arg1.size())
		return CValue(0);

	// 実行
	bool matched = false;
	try {
		CRegexpW regex; ReCompile(regex, vm, p.lvar, arg1.c_str(), re_option);
		CRegexpContext ctx;
		matched = regex.Match(arg0.c_str(),static_cast<int>(arg0.size()),ctx,0);
		if (matched) {
			StoreReResultDetails(arg0,ctx);
		}
	}
	catch(const CRegexpException &e) {
		int code = RegexErrorCode(e);
		vm.logger().Error(E_W, code, L"RE_SEARCH", p.dicname, p.line);
		SetError(code);
	}
	catch(...) {
		vm.logger().Error(E_W, 17, L"RE_SEARCH", p.dicname, p.line);
		SetError(17);
	}

	return CValue(matched ? 1 : 0);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::RE_ASEARCH / RE_ASEARCHEX
 * -----------------------------------------------------------------------
 */

CValue	CSystemFunction::RE_ASEARCH(CSF_FUNCPARAM &p)
{
	int	sz = static_cast<int>(p.arg.array_size());

	if (sz < 2) {
		//check real arg size : if search target is empty array , arg array is 1
		if (p.valuearg.size() < 2) {
			vm.logger().Error(E_W, 8, L"RE_ASEARCH", p.dicname, p.line);
			SetError(8);
		}
		return CValue(-1);
	}

	const CValue &key = p.arg.array()[0];

	try {
		CRegexpW regex; ReCompile(regex, vm, p.lvar, key.GetValueString().c_str(), re_option);
		CRegexpContext ctx;

		for(int i = 1; i < sz; i++) {
			try {
				const yaya::string_t &target = p.arg.array()[i].GetValueString();
				if (regex.Match(target.c_str(),static_cast<int>(target.size()),ctx,0)) {
					return CValue(i-1);
				}
			}
			catch(const CRegexpException &e) {
				int code = RegexErrorCode(e);
				vm.logger().Error(E_W, code, L"RE_ASEARCH", p.dicname, p.line);
				SetError(code);
			}
			catch(...) {
				vm.logger().Error(E_W, 17, L"RE_ASEARCH", p.dicname, p.line);
				SetError(17);
			}
		}

	}
	catch(const CRegexpException &e) {
		int code = RegexErrorCode(e);
		vm.logger().Error(E_W, code, L"RE_ASEARCH", p.dicname, p.line);
		SetError(code);
		return CValue(F_TAG_ARRAY, 0/*dmy*/);
	}
	catch(...) {
		vm.logger().Error(E_W, 17, L"RE_ASEARCH", p.dicname, p.line);
		SetError(17);
		return CValue(F_TAG_ARRAY, 0/*dmy*/);
	}

	return CValue(-1);
}

CValue	CSystemFunction::RE_ASEARCHEX(CSF_FUNCPARAM &p)
{
	int	sz = static_cast<int>(p.arg.array_size());

	if (sz < 2) {
		//check real arg size : if search target is empty array , arg array is 1
		if (p.valuearg.size() < 2) {
			vm.logger().Error(E_W, 8, L"RE_ASEARCHEX", p.dicname, p.line);
			SetError(8);
		}
		return CValue(F_TAG_ARRAY, 0/*dmy*/);
	}

	const CValue &key = p.arg.array()[0];
	CValue res(F_TAG_ARRAY, 0/*dmy*/);

	try {
		CRegexpW regex; ReCompile(regex, vm, p.lvar, key.GetValueString().c_str(), re_option);
		CRegexpContext ctx;

		for(int i = 1; i < sz; i++) {
			try {
				const yaya::string_t &target = p.arg.array()[i].GetValueString();
				if (regex.Match(target.c_str(),static_cast<int>(target.size()),ctx,0)) {
					res.array().emplace_back(CValue(i-1));
				}
			}
			catch(const CRegexpException &e) {
				int code = RegexErrorCode(e);
				vm.logger().Error(E_W, code, L"RE_ASEARCHEX", p.dicname, p.line);
				SetError(code);
			}
			catch(...) {
				vm.logger().Error(E_W, 17, L"RE_ASEARCHEX", p.dicname, p.line);
				SetError(17);
			}
		}

	}
	catch(const CRegexpException &e) {
		int code = RegexErrorCode(e);
		vm.logger().Error(E_W, code, L"RE_ASEARCHEX", p.dicname, p.line);
		SetError(code);
		return CValue(F_TAG_ARRAY, 0/*dmy*/);
	}
	catch(...) {
		vm.logger().Error(E_W, 17, L"RE_ASEARCHEX", p.dicname, p.line);
		SetError(17);
		return CValue(F_TAG_ARRAY, 0/*dmy*/);
	}

	return res;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::RE_MATCH
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::RE_MATCH(CSF_FUNCPARAM &p)
{
	ClearReResultDetails();

	// 引数の数/型チェック
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"RE_MATCH", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsString()) {
		vm.logger().Error(E_W, 9, L"RE_MATCH", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	const yaya::string_t &arg0 = p.arg.array()[0].GetValueString();
	const yaya::string_t &arg1 = p.arg.array()[1].GetValueString();

	if (!arg0.size() || !arg1.size())
		return CValue(0);

	// 実行
	bool matched = false;
	try {
		CRegexpW regex; ReCompile(regex, vm, p.lvar, arg1.c_str(), re_option);
		CRegexpContext ctx;
		matched = regex.MatchExact(arg0.c_str(),static_cast<int>(arg0.size()),ctx);
		if (matched) {
			StoreReResultDetails(arg0,ctx);
		}
	}
	catch(const CRegexpException &e) {
		int code = RegexErrorCode(e);
		vm.logger().Error(E_W, code, L"RE_MATCH", p.dicname, p.line);
		SetError(code);
	}
	catch(...) {
		vm.logger().Error(E_W, 17, L"RE_MATCH", p.dicname, p.line);
		SetError(17);
	}

	return CValue(matched ? 1 : 0);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::RE_GREP
 *
 *  regex_grepは使用せず、regex_searchを繰り返し実行することで同等の機能としています。
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::RE_GREP(CSF_FUNCPARAM &p)
{
	ClearReResultDetails();

	// 引数の数/型チェック
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"RE_GREP", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsString()) {
		vm.logger().Error(E_W, 9, L"RE_GREP", p.dicname, p.line);
		SetError(9);
	}

	const yaya::string_t &arg0 = p.arg.array()[0].GetValueString();
	const yaya::string_t &arg1 = p.arg.array()[1].GetValueString();

	if (!arg0.size() || !arg1.size())
		return CValue(0);

	// 実行
	int	match_count = 0;

	try {
		// GLOBAL：同じCRegexpContextで続けてMatchすると、前回の一致の続きから探す
		CRegexpW regex; ReCompile(regex, vm, p.lvar, arg1.c_str(), re_option | CRegexpW::GLOBAL);
		CRegexpContext ctx;

		while ( regex.Match(arg0.c_str(),static_cast<int>(arg0.size()),ctx) ) {
			match_count++;

			re_result.Add(ctx.GetStart(0), ctx.GetEnd(0)-ctx.GetStart(0));
		}

	}
	catch(const CRegexpException &e) {
		int code = RegexErrorCode(e);
		match_count = 0;
		vm.logger().Error(E_W, code, L"RE_GREP", p.dicname, p.line);
		SetError(code);
	}
	catch(...) {
		match_count = 0;
		vm.logger().Error(E_W, 17, L"RE_GREP", p.dicname, p.line);
		SetError(17);
	}

	// 例外で止まったときも、それまでの一致は詳細に残す
	re_result.Commit(arg0);

	return CValue(match_count);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::GETLASTERROR
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::GETLASTERROR(CSF_FUNCPARAM &p)
{
	return CValue(lasterror);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SETLASTERROR
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::SETLASTERROR(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"SETLASTERROR", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (p.arg.array()[0].IsNum()) {
		lasterror = static_cast<int>( p.arg.array()[0].GetValueInt() );
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	vm.logger().Error(E_W, 9, L"SETLASTERROR", p.dicname, p.line);
	SetError(9);
	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::EmBeD_HiStOrY
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::EmBeD_HiStOrY(CSF_FUNCPARAM &p)
{
	vm.logger().Error(E_E, 49, p.dicname, p.line);
	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::RE_OPTION
 *
 *  引数1個：Perlスタイルの正規表現オプション
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::RE_OPTION(CSF_FUNCPARAM &p)
{
	// 引数の数/型チェック
	if (p.arg.array_size() >= 1) {
		yaya::string_t opt = p.arg.array()[0].GetValueString();

		re_option = 0;
		if ( opt.find(L"m") != yaya::string_t::npos ) {
			re_option |= CRegexpW::MULTILINE;
		}
		if ( opt.find(L"s") != yaya::string_t::npos ) {
			re_option |= CRegexpW::SINGLELINE;
		}
		if ( opt.find(L"x") != yaya::string_t::npos ) {
			re_option |= CRegexpW::EXTENDED;
		}
		if ( opt.find(L"i") != yaya::string_t::npos ) {
			re_option |= CRegexpW::IGNORECASE;
		}
	}

	yaya::string_t result;

	if ( (re_option & CRegexpW::MULTILINE) != 0 ) {
		result += L'm';
	}
	if ( (re_option & CRegexpW::SINGLELINE) != 0 ) {
		result += L's';
	}
	if ( (re_option & CRegexpW::EXTENDED) != 0 ) {
		result += L'x';
	}
	if ( (re_option & CRegexpW::IGNORECASE) != 0 ) {
		result += L'i';
	}

	return CValue(result);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::RE_SPLIT
 *
 *  regex_splitは使用せず、regex_searchを繰り返し実行することで同等の機能としています。
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::RE_SPLIT(CSF_FUNCPARAM &p)
{
	ClearReResultDetails();

	// 引数の数/型チェック
	int sz = static_cast<int>(p.arg.array_size());
	if (sz < 2) {
		vm.logger().Error(E_W, 8, L"RE_SPLIT", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsString()) {
		vm.logger().Error(E_W, 9, L"RE_SPLIT", p.dicname, p.line);
		SetError(9);
	}

	yaya::string_t::size_type nums = 0;
	if (sz > 2) {
		if (!p.arg.array()[2].IsNum()) {
			vm.logger().Error(E_W, 9, L"RE_SPLIT", p.dicname, p.line);
			SetError(9);
			return CValue(F_TAG_ARRAY, 0/*dmy*/);
		}
		nums = static_cast<yaya::string_t::size_type>(p.arg.array()[2].GetValueInt());

		if ( nums <= 1 ) {
			return CValue(p.arg.array()[0]);
		}
	}

	return RE_SPLIT_CORE(p.arg, p.lvar, p.dicname, p.line, L"RE_SPLIT", nums);
}

// RE_SPLIT_CORE が切り出す arg0.substr(t_pos, start - t_pos) の長さ
// （start が t_pos より手前なら、substr と同じく残り全部になる）
static size_t ReSplitPieceLen(const yaya::string_t &s, int t_pos, int start)
{
	size_t rest = s.size() - static_cast<size_t>(t_pos);
	size_t n = static_cast<size_t>(start - t_pos);
	return n < rest ? n : rest;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::RE_REPLACE
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::RE_REPLACE(CSF_FUNCPARAM &p)
{
	ClearReResultDetails();

	// 引数の数/型チェック
	if (p.arg.array_size() < 3) {
		vm.logger().Error(E_W, 8, L"RE_REPLACE", p.dicname, p.line);
		SetError(8);
		return p.arg.array_size() ? CValue(p.arg.array()[0].GetValueString()) : CValue(yaya::string_t());
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsString() ||
		!p.arg.array()[2].IsString()) {
		vm.logger().Error(E_W, 9, L"RE_REPLACE", p.dicname, p.line);
		SetError(9);
	}

	size_t count = 0;
	if ( p.arg.array_size() >= 4 ) {
		if (!p.arg.array()[3].IsInt()) {
			vm.logger().Error(E_W, 9, L"RE_REPLACE", p.dicname, p.line);
			SetError(9);
		}
		count = (size_t)p.arg.array()[3].GetValueInt();
		if ( count <= 0 ) { count = 0; }
		else { count += 1; }
	}

	const yaya::string_t &arg0 = p.arg.array()[0].GetValueString();
	const yaya::string_t &arg1 = p.arg.array()[1].GetValueString();
	const yaya::string_t &arg2 = p.arg.array()[2].GetValueString();

	if (!arg0.size() || !arg1.size())
		return CValue(arg0);

	// 一致を探して詳細に記録する。進め方と個数の数え方は RE_SPLIT_CORE と同じだが、分割した配列は作らない
	bool failed = false;
	try {
		// GLOBAL：同じCRegexpContextで続けてMatchすると、前回の一致の続きから探す
		CRegexpW regex; ReCompile(regex, vm, p.lvar, arg1.c_str(), re_option | CRegexpW::GLOBAL);
		CRegexpContext ctx;
		size_t n = 1;

		while ( regex.Match(arg0.c_str(),static_cast<int>(arg0.size()),ctx) ) {
			n += 1;

			re_result.Add(ctx.GetStart(0), ctx.GetEnd(0)-ctx.GetStart(0));

			if ( count != 0 && (n >= count) ) {
				break;
			}
		}
	}
	catch(const CRegexpException &e) {
		int code = RegexErrorCode(e);
		failed = true;
		vm.logger().Error(E_W, code, L"RE_REPLACE", p.dicname, p.line);
		SetError(code);
	}
	catch(...) {
		failed = true;
		vm.logger().Error(E_W, 17, L"RE_REPLACE", p.dicname, p.line);
		SetError(17);
	}

	// 例外で止まったときも、それまでの一致は詳細に残す（置換はしない）
	re_result.Commit(arg0);

	size_t num = re_result.size();
	if (failed || num == 0)
		return CValue(arg0);

	// 置換後文字列の作成。一致の間の部分と置換文字列を交互につなぐ
	// VC6 の std::basic_string は足りない分しか確保し直さず、少しずつ足すと2乗の時間がかかるので、先に長さを求めて確保する
	size_t total = 0;
	int t_pos = 0;
	size_t i;
	for(i = 0; i < num; i++) {
		total += ReSplitPieceLen(arg0, t_pos, re_result.pos(i)) + arg2.size();
		t_pos = re_result.pos(i) + re_result.len(i);
	}
	total += arg0.size() - t_pos;

	yaya::string_t	result;
	result.reserve(total);
	t_pos = 0;
	for(i = 0; i < num; i++) {
		result.append(arg0, t_pos, ReSplitPieceLen(arg0, t_pos, re_result.pos(i)));
		result += arg2;
		t_pos = re_result.pos(i) + re_result.len(i);
	}
	result.append(arg0, t_pos, yaya::string_t::npos);

	return CValue(result);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::RE_REPLACEEX
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::RE_REPLACEEX(CSF_FUNCPARAM &p)
{
	ClearReResultDetails();

	// 引数の数/型チェック
	if (p.arg.array_size() < 3) {
		vm.logger().Error(E_W, 8, L"RE_REPLACEEX", p.dicname, p.line);
		SetError(8);
		return p.arg.array_size() ? CValue(p.arg.array()[0].GetValueString()) : CValue(yaya::string_t());
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsString() ||
		!p.arg.array()[2].IsString()) {
		vm.logger().Error(E_W, 9, L"RE_REPLACEEX", p.dicname, p.line);
		SetError(9);
	}

	yaya::int_t count = -1;
	if ( p.arg.array_size() >= 4 ) {
		if (!p.arg.array()[3].IsInt()) {
			vm.logger().Error(E_W, 9, L"RE_REPLACEEX", p.dicname, p.line);
			SetError(9);
		}
		count = p.arg.array()[3].GetValueInt();
		if ( count <= 0 ) { count = -1; }
	}

	const yaya::string_t &arg0 = p.arg.array()[0].GetValueString();
	const yaya::string_t &arg1 = p.arg.array()[1].GetValueString();
	const yaya::string_t &arg2_orig = p.arg.array()[2].GetValueString();

	if (!arg0.size() || !arg1.size())
		return CValue(arg0);

	yaya::string_t arg2 = arg2_orig;

	//最後から1文字手前まで
	// replaceでイテレータが無効になるので、位置で進める
	if ( arg2.size() > 0 ) {
		for ( yaya::string_t::size_type i = 0 ; i + 1 < arg2.size() ; ++i ) {
			if ( arg2[i] == L'\\' ) {
				yaya::char_t c = arg2[i+1];
				
				if ( c == L'\\' ) {
					arg2.replace(i,2,L"\\");
				}
				else if ( c == L'a' ) {
					arg2.replace(i,2,L"\a");
				}
				else if ( c == L'e' ) {
					arg2.replace(i,2,L"\x1B");
				}
				else if ( c == L'f' ) {
					arg2.replace(i,2,L"\f");
				}
				else if ( c == L'n' ) {
					arg2.replace(i,2,L"\n");
				}
				else if ( c == L'r' ) {
					arg2.replace(i,2,L"\r");
				}
				else if ( c == L't' ) {
					arg2.replace(i,2,L"\t");
				}
				else if ( c == L'v' ) {
					arg2.replace(i,2,L"\v");
				}
				else if ( c >= L'0' && c <= L'9' ) {
					yaya::char_t rep[3] = L"$0";
					rep[1] = c;
					arg2.replace(i,2,rep);
					i += 1; //次の文字は読み飛ばして良い
				}
			}
		}
	}

	// 実行
	yaya::string_t str_result;

	try {
		CRegexpW regex; ReCompile(regex, vm, p.lvar, arg1.c_str(), re_option);
		CRegexpString result;
		int last_start = -1, last_end = -1;

		int replaced = regex.Replace(arg0.c_str(),static_cast<int>(arg0.size()),arg2.c_str(),result,(int)count,&last_start,&last_end);

		str_result.assign(result.c_str(),result.size());

		// 最後に置換した部分（置換後の文字列中の位置）を詳細として返す
		if (replaced > 0) {
			re_result.Add(last_start, last_end-last_start);
			re_result.Commit(str_result);
		}
	}
	catch(const CRegexpException &e) {
		int code = RegexErrorCode(e);
		vm.logger().Error(E_W, code, L"RE_REPLACEEX", p.dicname, p.line);
		SetError(code);
	}
	catch(...) {
		vm.logger().Error(E_W, 17, L"RE_REPLACEEX", p.dicname, p.line);
		SetError(17);
	}
	return CValue(str_result);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::RE_GETSTR
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::RE_GETSTR(CSF_FUNCPARAM &p)
{
	return re_result.Get(CReResult::KIND_STR);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::RE_GETPOS
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::RE_GETPOS(CSF_FUNCPARAM &p)
{
	return re_result.Get(CReResult::KIND_POS);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::RE_GETLEN
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::RE_GETLEN(CSF_FUNCPARAM &p)
{
	return re_result.Get(CReResult::KIND_LEN);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::RE_SPLIT_CORE
 *
 *  RE_SPLITの主処理部分です。RE_REPLACEでも使用します。
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::RE_SPLIT_CORE(const CValue &arg, CLocalVariable &lvar, const yaya::string_t &d, int l, const yaya::char_t *fncname, size_t num)
{
	const yaya::string_t &arg0 = arg.array()[0].GetValueString();
	const yaya::string_t &arg1 = arg.array()[1].GetValueString();

	int	t_pos = 0;
	size_t count = 1;
	CValue	splits(F_TAG_ARRAY, 0/*dmy*/);

	try {
		// GLOBAL：同じCRegexpContextで続けてMatchすると、前回の一致の続きから探す
		CRegexpW regex; ReCompile(regex, vm, lvar, arg1.c_str(), re_option | CRegexpW::GLOBAL);
		CRegexpContext ctx;

		while ( regex.Match(arg0.c_str(),static_cast<int>(arg0.size()),ctx) ) {
			count += 1;

			splits.array().emplace_back(arg0.substr(t_pos, ctx.GetStart(0)-t_pos));
			t_pos = ctx.GetEnd(0);

			re_result.Add(ctx.GetStart(0), ctx.GetEnd(0)-ctx.GetStart(0));

			if ( num != 0 && (count >= num) ) {
				break;
			}
		}

		int len = static_cast<int>(arg0.size() - t_pos);
		if ( len > 0 ) {
			splits.array().emplace_back(arg0.substr(t_pos, len));
		}
		else {
			splits.array().emplace_back(yaya::string_t());
		}
	}
	catch(const CRegexpException &e) {
		int code = RegexErrorCode(e);
		splits = CValue(F_TAG_ARRAY, 0/*dmy*/);
		vm.logger().Error(E_W, code, fncname, d, l);
		SetError(code);
	}
	catch(...) {
		splits = CValue(F_TAG_ARRAY, 0/*dmy*/);
		vm.logger().Error(E_W, 17, fncname, d, l);
		SetError(17);
	}

	// 例外で止まったときも、それまでの一致は詳細に残す
	re_result.Commit(arg0);

	return splits;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::CHRCODE
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::CHRCODE(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"CHRCODE", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"CHRCODE", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	if (!p.arg.array()[0].s_value.size()) {
		vm.logger().Error(E_W, 10, L"CHRCODE", p.dicname, p.line);
		SetError(10);
		return CValue(0);
	}

	size_t getpos = 0;

	if (p.arg.array_size() >= 2) {
		if (!p.arg.array()[1].IsInt()) {
			vm.logger().Error(E_W, 9, L"CHRCODE", p.dicname, p.line);
			SetError(9);
			return CValue(0);
		}
		getpos = static_cast<size_t>( p.arg.array()[1].GetValueInt() );
		if ( getpos >= p.arg.array()[0].s_value.length() ) {
			getpos = p.arg.array()[0].s_value.length() - 1;
		}
	}

	return CValue(static_cast<yaya::int_t>(p.arg.array()[0].s_value[getpos]));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ISINTSTR
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::ISINTSTR(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"ISINTSTR", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"ISINTSTR", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	return CValue((yaya::int_t)IsIntString(p.arg.array()[0].s_value));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ISREALSTR
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::ISREALSTR(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"ISREALSTR", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"ISREALSTR", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	return CValue( IsIntString(p.arg.array()[0].s_value) || IsDoubleButNotIntString(p.arg.array()[0].s_value) );
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SPLITPATH
 * -----------------------------------------------------------------------
 */
#if defined(WIN32)
CValue	CSystemFunction::SPLITPATH(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"SPLITPATH", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"SPLITPATH", p.dicname, p.line);
		SetError(9);
	}

	yaya::string_t drive, dir, fname, ext;
	yaya::string_t path = p.arg.array()[0].GetValueString();

	SplitPathParts(path, drive, dir, fname, ext);

	CValue	result(F_TAG_ARRAY, 0/*dmy*/);
	result.array().emplace_back(drive);
	result.array().emplace_back(dir);
	result.array().emplace_back(fname);
	result.array().emplace_back(ext);

	return CValue(result);
}
#elif defined(POSIX)
CValue CSystemFunction::SPLITPATH(CSF_FUNCPARAM &p) {
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"SPLITPATH", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"SPLITPATH", p.dicname, p.line);
		SetError(9);
	}

	yaya::string_t path = p.arg.array()[0].GetValueString();
	fix_filepath(path);

	CValue result(F_TAG_ARRAY, 0/*dmy*/);
	result.array().emplace_back(yaya::string_t()); // driveは常に空文字列

	yaya::string_t::size_type pos_slash = path.rfind(L'/');
	yaya::string_t fname;
	if (pos_slash == yaya::string_t::npos) {
		result.array().emplace_back(yaya::string_t()); // dirも空
		fname = path;
	}
	else {
		result.array().emplace_back(path.substr(0, pos_slash+1));
		fname = path.substr(pos_slash+1);
	}

	yaya::string_t::size_type pos_period = fname.rfind(L'.');
	if (pos_period == yaya::string_t::npos) {
		result.array().emplace_back(fname);
		result.array().emplace_back(yaya::string_t()); // extは空
	}
	else {
		result.array().emplace_back(fname.substr(0, pos_period));
		result.array().emplace_back(fname.substr(pos_period+1));
	}

	return CValue(result);
}
#endif


/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::IARRAY
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::IARRAY(CSF_FUNCPARAM &p)
{
	return CValue(F_TAG_ARRAY, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::CVINT
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::CVINT(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"CVINT", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (p.pcellarg[0]->value_GetType() == F_TAG_VARIABLE)
		vm.variable().SetValue(p.pcellarg[0]->index, p.arg.array()[0].GetValueInt());
	else if (p.pcellarg[0]->value_GetType() == F_TAG_LOCALVARIABLE)
		p.lvar.SetValue(p.pcellarg[0]->get_name(), CValue(p.arg.array()[0].GetValueInt()));
	else {
		vm.logger().Error(E_W, 11, L"CVINT", p.dicname, p.line);
		SetError(11);
	}

	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::CVSTR
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::CVSTR(CSF_FUNCPARAM &p)
{
	if (!p.valuearg.size()) {
		vm.logger().Error(E_W, 8, L"CVSTR", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (p.pcellarg[0]->value_GetType() == F_TAG_VARIABLE)
		vm.variable().SetValue(p.pcellarg[0]->index, TOSTR(p));
	else if (p.pcellarg[0]->value_GetType() == F_TAG_LOCALVARIABLE)
		p.lvar.SetValue(p.pcellarg[0]->get_name(), TOSTR(p));
	else {
		vm.logger().Error(E_W, 11, L"CVSTR", p.dicname, p.line);
		SetError(11);
	}

	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::CVREAL
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::CVREAL(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"CVREAL", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (p.pcellarg[0]->value_GetType() == F_TAG_VARIABLE)
		vm.variable().SetValue(p.pcellarg[0]->index, p.arg.array()[0].GetValueDouble());
	else if (p.pcellarg[0]->value_GetType() == F_TAG_LOCALVARIABLE)
		p.lvar.SetValue(p.pcellarg[0]->get_name(), CValue(p.arg.array()[0].GetValueDouble()));
	else {
		vm.logger().Error(E_W, 11, L"CVREAL", p.dicname, p.line);
		SetError(11);
	}

	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::CVAUTO
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::CVAUTO(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"CVAUTO", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (!p.arg.array()[0].IsString()) {
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	yaya::string_t str = p.arg.array()[0].GetValueString();

	if ( IsIntString(str) ) {
		yaya::int_t ret = p.arg.array()[0].GetValueInt();

		if (p.pcellarg[0]->value_GetType() == F_TAG_VARIABLE) {
			vm.variable().SetValue(p.pcellarg[0]->index, ret);
		}
		else if (p.pcellarg[0]->value_GetType() == F_TAG_LOCALVARIABLE) {
			p.lvar.SetValue(p.pcellarg[0]->get_name(), CValue(ret));
		}
		else {
			vm.logger().Error(E_W, 11, L"CVAUTO", p.dicname, p.line);
			SetError(11);
		}
	}
	else if ( IsDoubleButNotIntString(str) ) {
		double ret = p.arg.array()[0].GetValueDouble();

		if (p.pcellarg[0]->value_GetType() == F_TAG_VARIABLE) {
			vm.variable().SetValue(p.pcellarg[0]->index, ret);
		}
		else if (p.pcellarg[0]->value_GetType() == F_TAG_LOCALVARIABLE) {
			p.lvar.SetValue(p.pcellarg[0]->get_name(), CValue(ret));
		}
		else {
			vm.logger().Error(E_W, 11, L"CVAUTO", p.dicname, p.line);
			SetError(11);
		}
	}

	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::CVAUTOEX
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::CVAUTOEX(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"CVAUTO", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (!p.arg.array()[0].IsString()) {
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	yaya::string_t str = p.arg.array()[0].GetValueString();

	if ( IsIntString(str) ) {
		yaya::int_t ret = p.arg.array()[0].GetValueInt();

		yaya::string_t ret_str = yaya::ws_lltoa(ret, 10);

		if ( ret_str != str ) {
			return CValue(F_TAG_NOP, 0/*dmy*/);
		}

		if (p.pcellarg[0]->value_GetType() == F_TAG_VARIABLE) {
			vm.variable().SetValue(p.pcellarg[0]->index, ret);
		}
		else if (p.pcellarg[0]->value_GetType() == F_TAG_LOCALVARIABLE) {
			p.lvar.SetValue(p.pcellarg[0]->get_name(), CValue(ret));
		}
		else {
			vm.logger().Error(E_W, 11, L"CVAUTO", p.dicname, p.line);
			SetError(11);
		}
	}
	else if ( IsDoubleButNotIntString(str) ) {
		double ret = p.arg.array()[0].GetValueDouble();

		yaya::string_t ret_str = yaya::ws_ftoa(ret);

		if ( ret_str != str ) {
			return CValue(F_TAG_NOP, 0/*dmy*/);
		}

		if (p.pcellarg[0]->value_GetType() == F_TAG_VARIABLE) {
			vm.variable().SetValue(p.pcellarg[0]->index, ret);
		}
		else if (p.pcellarg[0]->value_GetType() == F_TAG_LOCALVARIABLE) {
			p.lvar.SetValue(p.pcellarg[0]->get_name(), CValue(ret));
		}
		else {
			vm.logger().Error(E_W, 11, L"CVAUTO", p.dicname, p.line);
			SetError(11);
		}
	}

	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::LETTONAME
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::LETTONAME(CSF_FUNCPARAM &p)
{
	int	sz = static_cast<int>(p.valuearg.size());

	if (sz < 2) {
		if ( sz && p.valuearg[0].IsArray() && p.valuearg[0].array_size() >= 2 ) {
			yaya::string_t	vname = p.valuearg[0].array()[0].GetValueString();

			if ( vname[0] == L'_' ) {
				p.lvar.SetValue(vname,p.valuearg[0].array()[1]);
			}
			else {
				int	index = vm.variable().Make(vname, 0);
				vm.variable().SetValue(index,p.valuearg[0].array()[1]);
			}

			return CValue(F_TAG_NOP, 0/*dmy*/);
		}
		else {
			vm.logger().Error(E_W, 8, L"LETTONAME", p.dicname, p.line);
			SetError(8);

			return CValue(F_TAG_NOP, 0/*dmy*/);
		}
	}

	if (!p.valuearg[0].IsString()) {
		vm.logger().Error(E_W, 9, L"LETTONAME", p.dicname, p.line);
		SetError(9);
	}

	yaya::string_t	vname = p.valuearg[0].GetValueString();

	if ( vname[0] == L'_' ) {
		p.lvar.SetValue(vname,p.valuearg[1]);
	}
	else {
		int	index = vm.variable().Make(vname, 0);
		vm.variable().SetValue(index,p.valuearg[1]);
	}

	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::LSO
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::LSO(CSF_FUNCPARAM &)
{
	return CValue((yaya::int_t)lso);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::STRFORM
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::STRFORM(CSF_FUNCPARAM &p)
{
	int	sz = static_cast<int>(p.arg.array_size());

	if (!sz)
		return CValue();

	if (sz == 1)
		return CValue(p.arg.array()[0]);

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"STRFORM", p.dicname, p.line);
		SetError(9);
		return CValue(p.arg.array()[0]);
	}

	// '$'でsplitする
	std::vector<yaya::string_t>	vargs;
	int	vargs_sz = static_cast<int>(SplitToMultiString(p.arg.array()[0].GetValueString(), &vargs, yaya::string_t(L"$")));
	if (!vargs_sz)
		return CValue();

	// 各要素ごとに_snwprintfで書式化して結合していく
	yaya::string_t	left, right;
	yaya::string_t	result = vargs[0];
	const size_t	t_str_size = 1024;	// 1つの書式指定で展開できる最大文字数（終端を含む）
	yaya::char_t	t_str[t_str_size];
	yaya::string_t	t_format;

	for(int i = 1; i < vargs_sz; i++) {
		t_format = L"%";

		const yaya::char_t *arg_str = vargs[i].c_str();
		if ( (*arg_str == L'-') || (*arg_str == L'+') || (*arg_str == L'0') || (*arg_str == L' ') || (*arg_str == L'#') ) { //flag
			t_format += *arg_str;
			arg_str += 1;
		}
		while ( (*arg_str >= L'0') && (*arg_str <= L'9') ) { //width
			t_format += *arg_str;
			arg_str += 1;
		}
		if ( *arg_str == L'.' ) { //precision
			t_format += *arg_str;
			arg_str += 1;
			while ( (*arg_str >= L'0') && (*arg_str <= L'9') ) {
				t_format += *arg_str;
				arg_str += 1;
			}
		}
		if ( (*arg_str == L'h') || (*arg_str == L'l') || (*arg_str == L'L') ) { //extension
			//ここは読み飛ばす
			arg_str += 1;
		}
		if ( wcsncmp(arg_str,L"I64",3) == 0 ) {
			//ここは読み飛ばす
			arg_str += 3;
		}
		int type = F_TAG_VOID;
		if ( (*arg_str == L'c') || (*arg_str == L'C') || (*arg_str == L'd') || (*arg_str == L'i') || (*arg_str == L'o') || (*arg_str == L'u') || (*arg_str == L'x') || (*arg_str == L'X') ) {
			type = F_TAG_INT;
#ifdef INT64_IS_NOT_STD
			t_format += L"I64";
#else
			t_format += L"ll";
#endif
			t_format += *arg_str;
			arg_str += 1;
		}
		else if ( (*arg_str == L'e') || (*arg_str == L'E') || (*arg_str == L'f') || (*arg_str == L'g') || (*arg_str == L'G') ) {
			type = F_TAG_DOUBLE;
			t_format += *arg_str;
			arg_str += 1;
		}
		else if ( *arg_str == L's' ) {
			type = F_TAG_STRING;
			t_format += *arg_str;
			arg_str += 1;
		}
		else if ( *arg_str == L'S' ) {
			type = F_TAG_STRING;
			t_format += L's'; //ワイド文字列しか使わないので調整
			arg_str += 1;
		}
		else if ( (*arg_str == L'n') || (*arg_str == L'p') ) {
			//nとpは無視
			arg_str += 1;
		}

		yaya::string_t	format = L"%" + vargs[i];
		if (i < sz) {
			switch ( type ) {
			case F_TAG_INT:
				yaya::snprintf(t_str,t_str_size,t_format.c_str(),p.arg.array()[i].GetValueInt());
				break;
			case F_TAG_DOUBLE:
				yaya::snprintf(t_str,t_str_size,t_format.c_str(),p.arg.array()[i].GetValueDouble());
				{
					// ロケールによらず小数点は"."にする（長さは変わらないか短くなる）
					yaya::string_t t_num(t_str);
					yaya::ws_decimal_point_to_dot(t_num);
					wcsncpy(t_str, t_num.c_str(), t_str_size - 1);
					t_str[t_str_size - 1] = 0;
				}
				break;
			case F_TAG_STRING:
				yaya::snprintf(t_str,t_str_size,t_format.c_str(),p.arg.array()[i].GetValueString().c_str());
				break;
			case F_TAG_VOID:
				t_str[0] = 0;
				break;
			default:
				vm.logger().Error(E_E, 91, p.dicname, p.line);
				t_str[0] = 0;
				break;
			};
			result += t_str;
			result += arg_str;
		}
		else {
			result += L'$' + vargs[i];
		}
	}

	return CValue(result);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ANY
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::ANY(CSF_FUNCPARAM &p)
{
	// 引数無しなら空文字列
	int	sz = static_cast<int>(p.arg.array_size());
	if (!sz) {
		SetLso(-1);
		return CValue();
	}

	if (sz == 1) {
		// 引数1つで文字列でないなら引数がそのまま返る
		if (!p.arg.array()[0].IsString()) {
			SetLso(0);
			return CValue(p.arg.array()[0]);
		}

		// 引数1つで文字列なら簡易配列として処理　変数の場合はそのデリミタで分割する
		yaya::string_t	delimiter = VAR_DELIMITER;
		if (p.pcellarg[0]->value_GetType() == F_TAG_VARIABLE)
			delimiter = vm.variable().GetDelimiter(p.pcellarg[0]->index);
		else if (p.pcellarg[0]->value_GetType() == F_TAG_LOCALVARIABLE)
			delimiter = p.lvar.GetDelimiter(p.pcellarg[0]->get_name());

		std::vector<yaya::string_t>	s_array;
		int	a_sz = static_cast<int>(SplitToMultiString(p.arg.array()[0].GetValueString(), &s_array, delimiter));
		if (!a_sz) {
			SetLso(-1);
			return CValue();
		}

		size_t s_pos = vm.genrand_uint(a_sz);
		SetLso(s_pos);
		return CValue(s_array[s_pos]);
	}

	// 引数が複数なら汎用配列として処理
	size_t s_pos = vm.genrand_uint(sz);
	SetLso(s_pos);
	return CValue(p.arg.array()[s_pos]);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SAVEVAR
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::SAVEVAR(CSF_FUNCPARAM &p)
{
	if ( p.arg.array_size() ) {
		yaya::string_t path = p.arg.array()[0].GetValueString();
		vm.basis().SaveVariable(path.c_str());
	}
	else {
		vm.basis().SaveVariable();
	}

	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::RESTOREVAR
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::RESTOREVAR(CSF_FUNCPARAM &p)
{
	if ( p.arg.array_size() ) {
		yaya::string_t path = p.arg.array()[0].GetValueString();
		vm.basis().RestoreVariable(path.c_str());
	}
	else {
		vm.basis().RestoreVariable();
	}

	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SERIALIZEVAR
 *
 *  指定した変数の値を、セーブファイルの「変数内容」の書式の文字列にします。
 *  名前が"_"で始まればローカル変数、それ以外はグローバル変数です。
 *  存在しない・VOID・消去済みの変数は、警告を出してVOIDを返します。
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::SERIALIZEVAR(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"SERIALIZEVAR", p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"SERIALIZEVAR", p.dicname, p.line);
		SetError(9);
	}

	const yaya::string_t &name = p.arg.array()[0].GetValueString();
	if (!name.size()) {
		vm.logger().Error(E_W, 10, L"SERIALIZEVAR", p.dicname, p.line);
		SetError(10);
		return CValue();
	}

	CVariable *pv;
	if (name[0] == L'_')
		pv = p.lvar.GetPtr(name);
	else
		pv = vm.variable().GetPtr(name);

	yaya::string_t result;
	if (!pv || pv->IsErased() || !AppendSaveValue(result, pv->value_const())) {
		vm.logger().Error(E_W, 12, L"SERIALIZEVAR : " + name, p.dicname, p.line);
		SetError(12);
		return CValue();
	}

	return CValue(result);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::DESERIALIZEVAR
 *
 *  SERIALIZEVARの書式の文字列から値を復元し、指定した変数へ格納します。
 *  名前が"_"で始まればローカル変数、それ以外はグローバル変数です（無ければ作ります）。
 *  LETTONAMEと同じく、setter/watcherは呼ばず、デリミタなどの属性も変えません。
 *  成功すれば1、書式として読めなければ変数に触れずに警告を出して0を返します。
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::DESERIALIZEVAR(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"DESERIALIZEVAR", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString() || !p.arg.array()[1].IsString()) {
		vm.logger().Error(E_W, 9, L"DESERIALIZEVAR", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	const yaya::string_t &name = p.arg.array()[0].GetValueString();
	const yaya::string_t &text = p.arg.array()[1].GetValueString();

	if (!name.size()) {
		vm.logger().Error(E_W, 10, L"DESERIALIZEVAR", p.dicname, p.line);
		SetError(10);
		return CValue(0);
	}

	// 変数名の正当性（グローバルはRESTOREVARと同じ検査。ローカルは"_"始まりの名前が正当で16が返る）
	bool is_local = (name[0] == L'_');
	if (IsLegalVariableName(name) != (is_local ? 16 : 0)) {
		vm.logger().Error(E_W, 12, L"DESERIALIZEVAR : " + name, p.dicname, p.line);
		SetError(12);
		return CValue(0);
	}

	CValue restored;
	if (!RestoreSaveValue(restored, text)) {
		vm.logger().Error(E_W, 26, L"DESERIALIZEVAR : " + name, p.dicname, p.line);
		SetError(26);
		return CValue(0);
	}

	if (is_local) {
		p.lvar.SetValue(name, restored);
	}
	else {
		int index = vm.variable().Make(name, 0);
		vm.variable().SetValue(index, restored);
	}

	return CValue(1);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::GETSTRBYTES
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::GETSTRBYTES(CSF_FUNCPARAM &p)
{
	int	sz = static_cast<int>(p.arg.array_size());

	if (!sz) {
		vm.logger().Error(E_W, 8, L"GETSTRBYTES", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	// 文字コード取得
	int	charset = CHARSET_SJIS;
	if (sz > 1) {
		charset = GetCharset(p.arg.array()[1],L"GETSTRBYTES", p.dicname, p.line);
		if ( charset < 0 ) {
			return CValue(0);
		}
	}

	// 主処理
	char	*t_str = Ccct::Ucs2ToMbcs(p.arg.array()[0].GetValueString(), charset);
	if (t_str == NULL) {
		vm.logger().Error(E_E, 89, L"GETSTRBYTES", p.dicname, p.line);
		return CValue(0);
	}
	int	result = static_cast<int>(::strlen(t_str));
	free(t_str);
	t_str = NULL;

	return CValue(result);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::STRENCODE
 * -----------------------------------------------------------------------
 */

//std::tolowerの定義がへちょい処理系対策
struct ToLower {
	// 変換タイプ名の比較にしか使わないのでASCIIだけ（::tolowerに255超の値を渡すと未定義）
	yaya::char_t operator()(yaya::char_t c) { return (c >= L'A' && c <= L'Z') ? static_cast<yaya::char_t>(c - L'A' + L'a') : c; }
};

CValue	CSystemFunction::STRENCODE(CSF_FUNCPARAM &p)
{
	int	sz = static_cast<int>(p.arg.array_size());

	if (!sz) {
		vm.logger().Error(E_W, 8, L"STRENCODE", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	// 文字コード取得
	int	charset = CHARSET_SJIS;
	if (sz > 1) {
		charset = GetCharset(p.arg.array()[1],L"STRENCODE", p.dicname, p.line);
		if ( charset < 0 ) {
			return CValue(0);
		}
	}

	//変換タイプ
	yaya::string_t type = L"url";
	if ( sz > 2 ) {
		type = p.arg.array()[2].GetValueString();
		std::transform(type.begin(), type.end(), type.begin(), ToLower());
	}

	// 主処理
	char *t_str = Ccct::Ucs2ToMbcs(p.arg.array()[0].GetValueString(), charset);
	if (t_str == NULL) {
		vm.logger().Error(E_E, 89, L"STRENCODE", p.dicname, p.line);
		return CValue(0);
	}

	yaya::native_signed len = strlen(t_str);

	yaya::string_t result;
	result.reserve(len);

	if ( wcsicmp(type.c_str(),L"base64") == 0 ) {
		EncodeBase64(result,t_str,strlen(t_str));
	}
	else if ( wcsicmp(type.c_str(),L"form") == 0 ) {
		EncodeURL(result,t_str,strlen(t_str),true);
	}
	else {
		EncodeURL(result,t_str,strlen(t_str),false);
	}

	free(t_str);
	t_str = NULL;

	return CValue(result);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::STRDECODE
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::STRDECODE(CSF_FUNCPARAM &p)
{
	int	sz = static_cast<int>(p.arg.array_size());

	if (!sz) {
		vm.logger().Error(E_W, 8, L"STRDECODE", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	// 文字コード取得
	int	charset = CHARSET_SJIS;
	if (sz > 1) {
		charset = GetCharset(p.arg.array()[1],L"STRDECODE", p.dicname, p.line);
		if ( charset < 0 ) {
			return CValue(0);
		}
	}

	//変換タイプ
	yaya::string_t type = L"url";
	if ( sz > 2 ) {
		type = p.arg.array()[2].GetValueString();
		std::transform(type.begin(), type.end(), type.begin(), ToLower());
	}

	// 主処理
	yaya::string_t src = p.arg.array()[0].GetValueString();

	std::string str;
	str.reserve(src.size());

	if ( wcsicmp(type.c_str(),L"base64") == 0 ) {
		DecodeBase64(str,src.c_str(),src.length());
	}
	else if ( wcsicmp(type.c_str(),L"form") == 0 ) {
		DecodeURL(str,src.c_str(),src.length(),true);
	}
	else { //if url
		DecodeURL(str,src.c_str(),src.length(),false);
	}

	yaya::char_t *t_str = Ccct::MbcsToUcs2(str, charset);
	if (t_str == NULL) {
		vm.logger().Error(E_E, 89, L"STRDECODE", p.dicname, p.line);
		return CValue(0);
	}

	CValue result(t_str);
	free(t_str);
	t_str = NULL;

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ASEARCH / ASEARCHEX
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::ASEARCH(CSF_FUNCPARAM &p)
{
	int	sz = static_cast<int>(p.arg.array_size());

	if (sz < 2) {
		//check real arg size : if search target is empty array , arg array is 1
		if (p.valuearg.size() < 2) {
			vm.logger().Error(E_W, 8, L"ASEARCH", p.dicname, p.line);
			SetError(8);
		}
		return CValue(-1);
	}

	const CValue &key = p.arg.array()[0];
	for (int i = 1; i < sz; i++) {
		if (key.Compare(p.arg.array()[i])) {
			return CValue(i - 1);
		}
	}

	return CValue(-1);
}

CValue	CSystemFunction::ASEARCHEX(CSF_FUNCPARAM &p)
{
	int	sz = static_cast<int>(p.arg.array_size());

	if (sz < 2) {
		//check real arg size : if search target is empty array , arg array is 1
		if (p.valuearg.size() < 2) {
			vm.logger().Error(E_W, 8, L"ASEARCHEX", p.dicname, p.line);
			SetError(8);
		}
		return CValue(F_TAG_ARRAY, 0/*dmy*/);
	}

	CValue	result(F_TAG_ARRAY, 0/*dmy*/);
	const CValue &key = p.arg.array()[0];
	for(int i = 1; i < sz; i++) {
		if (key.Compare(p.arg.array()[i])) {
			result.array().emplace_back(CValue(i - 1));
		}
	}

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ASORT
 * -----------------------------------------------------------------------
 */

//string,ascent
template <class TTYPE>
class CSFSORT_StringAscent {
private:
	const CValueArray &a;

public:
	CSFSORT_StringAscent(const CValueArray &ain) : a(ain) { }
	CSFSORT_StringAscent(const CSFSORT_StringAscent &ain) : a(ain.a) { }

	inline bool operator()(const TTYPE& x, const TTYPE& y) const {
		return wcscmp(a[x].GetValueString().c_str(),a[y].GetValueString().c_str()) < 0;
	}
};

//string,descent
template <class TTYPE>
class CSFSORT_StringDescent {
private:
	const CValueArray &a;

public:
	CSFSORT_StringDescent(const CValueArray &ain) : a(ain) { }
	CSFSORT_StringDescent(const CSFSORT_StringDescent &ain) : a(ain.a) { }

	inline bool operator()(const TTYPE& x, const TTYPE& y) const {
		return wcscmp(a[x].GetValueString().c_str(),a[y].GetValueString().c_str()) > 0;
	}
};

//string,ascent,case insensitive
template <class TTYPE>
class CSFSORT_StringAscentI {
private:
	const CValueArray &a;

public:
	CSFSORT_StringAscentI(const CValueArray &ain) : a(ain) { }
	CSFSORT_StringAscentI(const CSFSORT_StringAscentI &ain) : a(ain.a) { }

	inline bool operator()(const TTYPE& x, const TTYPE& y) const {
		return wcsicmp(a[x].GetValueString().c_str(),a[y].GetValueString().c_str()) < 0;
	}
};

//string,descent,case insensitive
template <class TTYPE>
class CSFSORT_StringDescentI {
private:
	const CValueArray &a;

public:
	CSFSORT_StringDescentI(const CValueArray &ain) : a(ain) { }
	CSFSORT_StringDescentI(const CSFSORT_StringDescentI &ain) : a(ain.a) { }

	inline bool operator()(const TTYPE& x, const TTYPE& y) const {
		return wcsicmp(a[x].GetValueString().c_str(),a[y].GetValueString().c_str()) > 0;
	}
};

//string,ascent,length
template <class TTYPE>
class CSFSORT_StringAscentL {
private:
	const CValueArray &a;

public:
	CSFSORT_StringAscentL(const CValueArray &ain) : a(ain) { }
	CSFSORT_StringAscentL(const CSFSORT_StringAscentL &ain) : a(ain.a) { }

	inline bool operator()(const TTYPE& x, const TTYPE& y) const {
		return a[x].GetValueString().size() < a[y].GetValueString().size();
	}
};

//string,descent,length
template <class TTYPE>
class CSFSORT_StringDescentL {
private:
	const CValueArray &a;

public:
	CSFSORT_StringDescentL(const CValueArray &ain) : a(ain) { }
	CSFSORT_StringDescentL(const CSFSORT_StringDescentL &ain) : a(ain.a) { }

	inline bool operator()(const TTYPE& x, const TTYPE& y) const {
		return a[x].GetValueString().size() > a[y].GetValueString().size();
	}
};

//int,ascent
template <class TTYPE>
class CSFSORT_IntAscent {
private:
	const CValueArray &a;

public:
	CSFSORT_IntAscent(const CValueArray &ain) : a(ain) { }
	CSFSORT_IntAscent(const CSFSORT_IntAscent &ain) : a(ain.a) { }

	inline bool operator()(const TTYPE& x, const TTYPE& y) const {
		return a[x].GetValueInt() < a[y].GetValueInt();
	}
};

//int,descent
template <class TTYPE>
class CSFSORT_IntDescent {
private:
	const CValueArray &a;

public:
	CSFSORT_IntDescent(const CValueArray &ain) : a(ain) { }
	CSFSORT_IntDescent(const CSFSORT_IntDescent &ain) : a(ain.a) { }

	inline bool operator()(const TTYPE& x, const TTYPE& y) const {
		return a[x].GetValueInt() > a[y].GetValueInt();
	}
};

//double,ascent
template <class TTYPE>
class CSFSORT_DoubleAscent {
private:
	const CValueArray &a;

public:
	CSFSORT_DoubleAscent(const CValueArray &ain) : a(ain) { }
	CSFSORT_DoubleAscent(const CSFSORT_DoubleAscent &ain) : a(ain.a) { }

	inline bool operator()(const TTYPE& x, const TTYPE& y) const {
		return a[x].GetValueDouble() < a[y].GetValueDouble();
	}
};

//double,descent
template <class TTYPE>
class CSFSORT_DoubleDescent {
private:
	const CValueArray &a;

public:
	CSFSORT_DoubleDescent(const CValueArray &ain) : a(ain) { }
	CSFSORT_DoubleDescent(const CSFSORT_DoubleDescent &ain) : a(ain.a) { }

	inline bool operator()(const TTYPE& x, const TTYPE& y) const {
		return a[x].GetValueDouble() > a[y].GetValueDouble();
	}
};

CValue	CSystemFunction::ASORT(CSF_FUNCPARAM &p)
{
	unsigned int sz = static_cast<unsigned int>(p.arg.array_size());
	if (sz <= 0) {
		vm.logger().Error(E_W, 8, L"ASORT", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_ARRAY, 0/*dmy*/);
	}
	if (sz <= 1) {
		return CValue(F_TAG_ARRAY, 0/*dmy*/);
	}

	yaya::string_t option = p.arg.array()[0].GetValueString();
	if ( ! p.arg.array()[0].IsString() || option.size() == 0 ) {
		option = L"string,ascent";
	}

	if (sz <= 2) {
		CValue rval(F_TAG_ARRAY, 0/*dmy*/);
		if ( option.find(L"index") != yaya::string_t::npos ) {
			rval.array().emplace_back(CValue(0));
		}
		else {
			rval.array().emplace_back(p.arg.array()[1]);
		}
		return rval;
	}

	std::vector<unsigned int> sort_vector;

	for ( unsigned int i = 1 ; i < sz ; ++i ) {
		sort_vector.emplace_back(i);
	}

	bool isDescent = (option.find(L"des") != yaya::string_t::npos);

	if ( option.find(L"int") != yaya::string_t::npos ) { //int
		if ( isDescent ) {
			std::sort(sort_vector.begin(),sort_vector.end(),CSFSORT_IntDescent<unsigned int>(p.arg.array()));
		}
		else {
			std::sort(sort_vector.begin(),sort_vector.end(),CSFSORT_IntAscent<unsigned int>(p.arg.array()));
		}
	}
	else if ( option.find(L"double") != yaya::string_t::npos ) { //double
		if ( isDescent ) {
			std::sort(sort_vector.begin(),sort_vector.end(),CSFSORT_DoubleDescent<unsigned int>(p.arg.array()));
		}
		else {
			std::sort(sort_vector.begin(),sort_vector.end(),CSFSORT_DoubleAscent<unsigned int>(p.arg.array()));
		}
	}
	else /*if ( option.find(L"str") != yaya::string_t::npos )*/ {
		if ( option.find(L"len") != yaya::string_t::npos ) { //strlen
			if ( isDescent ) {
				std::sort(sort_vector.begin(),sort_vector.end(),CSFSORT_StringDescentL<unsigned int>(p.arg.array()));
			}
			else {
				std::sort(sort_vector.begin(),sort_vector.end(),CSFSORT_StringAscentL<unsigned int>(p.arg.array()));
			}
		}
		else if ( option.find(L"case") != yaya::string_t::npos ) { //string,case
			if ( isDescent ) {
				std::sort(sort_vector.begin(),sort_vector.end(),CSFSORT_StringDescent<unsigned int>(p.arg.array()));
			}
			else {
				std::sort(sort_vector.begin(),sort_vector.end(),CSFSORT_StringAscent<unsigned int>(p.arg.array()));
			}
		}
		else /*if ( option.find(L"case") != yaya::string_t::npos )*/ { //string
			if ( isDescent ) {
				std::sort(sort_vector.begin(),sort_vector.end(),CSFSORT_StringDescentI<unsigned int>(p.arg.array()));
			}
			else {
				std::sort(sort_vector.begin(),sort_vector.end(),CSFSORT_StringAscentI<unsigned int>(p.arg.array()));
			}
		}
	}

	CValue rval(F_TAG_ARRAY, 0/*dmy*/);

	if ( option.find(L"index") != yaya::string_t::npos ) {
		unsigned int n = static_cast<unsigned int>(sort_vector.size());
		for ( unsigned int i = 0 ; i < n ; ++i ) {
			rval.array().emplace_back(CValue((yaya::int_t)sort_vector[i]-1));
		}
	}
	else {
		unsigned int n = static_cast<unsigned int>(sort_vector.size());
		for ( unsigned int i = 0 ; i < n ; ++i ) {
			rval.array().emplace_back(p.arg.array()[sort_vector[i]]);
		}
	}

	return rval;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::GETDELIM
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::GETDELIM(CSF_FUNCPARAM &p)
{
	if (!p.pcellarg.size()) {
		vm.logger().Error(E_W, 8, L"GETDELIM", p.dicname, p.line);
		SetError(8);
		return yaya::string_t();
	}

	CValue delimiter = CValue(yaya::string_t());
	if (p.pcellarg[0]->value_GetType() == F_TAG_VARIABLE)
		delimiter = vm.variable().GetDelimiter(p.pcellarg[0]->index);
	else if (p.pcellarg[0]->value_GetType() == F_TAG_LOCALVARIABLE)
		delimiter = p.lvar.GetDelimiter(p.pcellarg[0]->get_name());
	else {
		vm.logger().Error(E_W, 18, L"GETDELIM", p.dicname, p.line);
		SetError(18);
	}

	return delimiter;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SETSETTING
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::SETSETTING(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"SETSETTING", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	bool result = vm.basis().SetParameter(p.arg.array()[0].GetValueString(),p.arg.array()[1].GetValueString());
	if ( result ) {
		vm.basis().SetLogger();
		return CValue(1);
	}
	else {
		return CValue(0);
	}
}


/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::GETSETTING
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::GETSETTING(CSF_FUNCPARAM &p)
{
	int	sz = static_cast<int>(p.arg.array_size());

	if (!sz) {
		vm.logger().Error(E_W, 8, L"GETSETTING", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (p.arg.array()[0].IsString()) {
		const yaya::string_t str = p.arg.array()[0].GetValueString();

		if ( str == L"coreinfo.version" ) {
			return CValue(yaya::string_t(aya_version));
		}
		if ( str == L"coreinfo.path" ) {
			return CValue(vm.basis().GetRootPath());
		}
		if ( str == L"coreinfo.name" ) {
			return CValue(yaya::string_t(aya_name));
		}
		if ( str == L"coreinfo.author" ) {
			return CValue(yaya::string_t(aya_author));
		}
		if ( str == L"coreinfo.savefile" ) {
			return CValue(vm.basis().GetSavefilePath());
		}
		if ( str == L"coreinfo.mode" ) {
			return CValue(vm.basis().GetModeName());
		}
		if ( str == L"coreinfo.locale" ) {
			return CValue(Ccct::GetOsLocaleName(false));
		}
		if ( str == L"coreinfo.uilocale" ) {
			return CValue(Ccct::GetOsLocaleName(true));
		}
		if ( str == L"coreinfo.timezone" ) {
			return CValue(GetLocalTimeZoneId());
		}

		return vm.basis().GetParameter(str);
	}
	else {
		switch(p.arg.array()[0].GetValueInt()) {
		case 0:	// AYAINFO_VERSION
			return CValue(yaya::string_t(aya_version));
		case 1:	// AYAINFO_CHARSET
			return CValue(static_cast<yaya::int_t>(vm.basis().GetDicCharset()));
		case 2:	// AYAINFO_PATH
			return CValue(vm.basis().GetRootPath());
		case 3:	// AYAINFO_NAME
			return CValue(yaya::string_t(aya_name));
		case 4:	// AYAINFO_AUTHOR
			return CValue(yaya::string_t(aya_author));
		default:
			break;
		};
	}

	vm.logger().Error(E_W, 12, L"GETSETTING", p.dicname, p.line);
	SetError(12);
	return CValue(F_TAG_NOP, 0/*dmy*/);
}


/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ARRAYDEDUP
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::ARRAYDEDUP(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size())
		return CValue(F_TAG_ARRAY, 0/*dmy*/);

	CValue result(F_TAG_ARRAY, 0/*dmy*/);
	std::set<CValue,CValueLess> tmpset;

	for ( CValueArray::const_iterator itr = p.arg.array().begin() ; itr != p.arg.array().end() ; ++itr ) {
		tmpset.insert(*itr);
	}

	std::copy(tmpset.begin(), tmpset.end(), std::back_inserter(result.array()));
	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SPLIT
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::SPLIT(CSF_FUNCPARAM &p)
{
	int	sz = static_cast<int>(p.arg.array_size());

	if (sz < 2) {
		vm.logger().Error(E_W, 8, L"SPLIT", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_ARRAY, 0/*dmy*/);
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsString()) {
		vm.logger().Error(E_W, 9, L"SPLIT", p.dicname, p.line);
		SetError(9);
	}

	yaya::string_t::size_type nums = 0;
	if (sz > 2) {
		if (!p.arg.array()[2].IsNum()) {
			vm.logger().Error(E_W, 9, L"SPLIT", p.dicname, p.line);
			SetError(9);
			return CValue(F_TAG_ARRAY, 0/*dmy*/);
		}
		nums = static_cast<yaya::string_t::size_type>(p.arg.array()[2].GetValueInt());
	}

	CValue	result(F_TAG_ARRAY, 0/*dmy*/);

	const yaya::string_t &tgt_str = p.arg.array()[0].GetValueString();
	const yaya::string_t &sep_str = p.arg.array()[1].GetValueString();

	if (nums == 1 || sep_str.length() == 0) {
		result.array().emplace_back(CValue(p.arg.array()[0].GetValueString()));
		return result;
	}

	const yaya::string_t::size_type sep_strlen = sep_str.size();
	const yaya::string_t::size_type tgt_strlen = tgt_str.size();
	yaya::string_t::size_type seppoint = 0;
	yaya::string_t::size_type spoint;

	for(yaya::string_t::size_type i = 1; ; i++) {
		spoint = tgt_str.find(sep_str,seppoint);
		if (spoint == yaya::string_t::npos || i == nums) {
			result.array().emplace_back(CValue(tgt_str.substr(seppoint,tgt_strlen - seppoint)));
			break;
		}
		result.array().emplace_back(CValue(tgt_str.substr(seppoint, spoint-seppoint)));
		seppoint = spoint + sep_strlen;
	}

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SETTAMAHWND
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::SETTAMAHWND(CSF_FUNCPARAM &p)
{
	if(!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"SETTAMAHWND", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if(p.arg.array()[0].IsNum()) {
		size_t hwnd = static_cast<size_t>( p.arg.array()[0].GetValueInt() );
#ifdef _WINDOWS
		vm.basis().SetLogRcvWnd((long)hwnd);
#endif
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	vm.logger().Error(E_W, 9, L"SETTAMAHWND", p.dicname, p.line);
	SetError(9);
	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::HASH_SPLIT
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::HASH_SPLIT(CSF_FUNCPARAM &p)
{
	int	sz = static_cast<int>(p.arg.array_size());
	if (sz < 3) {
		vm.logger().Error(E_W, 8, L"HASH_SPLIT", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_HASH, 0/*dmy*/);
	}

	if (!p.arg.array()[0].IsString() ||
		!p.arg.array()[1].IsString() ||
		!p.arg.array()[2].IsString()) {
		vm.logger().Error(E_W, 9, L"HASH_SPLIT", p.dicname, p.line);
		SetError(9);
	}

	CValue	result(F_TAG_HASH, 0/*dmy*/);

	const yaya::string_t &tgt_str  = p.arg.array()[0].GetValueString();
	const yaya::string_t &sep_str1 = p.arg.array()[1].GetValueString();
	const yaya::string_t &sep_str2 = p.arg.array()[2].GetValueString();

	if (sep_str1.length() == 0 || sep_str2.length() == 0) {
		vm.logger().Error(E_W, 10, L"HASH_SPLIT", p.dicname, p.line);
		SetError(10);
		return CValue(F_TAG_HASH, 0/*dmy*/);
	}
	
	const yaya::string_t::size_type sep_str1len = sep_str1.size();
	const yaya::string_t::size_type sep_str2len = sep_str2.size();
	const yaya::string_t::size_type tgt_strlen  = tgt_str.size();
	yaya::string_t::size_type seppoint = 0;
	yaya::string_t::size_type spoint,spoint2;
	yaya::string_t element;

	while(true) {
		if ( tgt_strlen-seppoint == 0 ) {
			break;
		}

		spoint = tgt_str.find(sep_str1,seppoint);
		if ( spoint == seppoint ) {
			seppoint += sep_str1len;
			continue;
		}

		if (spoint == yaya::string_t::npos) {
			element = tgt_str.substr(seppoint,tgt_strlen - seppoint);
		}
		else {
			element = tgt_str.substr(seppoint, spoint-seppoint);
		}
		
		spoint2 = element.find(sep_str2,0);

		if ( spoint2 == yaya::string_t::npos ) {
			result.hash().insert(std::pair<CValue,CValue>(element,CValue()));
		}
		else {
			if ( spoint2 != 0 ) {
				result.hash().insert(std::pair<CValue,CValue>(CValue(element.substr(0,spoint2))
					,CValue(element.substr(spoint2+sep_str2len,element.size()-spoint2-sep_str2len))));
			}
		}

		if (spoint == yaya::string_t::npos) {
			break;
		}

		seppoint = spoint + sep_str1len;
	}

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FATTRIB
 * -----------------------------------------------------------------------
 */

CValue	CSystemFunction::FATTRIB(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"FATTRIB", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsStringReal()) {
		vm.logger().Error(E_W, 9, L"FATTRIB", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

#if defined(WIN32)
	yaya::string_t fullpath = vm.basis().ToFullPath(p.arg.array()[0].s_value);

	CValue	result(F_TAG_ARRAY, 0/*dmy*/);

	WIN32_FIND_DATAW ffdata;
	if ( ::GetFileAttributesExW(fullpath.c_str(),GetFileExInfoStandard,&ffdata) ) {
		result.array().emplace_back(CValue((ffdata.dwFileAttributes & FILE_ATTRIBUTE_ARCHIVE   ) ? 1 : 0));
		result.array().emplace_back(CValue((ffdata.dwFileAttributes & FILE_ATTRIBUTE_COMPRESSED) ? 1 : 0));
		result.array().emplace_back(CValue((ffdata.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ) ? 1 : 0));
		result.array().emplace_back(CValue((ffdata.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN    ) ? 1 : 0));
		result.array().emplace_back(CValue((ffdata.dwFileAttributes == FILE_ATTRIBUTE_NORMAL   ) ? 1 : 0));
		result.array().emplace_back(CValue((ffdata.dwFileAttributes & FILE_ATTRIBUTE_OFFLINE   ) ? 1 : 0));
		result.array().emplace_back(CValue((ffdata.dwFileAttributes & FILE_ATTRIBUTE_READONLY  ) ? 1 : 0));
		result.array().emplace_back(CValue((ffdata.dwFileAttributes & FILE_ATTRIBUTE_SYSTEM    ) ? 1 : 0));
		result.array().emplace_back(CValue((ffdata.dwFileAttributes & FILE_ATTRIBUTE_TEMPORARY ) ? 1 : 0));

		result.array().emplace_back(CValue((yaya::int_t)FileTimeToEpochTime(ffdata.ftCreationTime)));
		result.array().emplace_back(CValue((yaya::int_t)FileTimeToEpochTime(ffdata.ftLastWriteTime)));
	}
	else {
		result = CValue(-1);
	}

#elif defined(POSIX)
	std::string path = posix_path(vm.basis().ToFullPath(p.arg.array()[0].s_value));

	struct stat sb;
	if (stat(path.c_str(), &sb) != 0) {
		return CValue(-1);
	}

	// hidden は名前が . で始まるもの、readonly は書き込めないもの
	std::string name = path;
	while (name.size() > 1 && name[name.size() - 1] == '/') {
		name.erase(name.size() - 1);
	}
	std::string::size_type slash = name.find_last_of('/');
	if (slash != std::string::npos) {
		name = name.substr(slash + 1);
	}
	bool is_hidden = name.size() > 0 && name[0] == '.' && name != "." && name != "..";
	bool is_readonly = access(path.c_str(), W_OK) != 0;
	bool is_dir = S_ISDIR(sb.st_mode);

	// 作成時刻が取れなければ、変更時刻と状態変更時刻の早いほうで代用する
	yaya::int_t created = (sb.st_ctime < sb.st_mtime) ? (yaya::int_t)sb.st_ctime : (yaya::int_t)sb.st_mtime;
#if defined(__APPLE__) || defined(__FreeBSD__)
	created = (yaya::int_t)sb.st_birthtime;
#elif defined(__linux__) && defined(STATX_BTIME)
	struct statx sx;
	if (statx(AT_FDCWD, path.c_str(), 0, STATX_BTIME, &sx) == 0 && (sx.stx_mask & STATX_BTIME)) {
		created = (yaya::int_t)sx.stx_btime.tv_sec;
	}
#endif

	CValue	result(F_TAG_ARRAY, 0/*dmy*/);
	result.array().emplace_back(CValue(0));
	result.array().emplace_back(CValue(0));
	result.array().emplace_back(CValue(is_dir ? 1 : 0));
	result.array().emplace_back(CValue(is_hidden ? 1 : 0));
	result.array().emplace_back(CValue((S_ISREG(sb.st_mode) && !is_hidden && !is_readonly) ? 1 : 0));
	result.array().emplace_back(CValue(0));
	result.array().emplace_back(CValue(is_readonly ? 1 : 0));
	result.array().emplace_back(CValue(0));
	result.array().emplace_back(CValue(0));
	result.array().emplace_back(CValue(created));
	result.array().emplace_back(CValue((yaya::int_t)sb.st_mtime));
#endif

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::GETFUNCLIST
 *  引数　　：　_argv[0] = 絞りこみ文字列
 *  　　　　　　指定した文字列が頭についてるもののみ抽出して配列で返す
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::GETFUNCLIST(CSF_FUNCPARAM &p)
{
	yaya::string_t name;

	//STRINGの場合のみ絞りこみ文字列として認識
	if ( p.arg.array_size() ) {
		if (p.arg.array()[0].IsString()) {
			name = p.arg.array()[0].GetValueString();
		}
	}

	CValue result(F_TAG_ARRAY, 0/*dmy*/);

	//絞りこみ文字列がない場合
	if ( name.empty() ) {
		for(std::vector<CFunction>::iterator it = vm.function_exec().func.begin(); it != vm.function_exec().func.end(); it++) {
			result.array().emplace_back(CValue(it->name));
		}
	}
	//ある場合
	else {
		yaya::string_t::size_type len = name.length();

		for(std::vector<CFunction>::iterator it = vm.function_exec().func.begin(); it != vm.function_exec().func.end(); it++) {
			if(name.compare(0,len,it->name,0,len) == 0) {
				result.array().emplace_back(CValue(it->name));
			}
		}
	}

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::GETSYSTEMFUNCLIST
 *  引数　　：　_argv[0] = 絞りこみ文字列
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::GETSYSTEMFUNCLIST(CSF_FUNCPARAM &p)
{
	yaya::string_t name;

	//STRINGの場合のみ絞りこみ文字列として認識
	if ( p.arg.array_size() ) {
		if (p.arg.array()[0].IsString()) {
			name = p.arg.array()[0].GetValueString();
		}
	}

	CValue result(F_TAG_ARRAY, 0/*dmy*/);

	//絞りこみ文字列がない場合
	if ( name.empty() ) {
		for ( int i = 0 ; i < sizeof(sysfunc) / sizeof(sysfunc[0]) ; ++i ) {
			result.array().emplace_back(CValue(sysfunc[i].name));
		}
	}
	//ある場合
	else {
		yaya::string_t::size_type len = name.length();

		for ( int i = 0 ; i < sizeof(sysfunc) / sizeof(sysfunc[0]) ; ++i ) {
			if ( name.compare(0,len,sysfunc[i].name,0,len) == 0 && sysfunc[i].name[0] ) {
				result.array().emplace_back(CValue(sysfunc[i].name));
			}
		}
	}

	return result;
}
/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::GETVARLIST
 *  引数　　：　_argv[0] = 絞りこみ文字列
 *  　　　　　　指定した文字列が頭についてるもののみ抽出して配列で返す
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::GETVARLIST(CSF_FUNCPARAM &p)
{
	yaya::string_t name;

	//STRINGの場合のみ絞りこみ文字列として認識
	if ( p.arg.array_size() ) {
		if (p.arg.array()[0].IsString()) {
			name = p.arg.array()[0].GetValueString();
		}
	}

	CValue result(F_TAG_ARRAY, 0/*dmy*/);

	//絞りこみ文字列がない場合
	if ( name.empty() ) {
		//グローバル変数
		size_t n = vm.variable().GetNumber();

		for(size_t i = 0; i < n; ++i) {
			CVariable *pVal = vm.variable().GetPtr(i);
			if (pVal && !pVal->IsErased()) {
				result.array().emplace_back(CValue(pVal->name));
			}
		}

		unsigned int depthmax = p.lvar.GetDepth();

		//ローカル変数
		for(unsigned int depth = 0; depth < depthmax; ++depth) {
			size_t n = p.lvar.GetNumber(depth);
			for(size_t i = 0; i < n; ++i) {
				CVariable *pVal = p.lvar.GetPtr(depth,i);
				if (pVal && !pVal->IsErased()) {
					result.array().emplace_back(CValue(pVal->name));
				}
			}
		}
	}
	//ある場合
	else {
		yaya::string_t::size_type len = name.length();

		if (name[0] != L'_') {
			//グローバル変数
			size_t n = vm.variable().GetNumber();

			for(size_t i = 0; i < n; ++i) {
				CVariable *pVal = vm.variable().GetPtr(i);
				if (pVal && !pVal->IsErased()) {
					if(name.compare(0,len,pVal->name,0,len) == 0) {
						result.array().emplace_back(CValue(pVal->name));
					}
				}
			}
		}
		else {
			//ローカル変数
			unsigned int depthmax = p.lvar.GetDepth();

			for(unsigned int depth = 0; depth < depthmax; ++depth) {
				size_t n = p.lvar.GetNumber(depth);
				for(size_t i = 0; i < n; ++i) {
					CVariable *pVal = p.lvar.GetPtr(depth,i);
					if (pVal && !pVal->IsErased()) {
						if(name.compare(0,len,pVal->name,0,len) == 0) {
							result.array().emplace_back(CValue(pVal->name));
						}
					}
				}
			}
		}
	}

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::GETCALLSTACK（呼び出し履歴）
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::GETCALLSTACK(CSF_FUNCPARAM &p)
{
	CValue result(F_TAG_ARRAY, 0/*dmy*/);

	std::vector<yaya::string_t> &stack = vm.call_limit().StackCall();

	size_t n = stack.size();

	for(size_t i = 0; i < n; ++i) {
		result.array().emplace_back(CValue(stack[i]));
	}

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::MakeReResultDetails
 *  機能概要：  正規表現系関数の処理結果詳細を蓄積します
 * -----------------------------------------------------------------------
 */
void	CSystemFunction::StoreReResultDetails(const yaya::string_t &str,const CRegexpContext &ctx)
{
	// 一致しなかったグループは飛ばして詰める（添字はグループ番号と一致しない）
	int	sz = ctx.GetGroupCount();
	for(int i = 0; i <= sz; i++) {
		if ( ctx.IsMatched(i) ) {
			re_result.Add(ctx.GetStart(i), ctx.GetEnd(i)-ctx.GetStart(i));
		}
	}
	re_result.Commit(str);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ClearReResultDetails
 *  機能概要：  正規表現系関数の処理結果詳細をクリアします
 * -----------------------------------------------------------------------
 */
void	CSystemFunction::ClearReResultDetails(void)
{
	re_result.Clear();
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CReResult::Commit
 *  機能概要：  Add で記録した一致の範囲（最も手前の位置から最も後ろの終わりまで）を、元の文字列から写します
 *
 *  写すのは記録した範囲だけなので、大きな文字列の先頭で一致したときに全体を写すことはない
 *  （正規表現の照合は、少なくともその範囲を読んでいる）
 * -----------------------------------------------------------------------
 */
void	CReResult::Commit(const yaya::string_t &src)
{
	if ( m_committed ) {
		return;
	}
	m_committed = true;

	if ( m_pos.empty() ) {
		m_src.erase();
		m_base = 0;
		return;
	}

	int srclen = static_cast<int>(src.size());
	int lo = m_pos[0];
	int hi = m_pos[0] + m_len[0];
	for(size_t i = 1; i < m_pos.size(); ++i) {
		if ( m_pos[i] < lo ) { lo = m_pos[i]; }
		if ( m_pos[i] + m_len[i] > hi ) { hi = m_pos[i] + m_len[i]; }
	}
	if ( lo < 0 ) { lo = 0; }
	if ( hi > srclen ) { hi = srclen; }
	if ( lo > hi ) { lo = hi; }

	m_base = lo;
	m_src.assign(src, static_cast<size_t>(lo), static_cast<size_t>(hi - lo));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CReResult::Get / Build
 *  機能概要：  RE_GETSTR / RE_GETPOS / RE_GETLEN が返す配列を作ります（作ったものは取っておく）
 * -----------------------------------------------------------------------
 */
CValue	CReResult::Get(int kind)
{
	if ( ! m_cached[kind] ) {
		m_cache[kind] = Build(kind);
		m_cached[kind] = true;
	}
	return m_cache[kind];
}

CValue	CReResult::Build(int kind) const
{
	CValue result(F_TAG_ARRAY, 0/*dmy*/);
	CValueArray &a = result.array();
	size_t n = m_pos.size();
	a.reserve(n);

	size_t i;
	if ( kind == KIND_POS ) {
		for(i = 0; i < n; ++i) {
			a.emplace_back(m_pos[i]);
		}
	}
	else if ( kind == KIND_LEN ) {
		for(i = 0; i < n; ++i) {
			a.emplace_back(m_len[i]);
		}
	}
	else {
		int srclen = static_cast<int>(m_src.size());
		for(i = 0; i < n; ++i) {
			// Commit が写した範囲の外（Commit し忘れなど）は空文字列にする
			int s = m_pos[i] - m_base;
			int e = s + m_len[i];
			if ( ! m_committed || s < 0 || e > srclen || s > e ) {
				a.emplace_back(yaya::string_t());
			}
			else {
				a.emplace_back(m_src.substr(static_cast<size_t>(s), static_cast<size_t>(e - s)));
			}
		}
	}
	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SetError
 *  機能概要：  GETLASTERRORが返す値を設定します
 * -----------------------------------------------------------------------
 */
void	CSystemFunction::SetError(int code)
{
	lasterror = code;
}

int CSystemFunction::GetCharset(const CValue &var,const wchar_t *fname, const yaya::string_t &d, int l)
{
	if (var.IsNum()) {
		int	charset = static_cast<int>( var.GetValueInt() );
		if (Ccct::CheckInvalidCharset(charset)) {
			vm.logger().Error(E_W, 12, fname, d, l);
			SetError(12);
			return -1;
		}
		return charset;
	}

	if (var.IsString()) {
		yaya::string_t cset = var.GetValueString();
		int	charset = Ccct::CharsetTextToIDStrict(cset.c_str());
		if (charset < 0) {
			vm.logger().Error(E_W, 12, yaya::string_t(fname) + L" : " + cset, d, l);
			SetError(12);
			return -1;
		}
		return charset;
	}

	vm.logger().Error(E_W, 9, fname, d, l);
	SetError(9);
	return -1;
}


/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::READFMO
 * -----------------------------------------------------------------------
 */
#if defined(WIN32)
CValue CSystemFunction::READFMO(CSF_FUNCPARAM &p)
{
	yaya::string_t fmoname = L"Sakura";

	if (p.arg.array_size() >= 1) {
		fmoname=p.arg.array()[0].GetValueString();
	}

	int charset = CHARSET_DEFAULT;

	if (p.arg.array_size() >= 2) {
		charset = GetCharset(p.arg.array()[1],L"READFMO", p.dicname, p.line);
		if ( charset < 0 ) {
			return CValue(F_TAG_NOP, 0/*dmy*/);
		}
	}

	char* tmpstr=Ccct::Ucs2ToMbcs(fmoname.c_str(),CHARSET_DEFAULT);

	if (tmpstr == NULL) {
		vm.logger().Error(E_E, 89, L"READFMO", p.dicname, p.line);
		SetError(89);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	HANDLE hFMO = ::OpenFileMappingA(FILE_MAP_READ,false,tmpstr);

	free(tmpstr);
	tmpstr = NULL;

	if(hFMO == NULL){
		vm.logger().Error(E_W, 13, L"READFMO(" + fmoname + L").OpenFileMapping Failed", p.dicname, p.line);
		SetError(13);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	void *pData = ::MapViewOfFile(hFMO,FILE_MAP_READ,0,0,0);
	if(pData == NULL){
		::CloseHandle(hFMO);
		vm.logger().Error(E_W, 13, L"READFMO(" + fmoname + L").MapViewOfFile Failed" , p.dicname, p.line);
		SetError(13);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	unsigned int size=*(unsigned int*)(pData);
	if ( size<=4 ) {
		::UnmapViewOfFile(pData);
		::CloseHandle(hFMO);
		vm.logger().Error(E_W, 13, L"READFMO(" + fmoname + L").FMO size less than 4 bytes" , p.dicname, p.line);
		SetError(13);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}
	else if ( size > 1000000 ) {
		::UnmapViewOfFile(pData);
		::CloseHandle(hFMO);
		vm.logger().Error(E_W, 13, L"READFMO(" + fmoname + L").FMO size too big" , p.dicname, p.line);
		SetError(13);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	char* pBuf = new char[size+1];
	memset( pBuf , 0 , size+1 );
	strncpy( pBuf , (const char*) pData+4, size-4 );
	pBuf[size-4] = 0;

	::UnmapViewOfFile(pData);
	::CloseHandle(hFMO);

	yaya::char_t *t_str = Ccct::MbcsToUcs2(pBuf,charset);

	if (t_str == NULL) {
		delete[](pBuf);
		pBuf = NULL;
		vm.logger().Error(E_E, 13, L"READFMO(" + fmoname + L").MbcsToUcs2 Failed", p.dicname, p.line);
		SetError(13);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}
	
	delete[](pBuf);
	pBuf = NULL;
	CValue result = CValue(t_str);
	free(t_str);
	t_str= NULL;

	return result;
}
#elif defined(POSIX)
static bool GetNinixFMO(std::string &sockdir, std::string &fmo);

/*
 *  POSIX では ninix の FMO を読む。ninix の FMO は1つだけなので名前は使わない。
 *  ninix の FMO は UTF-8 なので、文字コードの省略時は UTF-8 とする
 */
CValue CSystemFunction::READFMO(CSF_FUNCPARAM &p)
{
	yaya::string_t fmoname = L"Sakura";

	if (p.arg.array_size() >= 1) {
		fmoname=p.arg.array()[0].GetValueString();
	}

	int charset = CHARSET_UTF8;

	if (p.arg.array_size() >= 2) {
		charset = GetCharset(p.arg.array()[1],L"READFMO", p.dicname, p.line);
		if ( charset < 0 ) {
			return CValue(F_TAG_NOP, 0/*dmy*/);
		}
	}

	std::string sockdir;
	std::string data;

	if ( ! GetNinixFMO(sockdir, data) ) {
		vm.logger().Error(E_W, 13, L"READFMO(" + fmoname + L").ninix shared memory not found", p.dicname, p.line);
		SetError(13);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if ( data.empty() ) {
		vm.logger().Error(E_W, 13, L"READFMO(" + fmoname + L").GetFMO Failed", p.dicname, p.line);
		SetError(13);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}
	else if ( data.size() > 1000000 ) {
		vm.logger().Error(E_W, 13, L"READFMO(" + fmoname + L").FMO size too big" , p.dicname, p.line);
		SetError(13);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	yaya::char_t *t_str = Ccct::MbcsToUcs2(data.c_str(),charset);

	if (t_str == NULL) {
		vm.logger().Error(E_E, 13, L"READFMO(" + fmoname + L").MbcsToUcs2 Failed", p.dicname, p.line);
		SetError(13);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	CValue result = CValue(t_str);
	free(t_str);
	t_str= NULL;

	return result;
}
#else
CValue CSystemFunction::READFMO(CSF_FUNCPARAM &p)
{
	vm.logger().Error(E_W, 13, L"READFMO not implemented for non-win32 system.", p.dicname, p.line);
	return CValue(F_TAG_NOP, 0/*dmy*/);
}
#endif


/* -----------------------------------------------------------------------
 *  EXECUTE / EXECUTE_WAIT の共通処理
 *
 *  引数は ( パス [, 引数 [, 作業ディレクトリ ]] )。作業ディレクトリは起動するプロセスにだけ
 *  設定し、YAYA やホスト（SSP など）のカレントディレクトリは変えない。相対パスは他のファイル
 *  関数と同じく base_path から解決する。
 *  返値は 0（正常）または警告の番号（8/9）
 * -----------------------------------------------------------------------
 */
static int GetExecuteArgs(CAyaVM &vm, CSF_FUNCPARAM &p, yaya::string_t &file, yaya::string_t &param, yaya::string_t &dir)
{
	if (!p.arg.array_size()) {
		return 8;
	}

	if (!p.arg.array()[0].IsString()) {
		return 9;
	}

	file = p.arg.array()[0].s_value;

	param.erase();
	if ( p.arg.array_size() >= 2 ) {
		param = p.arg.array()[1].s_value;
	}

	dir.erase();
	if ( p.arg.array_size() >= 3 ) {
		if (!p.arg.array()[2].IsString()) {
			return 9;
		}
		if ( p.arg.array()[2].s_value.size() ) {
			dir = vm.basis().ToFullPath(p.arg.array()[2].s_value);
		}
	}

	return 0;
}

#if defined(WIN32)
/* -----------------------------------------------------------------------
 *  EXECUTE / EXECUTE_WAIT の作業ディレクトリが存在するか
 *  ShellExecute は存在しない作業ディレクトリを渡しても失敗にしないため、先に調べる
 * -----------------------------------------------------------------------
 */
static bool IsExecuteDirWin32(const char *dir)
{
	DWORD attr = ::GetFileAttributesA(dir);
	return attr != 0xFFFFFFFF && (attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
}
#endif

#if defined(POSIX)
/* -----------------------------------------------------------------------
 *  /bin/sh -c cmd を子プロセスで実行する
 *
 *  dir が空でなければ子プロセスの中だけで chdir する。
 *  どちらも子からさらに fork した孫に実行させる。wait が true なら子が孫の終了を待ち、
 *  終了コードをパイプで返す。false なら子はすぐ終わらせて回収する（孫は init に引き取られるので
 *  ゾンビが残らない）。
 *  ホストがマルチスレッドの場合に備え、fork から exec までの間は async-signal-safe な
 *  関数しか呼ばない（文字列は fork の前に用意しておく）。
 * -----------------------------------------------------------------------
 */
static yaya::int_t ExecutePosix(const std::string &cmd, const std::string &dir, bool wait)
{
	const char *s_dir = NULL;
	if ( dir.size() ) {
		struct stat sb;
		if ( stat(dir.c_str(), &sb) != 0 || ! S_ISDIR(sb.st_mode) ) {
			return -1;
		}
		s_dir = dir.c_str();
	}

	char *argv[4];
	argv[0] = const_cast<char*>("sh");
	argv[1] = const_cast<char*>("-c");
	argv[2] = const_cast<char*>(cmd.c_str());
	argv[3] = NULL;

	// 待つ場合は、子が孫を実行して終了コードをパイプで返す。
	// ホストが SIGCHLD を無視していると、ホスト側の waitpid は ECHILD になって終了コードを取れないため
	int fds[2] = { -1, -1 };
	if ( wait && pipe(fds) != 0 ) {
		return -1;
	}

	pid_t pid = fork();
	if ( pid < 0 ) {
		if ( wait ) {
			close(fds[0]);
			close(fds[1]);
		}
		return -1;
	}

	if ( pid == 0 ) {
		if ( wait ) {
			close(fds[0]);
			// 子プロセスの中だけ SIGCHLD を既定に戻し、孫の終了コードを受け取れるようにする
			struct sigaction sa;
			memset(&sa, 0, sizeof(sa));
			sa.sa_handler = SIG_DFL;
			sigemptyset(&sa.sa_mask);
			sigaction(SIGCHLD, &sa, NULL);
		}
		pid_t pid2 = fork();
		if ( pid2 < 0 ) {
			_exit(1);
		}
		if ( pid2 > 0 ) {
			if ( wait ) {
				int st = 0;
				pid_t r2;
				do {
					r2 = waitpid(pid2, &st, 0);
				} while ( r2 < 0 && errno == EINTR );
				int code = ( r2 == pid2 && WIFEXITED(st) ) ? WEXITSTATUS(st) : -1;
				ssize_t w;
				do {
					w = write(fds[1], &code, sizeof(code));
				} while ( w < 0 && errno == EINTR );
			}
			_exit(0);
		}
		if ( wait ) {
			close(fds[1]);
		}
		else {
			setsid();
		}
		if ( s_dir && chdir(s_dir) != 0 ) {
			_exit(127);
		}
		execv("/bin/sh", argv);
		_exit(127);
	}

	yaya::int_t result = -1;
	if ( wait ) {
		close(fds[1]);
		int code = -1;
		size_t got = 0;
		while ( got < sizeof(code) ) {
			ssize_t n = read(fds[0], reinterpret_cast<char*>(&code) + got, sizeof(code) - got);
			if ( n < 0 && errno == EINTR ) {
				continue;
			}
			if ( n <= 0 ) {
				break;
			}
			got += static_cast<size_t>(n);
		}
		close(fds[0]);
		if ( got == sizeof(code) ) {
			result = code;
		}
	}

	int status = 0;
	pid_t r;
	do {
		r = waitpid(pid, &status, 0);
	} while ( r < 0 && errno == EINTR );

	if ( wait ) {
		return result;
	}

	if ( r < 0 ) {
		// ホストが SIGCHLD を無視していると子は自動で回収され ECHILD になる。孫の起動までは済んでいる
		return ( errno == ECHILD ) ? 0 : -1;
	}
	return ( WIFEXITED(status) && WEXITSTATUS(status) == 0 ) ? 0 : -1;
}

/* -----------------------------------------------------------------------
 *  内部の文字列（UTF-16）を UTF-8 にする
 * -----------------------------------------------------------------------
 */
static std::string ToUtf8Posix(const yaya::string_t &str)
{
	std::string result;
	char *p = Ccct::Ucs2ToMbcs(str, CHARSET_UTF8);
	if ( p ) {
		result = p;
		free(p);
	}
	return result;
}

/* -----------------------------------------------------------------------
 *  シェルに渡すため、文字列を ' で囲む
 * -----------------------------------------------------------------------
 */
static std::string ShellQuotePosix(const std::string &str)
{
	std::string result = "'";
	for ( std::string::size_type i = 0; i < str.size(); ++i ) {
		if ( str[i] == '\'' ) {
			result += "'\\''";
		}
		else {
			result += str[i];
		}
	}
	result += '\'';
	return result;
}

/* -----------------------------------------------------------------------
 *  URL（スキーム:// か mailto:）か
 * -----------------------------------------------------------------------
 */
static bool IsUrlPosix(const std::string &str)
{
	std::string::size_type colon = str.find(':');
	if ( colon == std::string::npos || colon < 2 ) {
		return false;
	}
	for ( std::string::size_type i = 0; i < colon; ++i ) {
		char c = str[i];
		bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
			(i > 0 && ((c >= '0' && c <= '9') || c == '+' || c == '-' || c == '.'));
		if ( ! ok ) {
			return false;
		}
	}
	return str.compare(colon, 3, "://") == 0 || str.compare(0, colon + 1, "mailto:") == 0;
}

/* -----------------------------------------------------------------------
 *  EXECUTE / EXECUTE_WAIT のパスと引数からシェルに渡すコマンドを作る
 * -----------------------------------------------------------------------
 */
static std::string MakeExecuteCommandPosix(const yaya::string_t &file, const yaya::string_t &param)
{
#if defined(__APPLE__)
	const char *opener = "open ";
#else
	const char *opener = "xdg-open ";
#endif

	// URL は ShellExecute と同じく既定のアプリケーションで開く
	std::string url = ToUtf8Posix(file);
	if ( IsUrlPosix(url) ) {
		return opener + ShellQuotePosix(url);
	}

	std::string path = posix_path(file);
	std::string s_param = ToUtf8Posix(param);

	struct stat sb;
	if ( stat(path.c_str(), &sb) == 0 ) {
		// ディレクトリと、実行できないファイル（文書など）は既定のアプリケーションで開く
		if ( S_ISDIR(sb.st_mode) || access(path.c_str(), X_OK) != 0 ) {
			return opener + ShellQuotePosix(path);
		}
		// 実行ファイルはパスに空白などがあっても1つの名前として渡す
		std::string cmd = ShellQuotePosix(path);
		if ( s_param.size() ) {
			cmd += ' ';
			cmd += s_param;
		}
		return cmd;
	}

	// 見つからなければ、従来どおりシェルのコマンドとして渡す（PATH から探す）
	std::string cmd = path;
	if ( s_param.size() ) {
		cmd += ' ';
		cmd += s_param;
	}
	return cmd;
}
#endif

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::EXECUTE_WAIT
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::EXECUTE_WAIT(CSF_FUNCPARAM &p)
{
	yaya::string_t file, param, dir;
	int err = GetExecuteArgs(vm, p, file, param, dir);
	if ( err ) {
		vm.logger().Error(E_W, err, L"EXECUTE_WAIT", p.dicname, p.line);
		SetError(err);
		return CValue(-1);
	}

	yaya::int_t result;

#if defined(WIN32)

	// パスをMBCSに変換
	char *s_filestr = Ccct::Ucs2ToMbcs(file, CHARSET_DEFAULT);
	if (s_filestr == NULL) {
		vm.logger().Error(E_E, 89, L"EXECUTE_WAIT", p.dicname, p.line);
		return CValue(-1);
	}

	char *s_parameter = NULL;
	if ( param.size() ) {
		s_parameter = Ccct::Ucs2ToMbcs(param, CHARSET_DEFAULT);
	}

	char *s_dir = NULL;
	if ( dir.size() ) {
		s_dir = Ccct::Ucs2ToMbcs(dir, CHARSET_DEFAULT);
	}

	SHELLEXECUTEINFOA inf;
	ZeroMemory(&inf,sizeof(inf));
	inf.cbSize = sizeof(inf);
	inf.fMask = SEE_MASK_NOCLOSEPROCESS;
	inf.lpVerb = "open";
	inf.lpFile = s_filestr;
	inf.lpParameters = s_parameter;
	inf.lpDirectory = s_dir;
	inf.nShow = SW_SHOWNORMAL;

	if ( s_dir && ! IsExecuteDirWin32(s_dir) ) {
		result = -1;
	}
	else if ( ::ShellExecuteExA(&inf) ) {
		if ( inf.hProcess ) {
			// 待つ間はGILを手放して、ほかのスレッド（SSPのrequestを含む）を動かす。
			// ワーカーが中断を求められたら、待つのをやめる（起動したプロセスはそのままにする）
			bool canceled = false;
			CWorkerContext *me = vm.threads().Current();
			{
				CGilRelease rel(vm.threads(), true);
				while ( ::WaitForSingleObject(inf.hProcess, 200) == WAIT_TIMEOUT ) {
					if ( me && me->cancel ) {
						canceled = true;
						break;
					}
				}
			}
			DWORD status;
			if ( ! canceled && ::GetExitCodeProcess(inf.hProcess,&status) ) {
				result = (yaya::int_t)status;
			}
			else {
				result = -1;
			}
			::CloseHandle(inf.hProcess);
		}
		else {
			// 起動済みのアプリケーションに処理を渡した場合などは待つプロセスがない
			result = 0;
		}
	}
	else {
		result = -1;
	}

	free(s_filestr);
	s_filestr = NULL;
	if ( s_parameter ) { free(s_parameter); s_parameter = NULL;}
	if ( s_dir ) { free(s_dir); s_dir = NULL;}

#elif defined(POSIX)

	std::string s_dir = posix_path(dir);
	std::string s_cmd = MakeExecuteCommandPosix(file, param);

	{
		// 待つ間はGILを手放して、ほかのスレッド（SSPのrequestを含む）を動かす。
		// POSIXでは、終わるまで待つ（中断を求められても途中では戻らない）
		CGilRelease rel(vm.threads(), true);
		result = ExecutePosix(s_cmd, s_dir, true);
	}

#endif

	// 実行
	return CValue(result);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::EXECUTE_CAPTURE
 *  機能概要：  外部プログラムを起動して終わるまで待ち、標準入力を渡して、標準出力・標準エラー出力を取り込みます
 *
 *  EXECUTE_CAPTURE(path[,param[,dir[,options]]])
 *  path / param / dir は EXECUTE_WAIT と同じ。ただしシェルの関連付けは使わず、実行ファイルを直接起動する
 *  （Windows は CreateProcess、POSIX は sh -c）。options は IHASH で作るハッシュ
 *    stdin(文字列) stderr("separate"/"merge"/"discard") timeout(ミリ秒、0=無制限)
 *    maxsize(バイト、出力ごとの上限) charset(標準入出力の文字コード)
 *  返値はハッシュ exitcode / stdout / stderr / status
 *  status は "ok" "timeout" "canceled" "truncated" "failed"
 * -----------------------------------------------------------------------
 */
static CValue MakeCaptureResult(yaya::int_t exitcode, const yaya::string_t &out, const yaya::string_t &err, const yaya::char_t *status)
{
	CValue result(F_TAG_HASH, 0/*dmy*/);
	CValueHash &h = result.hash();
	h[CValue(L"exitcode")] = CValue(exitcode);
	h[CValue(L"stdout")] = CValue(out);
	h[CValue(L"stderr")] = CValue(err);
	h[CValue(L"status")] = CValue(status);
	return result;
}

#if defined(POSIX)
/* -----------------------------------------------------------------------
 *  EXECUTE_CAPTURE のパスと引数からシェルに渡すコマンドを作る
 *  EXECUTE_WAIT と違い、URL・文書・ディレクトリを既定のアプリケーションで開くことはしない
 * -----------------------------------------------------------------------
 */
static std::string MakeCaptureCommandPosix(const yaya::string_t &file, const yaya::string_t &param)
{
	std::string path = posix_path(file);
	std::string s_param = ToUtf8Posix(param);

	// 実在するファイルは、パスに空白などがあっても1つの名前として渡す。
	// 見つからなければ、シェルのコマンドとして渡す（PATH から探す）
	struct stat sb;
	std::string cmd;
	if ( stat(path.c_str(), &sb) == 0 && ! S_ISDIR(sb.st_mode) ) {
		cmd = ShellQuotePosix(path);
	}
	else {
		cmd = path;
	}
	if ( s_param.size() ) {
		cmd += ' ';
		cmd += s_param;
	}
	return cmd;
}
#endif

CValue	CSystemFunction::EXECUTE_CAPTURE(CSF_FUNCPARAM &p)
{
	const yaya::char_t *fname = L"EXECUTE_CAPTURE";
	const yaya::string_t empty;

	// 引数が不正なときも、起動に失敗したときと同じ形のハッシュを返す（GETLASTERROR に番号を残す）
	if ( p.valuearg.size() < 1 ) {
		vm.logger().Error(E_W, 8, fname, p.dicname, p.line);
		SetError(8);
		return MakeCaptureResult(-1, empty, empty, L"failed");
	}
	if ( ! p.valuearg[0].IsString() ) {
		vm.logger().Error(E_W, 9, fname, p.dicname, p.line);
		SetError(9);
		return MakeCaptureResult(-1, empty, empty, L"failed");
	}

	yaya::string_t file = p.valuearg[0].s_value;
	yaya::string_t param;
	if ( p.valuearg.size() >= 2 ) {
		param = p.valuearg[1].GetValueString();
	}
	yaya::string_t dir;
	if ( p.valuearg.size() >= 3 && ! p.valuearg[2].IsVoid() ) {
		if ( ! p.valuearg[2].IsString() ) {
			vm.logger().Error(E_W, 9, fname, p.dicname, p.line);
			SetError(9);
			return MakeCaptureResult(-1, empty, empty, L"failed");
		}
		if ( p.valuearg[2].s_value.size() ) {
			dir = vm.basis().ToFullPath(p.valuearg[2].s_value);
		}
	}

	// オプション
	bool has_input = false;
	yaya::string_t input_text;
	int stderr_mode = PCAP_STDERR_SEPARATE;
	yaya::int_t timeout_ms = 0;
	yaya::int_t maxsize = 16 * 1024 * 1024;
	int charset = CHARSET_DEFAULT;

	if ( p.valuearg.size() >= 4 && ! p.valuearg[3].IsVoid() ) {
		if ( ! p.valuearg[3].IsHash() ) {
			vm.logger().Error(E_W, 9, fname, p.dicname, p.line);
			SetError(9);
			return MakeCaptureResult(-1, empty, empty, L"failed");
		}

		const CValueHash &opt = p.valuearg[3].hash();
		for ( CValueHash::const_iterator it = opt.begin(); it != opt.end(); ++it ) {
			const yaya::string_t key = it->first.GetValueString();
			const CValue &v = it->second;
			if ( v.IsVoid() ) {
				continue;	// 値がないキーは指定されていないものとして扱う
			}

			if ( key == L"stdin" ) {
				if ( ! v.IsString() && ! v.IsNum() ) {
					vm.logger().Error(E_W, 9, yaya::string_t(fname) + L" : " + key, p.dicname, p.line);
					SetError(9);
					return MakeCaptureResult(-1, empty, empty, L"failed");
				}
				has_input = true;
				input_text = v.GetValueString();
			}
			else if ( key == L"stderr" ) {
				if ( ! v.IsString() ) {
					vm.logger().Error(E_W, 9, yaya::string_t(fname) + L" : " + key, p.dicname, p.line);
					SetError(9);
					return MakeCaptureResult(-1, empty, empty, L"failed");
				}
				yaya::string_t mode = v.s_value;
				for ( size_t i = 0; i < mode.size(); ++i ) {
					if ( mode[i] >= L'A' && mode[i] <= L'Z' ) {
						mode[i] = static_cast<yaya::char_t>(mode[i] - L'A' + L'a');
					}
				}
				if ( mode == L"separate" ) {
					stderr_mode = PCAP_STDERR_SEPARATE;
				}
				else if ( mode == L"merge" ) {
					stderr_mode = PCAP_STDERR_MERGE;
				}
				else if ( mode == L"discard" ) {
					stderr_mode = PCAP_STDERR_DISCARD;
				}
				else {
					vm.logger().Error(E_W, 12, yaya::string_t(fname) + L" : " + v.s_value, p.dicname, p.line);
					SetError(12);
					return MakeCaptureResult(-1, empty, empty, L"failed");
				}
			}
			else if ( key == L"timeout" || key == L"maxsize" ) {
				if ( ! v.IsNum() ) {
					vm.logger().Error(E_W, 9, yaya::string_t(fname) + L" : " + key, p.dicname, p.line);
					SetError(9);
					return MakeCaptureResult(-1, empty, empty, L"failed");
				}
				yaya::int_t n = v.GetValueInt();
				const bool is_timeout = ( key == L"timeout" );
				if ( n < ( is_timeout ? 0 : 1 ) ) {
					vm.logger().Error(E_W, 12, yaya::string_t(fname) + L" : " + key, p.dicname, p.line);
					SetError(12);
					return MakeCaptureResult(-1, empty, empty, L"failed");
				}
				if ( n > 0x7FFFFFFF ) {
					n = 0x7FFFFFFF;
				}
				if ( is_timeout ) {
					timeout_ms = n;
				}
				else {
					// 32bit の size_t に収まる範囲にする
					maxsize = ( n > 0x40000000 ) ? 0x40000000 : n;
				}
			}
			else if ( key == L"charset" ) {
				if ( v.IsStringReal() && v.s_value.empty() ) {
					continue;
				}
				charset = GetCharset(v, fname, p.dicname, p.line);
				if ( charset < 0 ) {
					return MakeCaptureResult(-1, empty, empty, L"failed");
				}
				if ( charset == CHARSET_BINARY ) {
					charset = CHARSET_UTF8;
				}
			}
			else {
				// つづりの間違いが黙って無視されないよう、知らないキーは警告する（処理は続ける）
				vm.logger().Error(E_W, 12, yaya::string_t(fname) + L" : " + key, p.dicname, p.line);
				SetError(12);
			}
		}
	}

	// 実行する内容を、GIL を手放しても安全な（CValue と共有しない）データにして渡す
	CProcCapture cap;
	cap.has_input = has_input;
	cap.stderr_mode = stderr_mode;
	cap.timeout_ms = static_cast<unsigned long>(timeout_ms);
	cap.maxsize = static_cast<size_t>(maxsize);

	if ( has_input ) {
		char *bytes = Ccct::Ucs2ToMbcs(input_text, charset);
		if ( bytes == NULL ) {
			vm.logger().Error(E_W, 27, fname, p.dicname, p.line);
			SetError(27);
			return MakeCaptureResult(-1, empty, empty, L"failed");
		}
		cap.input = std::string(bytes, strlen(bytes));
		free(bytes);
	}

#if defined(WIN32)
	cap.cmdline.assign(1, L'"');
	cap.cmdline += file;
	cap.cmdline += L'"';
	if ( param.size() ) {
		cap.cmdline += L' ';
		cap.cmdline += param;
	}
	cap.dir = dir;
#elif defined(POSIX)
	cap.dir = posix_path(dir);
	cap.cmd = MakeCaptureCommandPosix(file, param);
#endif

	// 待つ間は GIL を手放して、ほかのスレッド（SSP の request を含む）を動かす。
	// ワーカーが中断を求められたら、子プロセスを終了させて戻る
	CWorkerContext *me = vm.threads().Current();
	cap.cancel = me ? &me->cancel : NULL;
	{
		CGilRelease rel(vm.threads(), true);
		ProcCaptureRun(cap);
	}

	yaya::string_t w_out, w_err;
	bool conv_ok = true;
	if ( cap.out.size() && ! Ccct::MbcsToUcs2Buf(w_out, cap.out, charset) ) {
		conv_ok = false;
	}
	if ( cap.err.size() && ! Ccct::MbcsToUcs2Buf(w_err, cap.err, charset) ) {
		conv_ok = false;
	}
	if ( ! conv_ok ) {
		vm.logger().Error(E_W, 27, fname, p.dicname, p.line);
		SetError(27);
	}

	const yaya::char_t *status = L"failed";
	switch ( cap.status ) {
	case PCAP_OK:        status = L"ok"; break;
	case PCAP_TIMEOUT:   status = L"timeout"; break;
	case PCAP_CANCELED:  status = L"canceled"; break;
	case PCAP_TRUNCATED: status = L"truncated"; break;
	default: break;
	}

	return MakeCaptureResult(cap.exitcode, w_out, w_err, status);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::GETENV
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::GETENV(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"GETENV", p.dicname, p.line);
		SetError(8);
		return yaya::string_t();
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"GETENV", p.dicname, p.line);
		SetError(9);
		return yaya::string_t();
	}

#if defined(WIN32)
	// getenvは環境変数を先頭から全部strchrで調べ、文字コード変換も2回かかる（約5μs）。
	// ワイド文字のAPIで直接取る。名前が空か'='を含むとき、値が長すぎるときは従来どおり
	const yaya::string_t &ename = p.arg.array()[0].s_value;
	if ( ! ename.empty() && ename.find(L'=') == yaya::string_t::npos ) {
		const DWORD sbuf_size = 512;
		wchar_t sbuf[sbuf_size];
		::SetLastError(NO_ERROR);
		DWORD n = ::GetEnvironmentVariableW(ename.c_str(), sbuf, sbuf_size);
		if ( n == 0 && ::GetLastError() == ERROR_ENVVAR_NOT_FOUND ) {
			vm.logger().Error(E_W, 12, L"GETENV", p.dicname, p.line);
			SetError(12);
			return yaya::string_t();
		}
		if ( n < sbuf_size ) {
			return CValue(yaya::string_t(sbuf, n));
		}
	}
#endif

	char *s_name = Ccct::Ucs2ToMbcs(p.arg.array()[0].s_value, CHARSET_DEFAULT);
	if (s_name == NULL) {
		vm.logger().Error(E_E, 89, L"GETENV", p.dicname, p.line);
		SetError(89);
		return yaya::string_t();
	}

	const char *s_env = getenv(s_name);

	free(s_name);
	s_name = NULL;

	if (s_env == NULL) {
		vm.logger().Error(E_W, 12, L"GETENV", p.dicname, p.line);
		SetError(12);
		return yaya::string_t();
	}

	yaya::char_t	*t_env = Ccct::MbcsToUcs2(s_env, CHARSET_DEFAULT);
	if (t_env == NULL) {
		vm.logger().Error(E_E, 89, L"GETENV", p.dicname, p.line);
		SetError(89);
		return yaya::string_t();
	}

	CValue	result(t_env);
	free(t_env);
	t_env = NULL;

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SLEEP
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::SLEEP(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"SLEEP", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsIntReal()) {
		vm.logger().Error(E_W, 9, L"SLEEP", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	int time = static_cast<int>( p.arg.array()[0].GetValueInt() );

	if ( time <= 0 ) {
		vm.logger().Error(E_W, 9, L"SLEEP", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	// ワーカースレッドなら、実行権を手放して待つ（中断されたら早く戻る）
	if (vm.threads().WorkerSleep(static_cast<unsigned long>(time))) {
		return CValue(0);
	}

#if defined(WIN32)
	::Sleep(time);

#elif defined(POSIX)
	struct timespec req,rem;
	req.tv_sec = time / 1000;
	req.tv_nsec = (time % 1000) * 1000 * 1000;

	while ( true ) {
		int r = nanosleep(&req,&rem);
		if ( r == 0 ) { break; }
		if ( (r != 0) && (errno != EINTR) ) { break; }
		req = rem;
	}
#endif

	return CValue(0);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::EXECUTE
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::EXECUTE(CSF_FUNCPARAM &p)
{
	yaya::string_t file, param, dir;
	int err = GetExecuteArgs(vm, p, file, param, dir);
	if ( err ) {
		vm.logger().Error(E_W, err, L"EXECUTE", p.dicname, p.line);
		SetError(err);
		return CValue(-1);
	}

#if defined(WIN32)
	int result;

	// パスをMBCSに変換
	char *s_filestr = Ccct::Ucs2ToMbcs(file, CHARSET_DEFAULT);
	if (s_filestr == NULL) {
		vm.logger().Error(E_E, 89, L"EXECUTE", p.dicname, p.line);
		return CValue(-1);
	}

	char *s_parameter = NULL;
	if ( param.size() ) {
		s_parameter = Ccct::Ucs2ToMbcs(param, CHARSET_DEFAULT);
	}

	char *s_dir = NULL;
	if ( dir.size() ) {
		s_dir = Ccct::Ucs2ToMbcs(dir, CHARSET_DEFAULT);
	}

	// 返値はHINSTANCE型だが中身は32以下ならエラーを表す整数（64bitではポインタの幅なのでINT_PTRで受ける）
	if ( s_dir && ! IsExecuteDirWin32(s_dir) ) {
		result = -1;
	}
	else {
		INT_PTR shellresult = (INT_PTR)::ShellExecuteA(NULL,"open",s_filestr,s_parameter,s_dir,SW_SHOWNORMAL);
		result = ( shellresult <= 32 ) ? -1 : (int)shellresult;
	}

	free(s_filestr);
	s_filestr = NULL;
	if ( s_parameter ) { free(s_parameter); s_parameter = NULL;}
	if ( s_dir ) { free(s_dir); s_dir = NULL;}

	// 実行
	return CValue(result);

#elif defined(POSIX)

	std::string s_dir = posix_path(dir);

	return CValue(ExecutePosix(MakeExecuteCommandPosix(file, param), s_dir, false));

#endif

}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::TRANSLATE
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::TRANSLATE(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 3) {
		vm.logger().Error(E_W, 8, L"TRANSLATE", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	yaya::string_t str          = p.arg.array()[0].GetValueString();
	yaya::string_t rep_from_str = p.arg.array()[1].GetValueString();
	yaya::string_t rep_to_str   = p.arg.array()[2].GetValueString();

	std::vector<yaya::char_t> rep_from;
	std::vector<yaya::char_t> rep_to;

	if ( ! ProcessTranslateSyntax(rep_from,rep_from_str, p.dicname, p.line) ) {
		return CValue(-1);
	}
	if ( ! ProcessTranslateSyntax(rep_to,rep_to_str, p.dicname, p.line) ) {
		return CValue(-1);
	}

	if ( rep_from.size() > rep_to.size() ) {
		if ( rep_to.size() > 0 ) {
			//置き換え先のほうが小さいっぽい？
			vm.logger().Error(E_W, 12, L"TRANSLATE", p.dicname, p.line);
			SetError(12);
			//警告を吐いた後で、一番最後の文字で埋めておく
			yaya::char_t cx = *(rep_to.end()-1);
			while ( rep_from.size() > rep_to.size() ) {
				rep_to.emplace_back(cx);
			}
		}
	}

	bool is_delete = (rep_to.size() == 0);

	//signedでカウントしないと erase時にひどいことになる
	int n = static_cast<int>(str.length());
	int rep_size = static_cast<int>(rep_from.size());

	for ( int i = 0 ; i < n ; ++i ) {
		yaya::char_t cx = str[i];
		for ( int r = 0 ; r < rep_size ; ++r ) {
			if ( cx == rep_from[r] ) {
				if ( is_delete ) {
					str.erase(i,1);
					n -= 1;
					i -= 1;
				}
				else {
					str[i] = rep_to[r];
				}
				break;
			}
		}
	}

	return CValue(str);
}

bool CSystemFunction::ProcessTranslateSyntax(std::vector<yaya::char_t> &array,yaya::string_t &str, const yaya::string_t &d, int l)
{
	size_t n = str.length();

	for ( size_t i = 0 ; i < n ; ++i ) {
		if ( str[i] == L'-' ) {
			if ( (i >= (n-1)) || (array.size() == 0) ) {
				//-が閉じてない、もしくは開いてない
				vm.logger().Error(E_W, 12, L"TRANSLATE", d, l);
				SetError(12);
				array.emplace_back(L'-');
				continue;
			}
			i += 1;
			yaya::char_t start = *(array.end()-1);
			array.erase(array.end()-1,array.end());
			yaya::char_t end = str[i];
			if ( start > end ) {
				//startのほうがでかい：ゼロ要素として処理可能なので続行
				vm.logger().Error(E_W, 12, L"TRANSLATE", d, l);
				SetError(12);
			}
			else if ( start == end ) {
				array.emplace_back(start);
			}
			else {
				if ( (end - start) >= 256 ) {
					//範囲がでかすぎる：ちょん切って続行
					vm.logger().Error(E_W, 12, L"TRANSLATE", d, l);
					SetError(12);
					end = start + 255;
				}

				// 文字型で回すとendが型の最大値のときに終わらないので、個数で回す
				size_t range_count = static_cast<size_t>(end - start) + 1;
				for ( size_t k = 0 ; k < range_count ; ++k ) {
					array.emplace_back(static_cast<yaya::char_t>(start + k));
				}
			}
		}
		else if ( str[i] == L'\\' ) {
			if ( i >= (n-1) ) {
				//エスケープ後の文字がない
				vm.logger().Error(E_W, 12, L"TRANSLATE", d, l);
				SetError(12);
				array.emplace_back(L'-');
				continue;
			}
			i += 1;
			yaya::char_t esc_char = str[i];

			if ( esc_char == L'a' ) {
				array.emplace_back(L'\a');
			}
			else if ( esc_char == L'b' ) {
				array.emplace_back(L'\b');
			}
			else if ( esc_char == L'e' ) {
				array.emplace_back(0x1bU);
			}
			else if ( esc_char == L'f' ) {
				array.emplace_back(L'\f');
			}
			else if ( esc_char == L'n' ) {
				array.emplace_back(L'\n');
			}
			else if ( esc_char == L'r' ) {
				array.emplace_back(L'\r');
			}
			else if ( esc_char == L't' ) {
				array.emplace_back(L'\t');
			}
			else {
				array.emplace_back(esc_char);
			}
		}
		else {
			array.emplace_back(str[i]);
		}
	}
	return true;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::DUMPVAR
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::DUMPVAR(CSF_FUNCPARAM &p)
{
	CLogExCode logex(vm);
	logex.OutVariableInfoForCheck();
	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::DIRECTSSTP
 * -----------------------------------------------------------------------
 */

#ifndef POSIX

static LRESULT CALLBACK DirectSSTPClientProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	if (msg == WM_COPYDATA) {
		COPYDATASTRUCT* cds = (COPYDATASTRUCT*)lParam;
		std::string* response = (std::string*)::GetWindowLongPtr(hwnd, GWLP_USERDATA);
		if (response) {
			response->assign(static_cast<const char*>(cds->lpData), cds->cbData);
		}
		return TRUE;
	}
	return ::DefWindowProc(hwnd, msg, wParam, lParam);
}

#else

static std::string SendDataUsingUnixSocket(const std::string &path, std::string request, bool has_header) {
	sockaddr_un addr = {};
	if (path.length() >= sizeof(addr.sun_path)) {
		return "";
	}
	int soc = socket(AF_UNIX, SOCK_STREAM, 0);
	if (soc == -1) {
		return "";
	}
	addr.sun_family = AF_UNIX;
	// null-terminatedも書き込ませる
	strncpy(addr.sun_path, path.c_str(), path.length() + 1);
	if (connect(soc, reinterpret_cast<const sockaddr *>(&addr), sizeof(addr)) == -1) {
		close(soc);
		return "";
	}
	// 相手が先に閉じていても SIGPIPE でホストが落ちないようにする
#if defined(MSG_NOSIGNAL)
	const int sendflags = MSG_NOSIGNAL;
#else
	const int sendflags = 0;
#	if defined(SO_NOSIGPIPE)
	{
		int on = 1;
		setsockopt(soc, SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof(on));
	}
#	endif
#endif
	if (send(soc, request.data(), request.size(), sendflags) != static_cast<ssize_t>(request.size())) {
		close(soc);
		return "";
	}
	shutdown(soc, SHUT_WR);
	char buffer[BUFFER_SIZE] = {};
	std::string data;
	uint32_t remain = 0;
	if (has_header) {
		// 4バイトが分割して届くこともあるので揃うまで読む
		size_t got = 0;
		while (got < sizeof(uint32_t)) {
			ssize_t r = read(soc, buffer + got, sizeof(uint32_t) - got);
			if (r <= 0) {
				close(soc);
				return "";
			}
			got += static_cast<size_t>(r);
		}
		memcpy(&remain, buffer, sizeof(uint32_t));
		if (remain <= 0x1000000) { //相手の申告した長さをそのまま確保しない
			data.reserve(remain);
		}
	}
	while (true) {
		ssize_t ret = read(soc, buffer, BUFFER_SIZE);
		if (ret == -1) {
			close(soc);
			return "";
		}
		if (ret == 0) {
			close(soc);
			break;
		}
		if (!has_header) {
			data.append(buffer, ret);
		}
		else {
			uint32_t n = (remain < static_cast<uint32_t>(ret)) ? remain : static_cast<uint32_t>(ret);
			data.append(buffer, n);
			remain -= n;
		}
	}
	return data;
}

/* -----------------------------------------------------------------------
 *  ninix の FMO を取得する
 *
 *  共有メモリ /ninix からソケットのディレクトリ（末尾 / 付き）を読み、
 *  そこの ninix ソケットに GetFMO を送る。
 *  sockdir にディレクトリ、fmo に FMO の内容を入れる。
 *  共有メモリが開けないなど ninix が見つからなければ false
 * -----------------------------------------------------------------------
 */
static bool GetNinixFMO(std::string &sockdir, std::string &fmo)
{
	int fd = shm_open("/ninix", O_RDWR, 0);
	if (fd == -1) {
		return false;
	}
	shm_t *shm = static_cast<shm_t *>(mmap(NULL, sizeof(shm_t), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0));
	close(fd);
	if (shm == MAP_FAILED) {
		return false;
	}
	if (sem_wait(&shm->sem) == -1) {
		munmap(shm, sizeof(shm_t));
		return false;
	}
	sockdir.assign(shm->buf, (shm->size < sizeof(shm->buf)) ? shm->size : sizeof(shm->buf));
	int post_result = sem_post(&shm->sem);
	munmap(shm, sizeof(shm_t));
	if (post_result == -1) {
		return false;
	}
	fmo = SendDataUsingUnixSocket(sockdir + "ninix", "GetFMO\r\n", true);
	return true;
}

#endif

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::THREADSTART
 *  機能概要：  指定した関数を別スレッドで実行します
 *
 *  THREADSTART(関数名[,引数...])　スレッドのID（1以上）を返します。
 *  失敗したときは負の値を返します。
 *  -1=関数がない -2=同時に動かせる数を超えた -3=終了処理中 -4=スレッドを作れない -5=このビルドは非対応
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::THREADSTART(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"THREADSTART", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"THREADSTART", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	CValue	args(F_TAG_ARRAY, 0/*dmy*/);
	for (size_t i = 1; i < p.arg.array_size(); ++i) {
		args.array().emplace_back(p.arg.array()[i]);
	}

	int r = vm.threads().Start(p.arg.array()[0].s_value, args);
	if (r < 0) {
		const yaya::char_t *reason = L"THREADSTART";
		switch (r) {
		case WORKER_START_NOFUNC:	reason = L"THREADSTART : function not found"; break;
		case WORKER_START_TOOMANY:	reason = L"THREADSTART : too many threads"; break;
		case WORKER_START_DENIED:	reason = L"THREADSTART : unloading"; break;
		case WORKER_START_FAILED:	reason = L"THREADSTART : cannot create a thread"; break;
		case WORKER_START_NOSUPPORT:reason = L"THREADSTART : not supported"; break;
		}
		vm.logger().Error(E_W, 35, reason, p.dicname, p.line);
		SetError(13);
	}
	return CValue(r);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::THREADSTATE
 *  機能概要：  スレッドの状態を返します
 *
 *  THREADSTATE(ID)　-1=IDがない 0=実行中 1=正常に終了 2=中断された 3=エラーで終了
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::THREADSTATE(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"THREADSTATE", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsIntReal()) {
		vm.logger().Error(E_W, 9, L"THREADSTATE", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	return CValue(vm.threads().State(static_cast<int>(p.arg.array()[0].GetValueInt())));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::THREADSTOP
 *  機能概要：  スレッドに中断を求めます（終わるのを待たない）
 *
 *  THREADSTOP(ID)　1=中断を求めた 0=すでに終わっている -1=IDがない
 *  スレッドは次の文の境目で関数を抜けます。SLEEPなどの待機は途中で戻ります
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::THREADSTOP(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"THREADSTOP", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsIntReal()) {
		vm.logger().Error(E_W, 9, L"THREADSTOP", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	return CValue(vm.threads().Stop(static_cast<int>(p.arg.array()[0].GetValueInt())));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::THREADJOIN
 *  機能概要：  スレッドが終わるのを待ちます
 *
 *  THREADJOIN(ID[,ミリ秒])　1=終わった 0=時間切れ -1=IDがない -2=自分自身
 *  ミリ秒を省略すると終わるまで待ちます。待っている間、ほかのスレッドは動けます
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::THREADJOIN(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"THREADJOIN", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsIntReal()) {
		vm.logger().Error(E_W, 9, L"THREADJOIN", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	long timeout = -1;
	if (p.arg.array_size() >= 2) {
		if (!p.arg.array()[1].IsIntReal()) {
			vm.logger().Error(E_W, 9, L"THREADJOIN", p.dicname, p.line);
			SetError(9);
			return CValue(-1);
		}
		timeout = static_cast<long>(p.arg.array()[1].GetValueInt());
		if (timeout < 0) {
			timeout = 0;
		}
	}

	return CValue(vm.threads().Join(static_cast<int>(p.arg.array()[0].GetValueInt()), timeout));
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::THREADRESULT
 *  機能概要：  終わったスレッドの関数の返り値を返します
 *
 *  THREADRESULT(ID)　実行中・中断された・IDがないときは空の値
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::THREADRESULT(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"THREADRESULT", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (!p.arg.array()[0].IsIntReal()) {
		vm.logger().Error(E_W, 9, L"THREADRESULT", p.dicname, p.line);
		SetError(9);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	CValue	result(F_TAG_NOP, 0/*dmy*/);
	int id = static_cast<int>(p.arg.array()[0].GetValueInt());
	if (vm.threads().State(id) != WORKER_FINISHED || !vm.threads().GetResult(id, result)) {
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}
	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::THREADCLOSE
 *  機能概要：  スレッドの記録を捨てます。実行中なら中断を求め、終わったら捨てます
 *
 *  THREADCLOSE(ID)　0=捨てた 1=中断を求めた（終わったら捨てる） -1=IDがない
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::THREADCLOSE(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"THREADCLOSE", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsIntReal()) {
		vm.logger().Error(E_W, 9, L"THREADCLOSE", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	return CValue(vm.threads().Close(static_cast<int>(p.arg.array()[0].GetValueInt())));
}

CValue	CSystemFunction::DIRECTSSTP(CSF_FUNCPARAM &p)
{
#ifdef POSIX
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"DIRECTSSTP", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsIntReal()) {
		vm.logger().Error(E_W, 9, L"DIRECTSSTP", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	int target = p.arg.array()[0].GetValueInt();
	char *req = Ccct::Ucs2ToMbcs(p.arg.array()[1].GetValueString(), CHARSET_UTF8);
	if (req == NULL) {
		vm.logger().Error(E_W, 13, L"DIRECTSSTP", p.dicname, p.line);
		SetError(13);
		return CValue(-1);
	}
	std::string request(req);
	free(req);

	// TODO: log error message
	std::string path;
	std::string data;
	bool fmo_ok;
	{
		// ワーカースレッドなら、待っている間は実行権を手放す（SSPがrequestを返せるように）
		CGilRelease rel(vm.threads());
		fmo_ok = GetNinixFMO(path, data);
	}
	if (!fmo_ok || data.empty()) {
		return CValue(-1);
	}
	// FMO は「ID.キー\x01値」の行の並び。hwnd が target の行の ID がソケット名
	std::istringstream iss(data);
	std::string uuid;
	std::string line;
	bool found = false;
	while (std::getline(iss, line)) {
		if (!line.empty() && line[line.size() - 1] == '\r') {
			line.erase(line.size() - 1);
		}
		std::string::size_type dot = line.find('.');
		if (dot == std::string::npos) {
			continue;
		}
		std::string::size_type sep = line.find('\x01', dot + 1);
		if (sep == std::string::npos) {
			continue;
		}
		if (line.compare(dot + 1, sep - dot - 1, "hwnd") != 0) {
			continue;
		}
		if (atoi(line.c_str() + sep + 1) == target) {
			uuid = line.substr(0, dot);
			found = true;
			break;
		}
	}
	if (!found) {
		return CValue(-1);
	}
	{
		CGilRelease rel(vm.threads());
		data = SendDataUsingUnixSocket(path + uuid, request, false);
	}
	if (data.empty()) {
		return CValue(-1);
	}

	wchar_t *res = Ccct::MbcsToUcs2(data.c_str(), CHARSET_UTF8);

	if ( ! res ) {
		return CValue(L"");
	}

	CValue val(res);

	free(res);

	return val;
#else
	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, L"DIRECTSSTP", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsIntReal()) {
		vm.logger().Error(E_W, 9, L"DIRECTSSTP", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	HWND hwnd = (HWND)p.arg.array()[0].GetValueInt();

	if ( ! hwnd || ! ::IsWindow(hwnd) ) {
		vm.logger().Error(E_W, 12, L"DIRECTSSTP", p.dicname, p.line);
		SetError(12);
		return CValue(-1);
	}

	int	charset = CHARSET_UTF8;
	if (p.arg.array_size() > 2) {
		charset = GetCharset(p.arg.array()[2],L"DIRECTSSTP", p.dicname, p.line);
		if ( charset < 0 ) {
			return CValue(-1);
		}
	}

	char *req = Ccct::Ucs2ToMbcs(p.arg.array()[1].GetValueString(),charset);
	if ( ! req ) {
		vm.logger().Error(E_W, 13, L"DIRECTSSTP", p.dicname, p.line);
		SetError(13);
		return CValue(-1);
	}

	const char* windowname = "yaya_sysfunc_DIRECTSSTP";
	
	WNDCLASSEX windowClass;
	ZeroMemory(&windowClass,sizeof(windowClass));

	windowClass.cbSize = sizeof(windowClass);
	windowClass.hInstance = ::GetModuleHandle(NULL);
	windowClass.lpszClassName = windowname;
	windowClass.lpfnWndProc = DirectSSTPClientProc;
	
	::RegisterClassEx(&windowClass);

	HWND propertyWindow = ::CreateWindow(windowname, windowname, 0, 0, 0, 100, 100, NULL, NULL, windowClass.hInstance, NULL);

	if ( ! propertyWindow ) {
		free(req);
		::UnregisterClass(windowClass.lpszClassName, windowClass.hInstance);
		vm.logger().Error(E_W, 13, L"DIRECTSSTP", p.dicname, p.line);
		SetError(13);
		return CValue(-1);
	}

	//メッセージ転送
	std::string res_str;
	::SetWindowLongPtr(propertyWindow, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(&res_str));

	COPYDATASTRUCT cds;
	cds.dwData = 9801;
	cds.cbData = static_cast<DWORD>(strlen(req));
	cds.lpData = req;

	//相手はWM_COPYDATAの処理中に、こちらのウインドウへWM_COPYDATAで返信してくるので、
	//待っている間も送られてきたメッセージを処理できるよう、SMTO_BLOCKは付けないこと
	DWORD_PTR res_dword = 0;
	LRESULT sent;
	DWORD sent_error;
	{
		// ワーカースレッドなら、待っている間は実行権を手放す（SSPがrequestを返せるように）
		CGilRelease rel(vm.threads());
		sent = ::SendMessageTimeout((HWND)hwnd, WM_COPYDATA, (WPARAM)propertyWindow, (LPARAM)&cds, SMTO_ABORTIFHUNG, 5000, &res_dword);
		sent_error = sent ? 0 : ::GetLastError();
	}
	
	//リソースの開放
	free(req);
	
	::DestroyWindow(propertyWindow);
	::UnregisterClass(windowClass.lpszClassName, windowClass.hInstance);

	//送れなかった、もしくは相手が応答しなかった
	if ( ! sent ) {
		yaya::string_t reason = (sent_error == ERROR_TIMEOUT) ? L"DIRECTSSTP : timeout" : L"DIRECTSSTP : send failed";
		vm.logger().Error(E_W, 13, reason, p.dicname, p.line);
		SetError(13);
		return CValue(-1);
	}

	wchar_t *res = Ccct::MbcsToUcs2(res_str,charset);

	if ( ! res ) {
		return CValue(L"");
	}

	CValue val(res);

	free(res);
	
	return val;
#endif
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FREADJSON
 *  機能概要：  JSONファイルを丸ごと読み込み、ハッシュ・配列等の値にします
 *
 *  FREADJSON(path[,charset])　charset省略時はUTF-8
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FREADJSON(CSF_FUNCPARAM &p)
{
	return FReadDataFile(p, L"FREADJSON", DATAFMT_JSON);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FREADXML
 *  機能概要：  XMLファイルを丸ごと読み込み、ルート要素をハッシュにします
 *
 *  FREADXML(path[,charset])　charset省略時はXML宣言のencoding（無ければUTF-8）
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FREADXML(CSF_FUNCPARAM &p)
{
	return FReadDataFile(p, L"FREADXML", DATAFMT_XML);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::PARSEJSON
 *  機能概要：  JSON文字列を解析し、ハッシュ・配列等の値にします
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::PARSEJSON(CSF_FUNCPARAM &p)
{
	return ParseDataString(p, L"PARSEJSON", DATAFMT_JSON);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ReadJsonPick
 *  機能概要：  引数の first 番目から後ろ（文字列だけ）を、JSONから取り出すキーとして読みます
 *
 *  返値　　：　成功時true。文字列でない引数があれば W0009 を出して false
 * -----------------------------------------------------------------------
 */
bool CSystemFunction::ReadJsonPick(CSF_FUNCPARAM &p, size_t first, const yaya::char_t *fname, CJsonPick &pick)
{
	for (size_t i = first; i < p.arg.array_size(); ++i) {
		const CValue &v = p.arg.array()[i];
		if (!v.IsStringReal()) {
			vm.logger().Error(E_W, 9, fname, p.dicname, p.line);
			SetError(9);
			return false;
		}
		pick.Add(v.s_value);
	}
	return true;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FREADJSONL
 *  機能概要：  JSON Lines（1行に1つのJSON）のファイルを読み、行ごとの値の配列にします
 *
 *  FREADJSONL(path[,start[,maxlines[,key...]]])
 *    start    : 読み始めるバイト位置（既定0）。行の途中なら、最初の1行は飛ばす
 *               （start の1つ前のバイトが改行でなければ行の途中とみなす）
 *    maxlines : 読む行数の上限（既定0=ファイルの終わりまで）
 *    key...   : 取り出すキー。各行が最上位のオブジェクトなら、そのキーだけを変換する
 *  返値はハッシュ。rows（解けた行の値の配列）、pos（各行の頭のバイト位置）、
 *  end（読み終えた位置。次はここから読む）、skipped（解けずに読み飛ばした行の数）
 *  ファイルを開けなければ空（W0025）
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FREADJSONL(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"FREADJSONL", p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"FREADJSONL", p.dicname, p.line);
		SetError(9);
		return CValue();
	}

	yaya::int_t start = 0;
	yaya::int_t maxlines = 0;
	if (p.arg.array_size() >= 2) {
		if (!p.arg.array()[1].IsInt()) {
			vm.logger().Error(E_W, 9, L"FREADJSONL", p.dicname, p.line);
			SetError(9);
			return CValue();
		}
		start = p.arg.array()[1].GetValueInt();
	}
	if (p.arg.array_size() >= 3) {
		if (!p.arg.array()[2].IsInt()) {
			vm.logger().Error(E_W, 9, L"FREADJSONL", p.dicname, p.line);
			SetError(9);
			return CValue();
		}
		maxlines = p.arg.array()[2].GetValueInt();
	}
	// 位置はfseekのlongで扱うので2GBまで
	if (start < 0 || start > 2147483647 || maxlines < 0) {
		vm.logger().Error(E_W, 12, L"FREADJSONL", p.dicname, p.line);
		SetError(12);
		return CValue();
	}

	CJsonPick pick;
	if (!ReadJsonPick(p, 3, L"FREADJSONL", pick)) {
		return CValue();
	}

	yaya::string_t full_path = vm.basis().ToFullPath(p.arg.array()[0].s_value);

	FILE *pF = yaya::w_fopen(full_path.c_str(), L"rb");
	if (!pF) {
		vm.logger().Error(E_W, 25, yaya::string_t(L"FREADJSONL : ") + p.arg.array()[0].s_value, p.dicname, p.line);
		SetError(25);
		return CValue();
	}

	// start の1つ前のバイトを見て、行の頭から始まるか確かめる（start が終わりを越えていれば何も読まない）
	bool skipfirst = false;
	bool beyond = false;
	if (start > 0) {
		if (fseek(pF, static_cast<long>(start - 1), SEEK_SET) != 0) {
			beyond = true;
		}
		else {
			int prev = fgetc(pF);
			if (prev == EOF) {
				beyond = true;
			}
			else {
				skipfirst = (prev != '\n');
			}
		}
	}

	std::string bytes;
	if (!beyond) {
		char buf[32768];
		for (;;) {
			size_t readsize = fread(buf, 1, sizeof(buf), pF);
			if (readsize > 0) {
				// VC6のstd::stringは足りない分しか確保し直さず、大きなファイルで二乗の時間がかかる。容量は倍々にする
				if (bytes.capacity() < bytes.size() + readsize) {
					bytes.reserve((bytes.size() + readsize) * 2);
				}
				bytes.append(buf, readsize);
			}
			if (readsize < sizeof(buf)) {
				break;
			}
		}
	}
	fclose(pF);

	// 行の途中から始まるときは、最初の（欠けた）1行を捨てる。改行が見つからなければ何も読まない
	yaya::int_t base = start;
	if (skipfirst) {
		std::string::size_type nl = bytes.find('\n');
		if (nl == std::string::npos) {
			bytes.erase();
		}
		else {
			bytes.erase(0, nl + 1);
			base += static_cast<yaya::int_t>(nl) + 1;
		}
	}

	CValue rows;
	CValue rowpos;
	yaya::int_t endpos = 0;
	yaya::int_t skipped = 0;
	JsonLinesToValue(bytes, base, maxlines, pick.empty() ? NULL : &pick, rows, rowpos, endpos, skipped);

	CValue result(F_TAG_HASH, 0/*dmy*/);
	CValueHash &rhash = result.hash();
	rhash[CValue(L"rows")].swap(rows);
	rhash[CValue(L"pos")].swap(rowpos);
	rhash[CValue(L"end")] = CValue(endpos);
	rhash[CValue(L"skipped")] = CValue(skipped);
	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::PARSEXML
 *  機能概要：  XML文字列を解析し、ルート要素をハッシュにします
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::PARSEXML(CSF_FUNCPARAM &p)
{
	return ParseDataString(p, L"PARSEXML", DATAFMT_XML);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::PARSEHEADER
 *  機能概要：  HTTPやSHIORIのようなヘッダ形式の文字列を解析します
 *
 *  以下のキーを持つハッシュを返します
 *    start    : 開始行（GET SHIORI/3.0 など）　なければ空文字列
 *    header   : キー→値のハッシュ　同じキーは後勝ち
 *    key      : キーの配列（出現順）
 *    value    : 値の配列（出現順）　第2引数が0以外ならTOAUTOEXと同じ規則で変換
 *    rawvalue : 変換前の値の配列（出現順）
 *    body     : 空行より後ろ　なければ空文字列
 *
 *  改行はCRLFとLFのどちらでもよい
 *  最初の:より前が空、もしくは空白を含む行はヘッダ行ではない（1行目なら開始行とする）
 *  値は:の直後の空白を1つだけ飛ばしたもの
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::PARSEHEADER(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"PARSEHEADER", p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"PARSEHEADER", p.dicname, p.line);
		SetError(9);
		return CValue();
	}

	bool conv = false;
	if (p.arg.array_size() >= 2) {
		conv = p.arg.array()[1].GetValueInt() != 0;
	}

	const yaya::string_t &str = p.arg.array()[0].s_value;
	const yaya::string_t::size_type len = str.size();

	CValue start(L"");
	CValue body(L"");
	CValue header(F_TAG_HASH, 0/*dmy*/);
	CValue keys(F_TAG_ARRAY, 0/*dmy*/);
	CValue values(F_TAG_ARRAY, 0/*dmy*/);
	CValue rawvalues(F_TAG_ARRAY, 0/*dmy*/);

	CValueHash &hash = header.hash();
	CValueArray &karr = keys.array();
	CValueArray &varr = values.array();
	CValueArray &rarr = rawvalues.array();

	yaya::string_t::size_type pos = 0;
	bool first = true;

	while (pos < len) {
		yaya::string_t::size_type end = str.find(L'\n', pos);
		yaya::string_t::size_type next;
		if (end == yaya::string_t::npos) {
			end = len;
			next = len;
		}
		else {
			next = end + 1;
		}
		if (end > pos && str[end - 1] == L'\r') {
			--end;
		}

		// 空行でヘッダ終わり
		if (end == pos) {
			body.s_value.assign(str, next, len - next);
			break;
		}

		yaya::string_t::size_type colon = yaya::string_t::npos;
		for (yaya::string_t::size_type i = pos; i < end; ++i) {
			if (str[i] == L':') {
				colon = i;
				break;
			}
			if (str[i] == L' ' || str[i] == L'\t') {
				break;
			}
		}

		if (colon == yaya::string_t::npos || colon == pos) {
			if (first) {
				start.s_value.assign(str, pos, end - pos);
			}
		}
		else {
			yaya::string_t::size_type vpos = colon + 1;
			if (vpos < end && (str[vpos] == L' ' || str[vpos] == L'\t')) {
				++vpos;
			}

			CValue key(str.substr(pos, colon - pos));
			CValue raw(str.substr(vpos, end - vpos));

			karr.push_back(key);
			rarr.push_back(raw);
			if (conv) {
				varr.push_back(AutoConvertEx(raw.s_value));
			}
			else {
				varr.push_back(raw);
			}
			hash[key] = varr.back();
		}

		first = false;
		pos = next;
	}

	CValue result(F_TAG_HASH, 0/*dmy*/);
	CValueHash &rhash = result.hash();
	rhash[CValue(L"start")] = start;
	rhash[CValue(L"header")] = header;
	rhash[CValue(L"key")] = keys;
	rhash[CValue(L"value")] = values;
	rhash[CValue(L"rawvalue")] = rawvalues;
	rhash[CValue(L"body")] = body;

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FReadDataFile
 *  機能概要：  FREADJSON/FREADXML/FREADYAML/FREADTOML/FREADHTMLの本体
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FReadDataFile(CSF_FUNCPARAM &p, const yaya::char_t *fname, int fmt)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, fname, p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, fname, p.dicname, p.line);
		SetError(9);
		return CValue();
	}

	int charset = -1;
	if (p.arg.array_size() >= 2) {
		charset = GetCharset(p.arg.array()[1], fname, p.dicname, p.line);
		if (charset < 0) {
			return CValue();
		}
	}

	// FREADJSON(path, charset, key...) : charset の後ろは、取り出すキー
	CJsonPick pick;
	const CJsonPick *pickp = NULL;
	if (fmt == DATAFMT_JSON && p.arg.array_size() > 2) {
		if (!ReadJsonPick(p, 2, fname, pick)) {
			return CValue();
		}
		pickp = &pick;
	}

	yaya::string_t full_path = vm.basis().ToFullPath(p.arg.array()[0].s_value);

	FILE *pF = yaya::w_fopen(full_path.c_str(), L"rb");
	if (!pF) {
		vm.logger().Error(E_W, 25, yaya::string_t(fname) + L" : " + p.arg.array()[0].s_value, p.dicname, p.line);
		SetError(25);
		return CValue();
	}

	std::string bytes;
	char buf[32768];
	for (;;) {
		size_t readsize = fread(buf, 1, sizeof(buf), pF);
		if (readsize > 0) {
			// VC6のstd::stringは足りない分しか確保し直さず、大きなファイルで二乗の時間がかかる。容量は倍々にする
			if (bytes.capacity() < bytes.size() + readsize) {
				bytes.reserve((bytes.size() + readsize) * 2);
			}
			bytes.append(buf, readsize);
		}
		if (readsize < sizeof(buf)) {
			break;
		}
	}
	fclose(pF);

	if (charset < 0) {
		switch (fmt) {
		case DATAFMT_XML:
			charset = XmlDetectCharset(bytes);
			break;
		case DATAFMT_HTML:
			charset = HtmlDetectCharset(bytes);
			break;
		default:
			charset = CHARSET_UTF8;
			break;
		}
	}

	if (charset == CHARSET_UTF8 || charset == CHARSET_BINARY) {
		CutUtf8Bom(bytes);
		return ParseUtf8Data(p, fname, bytes, fmt, pickp);
	}

	// UTF-8以外はいったん内部文字列にしてからUTF-8にする
	yaya::string_t wstr;
	Ccct::MbcsToUcs2Buf(wstr, bytes, charset);

	char *utf8 = Ccct::Ucs2ToMbcs(wstr, CHARSET_UTF8);
	if (!utf8) {
		vm.logger().Error(E_W, 26, fname, p.dicname, p.line);
		SetError(26);
		return CValue();
	}
	std::string utf8str(utf8);
	free(utf8);

	return ParseUtf8Data(p, fname, utf8str, fmt, pickp);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ParseDataString
 *  機能概要：  PARSEJSON/PARSEXML/PARSEYAML/PARSETOML/PARSEHTMLの本体
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::ParseDataString(CSF_FUNCPARAM &p, const yaya::char_t *fname, int fmt)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, fname, p.dicname, p.line);
		SetError(8);
		return CValue();
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, fname, p.dicname, p.line);
		SetError(9);
		return CValue();
	}

	// PARSEJSON(str, key...) : str の後ろは、取り出すキー
	CJsonPick pick;
	const CJsonPick *pickp = NULL;
	if (fmt == DATAFMT_JSON && p.arg.array_size() > 1) {
		if (!ReadJsonPick(p, 1, fname, pick)) {
			return CValue();
		}
		pickp = &pick;
	}

	const yaya::string_t &str = p.arg.array()[0].s_value;
	yaya::string_t::size_type start = (!str.empty() && str[0] == 0xFEFF) ? 1 : 0; // BOM

	char *utf8 = Ccct::Ucs2ToMbcs(str.substr(start), CHARSET_UTF8);
	if (!utf8) {
		vm.logger().Error(E_W, 26, fname, p.dicname, p.line);
		SetError(26);
		return CValue();
	}
	std::string utf8str(utf8);
	free(utf8);

	return ParseUtf8Data(p, fname, utf8str, fmt, pickp);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ParseUtf8Data
 *  機能概要：  UTF-8のJSON/XML/YAML/TOML/HTMLを解析します　失敗時は警告を出して空値を返します
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::ParseUtf8Data(CSF_FUNCPARAM &p, const yaya::char_t *fname, const std::string &utf8, int fmt, const CJsonPick *pick)
{
	CValue result;
	yaya::string_t errstr;
	bool ok;

	switch (fmt) {
	case DATAFMT_XML:
		ok = XmlToValue(utf8, result, errstr);
		break;
	case DATAFMT_YAML:
		ok = YamlToValue(utf8, result, errstr);
		break;
	case DATAFMT_TOML:
		ok = TomlToValue(utf8, result, errstr);
		break;
	case DATAFMT_HTML:
		ok = HtmlToValue(utf8, result, errstr);
		break;
	default:
		ok = JsonToValue(utf8, result, pick);
		break;
	}

	if (!ok) {
		if (errstr.empty()) {
			vm.logger().Error(E_W, 26, fname, p.dicname, p.line);
		}
		else {
			vm.logger().Error(E_W, 26, yaya::string_t(fname) + L" : " + errstr, p.dicname, p.line);
		}
		SetError(26);
		return CValue();
	}

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FWRITEJSON
 *  機能概要：  値をJSONにしてファイルに書き込みます（上書き）
 *
 *  FWRITEJSON(path,value[,charset[,pretty]])　charset省略時はUTF-8、pretty省略時は1（整形する）
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FWRITEJSON(CSF_FUNCPARAM &p)
{
	return FWriteDataFile(p, L"FWRITEJSON", DATAFMT_JSON);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FWRITEXML
 *  機能概要：  要素のハッシュをXMLにしてファイルに書き込みます（上書き）
 *
 *  FWRITEXML(path,value[,charset[,pretty]])　charset省略時はUTF-8、pretty省略時は1（整形する）
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FWRITEXML(CSF_FUNCPARAM &p)
{
	return FWriteDataFile(p, L"FWRITEXML", DATAFMT_XML);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::DUMPJSON
 *  機能概要：  値をJSONの文字列にします
 *
 *  DUMPJSON(value[,pretty])　pretty省略時は0（1行にする）
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::DUMPJSON(CSF_FUNCPARAM &p)
{
	return DumpData(p, L"DUMPJSON", DATAFMT_JSON);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::DUMPXML
 *  機能概要：  要素のハッシュをXMLの文字列にします（XML宣言付き）
 *
 *  DUMPXML(value[,pretty])　pretty省略時は0（1行にする）
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::DUMPXML(CSF_FUNCPARAM &p)
{
	return DumpData(p, L"DUMPXML", DATAFMT_XML);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FREADYAML
 *  機能概要：  YAMLファイルを丸ごと読み込み、ハッシュ・配列等の値にします
 *
 *  FREADYAML(path[,charset])　charset省略時はUTF-8
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FREADYAML(CSF_FUNCPARAM &p)
{
	return FReadDataFile(p, L"FREADYAML", DATAFMT_YAML);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FREADTOML
 *  機能概要：  TOMLファイルを丸ごと読み込み、ハッシュにします
 *
 *  FREADTOML(path[,charset])　charset省略時はUTF-8
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FREADTOML(CSF_FUNCPARAM &p)
{
	return FReadDataFile(p, L"FREADTOML", DATAFMT_TOML);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::PARSEYAML
 *  機能概要：  YAML文字列を解析し、ハッシュ・配列等の値にします
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::PARSEYAML(CSF_FUNCPARAM &p)
{
	return ParseDataString(p, L"PARSEYAML", DATAFMT_YAML);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::PARSETOML
 *  機能概要：  TOML文字列を解析し、ハッシュにします
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::PARSETOML(CSF_FUNCPARAM &p)
{
	return ParseDataString(p, L"PARSETOML", DATAFMT_TOML);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FWRITEYAML
 *  機能概要：  値をYAMLにしてファイルに書き込みます（上書き）
 *
 *  FWRITEYAML(path,value[,charset[,pretty]])　charset省略時はUTF-8、pretty省略時は1（ブロック形式）
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FWRITEYAML(CSF_FUNCPARAM &p)
{
	return FWriteDataFile(p, L"FWRITEYAML", DATAFMT_YAML);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FWRITETOML
 *  機能概要：  ハッシュをTOMLにしてファイルに書き込みます（上書き）
 *
 *  FWRITETOML(path,value[,charset[,pretty]])　charset省略時はUTF-8、pretty省略時は1（[表]の見出しを使う）
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FWRITETOML(CSF_FUNCPARAM &p)
{
	return FWriteDataFile(p, L"FWRITETOML", DATAFMT_TOML);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::DUMPYAML
 *  機能概要：  値をYAMLの文字列にします
 *
 *  DUMPYAML(value[,pretty])　pretty省略時は1（ブロック形式）、0なら1行のフロー形式
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::DUMPYAML(CSF_FUNCPARAM &p)
{
	return DumpData(p, L"DUMPYAML", DATAFMT_YAML);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::DUMPTOML
 *  機能概要：  ハッシュをTOMLの文字列にします
 *
 *  DUMPTOML(value[,pretty])　pretty省略時は1（[表]の見出しを使う）、0なら最上位のキー1つにつき1行
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::DUMPTOML(CSF_FUNCPARAM &p)
{
	return DumpData(p, L"DUMPTOML", DATAFMT_TOML);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FREADHTML
 *  機能概要：  HTMLファイルを丸ごと読み込み、<html>要素をハッシュにします
 *
 *  FREADHTML(path[,charset])　charset省略時はBOMと<meta charset>から判定（無ければUTF-8）
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FREADHTML(CSF_FUNCPARAM &p)
{
	return FReadDataFile(p, L"FREADHTML", DATAFMT_HTML);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::PARSEHTML
 *  機能概要：  HTML文字列を解析し、<html>要素をハッシュにします
 *
 *  PARSEHTML(str)
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::PARSEHTML(CSF_FUNCPARAM &p)
{
	return ParseDataString(p, L"PARSEHTML", DATAFMT_HTML);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::FWriteDataFile
 *  機能概要：  FWRITEJSON/FWRITEXML/FWRITEYAML/FWRITETOMLの本体
 *
 *  返値　　：　成功時1　失敗時0
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::FWriteDataFile(CSF_FUNCPARAM &p, const yaya::char_t *fname, int fmt)
{
	if (p.valuearg.size() < 2) {
		vm.logger().Error(E_W, 8, fname, p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.valuearg[0].IsString()) {
		vm.logger().Error(E_W, 9, fname, p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	// charsetは空文字・空値なら省略扱い
	int charset = CHARSET_UTF8;
	if (p.valuearg.size() >= 3 && !p.valuearg[2].IsVoid() && !(p.valuearg[2].IsStringReal() && p.valuearg[2].s_value.empty())) {
		charset = GetCharset(p.valuearg[2], fname, p.dicname, p.line);
		if (charset < 0) {
			return CValue(0);
		}
	}
	if (charset == CHARSET_BINARY) {
		charset = CHARSET_UTF8;
	}

	bool pretty = true;
	if (p.valuearg.size() >= 4) {
		pretty = p.valuearg[3].GetValueInt() != 0;
	}

	yaya::string_t out;
	if (!ValueToData(p, fname, p.valuearg[1], charset, pretty, fmt, out)) {
		return CValue(0);
	}
	if (pretty && (out.empty() || out[out.size() - 1] != L'\n')) {
		out += L'\n';
	}

	char *bytes = Ccct::Ucs2ToMbcs(out, charset);
	if (!bytes) {
		vm.logger().Error(E_W, 27, fname, p.dicname, p.line);
		SetError(27);
		return CValue(0);
	}

	// 表せない文字はValueToDataでエスケープしてあるので、読み戻して元に戻らなければ変換の失敗とする
	if (charset != CHARSET_UTF8) {
		yaya::string_t back;
		if (!Ccct::MbcsToUcs2Buf(back, bytes, charset) || back != out) {
			free(bytes);
			vm.logger().Error(E_W, 27, fname, p.dicname, p.line);
			SetError(27);
			return CValue(0);
		}
	}

	yaya::string_t full_path = vm.basis().ToFullPath(p.valuearg[0].s_value);

	FILE *pF = yaya::w_fopen(full_path.c_str(), L"wb");
	if (!pF) {
		free(bytes);
		vm.logger().Error(E_W, 25, yaya::string_t(fname) + L" : " + p.valuearg[0].s_value, p.dicname, p.line);
		SetError(25);
		return CValue(0);
	}

	size_t len = strlen(bytes);
	size_t written = fwrite(bytes, 1, len, pF);
	fclose(pF);
	free(bytes);

	if (written != len) {
		vm.logger().Error(E_W, 13, fname, p.dicname, p.line);
		SetError(13);
		return CValue(0);
	}

	return CValue(1);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::DumpData
 *  機能概要：  DUMPJSON/DUMPXML/DUMPYAML/DUMPTOMLの本体
 *
 *  prettyの既定はJSON/XMLが0（1行）、YAML/TOMLが1（整形）
 *  返値　　：　成功時は文字列　失敗時は空文字列
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::DumpData(CSF_FUNCPARAM &p, const yaya::char_t *fname, int fmt)
{
	if (p.valuearg.empty()) {
		vm.logger().Error(E_W, 8, fname, p.dicname, p.line);
		SetError(8);
		return CValue(L"");
	}

	bool pretty = (fmt == DATAFMT_YAML || fmt == DATAFMT_TOML);
	if (p.valuearg.size() >= 2) {
		pretty = p.valuearg[1].GetValueInt() != 0;
	}

	yaya::string_t out;
	if (!ValueToData(p, fname, p.valuearg[0], CHARSET_UTF8, pretty, fmt, out)) {
		return CValue(L"");
	}

	return CValue(out);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::ValueToData
 *  機能概要：  値をJSON/XML/YAML/TOMLの文字列にします　XMLの宣言にはcharsetの名前を書きます
 *
 *  charsetで表せない文字は、それぞれの形式のエスケープ（JSONは\uXXXX、XMLは&#xXXXX;、
 *  YAML/TOMLは"..."の中の\uXXXX）で書きます
 *  返値　　：　成功時true　失敗時は警告を出してfalse
 * -----------------------------------------------------------------------
 */
bool	CSystemFunction::ValueToData(CSF_FUNCPARAM &p, const yaya::char_t *fname, const CValue &value, int charset, bool pretty, int fmt, yaya::string_t &out)
{
	yaya::string_t errstr;
	bool ok = true;

	CCharsetEncodable encodable(charset);
	const CCharsetEncodable *enc = (charset == CHARSET_UTF8) ? NULL : &encodable;

	switch (fmt) {
	case DATAFMT_XML:
		ok = ValueToXml(value, XmlCharsetName(charset), pretty, out, errstr, enc);
		break;
	case DATAFMT_YAML:
		ValueToYaml(value, pretty, out, enc);
		break;
	case DATAFMT_TOML:
		ok = ValueToToml(value, pretty, out, errstr, enc);
		break;
	default:
		ValueToJson(value, pretty, out, enc);
		break;
	}

	if (!ok) {
		vm.logger().Error(E_W, 27, yaya::string_t(fname) + L" : " + errstr, p.dicname, p.line);
		SetError(27);
		return false;
	}
	return true;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::LICENSE
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::LICENSE(CSF_FUNCPARAM &p)
{
	CValue v(F_TAG_ARRAY, 0/*dmy*/);

	v.array().emplace_back(yaya::string_t(aya_name) + aya_version);
	v.array().emplace_back(yaya::string_t(L"Copyright (C) 2007 - 2013, ") + aya_author);
	v.array().emplace_back(L"All rights reserved.");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"Redistribution and use in source and binary forms, with or without");
	v.array().emplace_back(L"modification, are permitted provided that the following conditions");
	v.array().emplace_back(L"are met:");
	v.array().emplace_back(L"");
	v.array().emplace_back(L" 1. Redistributions of source code must retain the above copyright");
	v.array().emplace_back(L"    notice, this list of conditions and the following disclaimer.");
	v.array().emplace_back(L"");
	v.array().emplace_back(L" 2. Redistributions in binary form must reproduce the above copyright");
	v.array().emplace_back(L"    notice, this list of conditions and the following disclaimer in the");
	v.array().emplace_back(L"    documentation and/or other materials provided with the distribution.");
	v.array().emplace_back(L"");
	v.array().emplace_back(L" 3. The names of its contributors may not be used to endorse or promote ");
	v.array().emplace_back(L"    products derived from this software without specific prior written ");
	v.array().emplace_back(L"    permission.");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS");
	v.array().emplace_back(L"\"AS IS\" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT");
	v.array().emplace_back(L"LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR");
	v.array().emplace_back(L"A PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR");
	v.array().emplace_back(L"CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,");
	v.array().emplace_back(L"EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,");
	v.array().emplace_back(L"PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR");
	v.array().emplace_back(L"PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF");
	v.array().emplace_back(L"LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING");
	v.array().emplace_back(L"NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS");
	v.array().emplace_back(L"SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.");
	v.array().emplace_back(L"");

	v.array().emplace_back(L"---MT19937---");
	v.array().emplace_back(L"Copyright (C) 1997 - 2002, Makoto Matsumoto and Takuji Nishimura,");
	v.array().emplace_back(L"All rights reserved.");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"Redistribution and use in source and binary forms, with or without");
	v.array().emplace_back(L"modification, are permitted provided that the following conditions");
	v.array().emplace_back(L"are met:");
	v.array().emplace_back(L"");
	v.array().emplace_back(L" 1. Redistributions of source code must retain the above copyright");
	v.array().emplace_back(L"    notice, this list of conditions and the following disclaimer.");
	v.array().emplace_back(L"");
	v.array().emplace_back(L" 2. Redistributions in binary form must reproduce the above copyright");
	v.array().emplace_back(L"    notice, this list of conditions and the following disclaimer in the");
	v.array().emplace_back(L"    documentation and/or other materials provided with the distribution.");
	v.array().emplace_back(L"");
	v.array().emplace_back(L" 3. The names of its contributors may not be used to endorse or promote ");
	v.array().emplace_back(L"    products derived from this software without specific prior written ");
	v.array().emplace_back(L"    permission.");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS");
	v.array().emplace_back(L"\"AS IS\" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT");
	v.array().emplace_back(L"LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR");
	v.array().emplace_back(L"A PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR");
	v.array().emplace_back(L"CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,");
	v.array().emplace_back(L"EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,");
	v.array().emplace_back(L"PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR");
	v.array().emplace_back(L"PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF");
	v.array().emplace_back(L"LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING");
	v.array().emplace_back(L"NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS");
	v.array().emplace_back(L"SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.");
	v.array().emplace_back(L"");

	v.array().emplace_back(L"---parson---");
	v.array().emplace_back(L"MIT License");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"Copyright (c) 2012 - 2026 Krzysztof Gabis");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"Permission is hereby granted, free of charge, to any person obtaining a copy");
	v.array().emplace_back(L"of this software and associated documentation files (the \"Software\"), to deal");
	v.array().emplace_back(L"in the Software without restriction, including without limitation the rights");
	v.array().emplace_back(L"to use, copy, modify, merge, publish, distribute, sublicense, and/or sell");
	v.array().emplace_back(L"copies of the Software, and to permit persons to whom the Software is");
	v.array().emplace_back(L"furnished to do so, subject to the following conditions:");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"The above copyright notice and this permission notice shall be included in");
	v.array().emplace_back(L"all copies or substantial portions of the Software.");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"THE SOFTWARE IS PROVIDED \"AS IS\", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR");
	v.array().emplace_back(L"IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,");
	v.array().emplace_back(L"FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE");
	v.array().emplace_back(L"AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER");
	v.array().emplace_back(L"LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,");
	v.array().emplace_back(L"OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN");
	v.array().emplace_back(L"THE SOFTWARE.");
	v.array().emplace_back(L"");

	v.array().emplace_back(L"---TinyXML-2---");
	v.array().emplace_back(L"Original code by Lee Thomason (www.grinninglizard.com)");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"This software is provided 'as-is', without any express or implied");
	v.array().emplace_back(L"warranty. In no event will the authors be held liable for any");
	v.array().emplace_back(L"damages arising from the use of this software.");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"Permission is granted to anyone to use this software for any");
	v.array().emplace_back(L"purpose, including commercial applications, and to alter it and");
	v.array().emplace_back(L"redistribute it freely, subject to the following restrictions:");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"1. The origin of this software must not be misrepresented; you must");
	v.array().emplace_back(L"not claim that you wrote the original software. If you use this");
	v.array().emplace_back(L"software in a product, an acknowledgment in the product documentation");
	v.array().emplace_back(L"would be appreciated but is not required.");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"2. Altered source versions must be plainly marked as such, and");
	v.array().emplace_back(L"must not be misrepresented as being the original software.");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"3. This notice may not be removed or altered from any source");
	v.array().emplace_back(L"distribution.");
	v.array().emplace_back(L"");

	v.array().emplace_back(L"---Gumbo---");
	v.array().emplace_back(L"Copyright 2010 Google Inc. All Rights Reserved.");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"Licensed under the Apache License, Version 2.0 (the \"License\");");
	v.array().emplace_back(L"you may not use this file except in compliance with the License.");
	v.array().emplace_back(L"You may obtain a copy of the License at");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"    http://www.apache.org/licenses/LICENSE-2.0");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"Unless required by applicable law or agreed to in writing, software");
	v.array().emplace_back(L"distributed under the License is distributed on an \"AS IS\" BASIS,");
	v.array().emplace_back(L"WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.");
	v.array().emplace_back(L"See the License for the specific language governing permissions and");
	v.array().emplace_back(L"limitations under the License.");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"Gumbo contains the UTF-8 decoder below.");
	v.array().emplace_back(L"Copyright (c) 2008-2009 Bjoern Hoehrmann <bjoern@hoehrmann.de>");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"Permission is hereby granted, free of charge, to any person obtaining a copy");
	v.array().emplace_back(L"of this software and associated documentation files (the \"Software\"), to deal");
	v.array().emplace_back(L"in the Software without restriction, including without limitation the rights");
	v.array().emplace_back(L"to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies");
	v.array().emplace_back(L"of the Software, and to permit persons to whom the Software is furnished to do");
	v.array().emplace_back(L"so, subject to the following conditions:");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"The above copyright notice and this permission notice shall be included in");
	v.array().emplace_back(L"all copies or substantial portions of the Software.");
	v.array().emplace_back(L"");

	v.array().emplace_back(L"---SQLite---");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"SQLite is in the public domain.");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"The author disclaims copyright to this source code.  In place of");
	v.array().emplace_back(L"a legal notice, here is a blessing:");
	v.array().emplace_back(L"");
	v.array().emplace_back(L"   May you do good and not evil.");
	v.array().emplace_back(L"   May you find forgiveness for yourself and forgive others.");
	v.array().emplace_back(L"   May you share freely, never taking more than you give.");
	v.array().emplace_back(L"");

	return v;
}

/* -----------------------------------------------------------------------
 *  LINT.* 用ヘルパ
 * -----------------------------------------------------------------------
 */
// 代入演算子のserialから代入先の変数セル位置を求める（代入でなければ-1）
// 配列要素への代入は直前の変数本体を返す（CFunction::Subst と同じ規則）
static ptrdiff_t LintGetLetTargetCellIndex(const CStatement &st, const CSerial &se)
{
	if ( ! F_TAG_ISLET(st.cell()[se.tindex].value_GetType()) || se.index.empty() ) {
		return -1;
	}
	size_t idx = se.index[0];
	if ( st.cell()[idx].value_GetType() == F_TAG_ARRAYORDER ) {
		if ( idx == 0 ) {
			return -1;
		}
		--idx;
	}
	return ptrdiff_t(idx);
}

// foreach _list ; _v（または _k, _v）の変数側ステートメント（代入先変数のみ）か
// 代入先の変数は偶数番目のセル（0, 2）にある
static bool LintIsForeachVarStatement(const std::vector<CStatement> &statement, std::vector<CStatement>::const_iterator s)
{
	if ( s == statement.begin() || (s - 1)->type != ST_FOREACH ) {
		return false;
	}
	return s->cell_size() == 1 || (s->cell_size() == 3 && s->cell()[1].value_GetType() == F_TAG_COMMA);
}

// case構文が内部で生成するローカル変数か
static bool LintIsInternalLocalVarName(const yaya::string_t &name)
{
	return ::wcsncmp(PREFIX_CASE_VAR, name.c_str(), PREFIX_CASE_VAR_SIZE) == 0;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::LINT.GetFuncUsedBy
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::LINT_GetFuncUsedBy(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"LINT.GetFuncUsedBy", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"LINT.GetFuncUsedBy", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	ptrdiff_t index = vm.function_exec().GetFunctionIndexFromName(p.arg.array()[0].s_value);
	if ( index < 0 ) {
		vm.logger().Error(E_W, 12, L"LINT.GetFuncUsedBy", p.dicname, p.line);
		SetError(12);
		return CValue(-1);
	}

	CValue result(F_TAG_ARRAY, 0/*dmy*/);
	const CFunction *it = &vm.function_exec().func[size_t(index)];
	std::set<yaya::string_t> name_set;

	for ( std::vector<CStatement>::const_iterator s = it->statement.begin() ; s != it->statement.end() ; ++s ) {
		for ( std::vector<CCell>::const_iterator c = s->cell().begin() ; c != s->cell().end() ; ++c ) {
			if (F_TAG_ISFUNC(c->value_GetType())) {
				name_set.insert(c->get_name());
			}
		}
	}

	std::copy(name_set.begin(), name_set.end(), std::back_inserter(result.array()));
	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::LINT.GetUserDefFuncUsedBy
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::LINT_GetUserDefFuncUsedBy(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"LINT.GetUserDefFuncUsedBy", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"LINT.GetUserDefFuncUsedBy", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	ptrdiff_t index = vm.function_exec().GetFunctionIndexFromName(p.arg.array()[0].s_value);
	if ( index < 0 ) {
		vm.logger().Error(E_W, 12, L"LINT.GetUserDefFuncUsedBy", p.dicname, p.line);
		SetError(12);
		return CValue(-1);
	}

	CValue result(F_TAG_ARRAY, 0/*dmy*/);
	const CFunction *it = &vm.function_exec().func[size_t(index)];
	std::set<yaya::string_t> name_set;

	for ( std::vector<CStatement>::const_iterator s = it->statement.begin() ; s != it->statement.end() ; ++s ) {
		for ( std::vector<CCell>::const_iterator c = s->cell().begin() ; c != s->cell().end() ; ++c ) {
			if ( c->value_GetType() == F_TAG_USERFUNC ) {
				name_set.insert(c->get_name());
			}
		}
	}

	std::copy(name_set.begin(), name_set.end(), std::back_inserter(result.array()));
	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::LINT.GetGlobalVarUsedBy
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::LINT_GetGlobalVarUsedBy(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"LINT.GetGlobalVarUsedBy", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"LINT.GetGlobalVarUsedBy", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	ptrdiff_t index = vm.function_exec().GetFunctionIndexFromName(p.arg.array()[0].s_value);
	if ( index < 0 ) {
		vm.logger().Error(E_W, 12, L"LINT.GetGlobalVarUsedBy", p.dicname, p.line);
		SetError(12);
		return CValue(-1);
	}

	CValue result(F_TAG_ARRAY, 0/*dmy*/);
	const CFunction *it = &vm.function_exec().func[size_t(index)];
	std::set<yaya::string_t> name_set;

	for ( std::vector<CStatement>::const_iterator s = it->statement.begin() ; s != it->statement.end() ; ++s ) {
		for ( std::vector<CCell>::const_iterator c = s->cell().begin() ; c != s->cell().end() ; ++c ) {
			if ( c->value_GetType() == F_TAG_VARIABLE) {
				name_set.insert(c->get_name());
			}
		}
	}

	std::copy(name_set.begin(), name_set.end(), std::back_inserter(result.array()));
	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::LINT.GetLocalVarUsedBy
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::LINT_GetLocalVarUsedBy(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"LINT.GetLocalVarUsedBy", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"LINT.GetLocalVarUsedBy", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	ptrdiff_t index = vm.function_exec().GetFunctionIndexFromName(p.arg.array()[0].s_value);
	if ( index < 0 ) {
		vm.logger().Error(E_W, 12, L"LINT.GetLocalVarUsedBy", p.dicname, p.line);
		SetError(12);
		return CValue(-1);
	}

	CValue result(F_TAG_ARRAY, 0/*dmy*/);
	const CFunction *it = &vm.function_exec().func[size_t(index)];
	CValueArray& array = result.array();
	size_t value_count = 0;

	for ( std::vector<CStatement>::const_iterator s = it->statement.begin() ; s != it->statement.end() ; ++s ) {
		if(s->type==ST_OPEN) {
			array.emplace_back(L"{");
		}
		else if(s->type==ST_CLOSE) {
			array.emplace_back(L"}");
		}
		else {
			// 代入は右辺の評価後に行われるので、代入先は同一ステートメント内の最後に並べる
			const std::vector<CCell> &cells = s->cell();
			std::vector<bool> is_let_target(cells.size(), false);
			for ( std::vector<CSerial>::const_iterator se = s->serial().begin() ; se != s->serial().end() ; ++se ) {
				ptrdiff_t t = LintGetLetTargetCellIndex(*s, *se);
				if ( t >= 0 ) {
					is_let_target[size_t(t)] = true;
				}
			}
			if ( LintIsForeachVarStatement(it->statement, s) ) {
				for ( size_t c = 0 ; c < cells.size() ; c += 2 ) {
					is_let_target[c] = true;
				}
			}

			for ( int pass = 0 ; pass < 2 ; ++pass ) {
				for ( size_t i = 0 ; i < cells.size() ; ++i ) {
					if ( is_let_target[i] != (pass == 1) ) {
						continue;
					}
					if ( cells[i].value_GetType() == F_TAG_LOCALVARIABLE && ! LintIsInternalLocalVarName(cells[i].get_name()) ) {
						array.emplace_back(cells[i].get_name());
						++value_count;
					}
				}
			}
		}
	}

	if ( value_count == 0 ) {
		//no local variable detected. clear all and return empty array.
		array.clear();
	}

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::LINT.GetGlobalVarLetted
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::LINT_GetGlobalVarLetted(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"LINT.GetGlobalVarLetted", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"LINT.GetGlobalVarLetted", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	ptrdiff_t index = vm.function_exec().GetFunctionIndexFromName(p.arg.array()[0].s_value);
	if ( index < 0 ) {
		vm.logger().Error(E_W, 12, L"LINT.GetGlobalVarLetted", p.dicname, p.line);
		SetError(12);
		return CValue(-1);
	}

	CValue result(F_TAG_ARRAY, 0/*dmy*/);
	const CFunction *it = &vm.function_exec().func[size_t(index)];
	std::set<yaya::string_t> name_set;

	for ( std::vector<CStatement>::const_iterator s = it->statement.begin() ; s != it->statement.end() ; ++s ) {
		if ( LintIsForeachVarStatement(it->statement, s) ) {
			for ( size_t c = 0 ; c < s->cell_size() ; c += 2 ) {
				const CCell &v_cell = s->cell()[c];
				if ( v_cell.value_GetType() == F_TAG_VARIABLE ) {
					name_set.insert(vm.variable().GetName(v_cell.index));
				}
			}
			continue;
		}
		for ( std::vector<CSerial>::const_iterator se = s->serial().begin() ; se != s->serial().end() ; ++se ) {
			ptrdiff_t t = LintGetLetTargetCellIndex(*s, *se);
			if ( t < 0 ) {
				continue;
			}
			const CCell &sid_0_cell = s->cell()[size_t(t)];
			if ( sid_0_cell.value_GetType() == F_TAG_VARIABLE ) {
				name_set.insert(vm.variable().GetName(sid_0_cell.index));
			}
		}
	}

	std::copy(name_set.begin(), name_set.end(), std::back_inserter(result.array()));
	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::LINT.GetLocalVarLetted
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::LINT_GetLocalVarLetted(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"LINT.GetLocalVarLetted", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"LINT.GetLocalVarLetted", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	ptrdiff_t index = vm.function_exec().GetFunctionIndexFromName(p.arg.array()[0].s_value);
	if ( index < 0 ) {
		vm.logger().Error(E_W, 12, L"LINT.GetLocalVarLetted", p.dicname, p.line);
		SetError(12);
		return CValue(-1);
	}

	CValue result(F_TAG_ARRAY, 0/*dmy*/);
	const CFunction *it = &vm.function_exec().func[size_t(index)];
	CValueArray& array = result.array();
	size_t value_count = 0;

	for ( std::vector<CStatement>::const_iterator s = it->statement.begin() ; s != it->statement.end() ; ++s ) {
		if (s->type == ST_OPEN) {
			array.emplace_back(L"{");
		}
		else if (s->type == ST_CLOSE) {
			array.emplace_back(L"}");
		}
		else if ( LintIsForeachVarStatement(it->statement, s) ) {
			for ( size_t c = 0 ; c < s->cell_size() ; c += 2 ) {
				const CCell &v_cell = s->cell()[c];
				if ( v_cell.value_GetType() == F_TAG_LOCALVARIABLE ) {
					array.emplace_back(v_cell.get_name());
					++value_count;
				}
			}
		}
		else {
			for ( std::vector<CSerial>::const_iterator se = s->serial().begin() ; se != s->serial().end() ; ++se ) {
				ptrdiff_t t = LintGetLetTargetCellIndex(*s, *se);
				if ( t < 0 ) {
					continue;
				}
				const CCell &sid_0_cell = s->cell()[size_t(t)];
				if ( sid_0_cell.value_GetType() == F_TAG_LOCALVARIABLE && ! LintIsInternalLocalVarName(sid_0_cell.get_name()) ) {
					array.emplace_back(sid_0_cell.get_name());
					++value_count;
				}
			}
		}
	}

	if ( value_count == 0 ) {
		//no local variable detected. clear all and return empty array.
		array.clear();
	}

	return result;
}

/* -----------------------------------------------------------------------
 *  LINT.GetVarRefs 用ヘルパ
 * -----------------------------------------------------------------------
 */
// case構文の内部変数セルを含むか（whenから変換されたif/elseifの判定用）
static bool LintHasCaseVarCell(const CStatement &st)
{
	for ( std::vector<CCell>::const_iterator c = st.cell().begin() ; c != st.cell().end() ; ++c ) {
		if ( c->value_GetType() == F_TAG_LOCALVARIABLE && LintIsInternalLocalVarName(c->get_name()) ) {
			return true;
		}
	}
	return false;
}

// case構文が変換された「内部変数 = 式」のステートメントか
static bool LintIsCaseSubst(const CStatement &st)
{
	return st.type == ST_FORMULA_SUBST && st.cell_size() > 0 &&
		st.cell()[0].value_GetType() == F_TAG_LOCALVARIABLE && LintIsInternalLocalVarName(st.cell()[0].get_name());
}

// ステートメントの文脈名
static const yaya::char_t* LintGetStatementContext(const std::vector<CStatement> &statement, size_t i)
{
	// for a ; b ; c と foreach a ; b は複数のステートメントに分割されている
	if ( i >= 1 && statement[i - 1].type == ST_FOR ) {
		return L"for-cond";
	}
	if ( i >= 2 && statement[i - 2].type == ST_FOR ) {
		return L"for-step";
	}
	if ( i >= 1 && statement[i - 1].type == ST_FOREACH ) {
		return L"foreach-var";
	}

	const CStatement &st = statement[i];
	switch ( st.type ) {
	case ST_FORMULA_OUT_FORMULA:
		return L"output";
	case ST_FORMULA_SUBST:
		return LintIsCaseSubst(st) ? L"case" : L"subst";
	case ST_IF:
		return LintHasCaseVarCell(st) ? L"when" : L"if";
	case ST_ELSEIF:
		return LintHasCaseVarCell(st) ? L"when" : L"elseif";
	case ST_WHILE:
		return L"while";
	case ST_SWITCH:
		return L"switch";
	case ST_FOR:
		return L"for-init";
	case ST_FOREACH:
		return L"foreach";
	case ST_PARALLEL:
		return L"parallel";
	case ST_VOID:
		return L"void";
	case ST_RETURN_PARAM:
		return L"return";
	default:
		return L"";
	}
}

// ステートメントiの"{"が開くブロックの種別名
static const yaya::char_t* LintGetBlockType(const std::vector<CStatement> &statement, size_t i, const yaya::char_t *parent)
{
	if ( i == 0 ) {
		return L"function";
	}
	if ( i >= 3 && statement[i - 3].type == ST_FOR ) {
		return L"for";
	}
	if ( i >= 2 && statement[i - 2].type == ST_FOREACH ) {
		return L"foreach";
	}

	const CStatement &prev = statement[i - 1];
	switch ( prev.type ) {
	case ST_IF:
		return LintHasCaseVarCell(prev) ? L"when" : L"if";
	case ST_ELSEIF:
		return LintHasCaseVarCell(prev) ? L"when" : L"elseif";
	case ST_ELSE:
		// othersはelseに変換されているので、caseブロック直下かどうかで区別する
		return ( parent && ::wcscmp(parent, L"case") == 0 ) ? L"others" : L"else";
	case ST_WHILE:
		return L"while";
	case ST_SWITCH:
		return L"switch";
	case ST_FORMULA_SUBST:
		if ( LintIsCaseSubst(prev) ) {
			return L"case";
		}
		break;
	default:
		break;
	}
	return L"plain";
}

// kind,category,name,access,line,depth,context の1件を作る
static yaya::string_t LintMakeRef(const yaya::char_t *kind, const yaya::char_t *category, const yaya::string_t &name,
	const yaya::char_t *access, const yaya::string_t &line, size_t depth, const yaya::char_t *context)
{
	yaya::string_t r(kind);
	r += L',';
	r += category;
	r += L',';
	r += name;
	r += L',';
	r += access;
	r += L',';
	r += line;
	r += L',';
	r += yaya::ws_itoa(int(depth));
	r += L',';
	r += context;
	return r;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::LINT.GetVarRefs
 *
 *  関数内の変数・関数の出現とブロックの出入りを、1件ずつ
 *  "kind,category,name,access,line,depth,context" の文字列で返します
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::LINT_GetVarRefs(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"LINT.GetVarRefs", p.dicname, p.line);
		SetError(8);
		return CValue(-1);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"LINT.GetVarRefs", p.dicname, p.line);
		SetError(9);
		return CValue(-1);
	}

	ptrdiff_t index = vm.function_exec().GetFunctionIndexFromName(p.arg.array()[0].s_value);
	if ( index < 0 ) {
		vm.logger().Error(E_W, 12, L"LINT.GetVarRefs", p.dicname, p.line);
		SetError(12);
		return CValue(-1);
	}

	CValue result(F_TAG_ARRAY, 0/*dmy*/);
	const CFunction *it = &vm.function_exec().func[size_t(index)];
	const std::vector<CStatement> &statement = it->statement;
	CValueArray& array = result.array();
	std::vector<const yaya::char_t*> block_stack;
	const yaya::string_t empty_name;

	for ( size_t i = 0 ; i < statement.size() ; ++i ) {
		const CStatement &st = statement[i];
		const yaya::string_t line = yaya::ws_itoa(int(st.linecount));

		if ( st.type == ST_OPEN ) {
			const yaya::char_t *blocktype = LintGetBlockType(statement, i, block_stack.empty() ? NULL : block_stack.back());
			block_stack.push_back(blocktype);
			array.emplace_back(LintMakeRef(L"{", blocktype, empty_name, L"", line, block_stack.size(), L""));
			continue;
		}
		if ( st.type == ST_CLOSE ) {
			if ( ! block_stack.empty() ) {
				array.emplace_back(LintMakeRef(L"}", block_stack.back(), empty_name, L"", line, block_stack.size(), L""));
				block_stack.pop_back();
			}
			continue;
		}

		const std::vector<CCell> &cells = st.cell();
		if ( cells.empty() ) {
			continue;
		}

		const yaya::char_t *context = LintGetStatementContext(statement, i);

		// 代入先のセルを調べる（=は書き込みのみ、複合代入は読み書き）
		std::vector<const yaya::char_t*> access(cells.size(), (const yaya::char_t*)NULL);
		for ( std::vector<CSerial>::const_iterator se = st.serial().begin() ; se != st.serial().end() ; ++se ) {
			ptrdiff_t t = LintGetLetTargetCellIndex(st, *se);
			if ( t >= 0 ) {
				int optype = cells[se->tindex].value_GetType();
				access[size_t(t)] = ( optype == F_TAG_EQUAL || optype == F_TAG_EQUAL_D ) ? L"w" : L"rw";
			}
		}
		if ( LintIsForeachVarStatement(statement, statement.begin() + i) ) {
			for ( size_t c = 0 ; c < cells.size() ; c += 2 ) {
				access[c] = L"w";
			}
		}

		// 代入は右辺の評価後に行われるので、代入先は同一ステートメント内の最後に並べる
		for ( int pass = 0 ; pass < 2 ; ++pass ) {
			for ( size_t c = 0 ; c < cells.size() ; ++c ) {
				if ( (access[c] != NULL) != (pass == 1) ) {
					continue;
				}
				const CCell &cell = cells[c];
				const yaya::char_t *acc = access[c] ? access[c] : L"r";

				switch ( cell.value_GetType() ) {
				case F_TAG_LOCALVARIABLE:
					if ( ! LintIsInternalLocalVarName(cell.get_name()) ) {
						array.emplace_back(LintMakeRef(L"var", L"local", cell.get_name(), acc, line, block_stack.size(), context));
					}
					break;
				case F_TAG_VARIABLE:
					array.emplace_back(LintMakeRef(L"var", L"global", cell.get_name(), acc, line, block_stack.size(), context));
					break;
				case F_TAG_USERFUNC:
					array.emplace_back(LintMakeRef(L"func", L"user", cell.get_name(), L"call", line, block_stack.size(), context));
					break;
				case F_TAG_SYSFUNC:
					if ( cell.get_name().size() ) {
						array.emplace_back(LintMakeRef(L"func", L"system", cell.get_name(), L"call", line, block_stack.size(), context));
					}
					break;
				default:
					break;
				}
			}
		}
	}

	return result;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SqlDbName
 *  機能概要：  SQL*関数に渡されたパスから、データベースを識別する名前を得ます
 *
 *  ":memory:"（メモリ上のデータベース）はそのまま、それ以外はフルパスにする
 * -----------------------------------------------------------------------
 */
yaya::string_t	CSystemFunction::SqlDbName(const yaya::string_t &path)
{
	if ( path == L":memory:" ) {
		return path;
	}
	return vm.basis().ToFullPath(path);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SQLOPEN
 *  機能概要：  SQLiteのデータベースを開きます
 *
 *  SQLOPEN(path[,mode])　modeは "rwc"（省略時）/ "rw" / "r"
 *  返値　　：　成功時1　失敗時0　既に開いていれば2
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::SQLOPEN(CSF_FUNCPARAM &p)
{
	if (p.arg.array_size() < 1) {
		vm.logger().Error(E_W, 8, L"SQLOPEN", p.dicname, p.line);
		SetError(8);
		return CValue(0);
	}

	if (!p.arg.array()[0].IsString() ||
		(p.arg.array_size() >= 2 && !p.arg.array()[1].IsString())) {
		vm.logger().Error(E_W, 9, L"SQLOPEN", p.dicname, p.line);
		SetError(9);
		return CValue(0);
	}

	if (p.arg.array()[0].s_value.empty()) {
		vm.logger().Error(E_W, 10, L"SQLOPEN", p.dicname, p.line);
		SetError(10);
		return CValue(0);
	}

	yaya::string_t	mode;
	if (p.arg.array_size() >= 2) {
		mode = p.arg.array()[1].s_value;
	}

	yaya::string_t	errstr;
	int	result = vm.sqlite().Open(SqlDbName(p.arg.array()[0].s_value), mode, vm.basis().GetRootPath(), errstr);

	switch ( result ) {
	case SQLDB_OK:
		return CValue(1);
	case SQLDB_ALREADY_OPEN:
		return CValue(2);
	case SQLDB_BAD_MODE:
		vm.logger().Error(E_W, 12, L"SQLOPEN", p.dicname, p.line);
		SetError(12);
		return CValue(0);
	default:
		vm.logger().Error(E_W, 29, yaya::string_t(L"SQLOPEN : ") + errstr, p.dicname, p.line);
		SetError(29);
		return CValue(0);
	}
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SQLCLOSE
 *  機能概要：  SQLiteのデータベースを閉じます
 *
 *  SQLCLOSE(path)
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::SQLCLOSE(CSF_FUNCPARAM &p)
{
	if (!p.arg.array_size()) {
		vm.logger().Error(E_W, 8, L"SQLCLOSE", p.dicname, p.line);
		SetError(8);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (!p.arg.array()[0].IsString()) {
		vm.logger().Error(E_W, 9, L"SQLCLOSE", p.dicname, p.line);
		SetError(9);
		return CValue(F_TAG_NOP, 0/*dmy*/);
	}

	if (vm.sqlite().Close(SqlDbName(p.arg.array()[0].s_value)) != SQLDB_OK) {
		vm.logger().Error(E_W, 15, L"SQLCLOSE", p.dicname, p.line);
		SetError(15);
	}

	return CValue(F_TAG_NOP, 0/*dmy*/);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SQLEXEC
 *  機能概要：  SQLを実行します
 *
 *  SQLEXEC(path,sql[,param...])
 *  返値　　：　INSERT/UPDATE/DELETEで変更された行数　失敗時-1
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::SQLEXEC(CSF_FUNCPARAM &p)
{
	return SqlExecute(p, L"SQLEXEC", false);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SQLQUERY
 *  機能概要：  SQLを実行して結果の行を返します
 *
 *  SQLQUERY(path,sql[,param...])
 *  返値　　：　列名→値のハッシュの配列　失敗時は空（VOID）
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::SQLQUERY(CSF_FUNCPARAM &p)
{
	return SqlExecute(p, L"SQLQUERY", true);
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CSystemFunction::SqlExecute
 *  機能概要：  SQLEXEC/SQLQUERYの本体
 *
 *  3番目以降の引数がパラメータ（CSqliteDB::Executeを参照）
 * -----------------------------------------------------------------------
 */
CValue	CSystemFunction::SqlExecute(CSF_FUNCPARAM &p, const yaya::char_t *fname, bool query)
{
	CValue	fail = query ? CValue() : CValue(-1);

	if (p.arg.array_size() < 2) {
		vm.logger().Error(E_W, 8, fname, p.dicname, p.line);
		SetError(8);
		return fail;
	}

	if (!p.arg.array()[0].IsString() || !p.arg.array()[1].IsString()) {
		vm.logger().Error(E_W, 9, fname, p.dicname, p.line);
		SetError(9);
		return fail;
	}

	CValue	rows(F_TAG_ARRAY, 0/*dmy*/);
	yaya::int_t	changes = 0;
	size_t	nparam = 0;
	size_t	nvalue = 0;
	yaya::string_t	errstr;

	int	result = vm.sqlite().Execute(SqlDbName(p.arg.array()[0].s_value), p.arg.array()[1].s_value,
		p.arg.array(), 2, query ? &rows : NULL, changes, nparam, nvalue, errstr);

	switch ( result ) {
	case SQLDB_OK:
		// 値がパラメータより多い（配列の展開による書き間違いが多い）。実行はするが知らせる
		if ( nvalue > nparam ) {
			yaya::char_t	buf[64] = L"";
			yaya::snprintf(buf, 63, L" : parameters %u, values %u",
				static_cast<unsigned int>(nparam), static_cast<unsigned int>(nvalue));
			vm.logger().Error(E_W, 30, yaya::string_t(fname) + buf, p.dicname, p.line);
			SetError(30);
		}
		if ( query ) {
			return rows;
		}
		return CValue(changes);
	case SQLDB_NOT_OPEN:
		vm.logger().Error(E_W, 15, fname, p.dicname, p.line);
		SetError(15);
		return fail;
	case SQLDB_BAD_PARAM:
		vm.logger().Error(E_W, 9, fname, p.dicname, p.line);
		SetError(9);
		return fail;
	default:
		vm.logger().Error(E_W, 29, yaya::string_t(fname) + L" : " + errstr, p.dicname, p.line);
		SetError(29);
		return fail;
	}
}
