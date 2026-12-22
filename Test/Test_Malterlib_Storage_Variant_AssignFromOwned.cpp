// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

using namespace NMib;
using namespace NMib::NStorage;
using namespace NMib::NStr;

namespace
{
	struct CVariantNode;
	struct COptionalNode;
}

DMibDefineSharedPointerType(CVariantNode, false, false);
DMibDefineSharedPointerType(COptionalNode, false, false);

namespace
{
	// A value that shows when it is read after its end
	struct CMarkedValue
	{
		CMarkedValue(int _Value);
		CMarkedValue(CMarkedValue const &_Other) = default;
		CMarkedValue &operator = (CMarkedValue const &_Other) = default;
		~CMarkedValue();

		int m_Value;
	};

	CMarkedValue::CMarkedValue(int _Value)
		: m_Value(_Value)
	{
	}

	CMarkedValue::~CMarkedValue()
	{
		fg_Volatile(m_Value) = -1;
	}

	using CVariantTree = TCVariant<int, CMarkedValue, TCSharedPointer<CVariantNode>>;

	// A variant can own a node, and through it the variant it is assigned from
	struct CVariantNode
	{
		CVariantTree m_Child;
	};

	// An optional can hold a node, and through it the optional it is assigned from
	struct COptionalNode
	{
		CStr m_Value;
		TCOptional<TCSharedPointer<COptionalNode>> m_Next;
	};

	struct CVariantAssignFromOwned_Tests : public NTest::CTest
	{
		void f_DoTests();
	};

	CVariantTree fg_MakeTree()
	{
		TCSharedPointer<CVariantNode> pNode = fg_Construct();
		pNode->m_Child = CMarkedValue(5);
		return pNode;
	}

	void CVariantAssignFromOwned_Tests::f_DoTests()
	{
		DMibTestSuite("Copy")
		{
			CVariantTree Tree = fg_MakeTree();
			auto const &Child = Tree.f_Get<2>()->m_Child;
			Tree = Child;
			DMibExpect(Tree.f_Get<1>().m_Value, ==, 5);
		};

		DMibTestSuite("CopyNonConst")
		{
			CVariantTree Tree = fg_MakeTree();
			Tree = Tree.f_Get<2>()->m_Child;
			DMibExpect(Tree.f_Get<1>().m_Value, ==, 5);
		};

		DMibTestSuite("Move")
		{
			CVariantTree Tree = fg_MakeTree();
			Tree = fg_Move(Tree.f_Get<2>()->m_Child);
			DMibExpect(Tree.f_Get<1>().m_Value, ==, 5);
		};

		DMibTestSuite("ValueCopy")
		{
			TCVariant<int, CMarkedValue> Value = CMarkedValue(5);
			Value = Value.f_Get<1>();
			DMibExpect(Value.f_Get<1>().m_Value, ==, 5);
		};

		DMibTestSuite("ValueMove")
		{
			TCVariant<int, CMarkedValue> Value = CMarkedValue(5);
			Value = fg_Move(Value.f_Get<1>());
			DMibExpect(Value.f_Get<1>().m_Value, ==, 5);
		};

		DMibTestSuite("Optional")
		{
			CStr const Expected = "A value that needs an allocation of its own to be stored";

			auto fMake = [&]
				{
					TCSharedPointer<COptionalNode> pLast = fg_Construct();
					pLast->m_Value = Expected;
					TCSharedPointer<COptionalNode> pFirst = fg_Construct();
					pFirst->m_Next = pLast;
					return TCOptional<TCSharedPointer<COptionalNode>>(pFirst);
				}
			;

			auto Copied = fMake();
			Copied = (*Copied)->m_Next;
			DMibExpect((*Copied)->m_Value, ==, Expected);

			auto Moved = fMake();
			Moved = fg_Move((*Moved)->m_Next);
			DMibExpect((*Moved)->m_Value, ==, Expected);
		};

		DMibTestSuite("ToItself")
		{
			CVariantTree Tree = CMarkedValue(5);
			auto &Alias = Tree;

			{
				DMibTestPath("Copy");
				Tree = Alias;
				DMibExpect(Tree.f_Get<1>().m_Value, ==, 5);
			}

			{
				DMibTestPath("Move");
				Tree = fg_Move(Alias);
				DMibExpect(Tree.f_Get<1>().m_Value, ==, 5);
			}
		};
	}

	DMibTestRegister(CVariantAssignFromOwned_Tests, Malterlib::Storage);
}
