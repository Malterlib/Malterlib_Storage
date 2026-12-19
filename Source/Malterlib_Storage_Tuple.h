// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

#include <tuple>
#include <Mib/Meta/Meta>

namespace NMib::NStorage
{
	template <typename ...tp_CTypes>
	using TCTuple = std::tuple<tp_CTypes...>;

	namespace NPrivate
	{
		template <typename t_CTuple>
		struct TCTuple_Len;

		// Support any qualifiers
		template <typename t_CType>
		struct TCTuple_Len<t_CType const>
			: public TCTuple_Len<t_CType>
		{
		};

		template <typename t_CType>
		struct TCTuple_Len<t_CType volatile>
			: public TCTuple_Len<t_CType>
		{
		};

		template <typename t_CType>
		struct TCTuple_Len<t_CType const volatile>
			: public TCTuple_Len<t_CType>
		{
		};

		template <typename ...tp_CTypes>
		struct TCTuple_Len<TCTuple<tp_CTypes...>>
			: public NMeta::NPrivate::TCTypeList_Len<NMeta::TCTypeList<tp_CTypes...>>
		{
		};
	}

	template <typename t_CType>
	inline constexpr umint gc_Tuple_Len = NPrivate::TCTuple_Len<t_CType>::mc_Value;

	namespace NPrivate
	{
		template <umint t_Index, typename t_CType>
		struct TCTuple_Get;

		template <umint t_Index, typename ...tp_CTypes>
		struct TCTuple_Get<t_Index, TCTuple<tp_CTypes...>>
		{
			using CType = NMeta::TCTypeList_Get<t_Index, NMeta::TCTypeList<tp_CTypes...>>;
		};

		template <umint t_Index, typename ...tp_CTypes>
		struct TCTuple_Get<t_Index, TCTuple<tp_CTypes...> const>
		{
			using CType = NMeta::TCTypeList_Get<t_Index, NMeta::TCTypeList<tp_CTypes...> const>;
		};

		template <umint t_Index, typename ...tp_CTypes>
		struct TCTuple_Get<t_Index, TCTuple<tp_CTypes...> volatile>
		{
			using CType = NMeta::TCTypeList_Get<t_Index, NMeta::TCTypeList<tp_CTypes...> volatile>;
		};

		template <umint t_Index, typename ...tp_CTypes>
		struct TCTuple_Get<t_Index, TCTuple<tp_CTypes...> const volatile>
		{
			using CType = NMeta::TCTypeList_Get<t_Index, NMeta::TCTypeList<tp_CTypes...> const volatile>;
		};

		template <umint t_Index, typename ...tp_CTypes>
		struct TCTuple_Get<t_Index, NMeta::TCTypeList<tp_CTypes...>>
		{
			using CType = NMeta::TCTypeList_Get<t_Index, NMeta::TCTypeList<tp_CTypes...>>;
		};

		template <umint t_Index, typename ...tp_CTypes>
		struct TCTuple_Get<t_Index, NMeta::TCTypeList<tp_CTypes...> const>
		{
			using CType = NMeta::TCTypeList_Get<t_Index, NMeta::TCTypeList<tp_CTypes...> const>;
		};

		template <umint t_Index, typename ...tp_CTypes>
		struct TCTuple_Get<t_Index, NMeta::TCTypeList<tp_CTypes...> volatile>
		{
			using CType = NMeta::TCTypeList_Get<t_Index, NMeta::TCTypeList<tp_CTypes...> volatile>;
		};

		template <umint t_Index, typename ...tp_CTypes>
		struct TCTuple_Get<t_Index, NMeta::TCTypeList<tp_CTypes...> const volatile>
		{
			using CType = NMeta::TCTypeList_Get<t_Index, NMeta::TCTypeList<tp_CTypes...> const volatile>;
		};
	}

	template <umint t_Index, typename t_CType>
	using TCTuple_Get = NPrivate::TCTuple_Get<t_Index, t_CType>::CType;
}

namespace NMib
{
	namespace NPrivate
	{
		template <umint t_Index, typename t_CTuple>
		concept cIsReferenceElement = NTraits::cIsReference<std::tuple_element_t<t_Index, t_CTuple>>;
	}

	template <umint tf_Index, typename tf_CType>
	DMibUnverified mark_artificial mark_nodebug inline_always auto fg_Get(DMibReturnsPart() tf_CType &&_Tuple) noexcept
		-> NTraits::TCPromoteQualifiers<tf_CType, decltype(std::get<tf_Index>(fg_RemoveQualifiers(fg_Forward<tf_CType>(_Tuple))))>
		requires (!NPrivate::cIsReferenceElement<tf_Index, NTraits::TCRemoveReferenceAndQualifiers<tf_CType>>)
	;

	// What a reference element refers to is not in the tuple
	template <umint tf_Index, typename tf_CType>
	DMibUnverified mark_artificial mark_nodebug inline_always auto fg_Get(DMibReturnsReachable() tf_CType &&_Tuple) noexcept
		-> NTraits::TCPromoteQualifiers<tf_CType, decltype(std::get<tf_Index>(fg_RemoveQualifiers(fg_Forward<tf_CType>(_Tuple))))>
		requires (NPrivate::cIsReferenceElement<tf_Index, NTraits::TCRemoveReferenceAndQualifiers<tf_CType>>)
	;

	template <umint tf_Index, typename tf_CType>
	mark_artificial mark_nodebug inline_always auto fg_GetForward(tf_CType &&_Tuple) noexcept
		-> NTraits::TCPromoteQualifiersAndReference<tf_CType, decltype(std::get<tf_Index>(fg_Forward<tf_CType>(_Tuple)))>
	;
}

namespace NMib::NStorage
{
	template <typename ...tfp_CTypes>
	constexpr inline_always TCTuple<tfp_CTypes & ...> fg_TupleReferences(tfp_CTypes & ...p_Params) noexcept;
	template <typename ...tfp_CParams>
	constexpr auto fg_TupleReferences(tfp_CParams && ...p_Params) -> decltype(std::tie(fg_Forward<tfp_CParams>(p_Params)...));
	static constexpr inline_always TCTuple<> fg_TupleReferences() noexcept;

	template <typename ...tfp_CParams>
	constexpr auto fg_Tuple(tfp_CParams && ...p_Params) -> decltype(std::make_tuple(fg_Forward<tfp_CParams>(p_Params)...));

	template <typename ...tfp_CParams>
	constexpr auto fg_TuplePerfectForward(tfp_CParams && ...p_Params) -> decltype(std::forward_as_tuple(fg_Forward<tfp_CParams>(p_Params)...));

	template <typename ...tfp_CParams>
	constexpr auto fg_TupleConcatenate(tfp_CParams && ...p_Params) -> decltype(std::tuple_cat(fg_Forward<tfp_CParams>(p_Params)...));

	template <typename tf_FFunctor, typename tf_CTuple>
	constexpr auto fg_TupleApply(DMibRunsGivenFunctionInPlace tf_FFunctor &&_fFunctor, tf_CTuple &&_Tuple);

	namespace NPrivate
	{
		template <typename tf_FFunctor, typename tf_CTuple, typename ...tfp_CTypes, umint ...tfp_Indices>
		mark_artificial constexpr inline_always auto fg_TupleApplyAs
			(
				DMibRunsGivenFunctionInPlace tf_FFunctor &&_fFunctor
				, tf_CTuple &&_Tuple
				, NMeta::TCTypeList<tfp_CTypes...> const &_TypeList
				, NMeta::TCIndices<tfp_Indices...> const &_Indices
			)
		;
	}

	template <typename tf_CTypeList, typename tf_FFunctor, typename tf_CTuple>
	mark_artificial constexpr inline_always auto fg_TupleApplyAs(DMibRunsGivenFunctionInPlace tf_FFunctor &&_fFunctor, tf_CTuple &&_Tuple);
}

#include "Malterlib_Storage_Tuple.hpp"

#ifndef DMibPNoShortCuts
using namespace NMib::NStorage;
#endif
