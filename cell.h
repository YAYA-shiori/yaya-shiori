// 
// AYA version 5
//
// 数式の項を扱うクラス　CCell/CSerial
// written by umeici. 2004
// 
// CCellはステートメント内の数式の項を、CSerialはその演算順序を保持するだけのクラスです。
// 操作はこれらのインスタンスを持つクラスが行ないます。
// CCellTmpは式の評価中の項の一時値です（実行のたびに別に持つ。function.hのCExecFrame）。
//

#ifndef	CELLH
#define	CELLH

//----

#if defined(WIN32) || defined(_WIN32_WCE)
# include "stdafx.h"
#endif

#include <vector>
#include <memory>
#include <string.h>

#include "value.h"
#include "globaldef.h"
#include "wsex.h"

class	CSerial
{
public:
	size_t	tindex;						// 演算子のCCell位置番号
	std::vector<size_t> index;				// 演算対象のCCell位置番号のリスト
									// 演算子がF_TAG_FUNCPARAM/F_TAG_SYSFUNCPARAMの場合は、index[0]が関数を示します
public:
	CSerial(int t) { tindex = t; }

	CSerial(void) { tindex = 0;  }
	~CSerial(void) {}
};

//----

// 項の名前の文字列表（定義はmisc.cpp）。同じ名前の項が同じ文字列を指すように、プロセス全体で1つの表に覚える。
// 表の文字列は変わらず、消えることもない（項が指したままでよい）。登録だけロックで守る。
// 空文字列はcell_empty_nameを返す（登録しない）
extern const yaya::string_t cell_empty_name;
const yaya::string_t *CellNameIntern(const yaya::string_t &name);

class	CCell
{
public:
	ptrdiff_t		index;			// 位置番号（thisが変数/ローカル変数/関数の際に使用します）
	ptrdiff_t		depth;			// {}入れ子の深さ（thisがローカル変数の時に使用します）

private:
	// この項の"名前"（thisがローカル変数/関数の時に使用します）。文字列そのものは持たず、名前の表の文字列を指す
	// （数百万の項が1個ずつwstringを持って膨らむのを避ける。複数のVMが同じ文字列を指すので、
	// 　VC6のstd::stringがコピーで参照カウントを増減しないよう、表の文字列は凍結してある）
	const yaya::string_t	*m_name;

public:
	const yaya::string_t &get_name(void) const {
		return *m_name;
	}
	void set_name(const yaya::string_t &name) {
		m_name = CellNameIntern(name);
	}

private:
	// 下位16ビットが型。CELL_INLINE が立っているときは、m_value を持たず m_num に数値そのものを持つ
	// （辞書に大量に並ぶ数値リテラルが、1個ずつ CValue と文字列を確保して膨らむのを避ける。
	// 　型は整数リテラルなら F_TAG_INT か、まだ項の種別を調べていない F_TAG_NOP、実数リテラルなら F_TAG_DOUBLE）
	mutable int     m_type;									// m_valueにタイプしか格納しない場合に使用

	mutable std_shared_ptr<CValue> m_value;		// 値（thisがリテラル値の際に使用します）
	unsigned int	m_num[2];					// CELL_INLINE のときの数値（yaya::int_t か double のビット列）

	enum {
		CELL_TYPE_MASK = 0xFFFF,
		CELL_INLINE    = 0x10000
	};

	// 型は符号付き16ビットで持つ（F_TAG_NOPは-1）。CELL_INLINEは型のビットとは別
	static int pack_type(int t) {
		return t & CELL_TYPE_MASK;
	}
	int unpack_type(void) const {
		return static_cast<short>(m_type & CELL_TYPE_MASK);
	}

	// 数値のまま持っているものを CValue にします（値を文字列や CValue として読み書きする旧来の経路のため）
	// F_TAG_NOP の整数は、項の種別を調べる前の文字列（10進数の正規形）として戻す
	void materialize(void) const {
		const int t = unpack_type();
		if ( t == F_TAG_DOUBLE ) {
			m_value = std_make_shared<CValue>(inline_double());
		}
		else if ( t == F_TAG_INT ) {
			m_value = std_make_shared<CValue>(inline_int());
		}
		else {
			m_value = std_make_shared<CValue>(t, 0);
			m_value->s_value = yaya::ws_lltoa(inline_int());
		}
		m_type = pack_type(t);
	}

public:
	CCell(int t)
	{
		index = -1;
		depth = -1;
		m_name = &cell_empty_name;
		m_type  = pack_type(t);
		m_num[0] = m_num[1] = 0;
	}

	CCell(void)
	{
		index = -1;
		depth = -1;
		m_name = &cell_empty_name;
		m_type  = F_TAG_STRING; //標準はSTRING
		m_num[0] = m_num[1] = 0;
	}

	~CCell(void) {
	}

	//////////////////////////////////////
	// 数値リテラルを数値のまま持っているか（真のとき value() 系を呼ぶと CValue を作って数値のままではなくなる）
	bool is_inline_num(void) const {
		return (m_type & CELL_INLINE) != 0;
	}
	bool inline_is_double(void) const {
		return unpack_type() == F_TAG_DOUBLE;
	}
	yaya::int_t inline_int(void) const {
		yaya::int_t v;
		memcpy(&v, m_num, sizeof(v));
		return v;
	}
	double inline_double(void) const {
		double v;
		memcpy(&v, m_num, sizeof(v));
		return v;
	}
	// 整数/実数リテラルの値。数値のままの項はそのまま返し、CValueを持つ項はそこから読む（どちらでも CValue を作らない）
	yaya::int_t literal_int(void) const {
		return is_inline_num() ? inline_int() : value_const().i_value;
	}
	double literal_double(void) const {
		return is_inline_num() ? inline_double() : value_const().d_value;
	}
	// 整数を数値のまま持たせます（type は F_TAG_INT か、項の種別を調べる前の F_TAG_NOP。
	// F_TAG_NOP のときの文字列は10進数の正規形に決まるので、値だけで元の文字列が決まるときにだけ使うこと）
	void set_inline_int(yaya::int_t v, int type) {
		m_value.reset();
		memcpy(m_num, &v, sizeof(v));
		m_type = pack_type(type) | CELL_INLINE;
	}
	void set_inline_double(double v) {
		m_value.reset();
		memcpy(m_num, &v, sizeof(v));
		m_type = F_TAG_DOUBLE | CELL_INLINE;
	}

	//////////////////////////////////////
	void value_SetType(int type) {
		if ( m_value.get() ) {
			m_value->SetType(type);
		}
		else if ( is_inline_num() ) {
			// 数値のままで表せる型への変更はそのまま行い、それ以外は CValue にしてから変える
			if ( type == F_TAG_NOP || (inline_is_double() ? (type == F_TAG_DOUBLE) : (type == F_TAG_INT)) ) {
				m_type = pack_type(type) | CELL_INLINE;
			}
			else {
				materialize();
				m_value->SetType(type);
			}
		}
		else {
			m_type = pack_type(type);
		}
	}
	YAYA_FORCEINLINE int value_GetType(void) const {
		if ( ! m_value.get() ) {
			return unpack_type();
		}
		else {
			return m_value->GetType();
		}
	}
	//-------------------//
	std_shared_ptr<CValue> &value_shared(void) const {
		if ( ! m_value.get() && is_inline_num() ) {
			materialize();
		}
		return m_value;
	}
	const CValue &value_const(void) const {
		if( ! m_value.get() ) {
			if ( is_inline_num() ) {
				materialize();
			}
			else {
				m_value=std_make_shared<CValue>(unpack_type(),0);
			}
		}
		return *m_value;
	}
	inline const CValue &value(void) const {
		return value_const();
	}
	CValue &value(void) {
		if( ! m_value.get() ) {
			if ( is_inline_num() ) {
				materialize();
			}
			else {
				m_value=std_make_shared<CValue>(unpack_type(),0);
			}
		}
		return *m_value;
	}
	void value_Delete(void) {
		if ( m_value.get() ) {
			m_type = pack_type(m_value->GetType());
			m_value.reset();
		}
	}
};

//----

// 式の評価中に項が持つ一時値（ansv/order/emb_ansv）。
// CCellは関数の中間コードとして読み取り専用で、一時値は関数を呼び出すたびに用意する
// 実行フレーム（CExecFrame、function.h）に項ごとに1つずつ持たせる。
// これにより、同じ関数が再帰したり、複数のスレッドから同時に実行されたりしても、
// 呼び出しごとの一時値が互いに上書きされない。
class	CCellTmp
{
private:
	mutable std_shared_ptr<CValue> m_ansv;		// 値（項が変数/ローカル変数/関数/演算子の際に、その内容/返値/演算結果を格納します）
	mutable std_shared_ptr<CValue> m_order;		// 演算時に使用（配列の序数を一時的に保持します）
	mutable std_shared_ptr<CValue> m_emb_ansv;	// 値（%[n]で参照される値を保持します）

public:
	CCellTmp(void) { }
	~CCellTmp(void) { }

	//////////////////////////////////////
	std_shared_ptr<CValue> &ansv_shared(void) const {
		return m_ansv;
	}
	std_shared_ptr<CValue> &ansv_shared_create(void) const {
		if( ! m_ansv.get() ) {
			m_ansv=std_make_shared<CValue>();
		}
		else if ( m_ansv.use_count() >= 2 ) {
			CValue *pV = m_ansv.get();
			m_ansv=std_make_shared<CValue>(*pV);
		}
		return m_ansv;
	}
	std_shared_ptr<CValue> &ansv_shared_get(void) const {
		if( ! m_ansv.get() ) {
			m_ansv=std_make_shared<CValue>();
		}
		return m_ansv;
	}
	const CValue &ansv_const(void) const {
		if ( ! m_ansv.get() ) {
			return emptyvalue;
		}
		return *m_ansv;
	}
	inline const CValue &ansv(void) const {
		return ansv_const();
	}
	YAYA_FORCEINLINE CValue &ansv(void) {
		if( ! m_ansv.get() ) {
			m_ansv=std_make_shared<CValue>();
		}
		return *m_ansv;
	}
	//////////////////////////////////////
	std_shared_ptr<CValue> &order_shared(void) const {
		return m_order;
	}
	const CValue &order_const(void) const {
		if ( ! m_order.get() ) {
			return emptyvalue;
		}
		return *m_order;
	}
	inline const CValue &order(void) const {
		return order_const();
	}
	CValue &order(void) {
		if( ! m_order.get() ) {
			m_order=std_make_shared<CValue>();
		}
		return *m_order;
	}
	//////////////////////////////////////
	std_shared_ptr<CValue> &emb_ansv_shared(void) const {
		return m_emb_ansv;
	}
	std_shared_ptr<CValue> &emb_shared_create(void) const {
		if( ! m_emb_ansv.get() ) {
			m_emb_ansv=std_make_shared<CValue>();
		}
		else if( m_emb_ansv.use_count() >= 2 ) {
			CValue *pV = m_emb_ansv.get();
			m_emb_ansv=std_make_shared<CValue>(*pV);
		}
		return m_emb_ansv;
	}
	std_shared_ptr<CValue> &emb_shared_get(void) const {
		if( ! m_emb_ansv.get() ) {
			m_emb_ansv=std_make_shared<CValue>();
		}
		return m_emb_ansv;
	}
	const CValue &emb_ansv_const(void) const {
		if ( ! m_emb_ansv.get() ) {
			return emptyvalue;
		}
		return *m_emb_ansv;
	}
	inline const CValue &emb_ansv(void) const {
		return emb_ansv_const();
	}
	CValue &emb_ansv(void) {
		if( ! m_emb_ansv.get() ) {
			m_emb_ansv=std_make_shared<CValue>();
		}
		return *m_emb_ansv;
	}
	//////////////////////////////////////
	// 大きな値（長い文字列、配列）を持ったままにしないよう手放す
	// 関数を抜けるたびに全項について呼ばれるので、まだ値を持たない項（多数）は、ポインタを見るだけで済ませる
	void tmpdata_cleanup(void) const {
		if ( m_ansv.get() ) {
			const CValue &c = *m_ansv;
			if ( (c.s_value.size() > 10000) || c.array_size() ) {
				m_ansv.reset();
			}
		}
		if ( m_emb_ansv.get() ) {
			const CValue &c = *m_emb_ansv;
			if ( (c.s_value.size() > 10000) || c.array_size() ) {
				m_emb_ansv.reset();
			}
		}
	}
};


//----

#endif
