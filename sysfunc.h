// 
// AYA version 5
//
// システム関数を実行するクラス　CSystemFunction
// written by umeici. 2004
// 

#ifndef	SYSFUNCH
#define	SYSFUNCH

//----

#if defined(WIN32) || defined(_WIN32_WCE)
# include "stdafx.h"
#endif

#include <vector>

#include "uka_regexp/uka_regexp.h"

#include "globaldef.h"
#include "value.h"

class CJsonPick;

// macOS の <fcntl.h> は FREAD / FWRITE をマクロにするので、メンバ関数名に使えるよう外す
#ifdef FREAD
# undef FREAD
#endif
#ifdef FWRITE
# undef FWRITE
#endif

class CAyaVM;
class CCell;
class CLocalVariable;
class CFunction;

typedef const std::vector<CValue> CValueArgArray;

class CSF_FUNCPARAM;

//----

class	CSystemFunction;
class	CSystemFunctionInit;

// 正規表現系関数の処理結果の詳細（RE_GETSTR / RE_GETPOS / RE_GETLEN が返す配列）
// 一致のたびに配列の要素（部分文字列と CValue 3つ）を作ると、一致の多い大きな文字列で重い。
// 一致の位置と長さだけを記録し、元の文字列は記録した範囲だけを写しておき、配列は読まれたときに作る。
// 作った配列は次に結果が変わるまで取っておく（返した配列は共有されるので、作った後は書き換えない）
class CReResult
{
private:
	std::vector<int>	m_pos;		// 一致した位置（元の文字列の先頭から）
	std::vector<int>	m_len;		// 一致した長さ
	yaya::string_t		m_src;		// 元の文字列のうち、記録した範囲（m_base から）の写し
	int					m_base;		// m_src の先頭の、元の文字列での位置
	bool				m_committed;	// m_src が m_pos / m_len に追いついているか

	CValue	m_cache[3];				// 作った配列（文字列 / 位置 / 長さ）
	bool	m_cached[3];

	void	ResetCache(void) {
		for(int i = 0; i < 3; ++i) {
			if ( m_cached[i] ) { m_cache[i] = CValue(); m_cached[i] = false; }
		}
	}
	CValue	Build(int kind) const;

public:
	enum { KIND_STR = 0, KIND_POS = 1, KIND_LEN = 2 };

	CReResult(void) : m_base(0), m_committed(true) { m_cached[0] = m_cached[1] = m_cached[2] = false; }

	void	Clear(void) { m_pos.clear(); m_len.clear(); m_src.erase(); m_base = 0; m_committed = true; ResetCache(); }
	// 一致を1つ記録する。続けて Commit で元の文字列を渡すこと
	void	Add(int pos, int len) { m_pos.push_back(pos); m_len.push_back(len); m_committed = false; ResetCache(); }
	// Add で記録した位置の基準になる文字列から、記録した範囲を写す
	void	Commit(const yaya::string_t &src);

	size_t	size(void) const { return m_pos.size(); }
	int		pos(size_t i) const { return m_pos[i]; }
	int		len(size_t i) const { return m_len[i]; }

	CValue	Get(int kind);

	void	swap(CReResult &r) {
		m_pos.swap(r.m_pos);
		m_len.swap(r.m_len);
		m_src.swap(r.m_src);
		std::swap(m_base, r.m_base);
		std::swap(m_committed, r.m_committed);
		for(int i = 0; i < 3; ++i) {
			m_cache[i].swap(r.m_cache[i]);
			std::swap(m_cached[i], r.m_cached[i]);
		}
	}
};

// システム関数が「直前の呼び出し」について覚えている状態（GETLASTERROR、LSO、RE_GETSTRなど）
// ワーカースレッドと実行権を切り替えるとき、スレッドごとに持てるよう入れ替える（workthread.cpp）
class CSysFuncState
{
public:
	int		lasterror;
	yaya::int_t	lso;
	CReResult	re_result;
	int		re_option;

	CSysFuncState(void) : lasterror(0), lso(0), re_option(0) { }
};

typedef CValue (CSystemFunction::*SysFuncProc)(CSF_FUNCPARAM &p);

typedef struct CSF_FUNCTABLE
{
	SysFuncProc func;
	const yaya::char_t* name;
} CSF_FUNCTABLE;

class	CSystemFunction
{
private:
	CAyaVM &vm;

	protected:
	int		lasterror;					// 最期に発生したエラーの番号
	yaya::int_t	lso;					// LSOが返す値（選択が無いときは -1。符号なしにすると 32bit で 4294967295 になる）

	CReResult	re_result;				// 正規表現処理結果の詳細情報（一致した文字列・位置・長さ）

	int re_option; //正規表現オプション

	static const CSF_FUNCTABLE sysfunc[];

	friend CSystemFunctionInit;

private:
	CSystemFunction(void);

public:
	CSystemFunction(CAyaVM &vmr);

	static ptrdiff_t FindIndex(const yaya::string_t &str);
	static size_t FindIndexLongestMatch(const yaya::string_t &str,size_t max_len = 0);

	static const yaya::char_t* GetNameFromIndex(int idx);
	static size_t GetMaxNameLength(void);

	static size_t HistoryIndex(void);
	static const yaya::char_t* HistoryFunctionName(void);

	void	SetLso(yaya::int_t order) { lso = order; }

	// 直前の呼び出しの状態をsと入れ替える。実行権を持つスレッドが切り替わるたびに、出る側・入る側で呼ぶ
	void	SwapState(CSysFuncState &s) {
		std::swap(lasterror, s.lasterror);
		std::swap(lso, s.lso);
		re_result.swap(s.re_result);
		std::swap(re_option, s.re_option);
	}

	CValue	Execute(ptrdiff_t index, const CValue &arg, const std::vector<CCell *> &pcellarg,
				CValueArgArray &valuearg, CLocalVariable &lvar, int l, CFunction *thisfunc);

private:
	bool ProcessTranslateSyntax(std::vector<yaya::char_t> &array,yaya::string_t &str, const yaya::string_t &d, int l);

	CValue	ToLowerOrUpper(CSF_FUNCPARAM &p,const yaya::char_t *funcname,bool isUpper);

protected:
	CValue	TOINT(CSF_FUNCPARAM &p);
	CValue	TOREAL(CSF_FUNCPARAM &p);
	CValue	TOSTR(CSF_FUNCPARAM &p);
	CValue	TOAUTO(CSF_FUNCPARAM &p);
	CValue	TOAUTOEX(CSF_FUNCPARAM &p);

	CValue	GETTYPE(CSF_FUNCPARAM &p);
	CValue	GETTYPEEX(CSF_FUNCPARAM &p);

	CValue	ISFUNC(CSF_FUNCPARAM &p);
	CValue	ISVAR(CSF_FUNCPARAM &p);
	CValue	LOGGING(CSF_FUNCPARAM &p);
	CValue	GETERRORLOG(CSF_FUNCPARAM &p);
	CValue	CLEARERRORLOG(CSF_FUNCPARAM& p);
	CValue	LOADLIB(CSF_FUNCPARAM &p);
	CValue	UNLOADLIB(CSF_FUNCPARAM &p);
	CValue	REQUESTLIB(CSF_FUNCPARAM &p);
	CValue	CHARSETLIB(CSF_FUNCPARAM &p);
	CValue	RAND(CSF_FUNCPARAM &p);
	CValue	SRAND(CSF_FUNCPARAM &p);
	CValue	FLOOR(CSF_FUNCPARAM &p);
	CValue	CEIL(CSF_FUNCPARAM &p);
	CValue	ROUND(CSF_FUNCPARAM &p);

	CValue	SIN(CSF_FUNCPARAM &p);
	CValue	COS(CSF_FUNCPARAM &p);
	CValue	TAN(CSF_FUNCPARAM &p);
	CValue	ASIN(CSF_FUNCPARAM &p);
	CValue	ACOS(CSF_FUNCPARAM &p);
	CValue	ATAN(CSF_FUNCPARAM &p);
	CValue	SINH(CSF_FUNCPARAM &p);
	CValue	COSH(CSF_FUNCPARAM &p);
	CValue	TANH(CSF_FUNCPARAM &p);

	CValue	LOG(CSF_FUNCPARAM &p);
	CValue	LOG10(CSF_FUNCPARAM &p);
	CValue	POW(CSF_FUNCPARAM &p);
	CValue	SQRT(CSF_FUNCPARAM &p);
	CValue	STRSTR(CSF_FUNCPARAM &p);
	CValue	STRLEN(CSF_FUNCPARAM &p);
	CValue	REPLACE(CSF_FUNCPARAM &p);
	CValue	SUBSTR(CSF_FUNCPARAM &p);
	CValue	ERASE(CSF_FUNCPARAM &p);
	CValue	INSERT(CSF_FUNCPARAM &p);
	CValue	TOUPPER(CSF_FUNCPARAM &p);
	CValue	TOLOWER(CSF_FUNCPARAM &p);
	CValue	TOBINSTR(CSF_FUNCPARAM &p);
	CValue	TOHEXSTR(CSF_FUNCPARAM &p);
	CValue	BINSTRTOI(CSF_FUNCPARAM &p);
	CValue	HEXSTRTOI(CSF_FUNCPARAM &p);
	CValue	CUTSPACE(CSF_FUNCPARAM &p);
	CValue	CHR(CSF_FUNCPARAM &p);
	CValue	FOPEN(CSF_FUNCPARAM &p);
	CValue	FCLOSE(CSF_FUNCPARAM &p);
	CValue	FREAD(CSF_FUNCPARAM &p);
	CValue	FREADBIN(CSF_FUNCPARAM &p);
	CValue	FREADENCODE(CSF_FUNCPARAM &p);
	CValue	FWRITE(CSF_FUNCPARAM &p);
	CValue	FWRITE2(CSF_FUNCPARAM &p);
	CValue	FWRITEBIN(CSF_FUNCPARAM &p);
	CValue	FWRITEDECODE(CSF_FUNCPARAM &p);
	CValue	FCOPY(CSF_FUNCPARAM &p);
	CValue	FMOVE(CSF_FUNCPARAM &p);
	CValue	MKDIR(CSF_FUNCPARAM &p);
	CValue	RMDIR(CSF_FUNCPARAM &p);
	CValue	FDEL(CSF_FUNCPARAM &p);
	CValue	FRENAME(CSF_FUNCPARAM &p);
	CValue	FDIGEST(CSF_FUNCPARAM &p);
	CValue	STRDIGEST(CSF_FUNCPARAM& p);
	CValue	FSIZE(CSF_FUNCPARAM &p);
	CValue	FENUM(CSF_FUNCPARAM &p);
	CValue	FCHARSET(CSF_FUNCPARAM &p);
	// ARRAYSYZE winnt.h とマクロが被った。減点２。
	CValue	ArraySize(CSF_FUNCPARAM &p);
	CValue	SETDELIM(CSF_FUNCPARAM &p);
	CValue	ISEVALUABLE(CSF_FUNCPARAM &p);
	CValue	EVAL(CSF_FUNCPARAM &p);
	CValue	ERASEVAR(CSF_FUNCPARAM &p);
	CValue	GETTIME(CSF_FUNCPARAM &p);
	CValue	GETTIMEZONE(CSF_FUNCPARAM &p);
	CValue	GETSECCOUNT(CSF_FUNCPARAM &p);
	CValue	GETTICKCOUNT(CSF_FUNCPARAM &p);
	CValue	GETMEMINFO(CSF_FUNCPARAM &p);

	CValue	GETLASTERROR(CSF_FUNCPARAM &p);
	CValue	SETLASTERROR(CSF_FUNCPARAM &p);

	CValue  EmBeD_HiStOrY(CSF_FUNCPARAM &p);

	CValue	RE_SEARCH(CSF_FUNCPARAM &p);
	CValue	RE_MATCH(CSF_FUNCPARAM &p);
	CValue	RE_GREP(CSF_FUNCPARAM &p);
	CValue	RE_REPLACE(CSF_FUNCPARAM &p);
	CValue	RE_SPLIT(CSF_FUNCPARAM &p);
	CValue	RE_OPTION(CSF_FUNCPARAM &p);

	CValue	RE_GETSTR(CSF_FUNCPARAM &p);
	CValue	RE_GETPOS(CSF_FUNCPARAM &p);
	CValue	RE_GETLEN(CSF_FUNCPARAM &p);

	CValue	RE_ASEARCH(CSF_FUNCPARAM &p);
	CValue	RE_ASEARCHEX(CSF_FUNCPARAM &p);

	CValue	CHRCODE(CSF_FUNCPARAM &p);
	CValue	ISINTSTR(CSF_FUNCPARAM &p);
	CValue	ISREALSTR(CSF_FUNCPARAM &p);
	CValue	SPLITPATH(CSF_FUNCPARAM &p);

	CValue  IARRAY(CSF_FUNCPARAM &p);

	CValue	CVINT(CSF_FUNCPARAM &p);
	CValue	CVSTR(CSF_FUNCPARAM &p);
	CValue	CVREAL(CSF_FUNCPARAM &p);
	CValue	CVAUTO(CSF_FUNCPARAM &p);
	CValue	CVAUTOEX(CSF_FUNCPARAM &p);
	
	CValue	LETTONAME(CSF_FUNCPARAM &p);
	CValue	LSO(CSF_FUNCPARAM &p);
	CValue	STRFORM(CSF_FUNCPARAM &p);
	CValue	ANY(CSF_FUNCPARAM &p);

	CValue	SAVEVAR(CSF_FUNCPARAM &p);
	CValue	RESTOREVAR(CSF_FUNCPARAM &p);
	CValue	SERIALIZEVAR(CSF_FUNCPARAM &p);
	CValue	DESERIALIZEVAR(CSF_FUNCPARAM &p);

	CValue	THREADSTART(CSF_FUNCPARAM &p);
	CValue	THREADSTATE(CSF_FUNCPARAM &p);
	CValue	THREADSTOP(CSF_FUNCPARAM &p);
	CValue	THREADJOIN(CSF_FUNCPARAM &p);
	CValue	THREADRESULT(CSF_FUNCPARAM &p);
	CValue	THREADCLOSE(CSF_FUNCPARAM &p);

	CValue	GETSTRBYTES(CSF_FUNCPARAM &p);

	CValue	ASEARCH(CSF_FUNCPARAM &p);
	CValue	ASEARCHEX(CSF_FUNCPARAM &p);

	CValue	ASORT(CSF_FUNCPARAM &p);

	CValue	GETDELIM(CSF_FUNCPARAM &p);

	CValue	GETSETTING(CSF_FUNCPARAM &p);
	CValue	SETSETTING(CSF_FUNCPARAM &p);

	CValue	ARRAYDEDUP(CSF_FUNCPARAM& p);
	CValue	SPLIT(CSF_FUNCPARAM &p);

	CValue	SETTAMAHWND(CSF_FUNCPARAM &p);

	CValue	FATTRIB(CSF_FUNCPARAM &p);

	CValue	GETFUNCLIST(CSF_FUNCPARAM &p);
	CValue	GETSYSTEMFUNCLIST(CSF_FUNCPARAM &p);
	CValue	GETVARLIST(CSF_FUNCPARAM &p);
	CValue	GETCALLSTACK(CSF_FUNCPARAM &p);

	CValue	RE_REPLACEEX(CSF_FUNCPARAM &p);

	CValue	CHARSETLIBEX(CSF_FUNCPARAM &p);

	CValue	CHARSETTEXTTOID(CSF_FUNCPARAM &p);
	CValue	CHARSETIDTOTEXT(CSF_FUNCPARAM &p);

	CValue  BITWISE_AND(CSF_FUNCPARAM &p);
	CValue  BITWISE_OR(CSF_FUNCPARAM &p);
	CValue  BITWISE_XOR(CSF_FUNCPARAM &p);
	CValue  BITWISE_NOT(CSF_FUNCPARAM &p);
	CValue  BITWISE_SHIFT(CSF_FUNCPARAM &p);

	CValue  ZEN2HAN(CSF_FUNCPARAM &p);
	CValue  HAN2ZEN(CSF_FUNCPARAM &p);

	CValue	STRENCODE(CSF_FUNCPARAM &p);
	CValue	STRDECODE(CSF_FUNCPARAM &p);

	CValue	READFMO(CSF_FUNCPARAM &p);

	CValue	EXECUTE(CSF_FUNCPARAM &p);
	CValue	EXECUTE_WAIT(CSF_FUNCPARAM &p);
	CValue	EXECUTE_CAPTURE(CSF_FUNCPARAM &p);
	CValue	SLEEP(CSF_FUNCPARAM &p);
	CValue	GETENV(CSF_FUNCPARAM &p);

	CValue	DUMPVAR(CSF_FUNCPARAM &p);
	CValue	DIRECTSSTP(CSF_FUNCPARAM &p);
	CValue	TRANSLATE(CSF_FUNCPARAM &p);

	CValue	LICENSE(CSF_FUNCPARAM &p);

	CValue	FSEEK(CSF_FUNCPARAM &p);
	CValue	FTELL(CSF_FUNCPARAM &p);
	CValue	FSTATUS(CSF_FUNCPARAM &p);

	CValue	DICLOAD(CSF_FUNCPARAM &p);
	CValue	DICUNLOAD(CSF_FUNCPARAM &p);

	CValue UNDEFFUNC(CSF_FUNCPARAM &p);
	CValue APPEND_RUNTIME_DIC(CSF_FUNCPARAM &p);
	CValue UNDEFGLOBALDEFINE(CSF_FUNCPARAM &p);

	CValue ISGLOBALDEFINE(CSF_FUNCPARAM &p);
	CValue SETGLOBALDEFINE(CSF_FUNCPARAM &p);

	CValue	GETFUNCINFO(CSF_FUNCPARAM &p);
	CValue	PROCESSGLOBALDEFINE(CSF_FUNCPARAM &p);

	CValue	FUNCDECL_READ(CSF_FUNCPARAM& p);
	CValue	FUNCDECL_WRITE(CSF_FUNCPARAM& p);
	CValue	FUNCDECL_ERASE(CSF_FUNCPARAM& p);

	CValue	OUTPUTNUM(CSF_FUNCPARAM& p);

	//LINT
	CValue	LINT_GetFuncUsedBy(CSF_FUNCPARAM& p);
	CValue	LINT_GetUserDefFuncUsedBy(CSF_FUNCPARAM& p);
	CValue	LINT_GetGlobalVarUsedBy(CSF_FUNCPARAM& p);
	CValue	LINT_GetLocalVarUsedBy(CSF_FUNCPARAM& p);
	CValue	LINT_GetGlobalVarLetted(CSF_FUNCPARAM& p);
	CValue	LINT_GetLocalVarLetted(CSF_FUNCPARAM& p);
	CValue	LINT_GetVarRefs(CSF_FUNCPARAM& p);

	CValue	RE_SPLIT_CORE(const CValue &arg, CLocalVariable &lvar, const yaya::string_t &d, int l, const yaya::char_t *fncname, size_t num);

	CValue	IHASH(CSF_FUNCPARAM &p);
	CValue	HASH_KEYS(CSF_FUNCPARAM &p);
	CValue	HASH_VALUES(CSF_FUNCPARAM &p);
	CValue	HASH_SPLIT(CSF_FUNCPARAM &p);
	CValue	HASH_EXIST(CSF_FUNCPARAM &p);
	CValue	HASH_SIZE(CSF_FUNCPARAM &p);

	CValue	FREADJSON(CSF_FUNCPARAM &p);
	CValue	FREADJSONL(CSF_FUNCPARAM &p);
	CValue	FREADXML(CSF_FUNCPARAM &p);
	CValue	PARSEJSON(CSF_FUNCPARAM &p);
	CValue	PARSEXML(CSF_FUNCPARAM &p);
	CValue	PARSEHEADER(CSF_FUNCPARAM &p);

	CValue	FWRITEJSON(CSF_FUNCPARAM &p);
	CValue	FWRITEXML(CSF_FUNCPARAM &p);
	CValue	DUMPJSON(CSF_FUNCPARAM &p);
	CValue	DUMPXML(CSF_FUNCPARAM &p);

	CValue	FREADYAML(CSF_FUNCPARAM &p);
	CValue	FREADTOML(CSF_FUNCPARAM &p);
	CValue	PARSEYAML(CSF_FUNCPARAM &p);
	CValue	PARSETOML(CSF_FUNCPARAM &p);
	CValue	FWRITEYAML(CSF_FUNCPARAM &p);
	CValue	FWRITETOML(CSF_FUNCPARAM &p);
	CValue	DUMPYAML(CSF_FUNCPARAM &p);
	CValue	DUMPTOML(CSF_FUNCPARAM &p);

	CValue	FREADHTML(CSF_FUNCPARAM &p);
	CValue	PARSEHTML(CSF_FUNCPARAM &p);

	CValue	SQLOPEN(CSF_FUNCPARAM &p);
	CValue	SQLCLOSE(CSF_FUNCPARAM &p);
	CValue	SQLEXEC(CSF_FUNCPARAM &p);
	CValue	SQLQUERY(CSF_FUNCPARAM &p);

	// JSON/XML/YAML/TOML/HTMLの共通処理（fmtはDATAFMT_*。HTMLは読み込みのみ）
	CValue	FReadDataFile(CSF_FUNCPARAM &p, const yaya::char_t *fname, int fmt);
	CValue	ParseDataString(CSF_FUNCPARAM &p, const yaya::char_t *fname, int fmt);
	CValue	ParseUtf8Data(CSF_FUNCPARAM &p, const yaya::char_t *fname, const std::string &utf8, int fmt, const CJsonPick *pick = NULL);
	bool	ReadJsonPick(CSF_FUNCPARAM &p, size_t first, const yaya::char_t *fname, CJsonPick &pick);
	CValue	FWriteDataFile(CSF_FUNCPARAM &p, const yaya::char_t *fname, int fmt);
	CValue	DumpData(CSF_FUNCPARAM &p, const yaya::char_t *fname, int fmt);
	bool	ValueToData(CSF_FUNCPARAM &p, const yaya::char_t *fname, const CValue &value, int charset, bool pretty, int fmt, yaya::string_t &out);

	// SQLEXEC/SQLQUERYの共通処理（queryなら結果の行を返す）
	CValue	SqlExecute(CSF_FUNCPARAM &p, const yaya::char_t *fname, bool query);
	yaya::string_t	SqlDbName(const yaya::string_t &path);

	void	StoreReResultDetails(const yaya::string_t &str,const CRegexpContext &ctx);
	void	ClearReResultDetails(void);
	void	SetError(int code);

	int		GetCharset(const CValue &var,const wchar_t *fname, const yaya::string_t &d, int l);
};

//----

#endif
