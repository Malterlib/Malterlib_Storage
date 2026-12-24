// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

using namespace NMib;
using namespace NMib::NStorage;

namespace
{
	struct CSharedNode;
	struct CSharedWithWeakNode;
}

DMibDefineSharedPointerType(CSharedNode, true, false);
DMibDefineSharedPointerType(CSharedWithWeakNode, false, false);

namespace
{
	constinit aint g_nAlive = 0;

	struct CNodeBase
	{
		CNodeBase(int _Value);
		CNodeBase(CNodeBase const &_Other);
		~CNodeBase();

		int m_Value;
	};

	CNodeBase::CNodeBase(int _Value)
		: m_Value(_Value)
	{
		++g_nAlive;
	}

	CNodeBase::CNodeBase(CNodeBase const &_Other)
		: m_Value(fg_Volatile(_Other.m_Value))
	{
		++g_nAlive;
	}

	CNodeBase::~CNodeBase()
	{
		fg_Volatile(m_Value) = -1;
		--g_nAlive;
	}

	// A node owns the next one, so letting go of a node before the next one has been taken over ends both
	struct CSharedNode : public CNodeBase
	{
		using CNodeBase::CNodeBase;

		CIntrusiveRefCount m_RefCount;
		TCSharedPointer<CSharedNode> m_pNext;
	};

	struct CSharedWithWeakNode : public CNodeBase
	{
		using CNodeBase::CNodeBase;

		TCSharedPointer<CSharedWithWeakNode, CSupportWeakTag> m_pNext;
	};

	struct CUniqueNode : public CNodeBase
	{
		using CNodeBase::CNodeBase;

		TCUniquePointer<CUniqueNode> m_pNext;
	};

	// An allocator with state: it counts what is deleted through it, and a moved-from one has nothing to count in
	struct CCountingDeleter
	{
		CCountingDeleter() = default;
		CCountingDeleter(aint *_pDeletes);
		CCountingDeleter(CCountingDeleter const &_Other) = default;
		CCountingDeleter(CCountingDeleter &&_Other);
		~CCountingDeleter();

		CCountingDeleter &operator = (CCountingDeleter const &_Other) = default;
		CCountingDeleter &operator = (CCountingDeleter &&_Other);

		template <typename tf_CObject>
		void operator () (tf_CObject *_pObject) const;

		aint *m_pDeletes = nullptr;
	};

	CCountingDeleter::CCountingDeleter(aint *_pDeletes)
		: m_pDeletes(_pDeletes)
	{
	}

	CCountingDeleter::CCountingDeleter(CCountingDeleter &&_Other)
		: m_pDeletes(fg_Exchange(_Other.m_pDeletes, nullptr))
	{
	}

	CCountingDeleter::~CCountingDeleter() = default;

	CCountingDeleter &CCountingDeleter::operator = (CCountingDeleter &&_Other)
	{
		m_pDeletes = fg_Exchange(_Other.m_pDeletes, nullptr);
		return *this;
	}

	template <typename tf_CObject>
	void CCountingDeleter::operator () (tf_CObject *_pObject) const
	{
		if (m_pDeletes)
			++*m_pDeletes;

		NMemory::CDefaultAllocator Allocator;
		fg_DeleteObject(Allocator, _pObject);
	}

	struct CPointerAssignFromOwned_Tests : public NTest::CTest
	{
		void f_DoTests();
	};

	template <typename tf_CNode, typename tf_FAssign>
	void fg_TestAssignNext(tf_FAssign const &_fAssign)
	{
		g_nAlive = 0;
		{
			decltype(tf_CNode::m_pNext) pNode = fg_Construct(1);
			pNode->m_pNext = fg_Construct(2);
			pNode->m_pNext->m_pNext = fg_Construct(3);

			_fAssign(pNode);

			DMibAssertTrue(!!pNode);
			DMibExpect(pNode->m_Value, ==, 2);
			DMibExpect(g_nAlive, ==, 2);
		}
		DMibExpect(g_nAlive, ==, 0)(NTest::ETestFlag_Aggregated);
	}

	void CPointerAssignFromOwned_Tests::f_DoTests()
	{
		DMibTestSuite("SharedCopy")
		{
			fg_TestAssignNext<CSharedNode>
				(
					[](auto &o_pNode)
					{
						o_pNode = o_pNode->m_pNext;
					}
				)
			;
		};

		DMibTestSuite("SharedWithWeakCopy")
		{
			fg_TestAssignNext<CSharedWithWeakNode>
				(
					[](auto &o_pNode)
					{
						o_pNode = o_pNode->m_pNext;
					}
				)
			;
		};

		DMibTestSuite("UniqueConstruct")
		{
			TCUniquePointer<CUniqueNode> pNode = fg_Construct(1);
			pNode->m_pNext = fg_Construct(5);

			{
				DMibTestPath("Construct");
				pNode = fg_Construct(pNode->m_pNext->m_Value);
				DMibExpect(pNode->m_Value, ==, 5);
			}

			{
				DMibTestPath("Move");
				TCUniquePointer<TCUniquePointer<CNodeBase>> pOuter = fg_Construct(fg_Construct(5));
				auto *pInner = pOuter->f_Get();
				pOuter = fg_Construct(fg_Move(*pOuter));
				DMibExpect(pOuter->f_Get(), ==, pInner);
			}

			{
				DMibTestPath("Copy");
				TCUniquePointer<CNodeBase> pValue = fg_Construct(5);
				auto &pAlias = pValue;
				pValue = fg_Copy(pAlias);
				DMibAssertTrue(!!pValue);
				DMibExpect(pValue->m_Value, ==, 5);
			}
		};

		DMibTestSuite("SharedExplicit")
		{
			g_nAlive = 0;
			{
				TCSharedPointer<CSharedNode> pNode = fg_Construct(1);
				pNode->m_pNext = fg_Construct(2);

				{
					DMibTestPath("Owned");
					pNode = fg_Explicit(pNode->m_pNext.f_Get());
					DMibAssertTrue(!!pNode);
					DMibExpect(pNode->m_Value, ==, 2);
				}

				{
					DMibTestPath("Itself");
					pNode = fg_Explicit(pNode.f_Get());
					DMibAssertTrue(!!pNode);
					DMibExpect(pNode->m_Value, ==, 2);
				}
			}
			DMibExpect(g_nAlive, ==, 0)(NTest::ETestFlag_Aggregated);
		};

		DMibTestSuite("ToItself")
		{
			TCSharedPointer<int, CSupportWeakTag> pShared = fg_Construct(5);
			auto &pSharedAlias = pShared;
			pShared = pSharedAlias;
			DMibAssertTrue(!!pShared);
			DMibExpect(*pShared, ==, 5);

			TCWeakPointer<int> pWeak = pShared;
			auto &pWeakAlias = pWeak;
			pWeak = pWeakAlias;
			DMibExpect(pWeak.f_Lock().f_Get(), ==, pShared.f_Get());
		};

		DMibTestSuite("AllocatorWithState")
		{
			using CAllocator = NMemory::TCAllocator_FunctorDeleter<CCountingDeleter, NMemory::CDefaultAllocator>;
			using CPointer = TCSharedPointer<CSharedNode, CAllocator>;

			aint nDeletes = 0;
			g_nAlive = 0;
			{
				NMemory::CDefaultAllocator Allocator;
				CPointer pFirst(fg_Attach(fg_ConstructObject<CSharedNode>(Allocator, 1)), CCountingDeleter(&nDeletes));
				CPointer pSecond(fg_Attach(fg_ConstructObject<CSharedNode>(Allocator, 2)), CCountingDeleter(&nDeletes));

				auto &pFirstAlias = pFirst;
				pFirst = pFirstAlias;
				DMibAssertTrue(!!pFirst);
				DMibExpect(pFirst->m_Value, ==, 1);
				DMibExpect(nDeletes, ==, 0);

				pFirst = pSecond;
				DMibExpect(pFirst->m_Value, ==, 2);
				DMibExpect(nDeletes, ==, 1);
			}
			DMibExpect(nDeletes, ==, 2);
			DMibExpect(g_nAlive, ==, 0);
		};
	}

	DMibTestRegister(CPointerAssignFromOwned_Tests, Malterlib::Storage);
}
