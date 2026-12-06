// 
// AYA version 5
//
// 出力の選択を行なうクラス　CSelecter/CDuplEvInfo
// written by umeici. 2004
// 
// CSelecterは出力の選択を行ないます。
// CDuplEvInfoは重複回避を行ないます。
//

#ifndef	SELECTERH
#define	SELECTERH

//----

#if defined(WIN32) || defined(_WIN32_WCE)
# include "stdafx.h"
#endif

#include <vector>

#include "cell.h"
#include "value.h"
#include "variable.h"

//There's no reason to define it in enum anymore.
typedef unsigned int choicetype_t;

//alternative definitions for constexpr
static const choicetype_t CHOICETYPE_RANDOM_FLAG       = 0x0001U;
static const choicetype_t CHOICETYPE_SEQUENTIAL_FLAG   = 0x0002U;
static const choicetype_t CHOICETYPE_NONOVERLAP_FLAG   = 0x0004U;
static const choicetype_t CHOICETYPE_ARRAY_FLAG        = 0x0008U;
static const choicetype_t CHOICETYPE_PICKONE_FLAG      = 0x0100U;
static const choicetype_t CHOICETYPE_POOL_FLAG         = 0x0200U;
static const choicetype_t CHOICETYPE_MELT_FLAG         = 0x0400U;
static const choicetype_t CHOICETYPE_ALL_FLAG          = 0x1000U;
static const choicetype_t CHOICETYPE_LAST_FLAG         = 0x2000U;
static const choicetype_t CHOICETYPE_VOID_FLAG         = 0x4000U;

static const choicetype_t CHOICETYPE_SELECT_FILTER     = 0x00FFU;
static const choicetype_t CHOICETYPE_OUTPUT_FILTER     = 0xFF00U;
static const choicetype_t CHOICETYPE_SPECOUT_FILTER    = 0xF000U;

static const choicetype_t CHOICETYPE_VOID              = CHOICETYPE_VOID_FLAG;                                  /* no output */
static const choicetype_t CHOICETYPE_ALL               = CHOICETYPE_ALL_FLAG;                                   /* Sum all outputs as strings */
static const choicetype_t CHOICETYPE_LAST              = CHOICETYPE_LAST_FLAG;                                  /* return last var only */
static const choicetype_t CHOICETYPE_RANDOM            = CHOICETYPE_PICKONE_FLAG | CHOICETYPE_RANDOM_FLAG;      /* random pick one */
static const choicetype_t CHOICETYPE_NONOVERLAP        = CHOICETYPE_PICKONE_FLAG | CHOICETYPE_NONOVERLAP_FLAG;  /* random but not overlapped until the cycle ends */
static const choicetype_t CHOICETYPE_SEQUENTIAL        = CHOICETYPE_PICKONE_FLAG | CHOICETYPE_SEQUENTIAL_FLAG;  /* pick sequential */
static const choicetype_t CHOICETYPE_ARRAY             = CHOICETYPE_PICKONE_FLAG | CHOICETYPE_ARRAY_FLAG;       /* extract as array */
static const choicetype_t CHOICETYPE_POOL              = CHOICETYPE_POOL_FLAG    | CHOICETYPE_RANDOM_FLAG;      /* random, ignoring scope */
static const choicetype_t CHOICETYPE_POOL_ARRAY        = CHOICETYPE_POOL_FLAG    | CHOICETYPE_ARRAY_FLAG;       /* array, ignoring scope : pick all candidates as array */
static const choicetype_t CHOICETYPE_NONOVERLAP_POOL   = CHOICETYPE_POOL_FLAG    | CHOICETYPE_NONOVERLAP_FLAG;  /* nonoverlap, ignoring scope */
static const choicetype_t CHOICETYPE_SEQUENTIAL_POOL   = CHOICETYPE_POOL_FLAG    | CHOICETYPE_SEQUENTIAL_FLAG;  /* sequential, ignoring scope */

class CAyaVM;

//----

class CVecValue
{
public:
	std::vector<CValue> array;
};

// 出力候補の領域（--で区切られた領域ごとの候補の並び）の一覧。std::vector<CVecValue>のうち使う部分だけを持つ。
// 領域は多くの{}で1つしか使わないので、最初の1つは中に持ち、2つ目からだけ確保する。
// （{}に入るたびに一覧の確保が起きるのを避けるため。VC6のvectorは空のvectorのコピーでも確保する。
// 　{}に入るたびに積まれるので、小さく保つ）
// 最初の領域は動かないので、2つ目以降を足しても最初の領域への参照は無効にならない
class CVecValueList
{
private:
	CVecValue				m_first;
	std::vector<CVecValue>	*m_rest;	// 2つ目以降。無ければNULL
	size_t					m_size;

public:
	CVecValueList(void) : m_rest(NULL), m_size(0) { }
	CVecValueList(const CVecValueList &rhs) : m_first(rhs.m_first), m_rest(rhs.m_rest ? new std::vector<CVecValue>(*rhs.m_rest) : NULL), m_size(rhs.m_size) { }
	CVecValueList& operator=(const CVecValueList &rhs) {
		if (this != &rhs) {
			CVecValueList	tmp(rhs);
			swap(tmp);
		}
		return *this;
	}
	~CVecValueList(void) { delete m_rest; }

	size_t size(void) const { return m_size; }

	CVecValue& operator[](size_t i) {
		return i ? (*m_rest)[i - 1] : m_first;
	}
	const CVecValue& operator[](size_t i) const {
		return i ? (*m_rest)[i - 1] : m_first;
	}
	CVecValue& back(void) {
		return (*this)[m_size - 1];
	}

	void emplace_back(const CVecValue &v) {
		if (m_size == 0) {
			if (v.array.size())
				m_first = v;
		}
		else {
			if (!m_rest)
				m_rest = new std::vector<CVecValue>;
			m_rest->push_back(v);
		}
		++m_size;
	}

	void clear(void) {
		m_first.array.clear();
		delete m_rest;
		m_rest = NULL;
		m_size = 0;
	}

	void swap(CVecValueList &rhs) {
		m_first.array.swap(rhs.m_first.array);
		std::swap(m_rest, rhs.m_rest);
		std::swap(m_size, rhs.m_size);
	}
};

//----

class	CDuplEvInfo
{
protected:
	choicetype_t	type;			// 選択種別

	std::vector<size_t>	num;			// --で区切られた領域毎の候補数
	std::vector<size_t>	roundorder;		// 巡回順序

	ptrdiff_t	lastroundorder; // 直前の巡回順序値
	size_t	total;			// 出力候補値の総数
	size_t	index;			// 現在の巡回位置

private:
	CDuplEvInfo(void);

public:
	CDuplEvInfo(choicetype_t tp)
	{
		type = tp;
		total = 0;
		index = 0;
		lastroundorder = -1;
	}

	choicetype_t	GetType(void) { return type; }

	CValue	Choice(CAyaVM &vm, size_t areanum, const CVecValueList &values, int mode);
	size_t	GetNum(CAyaVM& vm, size_t areanum, const CVecValueList& values, int mode);

protected:
	void	InitRoundOrder(CAyaVM &vm,int mode);
	bool	UpdateNums(size_t areanum, const CVecValueList &values);
	bool	UpdateNums(const CValue& value);
	CValue	GetValue(CAyaVM &vm, size_t areanum, const CVecValueList &values);
};

//----

class CSelecter
{
protected:
	CAyaVM *pvm;
	CVecValueList			values;			// 出力候補値
	size_t					areanum;		// 出力候補を蓄積する領域の数
	CDuplEvInfo				*duplctl;		// 対応する重複回避情報へのポインタ
	ptrdiff_t				aindex;			// switch構文で使用

	friend class CFunction;//for pool
public:

#if CPP_STD_VER < 2011
private:
	CSelecter() {
		aindex = areanum = 0;
		duplctl			 = nullptr;
		pvm				 = nullptr;
	}
public:
#else
	CSelecter()=delete;
#endif
	CSelecter(CAyaVM *pvmr, CDuplEvInfo* dc, ptrdiff_t aid);

	// srcの出力候補を奪って作ります（コピーしません）。奪われたsrcは破棄以外に使えません
	enum StealTag { STEAL };
	CSelecter(CSelecter &src, StealTag);

	// 候補の領域を持たない状態で作ります（swapで受け取る専用。受け取る前にOutput等を呼んではいけません）
	enum EmptyTag { EMPTY };
	CSelecter(CAyaVM *pvmr, EmptyTag);

	void	swap(CSelecter &rhs);

	void	AddArea(void);
	void	Append(const CValue &value);
	void	AppendTake(CValue &value);
	void	MeltArray(void);
	CValue	Output(void);
	void	OutputConsume(CValue &dst);
	size_t	OutputNum();

	static choicetype_t			GetDefaultBlockChoicetype(choicetype_t nowtype);
	static choicetype_t			StringToChoiceType(const yaya::string_t& ctypestr, CAyaVM &vm, const yaya::string_t& dicfilename, size_t linecount);
	static yaya::string_t		ChoiceTypeToString(choicetype_t ctype);

	void clear() {
		areanum = 0;
		values.clear();
		values.emplace_back(CVecValue());
	}
protected:
	CValue	StructArray1(size_t index);
	CValue	StructArray(void);
	CValue	StructString1(size_t index);
	CValue	StructString(void);
	CValue	ChoiceRandom(void);
	size_t	ChoiceRandom_NumGet(void);
	CValue	ChoiceRandom1(size_t index);
	CValue	ChoiceByIndex(void);
	CValue	ChoiceByIndex1(size_t index);
};

//----

#endif
