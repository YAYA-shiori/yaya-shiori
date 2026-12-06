// 
// AYA version 5
//
// 変数を扱うクラス　CVariable/CLVSubStack/CLocalVariable/CGlobalVariable
// written by umeici. 2004
// 
// CVariableクラスは値の保持しか行ないません。
//
// CLVSubStack/CLocalVariableはローカル変数を管理します。
// スタックとは名ばかりで実際の構造は可変長配列です（ランダムアクセスしたかったので）
//
// CLocalVariableのインスタンスは関数実行開始時に作成され、関数から返る際に破棄されます。
// 構造としては vector<vector<CVariable>> で、{}入れ子の深さ毎にローカル変数の配列を
// 持っていることになります。{}入れ子に入る際に配列が追加され、出る際に破棄されます。
//
// CGlobalVariableはグローバル変数を管理します。
//

#ifndef	VARIABLEH
#define	VARIABLEH

//----

#if defined(WIN32) || defined(_WIN32_WCE)
# include "stdafx.h"
#endif

#include <vector>
#include <deque>
#include <new>
#include <map>
#include <memory>

#include "cell.h"
#include "globaldef.h"
#include "value.h"

class CAyaVM;
class CFunction;

class	CVariable
{
public:
	yaya::string_t	name;					// 名前
	yaya::string_t	delimiter;				// デリミタ

	yaya::string_t setter;
	yaya::string_t watcher;
	yaya::string_t destorier;

protected:
	mutable std_shared_ptr<CValue> m_value;				// 値
	bool	erased;					// 消去されたことを示すフラグ（グローバル変数で使用）
									// 0/1=有効/消去された
	bool	in_code;				// 辞書（EVAL等を含む）の式に名前が書かれたことを示すフラグ（グローバル変数で使用）
									// embed.lazy,offの%埋め込みの解決に使う。消去しても戻さない

public:
	CVariable(const yaya::string_t &n)
	{
		name       = n;
		delimiter  = VAR_DELIMITER;

		erased     = 0;
		in_code    = 0;
	}

	CVariable(yaya::char_t *n)
	{
		name       = n;
		delimiter  = VAR_DELIMITER;

		erased     = 0;
		in_code    = 0;
	}

	CVariable(void)
	{
		name.erase();
		delimiter  = VAR_DELIMITER;

		erased     = 0;
		in_code    = 0;
	}

	~CVariable(void) {}

	void	Enable(void) { erased = 0; }
	void	Erase(void) {
		erased = 1;
		m_value.reset();
		setter.erase();
		watcher.erase();
		destorier.erase();
	}
	char	IsErased(void) { return erased; }

	void	SetInCode(void) { in_code = 1; }
	bool	IsInCode(void) const { return in_code; }

	//////////////////////////////////////
	std_shared_ptr<CValue> &value_shared(void) const {
		return m_value;
	}
	const CValue &value_const(void) const {
		if ( ! m_value.get() ) {
			return emptyvalue;
		}
		return *m_value;
	}
	inline const CValue &value(void) const {
		return value_const();
	}
	CValue &value(void) {
		if( ! m_value.get() ) {
			m_value=std_make_shared<CValue>();
		}
		return *m_value;
	}
	// watcherが無いときは値をそのまま返す（変数を読むたびに通るので、この判定は展開させる）
	YAYA_FORCEINLINE const CValue& call_watcher(CAyaVM& vm, CValue& save) {
		if (watcher.size())
			return call_watcher_func(vm, save);
		return value_const();
	}
	const CValue& call_watcher_func(CAyaVM& vm, CValue& save);
	void call_destorier(CAyaVM& vm);
	bool call_setter(CAyaVM& vm, const CValue& var_before, CValue& result);
	void set_watcher(const yaya::string_t& _watcher){watcher=_watcher;}
	void set_destorier(const yaya::string_t& _destorier){ destorier = _destorier;}
	void set_setter(const yaya::string_t& _setter){ setter = _setter;}
};

//----

class	CLVSubStack
{
public:
	std::vector<CVariable> substack;
};

//----

class	CLocalVariable
{
protected:
	// 階層ごとの変数。DelDepthは階層を捨てずに空にして取っておき（変数の領域ごと）、次のAddDepthで使い回す
	// （{}に入るたびの確保をなくすため）。今使っている階層は 0～depth で、stackの大きさではない
	std::vector<CLVSubStack> stack;
	int	depth;
	CAyaVM* pvm;

	size_t	Levels(void) const { return static_cast<size_t>(depth + 1); }
public:
	CLocalVariable(CAyaVM&vm);
	~CLocalVariable(void);

	CVariable	*GetArgvPtr(void);

	void	AddDepth(void);
	void	DelDepth(void);

	int		GetDepth(void) { return depth; }

	int		GetNumber(int depth);
	CVariable	*GetPtr(size_t depth,size_t index);
	CVariable	*GetPtr(const yaya::char_t* name);
	CVariable	*GetPtr(const yaya::string_t& name);

public:
	void	GetIndex(const yaya::char_t *name, int &id, int &dp);
	void	GetIndex(const yaya::string_t &name, int &id, int &dp);

	void	Make(const yaya::char_t *name);
	void	Make(const yaya::string_t &name);
	void	Make(const yaya::char_t *name, const CValue &value);
	void	Make(const yaya::string_t &name, const CValue &value);
	void	Make(const yaya::char_t *name, const yaya::string_t &delimiter);
	void	Make(const yaya::string_t &name, const yaya::string_t &delimiter);

	const CValue& GetValue(const yaya::char_t *name);
	const CValue& GetValue(const yaya::string_t &name);

	CValue*	GetValuePtr(const yaya::char_t *name);
	CValue*	GetValuePtr(const yaya::string_t &name);

	yaya::string_t	GetDelimiter(const yaya::char_t *name);
	yaya::string_t	GetDelimiter(const yaya::string_t &name);

	void	SetDelimiter(const yaya::char_t *name, const yaya::string_t &value);
	void	SetDelimiter(const yaya::string_t &name, const yaya::string_t &value);

	void	SetValue(const yaya::char_t *name, const CValue &value);
	void	SetValue(const yaya::string_t &name, const CValue &value);

	size_t	GetMacthedLongestNameLength(const yaya::string_t &name);

	void	Erase(const yaya::string_t &name);
};

//----

// グローバル変数の表。std::dequeと同じく、末尾に足しても既存の要素の参照が無効にならない
// （実行権を譲って止まっているワーカースレッドが変数への参照を持ったまま、別のスレッドが変数を作れるようにするため）。
// VC6のdeque::operator[]は要素が大きいと1ブロック1要素になり、変数を引くたびにブロックの計算が重いので、
// 2の冪の個数ずつの固定長のブロックを並べ、添字のシフトとマスクだけで引く
class	CVarTable
{
private:
	enum { VT_SHIFT = 6, VT_BLOCK = 1 << VT_SHIFT, VT_MASK = VT_BLOCK - 1 };

	std::vector<CVariable*>	m_blocks;
	size_t					m_size;

public:
	CVarTable(void) : m_size(0) { }
	CVarTable(const CVarTable &rhs) : m_size(0) { CopyFrom(rhs); }
	CVarTable& operator=(const CVarTable &rhs) {
		if (this != &rhs) {
			clear();
			CopyFrom(rhs);
		}
		return *this;
	}
	~CVarTable(void) { clear(); }

	size_t size(void) const { return m_size; }

	YAYA_FORCEINLINE CVariable& operator[](size_t i) {
		return m_blocks[i >> VT_SHIFT][i & VT_MASK];
	}
	const CVariable& operator[](size_t i) const {
		return m_blocks[i >> VT_SHIFT][i & VT_MASK];
	}

	void push_back(const CVariable &v) {
		if ((m_size >> VT_SHIFT) == m_blocks.size()) {
			m_blocks.push_back(static_cast<CVariable*>(::operator new(sizeof(CVariable) * VT_BLOCK)));
		}
		new (&m_blocks[m_size >> VT_SHIFT][m_size & VT_MASK]) CVariable(v);
		++m_size;
	}

	void clear(void) {
		while (m_size > 0) {
			--m_size;
			m_blocks[m_size >> VT_SHIFT][m_size & VT_MASK].~CVariable();
		}
		for (size_t b = 0; b < m_blocks.size(); ++b) {
			::operator delete(m_blocks[b]);
		}
		m_blocks.clear();
	}

private:
	void CopyFrom(const CVarTable &rhs) {
		for (size_t i = 0; i < rhs.m_size; ++i) {
			push_back(rhs[i]);
		}
	}
};

class	CGlobalVariable
{
protected:
	CVarTable var;
	yaya::indexmap varmap;

private:
	CAyaVM &vm;

	CGlobalVariable(void);

public:
	CGlobalVariable(CAyaVM &vmr) : vm(vmr) {
	}
	void	CompleteSetting(void)
	{
	}

	int		Make(const yaya::string_t &name, char erased);

	size_t	GetMacthedLongestNameLength(const yaya::string_t &name);
	size_t	GetMacthedLongestInCodeNameLength(const yaya::string_t &name);

	int		GetIndex(const yaya::string_t &name);

	yaya::string_t	GetName(size_t index) { return var[index].name; }
	size_t		GetNumber(void) { return var.size(); }
	YAYA_FORCEINLINE CVariable	*GetPtr(size_t index) { return &(var[index]); }
	CVariable	*GetPtr(const yaya::string_t& name) {
		int index= GetIndex(name);
		if (index != -1)
			return GetPtr(index);
		else
			return NULL;
	}

	CValue			*GetValuePtr(size_t index) { return &(var[index].value()); }
	const CValue	*GetValuePtr(size_t index) const { return &(var[index].value_const()); }

	void	SetType(size_t index, int type) { var[index].value().SetType(type); }

	const CValue&	GetValue(size_t index) const { return var[index].value_const(); }

	yaya::string_t&	GetDelimiter(size_t index) { return var[index].delimiter; }

	void	SetValue(size_t index, const CValue &value) { var[index].Enable(); var[index].value() = value; }
	void	SetValue(size_t index, yaya::int_t value) { var[index].Enable(); var[index].value() = value; }
	void	SetValue(size_t index, double value) { var[index].Enable(); var[index].value() = value; }
	void	SetValue(size_t index, const yaya::string_t &value) { var[index].Enable(); var[index].value() = value; }
	void	SetValue(size_t index, const yaya::char_t *value) { var[index].Enable(); var[index].value() = value; }
	void	SetValue(size_t index, const CValueArray &value) { var[index].Enable(); var[index].value() = value; }
	void	SetDelimiter(size_t index, const yaya::string_t value) { var[index].Enable(); var[index].delimiter = value; }

	void	EnableValue(size_t index) { var[index].Enable(); }

	void	Erase(const yaya::string_t &name)
	{
		int	index = GetIndex(name);
		if (index >= 0) {
			var[index].Erase();
		}
	}

};

//----

#endif
