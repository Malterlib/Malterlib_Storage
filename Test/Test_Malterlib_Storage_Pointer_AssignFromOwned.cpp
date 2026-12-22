// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

using namespace NMib;
using namespace NMib::NStorage;

namespace
{
	struct CSharedNode;
	struct CSharedWithWeakNode;
}

DMibDefineSharedPointerType(CSharedNode, false, false);
DMibDefineSharedPointerType(CSharedWithWeakNode, false, false);

namespace
{
	constinit aint g_nAlive = 0;

	struct CNodeBase
	{
		CNodeBase(int _Value);
		~CNodeBase();

		int m_Value;
	};

	CNodeBase::CNodeBase(int _Value)
		: m_Value(_Value)
	{
		++g_nAlive;
	}

	CNodeBase::~CNodeBase()
	{
		--g_nAlive;
	}

	// A node owns the next one, so letting go of a node before the next one has been taken over ends both
	struct CSharedNode : public CNodeBase
	{
		using CNodeBase::CNodeBase;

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

		DMibTestSuite("SharedMove")
		{
			fg_TestAssignNext<CSharedNode>
				(
					[](auto &o_pNode)
					{
						o_pNode = fg_Move(o_pNode->m_pNext);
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

		DMibTestSuite("UniqueMove")
		{
			fg_TestAssignNext<CUniqueNode>
				(
					[](auto &o_pNode)
					{
						o_pNode = fg_Move(o_pNode->m_pNext);
					}
				)
			;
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

			TCUniquePointer<int> pUnique = fg_Construct(6);
			auto &pUniqueAlias = pUnique;
			pUnique = fg_Move(pUniqueAlias);
			DMibAssertTrue(!!pUnique);
			DMibExpect(*pUnique, ==, 6);
		};
	}

	DMibTestRegister(CPointerAssignFromOwned_Tests, Malterlib::Storage);
}
