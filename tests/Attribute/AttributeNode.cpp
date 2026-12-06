#include <catch2/catch_all.hpp>

#include "Futurewalker.Attribute.AttributeNode.hpp"
#include "Futurewalker.Attribute.AttributeObserver.hpp"

#include "Futurewalker.Base.Locator.hpp"

using namespace Futurewalker;

FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, IntegerAttribute, 42);

TEST_CASE("AttributeNode")
{
    Locator::Register<UniqueIdentifierManager>();
    auto const uniqueIdManager = Locator::Resolve<UniqueIdentifierManager>();

    SECTION("simple get/set")
    {
        auto node = AttributeNode::Make();
        REQUIRE(*AttributeNode::GetValue<IntegerAttribute>(*node) == 42);
        AttributeNode::SetValue<IntegerAttribute>(*node, 24);
        REQUIRE(*AttributeNode::GetValue<IntegerAttribute>(*node) == 24);
    }

    SECTION("simple connect")
    {
        auto node = AttributeNode::Make();

        struct Observer
        {
            Shared<int> tracker = Shared<int>::Make();
            SInt32 notifyCount = 0;
            auto ReceiveEvent(Event<>& event) -> Bool
            {
                if (event.Is<AttributeEvent::Invalidated>())
                {
                    ++notifyCount;
                }

                return false;
            }

            auto GetTracker() -> Weak<void>
            {
                return tracker;
            }
        } observer;
        AttributeNode::ConnectAttributeEvent<IntegerAttribute>(*node, observer, &Observer::ReceiveEvent);
        AttributeNode::SetValue<IntegerAttribute>(*node, 24);
        REQUIRE(observer.notifyCount == 1);
        REQUIRE(*AttributeNode::GetValue<IntegerAttribute>(*node) == 24);
    }

    SECTION("simple get/set with observer")
    {
        auto node = AttributeNode::Make();
        auto observer = AttributeNode::GetObserver<IntegerAttribute>(*node);
        REQUIRE(*observer.GetValue() == 42);
        observer.SetValue(24);
        REQUIRE(*observer.GetValue() == 24);
    }

    SECTION("simple child get/set")
    {
        auto node = AttributeNode::Make();
        auto child = AttributeNode::Make();
        node->AddChild(child);

        auto observer = AttributeNode::GetObserver<IntegerAttribute>(*child);
        REQUIRE(*observer.GetValue() == 42);
        observer.SetValue(24);
        REQUIRE(*observer.GetValue() == 24);
    }

    SECTION("simple child overloading")
    {
        auto node = AttributeNode::Make();
        auto parentobserver = AttributeNode::GetObserver<IntegerAttribute>(*node);

        auto child = AttributeNode::Make();
        node->AddChild(child);

        auto childobserver = AttributeNode::GetObserver<IntegerAttribute>(*child);

        parentobserver.SetValue(24);

        REQUIRE(*childobserver.GetValue() == 24);
    }

    SECTION("reference to same node")
    {
        SECTION("get default value")
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, ReferencingAttribute, IntegerAttribute);
            auto node = AttributeNode::Make();
            auto observer = AttributeNode::GetObserver<ReferencingAttribute>(*node);
            REQUIRE(*observer.GetValue() == 42);
        }

        SECTION("get default value from other value")
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, ReferencingAttribute, IntegerAttribute);
            auto node = AttributeNode::Make();
            {
                auto observer = AttributeNode::GetObserver<ReferencingAttribute>(*node);
                observer.SetValue(24);
            }
            auto observer = AttributeNode::GetObserver<ReferencingAttribute>(*node);
            REQUIRE(*observer.GetValue() == 24);
        }

        SECTION("changing value")
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, ReferencingAttribute, IntegerAttribute);
            auto node = AttributeNode::Make();
            REQUIRE(*AttributeNode::GetValue<ReferencingAttribute>(*node) == 42);
            AttributeNode::SetValue<ReferencingAttribute>(*node, 24);
            REQUIRE(*AttributeNode::GetValue<ReferencingAttribute>(*node) == 24);
        }

        SECTION("changing value")
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, ReferencingAttribute, IntegerAttribute);
            auto node = AttributeNode::Make();
            REQUIRE(*AttributeNode::GetValue<ReferencingAttribute>(*node) == 42);
            AttributeNode::SetValue<IntegerAttribute>(*node, 24);
            REQUIRE(*AttributeNode::GetValue<ReferencingAttribute>(*node) == 24);
        }

        SECTION("indirect update")
        {
            auto node = AttributeNode::Make();
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr1, 1);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr2, 2);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, Attr3, Attr1);
            AttributeNode::SetReference<Attr3>(*node, Attr2);
            AttributeNode::SetValue<Attr2>(*node, 42);
            REQUIRE(*AttributeNode::GetValue<Attr3>(*node) == 42);
        }

        SECTION("indirect update")
        {
            auto node = AttributeNode::Make();
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr1, 1);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_FUNCTION(SInt32, Attr2, [](SInt32 a) { return a * 2; }, Attr1);
            REQUIRE(*AttributeNode::GetValue<Attr2>(*node) == 2);
            AttributeNode::SetValue<Attr1>(*node, 21);
            REQUIRE(*AttributeNode::GetValue<Attr2>(*node) == 42);
            auto parent = AttributeNode::Make();
            parent->AddChild(node);
            REQUIRE(*AttributeNode::GetValue<Attr2>(*node) == 42);
        }

        SECTION("indirect update")
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr1, 1);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_FUNCTION(SInt32, Attr3, [](SInt32 a) { return a * 2; }, Attr1);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, Attr2, Attr3);

            auto child = AttributeNode::Make();
            auto parent = AttributeNode::Make();
            parent->AddChild(child);

            AttributeNode::SetValue<Attr1>(*child, 21);
            REQUIRE(*AttributeNode::GetValue<Attr2>(*child) == 42);
        }

        SECTION("indirect update")
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr1, 1);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr2, 2);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_FUNCTION(SInt32, Attr3, [](SInt32 a) { return a * 2; }, Attr1);

            auto node = AttributeNode::Make();
            AttributeNode::SetReference<Attr2>(*node, Attr3);
            AttributeNode::SetValue<Attr1>(*node, 21);
            REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == 21);
            REQUIRE(*AttributeNode::GetValue<Attr2>(*node) == 42);
            REQUIRE(*AttributeNode::GetValue<Attr3>(*node) == 42);

            auto parent = AttributeNode::Make();
            parent->AddChild(node);
            REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == 21);
            REQUIRE(*AttributeNode::GetValue<Attr2>(*node) == 42);
            REQUIRE(*AttributeNode::GetValue<Attr3>(*node) == 42);
        }

        SECTION("indirect update")
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr1, 1);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr2, 2);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_FUNCTION(SInt32, Attr3, [](SInt32 a) { return a * 2; }, Attr1);

            auto child = AttributeNode::Make();
            AttributeNode::SetReference<Attr2>(*child, Attr3);
            REQUIRE(*AttributeNode::GetValue<Attr2>(*child) == 2);

            auto parent = AttributeNode::Make();
            parent->AddChild(child);

            AttributeNode::SetValue<Attr1>(*parent, 21);
            REQUIRE(*AttributeNode::GetValue<Attr2>(*child) == 42);

            auto root = AttributeNode::Make();
            root->AddChild(parent);
            REQUIRE(*AttributeNode::GetValue<Attr2>(*child) == 42);
        }
    }

    SECTION("reference to parent node")
    {
        FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, ReferencingAttribute, IntegerAttribute);

        auto node = AttributeNode::Make();
        auto child = AttributeNode::Make();
        node->AddChild(child);

        {
            auto observer = AttributeNode::GetObserver<IntegerAttribute>(*node);
            observer.SetValue(24);
        }
        {
            auto observer = AttributeNode::GetObserver<ReferencingAttribute>(*child);
            REQUIRE(*observer.GetValue() == 24);
        }
        {
            auto observer = AttributeNode::GetObserver<IntegerAttribute>(*child);
            observer.SetValue(-1);
        }
        {
            auto observer = AttributeNode::GetObserver<ReferencingAttribute>(*child);
            REQUIRE(*observer.GetValue() == -1);
        }
    }

    SECTION("reference to distant parent node")
    {
        FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr1, 0);
        FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, Attr2, Attr1);
        FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, Attr3, Attr2);

        auto node = AttributeNode::Make();
        AttributeNode::SetValue<Attr1>(*node, 12);

        auto child = AttributeNode::Make();
        AttributeNode::SetValue<Attr2>(*child, 45);
        REQUIRE((int)*AttributeNode::GetValue<Attr3>(*child) == 45);
        REQUIRE((int)*AttributeNode::GetValue<Attr2>(*child) == 45);

        node->AddChild(child);
        REQUIRE(*AttributeNode::GetValue<Attr3>(*child) == 45);

        node->RemoveChild(child);
        REQUIRE(*AttributeNode::GetValue<Attr3>(*child) == 45);

        node->AddChild(child);
        REQUIRE(*AttributeNode::GetValue<Attr3>(*child) == 45);

        auto node2 = AttributeNode::Make();
        node2->AddChild(node);
        REQUIRE((int)*AttributeNode::GetValue<Attr2>(*child) == 45);
        REQUIRE((int)*AttributeNode::GetValue<Attr3>(*child) == 45);

        auto node3 = AttributeNode::Make();
        node3->AddChild(node2);
        REQUIRE((int)*AttributeNode::GetValue<Attr2>(*child) == 45);
        REQUIRE((int)*AttributeNode::GetValue<Attr3>(*child) == 45);
    }

    SECTION("reference from child")
    {
        FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, ReferencingAttribute, IntegerAttribute);

        auto node = AttributeNode::Make();
        auto child = AttributeNode::Make();
        auto child1 = AttributeNode::Make();
        auto child2 = AttributeNode::Make();
        node->AddChild(child);
        child->AddChild(child1);
        child1->AddChild(child2);

        SECTION("simple get")
        {
            REQUIRE(*AttributeNode::GetValue<ReferencingAttribute>(*child) == 42);
        }

        SECTION("simple set on child")
        {
            AttributeNode::SetValue<IntegerAttribute>(*child, 24);

            REQUIRE(*AttributeNode::GetValue<ReferencingAttribute>(*child) == 24);

            AttributeNode::SetValue<IntegerAttribute>(*child, 0);

            REQUIRE(*AttributeNode::GetValue<ReferencingAttribute>(*child) == 0);
        }

        SECTION("simple set on parent")
        {
            AttributeNode::SetValue<IntegerAttribute>(*node, 24);

            REQUIRE(*AttributeNode::GetValue<ReferencingAttribute>(*child) == 24);

            AttributeNode::SetValue<IntegerAttribute>(*child, 0);

            REQUIRE(*AttributeNode::GetValue<ReferencingAttribute>(*child) == 0);
        }

        SECTION("simple set on parent + indirect update")
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, IndirectAttribute, ReferencingAttribute);

            AttributeNode::SetValue<IntegerAttribute>(*node, 24);

            REQUIRE(*AttributeNode::GetValue<ReferencingAttribute>(*child) == 24);

            // Create value dependency to ReferencingAttribute on child.
            REQUIRE(*AttributeNode::GetValue<IndirectAttribute>(*child) == 24);

            AttributeNode::SetValue<IntegerAttribute>(*child, 0);

            REQUIRE(*AttributeNode::GetValue<IndirectAttribute>(*child) == 0);
        }

        SECTION("simple set on parent + indirect update on grandchild")
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, IndirectAttribute, ReferencingAttribute);

            AttributeNode::SetValue<IntegerAttribute>(*node, 24);

            REQUIRE(*AttributeNode::GetValue<ReferencingAttribute>(*child) == 24);

            SECTION("child1")
            {
                // Create value dependency to ReferencingAttribute on child.
                REQUIRE(*AttributeNode::GetValue<IndirectAttribute>(*child1) == 24);

                AttributeNode::SetValue<IntegerAttribute>(*child1, 0);

                REQUIRE(*AttributeNode::GetValue<IndirectAttribute>(*child1) == 0);
            }

            SECTION("child2")
            {
                // Create value dependency to ReferencingAttribute on child.
                REQUIRE(*AttributeNode::GetValue<IndirectAttribute>(*child2) == 24);

                AttributeNode::SetValue<IntegerAttribute>(*child1, 0);

                REQUIRE(*AttributeNode::GetValue<IndirectAttribute>(*child2) == 0);
            }
        }

        SECTION("indirect reference with mixed depth")
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, AttributeC, 0);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, AttributeB, 0);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, AttributeA, AttributeB);
            AttributeNode::SetReference<AttributeB>(*child, AttributeC);
            AttributeNode::SetValue<AttributeC>(*child1, 42);
            REQUIRE(*AttributeNode::GetValue<AttributeA>(*child2) == 42);
        }

        SECTION("indirect reference with mixed depth 2")
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, AttributeD, 42);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, AttributeC, 0);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, AttributeB, AttributeC);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, AttributeA, AttributeB);
            AttributeNode::SetReference<AttributeB>(*child, AttributeD);
            AttributeNode::SetValue<AttributeD>(*child1, 24);
            REQUIRE(*AttributeNode::GetValue<AttributeA>(*child2) == 24);
        }

        SECTION("via observer 1")
        {
            {
                auto observer = AttributeNode::GetObserver<ReferencingAttribute>(*child);
                REQUIRE(*observer.GetValue() == 42);
            }
            {
                auto observer = AttributeNode::GetObserver<IntegerAttribute>(*child);
                observer.SetValue(-1);
            }
            {
                auto observer = AttributeNode::GetObserver<ReferencingAttribute>(*child);
                REQUIRE(*observer.GetValue() == -1);
            }
        }
    }

    SECTION("cached reference to value")
    {
        FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr1, 1);
        FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr2, 2);
        FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr3, 3);

        auto node = AttributeNode::Make();
        auto child = AttributeNode::Make();
        node->AddChild(child);

        SECTION("")
        {
        }

        SECTION("")
        {
            REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == 1);
            REQUIRE(*AttributeNode::GetValue<Attr2>(*node) == 2);
            REQUIRE(*AttributeNode::GetValue<Attr3>(*node) == 3);
        }

        SECTION("")
        {
            REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == 1);
            REQUIRE(*AttributeNode::GetValue<Attr2>(*child) == 2);
            REQUIRE(*AttributeNode::GetValue<Attr3>(*child) == 3);
        }

        SECTION("")
        {
            REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == 1);
            REQUIRE(*AttributeNode::GetValue<Attr2>(*child) == 2);
            REQUIRE(*AttributeNode::GetValue<Attr3>(*child) == 3);
            REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == 1);
            REQUIRE(*AttributeNode::GetValue<Attr2>(*node) == 2);
            REQUIRE(*AttributeNode::GetValue<Attr3>(*node) == 3);
        }

        AttributeNode::SetCache<Attr1>(*node, Attr2);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == 2);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == 2);

        AttributeNode::SetValue<Attr2>(*node, 3);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == 3);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == 3);

        AttributeNode::SetValue<Attr2>(*child, 4);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == 3);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == 3);

        AttributeNode::SetValue<Attr2>(*node, 5);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == 5);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == 5);

        AttributeNode::SetCache<Attr1>(*node, Attr3);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == 3);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == 3);

        node->RemoveChild(child);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == 3);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == 1);

        node->AddChild(child);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == 3);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == 3);

        AttributeNode::SetValue<Attr3>(*node, 4);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == 4);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == 4);
    }

    SECTION("cached reference to other reference")
    {
        FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr4, 2);
        FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr3, 1);
        FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, Attr2, Attr3);
        FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, Attr1, Attr2);

        auto node = AttributeNode::Make();
        auto child = AttributeNode::Make();
        node->AddChild(child);

        SECTION("")
        {
        }

        SECTION("")
        {
            REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == 1);
            REQUIRE(*AttributeNode::GetValue<Attr2>(*node) == 1);
            REQUIRE(*AttributeNode::GetValue<Attr3>(*node) == 1);
        }

        SECTION("")
        {
            REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == 1);
            REQUIRE(*AttributeNode::GetValue<Attr2>(*child) == 1);
            REQUIRE(*AttributeNode::GetValue<Attr3>(*child) == 1);
        }

        SECTION("")
        {
            REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == 1);
            REQUIRE(*AttributeNode::GetValue<Attr2>(*child) == 1);
            REQUIRE(*AttributeNode::GetValue<Attr3>(*child) == 1);
            REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == 1);
            REQUIRE(*AttributeNode::GetValue<Attr2>(*node) == 1);
            REQUIRE(*AttributeNode::GetValue<Attr3>(*node) == 1);
        }

        AttributeNode::SetCache<Attr1>(*node, Attr2);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == 1);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == 1);

        AttributeNode::SetValue<Attr3>(*node, -1);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == -1);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == -1);

        AttributeNode::SetReference<Attr2>(*node, Attr4);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == 2);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == 2);

        AttributeNode::SetReference<Attr2>(*child, Attr1);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == 2);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == 2);
        REQUIRE(*AttributeNode::GetValue<Attr2>(*child) == 2);
        REQUIRE(*AttributeNode::GetValue<Attr2>(*node) == 2);

        AttributeNode::SetValue<Attr2>(*node, 3);
        REQUIRE(*AttributeNode::GetValue<Attr2>(*node) == 3);
        REQUIRE(*AttributeNode::GetValue<Attr2>(*child) == 3);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == 3);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == 3);

        node->RemoveChild(child);
        node->AddChild(child);
        AttributeNode::SetValue<Attr2>(*node, 4);
        REQUIRE(*AttributeNode::GetValue<Attr2>(*node) == 4);
        REQUIRE(*AttributeNode::GetValue<Attr2>(*child) == 4);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == 4);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == 4);
    }

    SECTION("computed on same node")
    {
        SECTION("simple compute")
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr1, 21);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_FUNCTION(SInt32, ComputedAttribute, [](SInt32 a) { return a * 2; }, Attr1);
            auto node = AttributeNode::Make();
            REQUIRE(*AttributeNode::GetValue<ComputedAttribute>(*node) == 42);
            AttributeNode::SetValue<Attr1>(*node, 10);
            REQUIRE(*AttributeNode::GetValue<ComputedAttribute>(*node) == 20);
        }

        SECTION("simple compute")
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr1, 2);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_FUNCTION(SInt32, ComputedAttribute, [](SInt32 a, SInt32 b) { return a * b; }, Attr1, Attr1);
            auto node = AttributeNode::Make();
            REQUIRE(*AttributeNode::GetValue<ComputedAttribute>(*node) == 4);
            AttributeNode::SetValue<Attr1>(*node, 10);
            REQUIRE(*AttributeNode::GetValue<ComputedAttribute>(*node) == 100);
        }

        SECTION("simple compute")
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr1, 10);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr2, 32);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_FUNCTION(SInt32, ComputedAttribute, [](SInt32 a, SInt32 b) { return a + b; }, Attr1, Attr2);
            auto node = AttributeNode::Make();
            REQUIRE(*AttributeNode::GetValue<ComputedAttribute>(*node) == 42);
            AttributeNode::SetValue<Attr1>(*node, 24);
            REQUIRE(*AttributeNode::GetValue<ComputedAttribute>(*node) == 56);
            AttributeNode::SetValue<Attr2>(*node, 18);
            REQUIRE(*AttributeNode::GetValue<ComputedAttribute>(*node) == 42);
        }

        SECTION("simple compute with reference")
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr1, 21);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, Attr2, Attr1);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_FUNCTION(SInt32, ComputedAttribute, [](SInt32 a) { return a * 2; }, Attr2);
            auto node = AttributeNode::Make();
            REQUIRE(*AttributeNode::GetValue<ComputedAttribute>(*node) == 42);
            AttributeNode::SetValue<Attr1>(*node, 10);
            REQUIRE(*AttributeNode::GetValue<ComputedAttribute>(*node) == 20);
            AttributeNode::SetReference<Attr2>(*node, IntegerAttribute);
            REQUIRE(*AttributeNode::GetValue<ComputedAttribute>(*node) == 84);
            AttributeNode::SetValue<IntegerAttribute>(*node, 15);
            REQUIRE(*AttributeNode::GetValue<ComputedAttribute>(*node) == 30);
        }

        SECTION("simple compute with reference")
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr1, 0);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr2, 42);
            auto node = AttributeNode::Make();
            AttributeNode::SetFunction<Attr1>(*node, [](SInt32 a) { return a * 2; }, StaticAttributeRef(Attr2));
            REQUIRE(*AttributeNode::GetValue<Attr1>(*node) == 84);
        }
    }

    SECTION("add child")
    {
        SECTION("simple value")
        {
            auto node = AttributeNode::Make();
            auto child = AttributeNode::Make();

            REQUIRE(*AttributeNode::GetValue<IntegerAttribute>(*child) == 42);

            AttributeNode::SetValue<IntegerAttribute>(*node, 24);

            node->AddChild(child);

            REQUIRE(*AttributeNode::GetValue<IntegerAttribute>(*child) == 24);
        }

        SECTION("simple reference")
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, TestAttribute, IntegerAttribute);

            auto node = AttributeNode::Make();
            auto child = AttributeNode::Make();

            REQUIRE(*AttributeNode::GetValue<TestAttribute>(*child) == 42);

            SECTION("change value of referenced attribute")
            {
                AttributeNode::SetValue<IntegerAttribute>(*node, 24);

                node->AddChild(child);

                REQUIRE(*AttributeNode::GetValue<TestAttribute>(*child) == 24);
            }
        }

        SECTION("indirect update")
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr1, 0);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr2, 0);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, Attr3, Attr1);

            auto parent = AttributeNode::Make();
            AttributeNode::SetValue<Attr1>(*parent, 42);
            AttributeNode::SetValue<Attr2>(*parent, 24);

            auto child = AttributeNode::Make();

            AttributeNode::SetReference<Attr3>(*child, Attr2);

            parent->AddChild(child);

            REQUIRE(*AttributeNode::GetValue<Attr3>(*child) == 24);

            parent->RemoveChild(child);

            REQUIRE(*AttributeNode::GetValue<Attr3>(*child) == 0);
        }

        SECTION("simple cache")
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr1, 42);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr2, 0);

            auto parent = AttributeNode::Make();
            AttributeNode::SetValue<Attr1>(*parent, 24);

            auto child = AttributeNode::Make();
            AttributeNode::SetCache<Attr2>(*child, Attr1);

            SECTION("")
            {
                REQUIRE(*AttributeNode::GetValue<Attr2>(*child) == 42);
            }

            parent->AddChild(child);
            REQUIRE(*AttributeNode::GetValue<Attr2>(*child) == 24);

            AttributeNode::SetValue<Attr1>(*parent, 123);
            REQUIRE(*AttributeNode::GetValue<Attr2>(*child) == 123);
        }

        SECTION("indirect cache update")
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, AttrA, 42);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, AttrB, AttrA);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, AttrC, 0);

            auto parent = AttributeNode::Make();
            AttributeNode::SetValue<AttrA>(*parent, 24);

            auto child = AttributeNode::Make();
            AttributeNode::SetValue<AttrA>(*child, 42);
            AttributeNode::SetCache<AttrC>(*child, AttrB);

            REQUIRE(*AttributeNode::GetValue<AttrC>(*child) == 42);

            parent->AddChild(child); REQUIRE(*AttributeNode::GetValue<AttrC>(*child) == 42);
        }
    }

    SECTION("remove child")
    {
        SECTION("simple value")
        {
            auto node = AttributeNode::Make();
            auto const child = AttributeNode::Make();

            node->AddChild(child);

            REQUIRE(*AttributeNode::GetValue<IntegerAttribute>(*child) == 42);

            node->RemoveChild(child);

            REQUIRE(*AttributeNode::GetValue<IntegerAttribute>(*child) == 42);
        }

        SECTION("simple value")
        {
            auto node = AttributeNode::Make();
            auto const child = AttributeNode::Make();

            node->AddChild(child);

            AttributeNode::SetValue<IntegerAttribute>(*node, 24);

            REQUIRE(*AttributeNode::GetValue<IntegerAttribute>(*child) == 24);

            node->RemoveChild(child);

            REQUIRE(*AttributeNode::GetValue<IntegerAttribute>(*child) == 42);

            node->AddChild(child);
            REQUIRE(*AttributeNode::GetValue<IntegerAttribute>(*child) == 24);
        }

        SECTION("simple value")
        {
            auto const child1 = AttributeNode::Make();
            auto const child2 = AttributeNode::Make();

            auto node = AttributeNode::Make();
            node->AddChild(child1);
            child1->AddChild(child2);

            AttributeNode::SetValue<IntegerAttribute>(*node, 24);

            REQUIRE(*AttributeNode::GetValue<IntegerAttribute>(*child2) == 24);

            node->RemoveChild(child1);

            REQUIRE(*AttributeNode::GetValue<IntegerAttribute>(*child2) == 42);

            node->AddChild(child1);

            REQUIRE(*AttributeNode::GetValue<IntegerAttribute>(*child2) == 24);
        }
    }

    SECTION("Destroying parent node")
    {
        FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr1, 1);
        FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_REFERENCE(SInt32, Attr2, Attr1);

        auto root = AttributeNode::Make();
        auto parent = AttributeNode::Make();
        auto child = AttributeNode::Make();
        auto descendant = AttributeNode::Make();

        root->AddChild(parent);
        child->AddChild(descendant);

        REQUIRE(*AttributeNode::GetValue<Attr2>(*parent) == 1);
        REQUIRE(*AttributeNode::GetValue<Attr2>(*descendant) == 1);

        AttributeNode::SetValue<Attr1>(*root, 42);
        REQUIRE(*AttributeNode::GetValue<Attr2>(*parent) == 42);
        REQUIRE(*AttributeNode::GetValue<Attr2>(*descendant) == 1);

        parent->AddChild(child);
        REQUIRE(*AttributeNode::GetValue<Attr2>(*parent) == 42);
        REQUIRE(*AttributeNode::GetValue<Attr2>(*descendant) == 42);

        root.Reset();
        child.Reset();
        descendant.Reset();

        REQUIRE(*AttributeNode::GetValue<Attr2>(*parent) == 1);

        root = AttributeNode::Make();
        child = AttributeNode::Make();
        descendant = AttributeNode::Make();
        AttributeNode::SetValue<Attr1>(*root, 42);

        root->AddChild(parent);
        child->AddChild(descendant);
        REQUIRE(*AttributeNode::GetValue<Attr2>(*parent) == 42);
        REQUIRE(*AttributeNode::GetValue<Attr2>(*descendant) == 1);

        parent->AddChild(child);
        REQUIRE(*AttributeNode::GetValue<Attr2>(*parent) == 42);
        REQUIRE(*AttributeNode::GetValue<Attr2>(*descendant) == 42);
    }

    SECTION("Glitch-less")
    {
        FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr1, 1);
        FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(SInt32, Attr2, 42);

        auto parent = AttributeNode::Make();
        auto child = AttributeNode::Make();
        parent->AddChild(child);

        REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == 1);

        struct Listener
        {
            Shared<AttributeNode> child;

            auto GetTracker() -> Weak<void>
            {
                return child;
            }

            auto ReceiveAttributeEvent(Event<>& event) -> Bool
            {
                REQUIRE(event.Is<AttributeEvent::Invalidated>());
                REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == 42);
                return false;
            }
        };

        auto listener = Listener {
            .child = child,
        };
        AttributeNode::ConnectAttributeEvent<Attr1>(*child, listener, &Listener::ReceiveAttributeEvent);
        AttributeNode::SetReference<Attr1>(*child, Attr2);
        REQUIRE(*AttributeNode::GetValue<Attr1>(*child) == 42);
    }
}
