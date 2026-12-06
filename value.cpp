// 
// AYA version 5
//
// 値を扱うクラス　CValue
// written by umeici. 2004
// 

#if defined(WIN32) || defined(_WIN32_WCE)
# include "stdafx.h"
#endif

#include <math.h>
#include <float.h>
#include <vector>
#include <iterator>
#include <new>

#include "misc.h"
#include "globaldef.h"
#include "value.h"
#include "wsex.h"

//////////DEBUG/////////////////////////
#ifdef _WINDOWS
#ifdef _DEBUG
#include <crtdbg.h>
#define new new( _NORMAL_BLOCK, __FILE__, __LINE__)
#endif
#endif
////////////////////////////////////////

//からっぽ変数（ダミー用）
const CValue emptyvalue;

/* -----------------------------------------------------------------------
 *  関数名  ：  CValue::GetValueInt
 *  機能概要：  値をintで返します
 *
 *  型が配列であった場合は0を返します
 * -----------------------------------------------------------------------
 */
yaya::int_t	CValue::GetValueInt(void) const
{
	switch(type) {
	case F_TAG_INT:
		return i_value;
	case F_TAG_DOUBLE:
		{
			if ( d_value > static_cast<double>(LLONG_MAX) ) {
				return LLONG_MAX;
			}
			else if ( d_value < static_cast<double>(LLONG_MIN) ) {
				return LLONG_MIN;
			}
			else {
				return static_cast<yaya::int_t>(d_value);
			}
		}
	case F_TAG_STRING:
		return yaya::ws_atoll(s_value, 10);
	case F_TAG_ARRAY:
		return 0;
    case F_TAG_HASH:
        return 0;
	default:
		return 0;
	};
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CValue::GetValueDouble
 *  機能概要：  値をdoubleで返します
 *
 *  型が配列であった場合は0.0を返します
 * -----------------------------------------------------------------------
 */
double	CValue::GetValueDouble(void) const
{
	switch(type) {
	case F_TAG_INT:
		return (double)i_value;
	case F_TAG_DOUBLE:
		return d_value;
	case F_TAG_STRING:
		return yaya::ws_atof(s_value);
	case F_TAG_ARRAY:
		return 0.0;
	case F_TAG_HASH:
		return 0.0;
	default:
		return 0.0;
	};
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CValue::GetValueString
 *  機能概要：  値をyaya::string_tで返します
 *
 *  型が配列であった場合はデリミタで結合した文字列に変換して返します
 * -----------------------------------------------------------------------
 */
yaya::string_t	CValue::GetValueString(void) const
{
	switch(type) {
	case F_TAG_INT: {
			return yaya::ws_lltoa(i_value, 10);
		}
	case F_TAG_DOUBLE: {
			return yaya::ws_ftoa(d_value);
		}
	case F_TAG_STRING:
		return s_value;
	case F_TAG_ARRAY: {
			yaya::string_t	result;
			for(CValueArray::const_iterator it = array().begin();
				it != array().end(); it++) {
				if (it != array().begin())
					result += VAR_DELIMITER;
				result += it->GetValueString();
			}
			return result;
		}
	case F_TAG_HASH: {
			yaya::string_t	result;
			for(CValueHash::const_iterator it = hash().begin();
				it != hash().end(); it++) {
				if (it != hash().begin())
					result += VAR_DELIMITER;
				result += it->first.GetValueString();
				result += L"=";
				result += it->second.GetValueString();
			}
			return result;
		}
	default:
		return yaya::string_t();
	};
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CValue::GetValueStringForLogging
 *  機能概要：  値をyaya::string_tで返します（ロガー用）
 *
 *  GetValueStringとの違いは、文字列をダブルクォートするか否かと、
 *  入れ子の配列を(...)、ハッシュを{...}で囲むか否かです。
 * -----------------------------------------------------------------------
 */
static yaya::string_t	GetElementStringForLogging(const CValue &v)
{
	if (v.IsArray())
		return L"(" + v.GetValueStringForLogging() + L")";
	if (v.IsHash())
		return L"{" + v.GetValueStringForLogging() + L"}";
	return v.GetValueStringForLogging();
}

yaya::string_t	CValue::GetValueStringForLogging(void) const
{
	switch(type) {
	case F_TAG_INT: {
			return yaya::ws_lltoa(i_value);
		}
	case F_TAG_DOUBLE: {
			return yaya::ws_ftoa(d_value);
		}
	case F_TAG_STRING: {
			yaya::string_t	result = s_value;
			AddDoubleQuote(result);
			return result;
		}
	case F_TAG_ARRAY: {
			yaya::string_t	result;

			for(CValueArray::const_iterator it = array().begin();
				it != array().end(); it++) {
				if (it != array().begin())
					result += VAR_DELIMITER;
				result += GetElementStringForLogging(*it);
			}
			return result;
		}
	case F_TAG_HASH: {
			yaya::string_t	result;

			for(CValueHash::const_iterator it = hash().begin();
				it != hash().end(); it++) {
				if (it != hash().begin())
					result += VAR_DELIMITER;
				result += GetElementStringForLogging(it->first);
				result += L"=";
				result += GetElementStringForLogging(it->second);
			}
			return result;
		}
	default:
		return yaya::string_t();
	};
}

/* -----------------------------------------------------------------------
 *  SetArrayValue用：範囲指定の終端の次の位置を返します
 *
 *  序数はsize_tで持っているので、負の値は符号付きに戻して判定します。
 *  終端が負の場合（_a[2,-1]など）は、末尾までを指します。
 * -----------------------------------------------------------------------
 */
static size_t SetArrayValue_RangeEnd(size_t order1, size_t sz)
{
	if ((ptrdiff_t)order1 < 0)
		return sz;
	return (size_t)std::min<yaya::int_t>(static_cast<yaya::int_t>(order1) + 1, sz);
}

/* -----------------------------------------------------------------------
 *  SetArrayValue用：序数が末尾より先のとき、間を埋める個数を返します
 *
 *  序数が負のときは従来どおり埋めずに末尾へ追加します。
 *  埋める個数が多すぎるとき（_a[2000000000] = 1など）はメモリ不足として扱います。
 * -----------------------------------------------------------------------
 */
static const size_t SETARRAYVALUE_MAX_PAD = 0x1000000;

static size_t SetArrayValue_PadSize(size_t order, size_t sz)
{
	if ((ptrdiff_t)order < 0 || order <= sz)
		return 0;

	size_t	add = order - sz;
	if (add > SETARRAYVALUE_MAX_PAD)
		throw std::bad_alloc();

	return add;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CValue::SetArrayValue
 *  機能概要：  配列の指定した位置へ値を設定します。必要に応じて型変換を行います
 *
 *  元の型が簡易配列と汎用配列の場合はそのまま処理しますが、整数/実数だった場合は
 *  汎用配列に型変換されます。このとき元の値は失われ、[0]はVOIDになります。
 *
 *  汎用配列へ配列の値を設定する場合、spreadがtrueならその要素を展開して差し込み
 *  （_a[1] = (8,9) の動作）、falseなら配列を1つの要素として設定します。
 *  ただし序数が範囲指定の場合は、spreadにかかわらず展開します。
 *  範囲指定でなく、書き換える要素が配列やハッシュの場合は、spreadにかかわらず展開しません。
 *
 *  範囲指定の終端が負の場合（_a[2,-1]など）は、始点から末尾までを書き換えます。
 * -----------------------------------------------------------------------
 */
void	CValue::SetArrayValue(const CValue &oval, const CValue &value, bool spread)
{
	// 序数とデリミタの取得
	size_t	order = 0, order1 = 0;
	yaya::string_t	delimiter;
	int	aoflg = 0;
	if (type != F_TAG_HASH)
		aoflg = oval.DecodeArrayOrder(order, order1, delimiter);

	// 値を更新する
	if ( type == F_TAG_STRING ) {
		// 簡易配列
		// 元の文字列をデリミタで分割
		if (delimiter.empty())
			delimiter = VAR_DELIMITER;
		std::vector<yaya::string_t>	s_array;
		size_t	sz = SplitToMultiString(s_value, &s_array, delimiter);
		// 更新
		if (aoflg) {
			// 範囲つき
			if(order < sz) {
				size_t	s_index = (size_t)std::max<yaya::int_t>(static_cast<yaya::int_t>(order), 0);
				size_t	e_index = SetArrayValue_RangeEnd(order1, sz);

				if ( value.GetType() == F_TAG_ARRAY ) {
					std::vector<yaya::string_t>::iterator it = s_array.erase(s_array.begin() + s_index,s_array.begin() + e_index);
					
					if ( ! value.array().empty() ) {
						for ( CValueArray::const_iterator ita = value.array().begin() ;
							ita != value.array().end() ; ita++ ) {
							it = s_array.insert(it,ita->GetValueString());
							it++;
						}
					}
				}
				else {
					s_array.erase(s_array.begin() + s_index + 1,s_array.begin() + e_index);
					s_array[s_index] = value.GetValueString();
				}
			}
			else {
				size_t addsize = SetArrayValue_PadSize(order, sz);
				for(size_t i = 0; i < addsize; i++) {
					s_array.emplace_back(yaya::string_t());
				}
	
				if ( value.GetType() == F_TAG_ARRAY ) {
					if ( ! value.array().empty() ) {
						for ( CValueArray::const_iterator ita = value.array().begin() ;
							ita != value.array().end() ; ita++ ) {
							s_array.emplace_back(ita->GetValueString());
						}
					}
				}
				else {
					s_array.emplace_back(value.GetValueString());
				}
			}
		}
		else {
			// 範囲なし
			if (order < 0)
				return;
			else if (order < sz) {
				if ( value.GetType() == F_TAG_ARRAY ) {
					std::vector<yaya::string_t>::iterator it = s_array.erase(s_array.begin() + order);
					
					if ( ! value.array().empty() ) {
						for ( CValueArray::const_iterator ita = value.array().begin() ;
							ita != value.array().end() ; ita++ ) {
							it = s_array.insert(it,ita->GetValueString());
							it++;
						}
					}
				}
				else {
					s_array[order] = value.GetValueString();
				}
			}
			else {
				size_t addsize = SetArrayValue_PadSize(order, sz);
				for(size_t i = 0; i < addsize; i++) {
					s_array.emplace_back(yaya::string_t());
				}

				if ( value.GetType() == F_TAG_ARRAY ) {
					if ( ! value.array().empty() ) {
						for ( CValueArray::const_iterator ita = value.array().begin() ;
							ita != value.array().end() ; ita++ ) {
							s_array.emplace_back(ita->GetValueString());
						}
					}
				}
				else {
					s_array.emplace_back(value.GetValueString());
				}
			}
		}
		// 文字列の復元
		sz = s_array.size();
		if(!sz)
			s_value.erase();
		else {
			s_value = s_array[0];
			for(size_t i = 1; i < sz; i++) {
				s_value += delimiter + s_array[i];
			}
		}
	}
	else if (type == F_TAG_HASH) {
		// ハッシュ　序数の第一要素をキーとする
		hash()[oval.array()[0]] = value;
	}
	else {
		// 汎用配列（もしくは未初期化）
		if ( type != F_TAG_ARRAY ) {
			type = F_TAG_ARRAY;
			array().clear();
			array().emplace_back(CValue()); //従来(CValueSub)どおり：型変換済みの*thisはVOIDとして格納される
		}

		// 配列の値を展開して差し込むか
		bool	isspread = value.GetType() == F_TAG_ARRAY && (spread || aoflg);

		if(aoflg) {
			size_t	sz = array_size();
			// 範囲つき
			if (order < sz) {
				// 配列中途の書き換え
				size_t	s_index = (size_t)std::max<yaya::int_t>(static_cast<yaya::int_t>(order), 0);
				size_t	e_index = SetArrayValue_RangeEnd(order1, sz);
				
				if (isspread) {
					CValueArray::iterator it = array().erase(array().begin() + s_index,array().begin() + e_index);
					if ( ! value.array().empty() ) {
						array().insert(it, value.array().begin(), value.array().end());
					}
				}
				else {
					array().erase(array().begin() + s_index + 1,array().begin() + e_index);
					array()[s_index] = value;
				}
			}
			else {
				// 後端への追加
				size_t	addsize = SetArrayValue_PadSize(order, array().size());
				for(size_t i = 1; i <= addsize; i++) {
					array().emplace_back(CValue());
				}
				
				if (isspread) {
					if ( ! value.array().empty() ) {
						array().insert(array().end(),value.array().begin(), value.array().end());
					}
				}
				else {
					array().emplace_back(value);
				}
			}
		}
		else {
			// 範囲なし
			if (order < 0)
				return;
			if(order < array_size() ) {
				// 配列中途の書き換え
				// 今の要素が配列やハッシュなら、展開せずに丸ごと置き換える（入れ子の要素への代入）
				if (array()[order].IsArray() || array()[order].IsHash())
					isspread = false;
				if (isspread) {
					CValueArray::iterator it = array().erase(array().begin() + order);
					if ( ! value.array().empty() ) {
						array().insert(it, value.array().begin(), value.array().end());
					}
				}
				else {
					array()[order] = value;
				}
			}
			else {
				// 後端への追加
				size_t	addsize = SetArrayValue_PadSize(order, array().size());
				for(size_t i = 1; i <= addsize; i++) {
					array().emplace_back(CValue());
				}
				
				if (isspread) {
					if ( ! value.array().empty() ) {
						array().insert(array().end(),value.array().begin(), value.array().end());
					}
				}
				else {
					array().emplace_back(value);
				}
			}
		}
	}
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CValue::DecodeArrayOrder
 *  機能概要：  既定の書式で配列序数を格納しているthisから序数とデリミタを取得します
 *
 *  返値　　：  0/1=order1(範囲指定)無効/有効
 * -----------------------------------------------------------------------
 */
bool CValue::DecodeArrayOrder(size_t&order, size_t&order1, yaya::string_t &delimiter) const
{
	order  = 0;
	order1 = 0;
	// デリミタが指定されていなければ delimiter は空のまま返す（既定の VAR_DELIMITER の文字列を毎回確保しないため。
	// 簡易配列（文字列）を扱う呼び出し側が、空なら VAR_DELIMITER にする）
	delimiter.erase();

	if (type == F_TAG_ARRAY) {
		int	sz = static_cast<int>(array_size());
		if (sz) {
			// 要素0:序数
			if (array()[0].GetType() == F_TAG_INT)
				order = (size_t)array()[0].i_value;
			else if (array()[0].GetType() == F_TAG_DOUBLE)
				order = (size_t)floor(array()[0].d_value);
			else
				return 0;
			if (sz == 1)
				return 0;
			// 要素1:数値なら範囲指定、文字列ならデリミタ
			switch(array()[1].GetType()) {
			case F_TAG_INT:
				order1  = (size_t)array()[1].i_value;
				if (order > order1)
					exchange(order, order1);
				break;
			case F_TAG_DOUBLE:
				order1  = (size_t)floor(array()[1].d_value);
				if(order > order1)
					exchange(order, order1);
				break;
			case F_TAG_STRING:
				if (array()[1].s_value.size())
					delimiter = array()[1].s_value;
				return 0;
			default:
				return 0;
			};
			if (sz == 2)
				return 1;
			// 要素2:要素1が範囲指定だった場合はデリミタ
			if (array()[2].GetType() == F_TAG_STRING &&
				array()[2].s_value.size())
				delimiter = array()[2].s_value;
			return 1;
		}
	}

	return 0;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CValue::IsMissingElement
 *  機能概要：  既定の書式の配列序数ovalが指す要素がthisに無いかを返します
 *
 *  汎用配列の範囲外の序数、ハッシュの無いキー、thisがVOIDの場合に無いとみなします。
 *  これらはoperator []でVOIDが返る場合です。範囲指定の序数は対象外です。
 * -----------------------------------------------------------------------
 */
bool CValue::IsMissingElement(const CValue &oval) const
{
	if (type == F_TAG_VOID)
		return true;

	if (type != F_TAG_ARRAY && type != F_TAG_HASH)
		return false;

	size_t	order, order1;
	yaya::string_t	delimiter;
	if (oval.DecodeArrayOrder(order, order1, delimiter))
		return false;

	if (type == F_TAG_ARRAY)
		return order >= array_size();
	else
		return hash().count(oval.array()[0]) == 0;
}

/* -----------------------------------------------------------------------
 *  関数名  ：  CValue::GetElementFast / SetElementFast / IsMissingElementFast
 *  機能概要：  序数が配列でない値（整数など）のときの、汎用配列/ハッシュの要素の読み書きです
 *
 *  既定の書式の序数（CFunction::EncodeArrayOrder）は [序数, デリミタ] の配列を作るので、
 *  要素を1つ読むたびに配列と文字列の確保が起きます。汎用配列とハッシュはデリミタを使わないので、
 *  序数そのものから直接引きます。結果は operator [] / SetArrayValue / IsMissingElement と同じです。
 *  対象外のとき（序数が配列、汎用配列に整数以外の序数、簡易配列など）は false（Missing は -1）を返し、
 *  何もしません。呼び出し側は従来の経路に回してください。
 * -----------------------------------------------------------------------
 */
bool CValue::GetElementFast(const CValue &order, CValue &result) const
{
	if (order.type == F_TAG_ARRAY)
		return false;

	if (type == F_TAG_ARRAY) {
		if (order.type != F_TAG_INT)
			return false;
		const size_t	idx = (size_t)order.i_value;
		if (m_array.get() && idx < m_array->size())
			result = (*m_array)[idx];
		else
			result = CValue();
		return true;
	}
	if (type == F_TAG_HASH) {
		if (m_hash.get()) {
			CValueHash::const_iterator	it = m_hash->find(order);
			if (it != m_hash->end()) {
				result = it->second;
				return true;
			}
		}
		result = CValue();
		return true;
	}
	if (type == F_TAG_VOID) {
		result = CValue();
		return true;
	}
	return false;
}

bool CValue::SetElementFast(const CValue &order, const CValue &value, bool spread)
{
	if (order.type == F_TAG_ARRAY)
		return false;

	if (type == F_TAG_ARRAY) {
		if (order.type != F_TAG_INT)
			return false;
		const size_t	idx = (size_t)order.i_value;
		// 範囲外（後端への追加）と、配列を展開して差し込む場合は SetArrayValue に任せる
		if (idx >= array_size())
			return false;
		if (spread && value.type == F_TAG_ARRAY)
			return false;
		array()[idx] = value;
		return true;
	}
	if (type == F_TAG_HASH) {
		hash()[order] = value;
		return true;
	}
	return false;
}

int CValue::IsMissingElementFast(const CValue &order) const
{
	if (order.type == F_TAG_ARRAY)
		return -1;
	if (type == F_TAG_VOID)
		return 1;
	if (type == F_TAG_ARRAY) {
		if (order.type != F_TAG_INT)
			return -1;
		return ((size_t)order.i_value >= array_size()) ? 1 : 0;
	}
	if (type == F_TAG_HASH)
		return (m_hash.get() && m_hash->count(order)) ? 0 : 1;
	return 0;
}

/* -----------------------------------------------------------------------
 *  operator = (int)
 * -----------------------------------------------------------------------
 */
CValue &CValue::operator =(yaya::int_t value) LVALUE_MODIFIER
{
	type    = F_TAG_INT;
	i_value = value;
	m_array.reset();
	s_value.erase();

	return *this;
}

/* -----------------------------------------------------------------------
 *  operator = (double)
 * -----------------------------------------------------------------------
 */
CValue &CValue::operator =(double value) LVALUE_MODIFIER
{
	type    = F_TAG_DOUBLE;
	d_value = value;
	m_array.reset();
	s_value.erase();

	return *this;
}

/* -----------------------------------------------------------------------
 *  operator = (yaya::string_t)
 * -----------------------------------------------------------------------
 */
CValue &CValue::operator =(const yaya::string_t &value) LVALUE_MODIFIER
{
	type    = F_TAG_STRING;
	s_value = value;
	m_array.reset();

	return *this;
}

#if CPP_STD_VER > 2011
CValue& CValue::operator =(yaya::string_t&& value) LVALUE_MODIFIER
{
	type = F_TAG_STRING;
	std::swap(s_value,value);
	m_array.reset();

	return *this;
}
#endif

/* -----------------------------------------------------------------------
 *  operator = (yaya::char_t*)
 * -----------------------------------------------------------------------
 */
CValue &CValue::operator =(const yaya::char_t *value) LVALUE_MODIFIER
{
	type    = F_TAG_STRING;
	s_value = value;
	m_array.reset();

	return *this;
}

/* -----------------------------------------------------------------------
 *  operator = (CValueArray)
 * -----------------------------------------------------------------------
 */
CValue &CValue::operator =(const CValueArray &value) LVALUE_MODIFIER
{
	type    = F_TAG_ARRAY;
	array().assign(value.begin(), value.end());
	s_value.erase();

	return *this;
}

/* -----------------------------------------------------------------------
 *  operator = (CValueHash)
 * -----------------------------------------------------------------------
 */
CValue &CValue::operator =(const CValueHash &value) LVALUE_MODIFIER
{
	type    = F_TAG_HASH;
	hash() = value;

	return *this;
}

void CValue::SubstToArray(CValueArray &value) LVALUE_MODIFIER
{
	type    = F_TAG_ARRAY;
	array().swap(value);
	s_value.erase();
}

/* -----------------------------------------------------------------------
 *  CalcEscalationTypeNum
 *
 *  型の昇格ルールを扱います（数値優先）
 *  基本的にARRAY>DOUBLE>INTです。
 * -----------------------------------------------------------------------
 */
int CValue::CalcEscalationTypeNum(const int rhs) const
{
	int result = type > rhs ? type : rhs;
	if ( result != F_TAG_STRING ) { return result; }

	switch ( type <= rhs ? type : rhs ) {
	case F_TAG_VOID:
	case F_TAG_INT:
		return F_TAG_INT;
	case F_TAG_DOUBLE:
	case F_TAG_STRING:
		return F_TAG_DOUBLE;
	case F_TAG_ARRAY:
		return F_TAG_ARRAY;
    case F_TAG_HASH:
        return F_TAG_HASH;
	}
	return F_TAG_VOID;
}

/* -----------------------------------------------------------------------
 *  CalcEscalationTypeStr
 *
 *  型の昇格ルールを扱います（文字列優先）
 *  基本的にARRAY>STRING>DOUBLE>INT>VOIDです。
 *  型の#define時にそうなるように定義されているため、値比較で大きいほうを返します。
 * -----------------------------------------------------------------------
 */
int CValue::CalcEscalationTypeStr(const int rhs) const
{
	return type > rhs ? type : rhs;
}

/* -----------------------------------------------------------------------
 *  配列演算用補助テンプレートとファンクタ
 * -----------------------------------------------------------------------
 */
template<class Fn>
CValue CValue_ArrayCalc(const CValue &param1_left,const CValue &param2_right,Fn calc_fn)
{
	CValue result;
	if (param1_left.GetType() == F_TAG_ARRAY && param2_right.GetType() == F_TAG_ARRAY) {
		if ( param1_left.array_size() == 0 ) {
			return param2_right;
		}
		else {
			if ( param2_right.array_size() == 0 ) {
				return param1_left;
			}
			else {
				result.SetType(F_TAG_ARRAY);
				CValueArray::const_iterator it, it2;
				for(it = param1_left.array().begin() ; it != param1_left.array().end() ; ++it) {
					for(it2 = param2_right.array().begin() ; it2 != param2_right.array().end() ; ++it2) {
						result.array().emplace_back(calc_fn((*it),(*it2)));
					}
				}
			}
		}
	}
	else if (param1_left.GetType() == F_TAG_ARRAY) {
		if ( param1_left.array_size() == 0 ) {
			return param2_right;
		}
		else {
			result.SetType(F_TAG_ARRAY);
			const CValue t_vs(param2_right);
			for(CValueArray::const_iterator it = param1_left.array().begin(); it != param1_left.array().end(); it++) {
				result.array().emplace_back(calc_fn(*it,t_vs));
			}
		}
	}
	else if (param2_right.GetType() == F_TAG_ARRAY) {
		if ( param2_right.array_size() == 0 ) {
			return param1_left;
		}
		else {
			result.SetType(F_TAG_ARRAY);
			const CValue t_vs(param1_left);
			for(CValueArray::const_iterator it = param2_right.array().begin(); it != param2_right.array().end(); it++) {
				result.array().emplace_back(calc_fn(t_vs,*it));
			}
		}
	}
	return result;
}

template<class Fn>
bool CValue_ArrayCalc_Subst(CValue &param1_subst,const CValue &param2_right,Fn calc_fn_subst)
{
	CValue result;

	if ( param2_right.GetType() == F_TAG_ARRAY) {
		return false;
	}

	if ( param1_subst.array_size() == 0 ) { //演算対象がない
		param1_subst = param2_right;
		return true;
	}

	param1_subst.SetType(F_TAG_ARRAY);
	const CValue t_vs(param2_right);
	for(CValueArray::iterator it = param1_subst.array().begin(); it != param1_subst.array().end(); it++) {
		calc_fn_subst(*it,t_vs);
	}
	return true;
}

//for normal
class CValue_Add {
public:
	CValue operator()(const CValue &v1,const CValue &v2) const {
		return v1 + v2;
	}
};
class CValue_Sub {
public:
	CValue operator()(const CValue &v1,const CValue &v2) const {
		return v1 - v2;
	}
};
class CValue_Mul {
public:
	CValue operator()(const CValue &v1,const CValue &v2) const {
		return v1 * v2;
	}
};
class CValue_Div {
public:
	CValue operator()(const CValue &v1,const CValue &v2) const {
		return v1 / v2;
	}
};
class CValue_Mod {
public:
	CValue operator()(const CValue &v1,const CValue &v2) const {
		return v1 % v2;
	}
};

//for subst
class CValue_Add_Subst {
public:
	void operator()(CValue &v1,const CValue &v2) const {
		v1 += v2;
	}
};
class CValue_Sub_Subst {
public:
	void operator()(CValue &v1,const CValue &v2) const {
		v1 -= v2;
	}
};
class CValue_Mul_Subst {
public:
	void operator()(CValue &v1,const CValue &v2) const {
		v1 *= v2;
	}
};
class CValue_Div_Subst {
public:
	void operator()(CValue &v1,const CValue &v2) const {
		v1 /= v2;
	}
};
class CValue_Mod_Subst {
public:
	void operator()(CValue &v1,const CValue &v2) const {
		v1 %= v2;
	}
};


/* -----------------------------------------------------------------------
 *  operator + (CValue)
 * -----------------------------------------------------------------------
 */
CValue CValue::operator +(const CValue &value) const
{
	int t = CalcEscalationTypeStr(value.type);
	
	switch(t) {
	case F_TAG_INT:
		return CValue(GetValueInt() + value.GetValueInt());
	case F_TAG_DOUBLE:
		return CValue(GetValueDouble() + value.GetValueDouble());
	case F_TAG_STRING:
		return CValue(GetValueString() + value.GetValueString());
	case F_TAG_ARRAY:
		return CValue_ArrayCalc(*this,value,CValue_Add());
	case F_TAG_HASH:
		// ハッシュは文字列として連結する（配列とは要素ごとに演算）
		if ( type == F_TAG_ARRAY || value.type == F_TAG_ARRAY ) {
			return CValue_ArrayCalc(*this,value,CValue_Add());
		}
		return CValue(GetValueString() + value.GetValueString());
	};
	
	return CValue(value);
}

void CValue::operator +=(const CValue &value) LVALUE_MODIFIER
{
	int t = CalcEscalationTypeStr(value.type);
	if ( t == type ) { //左辺(自身)の型と同じ場合に限り
		if ( t == F_TAG_INT ) {
			i_value += value.GetValueInt();
			return;
		}
		if ( t == F_TAG_DOUBLE ) {
			d_value += value.GetValueDouble();
			return;
		}
		if ( t == F_TAG_STRING ) { //文字列時用パフォーマンス向上コード 長い文字列結合時にだいぶマシに
			// VC6のbasic_stringは容量を32文字ずつしか増やさず、足すたびに全体を複製して2乗の時間がかかるので倍々に確保する
			const yaya::string_t add = value.GetValueString();
			yaya::string_t::size_type need = s_value.size() + add.size();
			if ( need > s_value.capacity() ) {
				s_value.reserve(need * 2);
			}
			s_value += add;
			return;
		}
		if ( t == F_TAG_ARRAY ) { //配列時用パフォーマンス向上コード
			if ( CValue_ArrayCalc_Subst(*this,value,CValue_Add_Subst()) ) { return; }
		}
	}
	*this = operator+(value);
}

/* -----------------------------------------------------------------------
 *  operator - (CValue)
 * -----------------------------------------------------------------------
 */
CValue CValue::operator -(const CValue &value) const
{
	int t = CalcEscalationTypeNum(value.type);
	
	switch(t) {
	case F_TAG_INT:
		return CValue(GetValueInt() - value.GetValueInt());
	case F_TAG_DOUBLE:
		return CValue(GetValueDouble() - value.GetValueDouble());
	case F_TAG_ARRAY:
		return CValue_ArrayCalc(*this,value,CValue_Sub());
	case F_TAG_HASH:
		if ( type == F_TAG_ARRAY || value.type == F_TAG_ARRAY ) {
			return CValue_ArrayCalc(*this,value,CValue_Sub());
		}
		break;
	};
	
	return CValue(value);
}

void CValue::operator -=(const CValue &value) LVALUE_MODIFIER
{
	int t = CalcEscalationTypeStr(value.type);
	if ( t == type ) { //左辺(自身)の型と同じ場合に限り
		if ( t == F_TAG_INT ) {
			i_value -= value.GetValueInt();
			return;
		}
		if ( t == F_TAG_DOUBLE ) {
			d_value -= value.GetValueDouble();
			return;
		}
		if ( t == F_TAG_ARRAY ) { //配列時用パフォーマンス向上コード
			if ( CValue_ArrayCalc_Subst(*this,value,CValue_Sub_Subst()) ) { return; }
		}
	}
	*this = operator-(value);
}

/* -----------------------------------------------------------------------
 *  operator * (CValue)
 * -----------------------------------------------------------------------
 */
CValue CValue::operator *(const CValue &value) const
{
	int t = CalcEscalationTypeNum(value.type);
	
	switch(t) {
	case F_TAG_INT:
		return CValue(GetValueInt() * value.GetValueInt());
	case F_TAG_DOUBLE:
		return CValue(GetValueDouble() * value.GetValueDouble());
	case F_TAG_ARRAY:
		return CValue_ArrayCalc(*this,value,CValue_Mul());
	case F_TAG_HASH:
		if ( type == F_TAG_ARRAY || value.type == F_TAG_ARRAY ) {
			return CValue_ArrayCalc(*this,value,CValue_Mul());
		}
		break;
	};
	
	return CValue(value);
}

void CValue::operator *=(const CValue &value) LVALUE_MODIFIER
{
	int t = CalcEscalationTypeStr(value.type);
	if ( t == type ) { //左辺(自身)の型と同じ場合に限り
		if ( t == F_TAG_ARRAY ) { //配列時用パフォーマンス向上コード
			if ( CValue_ArrayCalc_Subst(*this,value,CValue_Mul_Subst()) ) { return; }
		}
	}
	*this = operator*(value);
}

/* -----------------------------------------------------------------------
 *  operator / (CValue)
 * -----------------------------------------------------------------------
 */
CValue CValue::operator /(const CValue &value) const
{
	int t = CalcEscalationTypeNum(value.type);
	
	switch(t) {
	case F_TAG_INT:
		{
			yaya::int_t denom = value.GetValueInt();
			if ( denom == -1 ) {
				// INT64_MIN / -1 はCPUが例外を出すので符号の反転で済ませる（INT64_MINはそのまま）
				return CValue((yaya::int_t)(0 - (std::uint64_t)GetValueInt()));
			}
			else if ( denom ) {
				return CValue(GetValueInt() / denom);
			}
			else {
				return CValue(GetValueInt());
			}
		}
	case F_TAG_DOUBLE:
		{
			double denom = value.GetValueDouble();
			if ( denom ) {
				return CValue(GetValueDouble() / denom);
			}
			else {
				return CValue(GetValueDouble());
			}
		}
	case F_TAG_ARRAY:
		return CValue_ArrayCalc(*this,value,CValue_Div());
	case F_TAG_HASH:
		if ( type == F_TAG_ARRAY || value.type == F_TAG_ARRAY ) {
			return CValue_ArrayCalc(*this,value,CValue_Div());
		}
		break;
	};
	
	return CValue(value);
}

void CValue::operator /=(const CValue &value) LVALUE_MODIFIER
{
	int t = CalcEscalationTypeStr(value.type);
	if ( t == type ) { //左辺(自身)の型と同じ場合に限り
		if ( t == F_TAG_ARRAY ) { //配列時用パフォーマンス向上コード
			if ( CValue_ArrayCalc_Subst(*this,value,CValue_Div_Subst()) ) { return; }
		}
	}
	*this = operator/(value);
}

/* -----------------------------------------------------------------------
 *  operator % (CValue)
 * -----------------------------------------------------------------------
 */
CValue CValue::operator %(const CValue &value) const
{
	int t = CalcEscalationTypeNum(value.type);
	
	switch(t) {
	case F_TAG_INT:
	case F_TAG_DOUBLE:
		{
			yaya::int_t denom = value.GetValueInt();
			if ( denom == -1 ) {
				// INT64_MIN % -1 はCPUが例外を出すが、-1で割った余りは常に0
				return CValue((yaya::int_t)0);
			}
			else if ( denom ) {
				return CValue(GetValueInt() % denom);
			}
			else {
				return CValue(GetValueInt());
			}
		}
	case F_TAG_ARRAY:
		return CValue_ArrayCalc(*this,value,CValue_Mod());
	case F_TAG_HASH:
		if ( type == F_TAG_ARRAY || value.type == F_TAG_ARRAY ) {
			return CValue_ArrayCalc(*this,value,CValue_Mod());
		}
		break;
	};
	
	return CValue(value);
}

void CValue::operator %=(const CValue &value) LVALUE_MODIFIER
{
	int t = CalcEscalationTypeStr(value.type);
	if ( t == type ) { //左辺(自身)の型と同じ場合に限り
		if ( t == F_TAG_ARRAY ) { //配列時用パフォーマンス向上コード
			if ( CValue_ArrayCalc_Subst(*this,value,CValue_Mod_Subst()) ) { return; }
		}
	}
	*this = operator%(value);
}

/* -----------------------------------------------------------------------
 *  operator [] (CValue)
 *
 *  thisの型がyaya::string_tの場合は簡易配列、array()の場合は配列扱いです。
 *  int/doubleは要素が1つの配列とみなし、序数が0ならその値が返されます。
 *
 *  序数が範囲外の場合やハッシュのキーが無い場合は、未定義の変数と同じくVOIDを返します。
 *  範囲指定が範囲外の場合は、空の範囲（文字列なら空文字列、配列なら空の配列）を返します。
 *
 *  引数の型は常にarray()であり、特定のフォーマットに準拠している必要があります。
 *  （呼び出し側でそのように成形する必要があります）
 * -----------------------------------------------------------------------
 */
CValue CValue::operator [](const CValue &value) const
{
	size_t	order, order1;
	yaya::string_t	delimiter;
	int	aoflg = value.DecodeArrayOrder(order, order1, delimiter);

	if (type == F_TAG_INT || type == F_TAG_DOUBLE) {
		// 数値　序数が0ならthis、それ以外は範囲外
		if (!order)
			return *this;
		else if (aoflg)
			return CValue(F_TAG_ARRAY, 0/*dmy*/);
		else
			return CValue();
	}
	if (type == F_TAG_STRING) {
		// 簡易配列

		// 文字列をデリミタで分割
		if (delimiter.empty())
			delimiter = VAR_DELIMITER;
		std::vector<yaya::string_t>	s_array;
		size_t	sz = SplitToMultiString(s_value, &s_array, delimiter);
		// 値の取得
		if (aoflg) {
			// 範囲あり
			if (order1 < 0 || order >= sz)
				return CValue(yaya::string_t());
			else {
				size_t	s_index = (size_t)std::max<yaya::int_t>(static_cast<yaya::int_t>(order), 0);
				size_t	e_index = (size_t)std::min<yaya::int_t>(static_cast<yaya::int_t>(order1) + 1, sz);
				size_t	i       = 0;
				size_t	j       = 0;
				yaya::string_t	result_str;
				for(std::vector<yaya::string_t>::iterator it = s_array.begin();
					it != s_array.end(); it++, i++) {
					if (s_index <= i && i < e_index) {
						if (j)
							result_str += delimiter;
						j = 1;
						result_str += *it;
					}
					else if (i >= e_index)
						break;
				}
				return result_str;
			}
		}
		else {
			// 範囲なし
			if (0 <= order && order < sz)
				return CValue(s_array[order]);
			else 
				return CValue();
		}
	}
	else if (type == F_TAG_ARRAY) {
		// 汎用配列

		size_t	sz = array_size();
		// 値の取得
		if (aoflg) {
			// 範囲あり
			if (order1 < 0 || order >= sz)
				return CValue(F_TAG_ARRAY, 0/*dmy*/);
			else {
				size_t	s_index = (size_t)std::max<yaya::int_t>(order, 0);
				size_t	e_index = (size_t)std::min<yaya::int_t>((yaya::int_t)order1 + 1, sz);
				size_t	i       = 0;
				CValue	result_array(F_TAG_ARRAY, 0/*dmy*/);
				for(CValueArray::const_iterator it = array().begin();
					it != array().end(); it++, i++) {
					if (s_index <= i && i < e_index)
						result_array.array().emplace_back(*it);
					else if (i >= e_index)
						break;
				}
				return result_array;
			}
		}
		else {
			// 範囲なし
			if (0 <= order && order < sz) {
				return CValue(array()[order]);
			}
			else {
				return CValue();
			}
		}
	}
    else if (type == F_TAG_HASH)
    {
        if (!aoflg)
        {
            if (hash().count(value.array()[0]))
            {
                return CValue(hash().find(value.array()[0])->second);
            }
            else {
                return CValue();
            }
        }
		// ハッシュの範囲指定は従来どおり空文字列
		return CValue(yaya::string_t());
    }

	// VOIDは要素を持たない
	return CValue();
}

/* -----------------------------------------------------------------------
 *  operator == / != (CValue)
 * -----------------------------------------------------------------------
 */
int CValue::Compare(const CValue &value) const
{
	int t = CalcEscalationTypeStr(value.type);

	switch(t) {
	case F_TAG_VOID:
		return 1; //VOID型同士の演算はTRUE
	case F_TAG_INT:
		return GetValueInt() == value.GetValueInt();
	case F_TAG_DOUBLE:
		return GetValueDouble() == value.GetValueDouble();
	case F_TAG_STRING:
		return GetValueString() == value.GetValueString();
	case F_TAG_ARRAY: {
			if (value.type == F_TAG_ARRAY) {
				size_t	len = array_size();
				if (len != value.array_size())
					return 0;
				else {
					CValueArray::const_iterator it, it2;
					size_t	i = 0;
					for(it = array().begin(), it2 = value.array().begin();
						it != array().end() && it2 != value.array().end(); it++, it2++)		
						i += it->Compare(*it2);
					return (i == len);
				}
			}
			else {
				return 0;
			}
		}
	case F_TAG_HASH:
		if (type == F_TAG_HASH && value.type == F_TAG_HASH) {
			if (hash_size() != value.hash_size())
				return 0;
			// キーの一致はハッシュの順序（CValueLess）と揃える
			CValueLess less;
			CValueHash::const_iterator it, it2;
			for(it = hash().begin(), it2 = value.hash().begin();
				it != hash().end() && it2 != value.hash().end(); it++, it2++) {
				if (less(it->first, it2->first) || less(it2->first, it->first) || !it->second.Compare(it2->second))
					return 0;
			}
			return 1;
		}
		else {
			return 0;
		}
	}

	return 0;
}

/* -----------------------------------------------------------------------
 *  CValueLess
 *
 *  ハッシュのキーや集合の要素の順序（std::map/std::set用）です。
 * -----------------------------------------------------------------------
 */
static bool CValueLess_IsNaN(double d)
{
#if defined(_MSC_VER)
	return _isnan(d) != 0;
#else
	return d != d;
#endif
}

// 文字列が正規形の整数（先頭の0や"-0"、"+"、空白を含まず、64bitに収まる）なら値を返す
static bool CValueLess_ParseCanonicalInt(const yaya::string_t &s, yaya::int_t &out)
{
	size_t n = s.size();
	size_t p = 0;
	bool neg = false;

	if (n == 0) {
		return false;
	}
	if (s[0] == L'-') {
		neg = true;
		p = 1;
		if (n == 1) {
			return false;
		}
	}
	if (s[p] == L'0') {
		if (n == 1) {
			out = 0;
			return true;
		}
		return false;
	}
	if (n - p > 19) {
		return false;
	}

	// 2^63
	const std::uint64_t int_min_abs = ULL_DEF(1) << 63;
	const std::uint64_t limit = neg ? int_min_abs : int_min_abs - 1;
	std::uint64_t acc = 0;
	for ( ; p < n; ++p) {
		if (s[p] < L'0' || s[p] > L'9') {
			return false;
		}
		std::uint64_t digit = s[p] - L'0';
		if (acc > (limit - digit) / 10) {
			return false;
		}
		acc = acc * 10 + digit;
	}

	if (neg) {
		out = -static_cast<yaya::int_t>(acc - 1) - 1; // -2^63でも溢れない
	}
	else {
		out = static_cast<yaya::int_t>(acc);
	}
	return true;
}

// 整数と実数を誤差なく比較する（dはNaNでないこと）
static int CValueLess_CompareIntDouble(yaya::int_t i, double d)
{
	if (d >= 9223372036854775808.0) {
		return -1;
	}
	if (d < -9223372036854775808.0) {
		return 1;
	}
	yaya::int_t di = static_cast<yaya::int_t>(d);
	if (i < di) {
		return -1;
	}
	if (i > di) {
		return 1;
	}
	double dd = static_cast<double>(di);
	if (d > dd) {
		return -1;
	}
	if (d < dd) {
		return 1;
	}
	return 0;
}

// スカラーのキーを 0=整数 1=実数 2=文字列 に分類する
// 整数の正規形の文字列は整数として扱う（h[1]とh["1"]を同じキーにするため）
enum { CVALUELESS_INT = 0, CVALUELESS_DOUBLE, CVALUELESS_STRING };

static int CValueLess_ScalarKind(const CValue &v, yaya::int_t &i)
{
	switch(v.GetType()) {
	case F_TAG_INT:
		i = v.i_value;
		return CVALUELESS_INT;
	case F_TAG_DOUBLE:
		return CVALUELESS_DOUBLE;
	case F_TAG_STRING:
		if (CValueLess_ParseCanonicalInt(v.s_value, i)) {
			return CVALUELESS_INT;
		}
		return CVALUELESS_STRING;
	default:
		return CVALUELESS_STRING;
	}
}

static bool CValueLess_Scalar(const CValue &lhs, const CValue &rhs)
{
	// 数値（整数・実数）< 文字列
	// 数値同士は数値として比較し、NaNは数値の最後に置く。文字列同士は文字列として比較する
	yaya::int_t li = 0, ri = 0;
	int lk = CValueLess_ScalarKind(lhs, li);
	int rk = CValueLess_ScalarKind(rhs, ri);

	bool lnum = lk != CVALUELESS_STRING;
	bool rnum = rk != CVALUELESS_STRING;
	if (lnum != rnum) {
		return lnum;
	}

	if (lnum) {
		if (lk == CVALUELESS_INT && rk == CVALUELESS_INT) {
			return li < ri;
		}
		bool lnan = lk == CVALUELESS_DOUBLE && CValueLess_IsNaN(lhs.d_value);
		bool rnan = rk == CVALUELESS_DOUBLE && CValueLess_IsNaN(rhs.d_value);
		if (lnan || rnan) {
			return !lnan && rnan;
		}
		if (lk == CVALUELESS_DOUBLE && rk == CVALUELESS_DOUBLE) {
			return lhs.d_value < rhs.d_value;
		}
		if (lk == CVALUELESS_INT) {
			return CValueLess_CompareIntDouble(li, rhs.d_value) < 0;
		}
		return CValueLess_CompareIntDouble(ri, lhs.d_value) > 0;
	}

	static const yaya::string_t empty;
	const yaya::string_t &ls = (lhs.GetType() == F_TAG_STRING) ? lhs.s_value : empty;
	const yaya::string_t &rs = (rhs.GetType() == F_TAG_STRING) ? rhs.s_value : empty;
	return ls < rs;
}

static int CValueLess_Class(const CValue &v)
{
	switch(v.GetType()) {
	case F_TAG_ARRAY: return 1;
	case F_TAG_HASH:  return 2;
	default:          return 0;
	}
}

bool CValueLess::operator()(const CValue &lhs, const CValue &rhs) const
{
	// スカラー < 配列 < ハッシュ
	// （CValue::Lessは配列/ハッシュを扱えないため、それらをキーや集合の要素にした際に
	// 　全て同一視されないよう、ここで順序を決める）
	int lc = CValueLess_Class(lhs);
	int rc = CValueLess_Class(rhs);
	if (lc != rc) {
		return lc < rc;
	}

	if (lc == 1) {
		// 配列：要素を先頭から比較
		CValueArray::const_iterator it = lhs.array().begin(), it2 = rhs.array().begin();
		for( ; it != lhs.array().end() && it2 != rhs.array().end(); ++it, ++it2) {
			if ((*this)(*it, *it2))
				return true;
			if ((*this)(*it2, *it))
				return false;
		}
		return it == lhs.array().end() && it2 != rhs.array().end();
	}
	else if (lc == 2) {
		// ハッシュ：キー、値の順で先頭から比較
		CValueHash::const_iterator it = lhs.hash().begin(), it2 = rhs.hash().begin();
		for( ; it != lhs.hash().end() && it2 != rhs.hash().end(); ++it, ++it2) {
			if ((*this)(it->first, it2->first))
				return true;
			if ((*this)(it2->first, it->first))
				return false;
			if ((*this)(it->second, it2->second))
				return true;
			if ((*this)(it2->second, it->second))
				return false;
		}
		return it == lhs.hash().end() && it2 != rhs.hash().end();
	}

	return CValueLess_Scalar(lhs, rhs);
}

/* -----------------------------------------------------------------------
 *  operator > | <= (CValue)
 * -----------------------------------------------------------------------
 */
int CValue::Great(const CValue &value) const
{
	int t = CalcEscalationTypeStr(value.type);

	if (t == F_TAG_INT) {
		return GetValueInt() > value.GetValueInt();
	}
	else if (t == F_TAG_DOUBLE) {
		return GetValueDouble() > value.GetValueDouble();
	}
	else if (t == F_TAG_STRING) {
		return GetValueString() > value.GetValueString();
	}
	return 0;

}

/* -----------------------------------------------------------------------
 *  operator < / >= (CValue)
 * -----------------------------------------------------------------------
 */
int CValue::Less(const CValue &value) const
{
	int t = CalcEscalationTypeStr(value.type);

	if (t == F_TAG_INT) {
		return GetValueInt() < value.GetValueInt();
	}
	else if (t == F_TAG_DOUBLE) {
		return GetValueDouble() < value.GetValueDouble();
	}
	else if (t == F_TAG_STRING) {
		return GetValueString() < value.GetValueString();
	}
	return 0;
}




