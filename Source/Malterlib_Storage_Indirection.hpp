// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

#include <Mib/Core/Core>

namespace NMib::NStorage::NIndirection
{
	template <typename t_CType, typename t_CAllocator>
	t_CAllocator &TCIndirection<t_CType, t_CAllocator>::fp_GetAllocator()
	{
		return mp_Data;
	}

	template <typename t_CType, typename t_CAllocator>
	template <typename tf_CDummy>
	void TCIndirection<t_CType, t_CAllocator>::fp_Delete()
	{
		if (mp_Data.m_pPointTo)
		{
			fg_DeleteObject(fp_GetAllocator(), (t_CType *)mp_Data.m_pPointTo);
			mp_Data.m_pPointTo = nullptr;
		}
	}

	template <typename t_CType, typename t_CAllocator>
	void TCIndirection<t_CType, t_CAllocator>::fp_Delete()
	{
		fp_Delete<t_CType>();
	}

	template <typename t_CType, typename t_CAllocator>
	template <typename tf_CDummy>
	void TCIndirection<t_CType, t_CAllocator>::fp_Create()
	{
		mp_Data.m_pPointTo = fg_ConstructObject<t_CType>(fp_GetAllocator());
	}

	template <typename t_CType, typename t_CAllocator>
	void TCIndirection<t_CType, t_CAllocator>::fp_Create()
	{
		fp_Create<t_CType>();
	}

	template <typename t_CType, typename t_CAllocator>
	mark_artificial mark_nodebug inline_always t_CType const &TCIndirection<t_CType, t_CAllocator>::f_Get() const &
	{
		return *mp_Data.m_pPointTo;
	}

	template <typename t_CType, typename t_CAllocator>
	mark_artificial mark_nodebug inline_always t_CType &TCIndirection<t_CType, t_CAllocator>::f_Get() &
	{
		return *mp_Data.m_pPointTo;
	}

	template <typename t_CType, typename t_CAllocator>
	mark_artificial mark_nodebug inline_always t_CType &&TCIndirection<t_CType, t_CAllocator>::f_Get() &&
	{
		return fg_Move(*mp_Data.m_pPointTo);
	}

	template <typename t_CType, typename t_CAllocator>
	template <typename ...tfp_CParams>
	mark_artificial inline_always auto TCIndirection<t_CType, t_CAllocator>::operator () (tfp_CParams && ...p_Params)
	{
		return this->f_Get()(fg_Forward<tfp_CParams>(p_Params)...);
	}

	template <typename t_CType, typename t_CAllocator>
	template <typename ...tfp_CParams>
	mark_artificial inline_always auto TCIndirection<t_CType, t_CAllocator>::operator () (tfp_CParams && ...p_Params) const
	{
		return this->f_Get()(fg_Forward<tfp_CParams>(p_Params)...);
	}

	template <typename t_CType, typename t_CAllocator>
	template <typename tf_CMemberPtr>
	mark_artificial mark_nodebug inline_always auto TCIndirection<t_CType, t_CAllocator>::operator ->* (tf_CMemberPtr const &_MemberPtr)
		-> NFunction::TCMemberFunctionBoundFunctor<tf_CMemberPtr, t_CType *>
		requires (NTraits::cIsMemberFunctionPointer<tf_CMemberPtr>)
	{
		return NFunction::fg_MemberFunctionFunctor(_MemberPtr, &(this->f_Get()));
	}

	template <typename t_CType, typename t_CAllocator>
	template <typename tf_CMemberPtr>
	mark_artificial mark_nodebug inline_always auto TCIndirection<t_CType, t_CAllocator>::operator ->* (tf_CMemberPtr const &_MemberPtr)
		-> NTraits::TCAddLValueReference<NTraits::TCRemoveMemberObjectPointer<tf_CMemberPtr>>
		requires (NTraits::cIsMemberObjectPointer<tf_CMemberPtr>)
	{
		return (this->f_Get()).*_MemberPtr;
	}

	template <typename t_CType, typename t_CAllocator>
	template <typename tf_CMemberPtr>
	mark_artificial mark_nodebug inline_always auto TCIndirection<t_CType, t_CAllocator>::operator ->* (tf_CMemberPtr const &_MemberPtr) const
		-> NFunction::TCMemberFunctionBoundFunctor<tf_CMemberPtr, NTraits::TCAddConst<t_CType> *>
		requires (NTraits::cIsMemberFunctionPointer<tf_CMemberPtr>)
	{
		return NFunction::fg_MemberFunctionFunctor(_MemberPtr, &(this->f_Get()));
	}

	template <typename t_CType, typename t_CAllocator>
	template <typename tf_CMemberPtr>
	mark_artificial mark_nodebug inline_always auto TCIndirection<t_CType, t_CAllocator>::operator ->* (tf_CMemberPtr const &_MemberPtr) const
		-> NTraits::TCAddLValueReference<NTraits::TCAddConst<NTraits::TCRemoveMemberObjectPointer<tf_CMemberPtr>>>
		requires (NTraits::cIsMemberObjectPointer<tf_CMemberPtr>)
	{
		return (this->f_Get()).*_MemberPtr;
	}

	template <typename t_CType, typename t_CAllocator>
	TCIndirection<t_CType, t_CAllocator>::TCIndirection()
	{
		this->fp_Create();
	}

	template <typename t_CType, typename t_CAllocator>
	TCIndirection<t_CType, t_CAllocator>::~TCIndirection()
	{
		this->fp_Delete();
	}

	template <typename t_CType, typename t_CAllocator>
	template <typename ...tfp_CParams>
	TCIndirection<t_CType, t_CAllocator>::TCIndirection(tfp_CParams && ...p_Params)
		requires NTraits::cIsPlacementNewConstructibleWith<t_CType, tfp_CParams && ...>
	{
		this->mp_Data.m_pPointTo = fg_ConstructObject<t_CType>(this->fp_GetAllocator(), fg_Forward<tfp_CParams>(p_Params)...);
	}

	template <typename t_CType, typename t_CAllocator>
	TCIndirection<t_CType, t_CAllocator>::TCIndirection(TCIndirection const &_Other)
	{
		this->mp_Data.m_pPointTo = fg_ConstructObject<t_CType>(this->fp_GetAllocator(), _Other.f_Get());
	}

	template <typename t_CType, typename t_CAllocator>
	TCIndirection<t_CType, t_CAllocator>::TCIndirection(TCIndirection &_Other)
	{
		this->mp_Data.m_pPointTo = fg_ConstructObject<t_CType>(this->fp_GetAllocator(), _Other.f_Get());
	}

	template <typename t_CType, typename t_CAllocator>
	TCIndirection<t_CType, t_CAllocator>::TCIndirection(TCIndirection &&_Other)
	{
		static_assert(!t_CAllocator::mc_CanBeStatic, "The object can lie inside the allocator of the source, so it can't be taken over");

		this->mp_Data.m_pPointTo = _Other.mp_Data.m_pPointTo;
		_Other.mp_Data.m_pPointTo = nullptr;
	}

	template <typename t_CType, typename t_CAllocator>
	template <typename tf_CParam0>
	TCIndirection<t_CType, t_CAllocator> &TCIndirection<t_CType, t_CAllocator>::operator = (tf_CParam0 &&_Param0)
	{
		this->f_Get() = fg_Forward<tf_CParam0>(_Param0);
		return *this;
	}

	template <typename t_CType, typename t_CAllocator>
	TCIndirection<t_CType, t_CAllocator> &TCIndirection<t_CType, t_CAllocator>::operator = (TCIndirection const &_Other)
	{
		this->f_Get() = _Other.f_Get();
		return *this;
	}

	template <typename t_CType, typename t_CAllocator>
	TCIndirection<t_CType, t_CAllocator> &TCIndirection<t_CType, t_CAllocator>::operator = (TCIndirection &_Other)
	{
		this->f_Get() = _Other.f_Get();
		return *this;
	}

	template <typename t_CType, typename t_CAllocator>
	TCIndirection<t_CType, t_CAllocator> &TCIndirection<t_CType, t_CAllocator>::operator = (TCIndirection &&_Other)
	{
		static_assert(!t_CAllocator::mc_CanBeStatic, "The object can lie inside the allocator of the source, so it can't be taken over");

		this->fp_Delete();
		this->mp_Data.m_pPointTo = _Other.mp_Data.m_pPointTo;
		_Other.mp_Data.m_pPointTo = nullptr;
		return *this;
	}

	template <typename t_CType, typename t_CAllocator>
	mark_artificial mark_nodebug inline_always TCIndirection<t_CType, t_CAllocator>::operator t_CType const & () const
	{
		return this->f_Get();
	}

	template <typename t_CType, typename t_CAllocator>
	mark_artificial mark_nodebug inline_always TCIndirection<t_CType, t_CAllocator>::operator t_CType & ()
	{
		return this->f_Get();
	}

	template <typename t_CType, typename t_CAllocator>
	template <typename tf_CStream>
	void TCIndirection<t_CType, t_CAllocator>::f_Stream(tf_CStream &_Stream)
	{
		_Stream % this->f_Get();
	}

	template <typename t_CType, typename t_CAllocator>
	template <typename tf_CStr>
	void TCIndirection<t_CType, t_CAllocator>::f_Format(tf_CStr &o_String) const
	{
		o_String += typename tf_CStr::CFormat("{}") << f_Get();
	}

	template <typename t_CType, typename t_CAllocator>
	template <typename tf_CRight>
	auto TCIndirection<t_CType, t_CAllocator>::operator <=> (tf_CRight const &_Right) const noexcept(noexcept(this->f_Get() <=> _Right))
	{
		return this->f_Get() <=> _Right;
	}

	template <typename t_CType, typename t_CAllocator>
	template <typename tf_CType, typename tf_CAllocator>
	auto TCIndirection<t_CType, t_CAllocator>::operator <=> (TCIndirection<tf_CType, tf_CAllocator> const &_Right) const noexcept(noexcept(this->f_Get() <=> _Right.f_Get()))
	{
		return this->f_Get() <=> _Right.f_Get();
	}

	template <typename t_CType, typename t_CAllocator>
	template <typename tf_CRight>
	auto TCIndirection<t_CType, t_CAllocator>::operator == (tf_CRight const &_Right) const noexcept(noexcept(this->f_Get() == _Right))
	{
		return this->f_Get() == _Right;
	}

	template <typename t_CType, typename t_CAllocator>
	template <typename tf_CType, typename tf_CAllocator>
	auto TCIndirection<t_CType, t_CAllocator>::operator == (TCIndirection<tf_CType, tf_CAllocator> const &_Right) const noexcept(noexcept(this->f_Get() == _Right.f_Get()))
	{
		return this->f_Get() == _Right.f_Get();
	}
}

namespace NMib
{
	template <typename tf_CType>
	NStorage::TCIndirection<NTraits::TCDecay<tf_CType>> fg_Indirect(tf_CType &&_Type)
	{
		return NStorage::TCIndirection<NTraits::TCDecay<tf_CType>>(fg_Forward<tf_CType>(_Type));
	}
}
