#include <catch2/catch_all.hpp>

#include <Futurewalker.Text.LineBreakIterator.hpp>

using namespace Futurewalker;

TEST_CASE("LineBreakIterator")
{
    auto bi = LineBreakIterator("en-US");

    SECTION("")
    {
        bi.SetText(u8"");
        REQUIRE(bi.GetCurrent() == String::IndexType(0));

        auto b1 = bi.GetNext();
        REQUIRE(!b1.HasValue());
    }

    SECTION("")
    {
        bi.SetText(u8"ABC");
        REQUIRE(bi.GetCurrent() == String::IndexType(0));

        auto b1 = bi.GetNext();
        REQUIRE(b1.HasValue());
        REQUIRE(*b1 == String::IndexType(3));
        // The behavior has changed in ICU 79.1 to return hard breaks for the end of text.
        // End of text should be considered a hard break according to the Unicode Line Breaking Algorithm.
        // https://unicode-org.atlassian.net/browse/ICU-23401
        REQUIRE(bi.GetCurrentBreakCategory() == LineBreakIterator::BreakCategory::Hard);
        REQUIRE(!bi.GetNext().HasValue());
    }

    SECTION("")
    {
        bi.SetText(String(u8"\n"));
        REQUIRE(bi.GetCurrent() == String::IndexType(0));

        auto b1 = bi.GetNext();
        REQUIRE(b1.HasValue());
        REQUIRE(*b1 == String::IndexType(1)); // after '\n'
        REQUIRE(bi.GetCurrentBreakCategory() == LineBreakIterator::BreakCategory::Hard);
        REQUIRE(!bi.GetNext().HasValue());
    }

    SECTION("")
    {
        bi.SetText(String(u8"\n\n"));
        REQUIRE(bi.GetCurrent() == String::IndexType(0));

        auto b1 = bi.GetNext();
        REQUIRE(b1.HasValue());
        REQUIRE(*b1 == String::IndexType(1)); // after first '\n'
        REQUIRE(bi.GetCurrentBreakCategory() == LineBreakIterator::BreakCategory::Hard);
        auto b2 = bi.GetNext();
        REQUIRE(b2.HasValue());
        REQUIRE(*b2 == String::IndexType(2)); // after second '\n'
        REQUIRE(bi.GetCurrentBreakCategory() == LineBreakIterator::BreakCategory::Hard);
        REQUIRE(!bi.GetNext().HasValue());
    }

    SECTION("")
    {
        bi.SetText(String(u8"ABC\n"));
        REQUIRE(bi.GetCurrent() == String::IndexType(0));

        auto b1 = bi.GetNext();
        REQUIRE(b1.HasValue());
        REQUIRE(*b1 == String::IndexType(4)); // after 'C' and '\n'
        REQUIRE(bi.GetCurrentBreakCategory() == LineBreakIterator::BreakCategory::Hard);
        REQUIRE(!bi.GetNext().HasValue());
    }

    SECTION("")
    {
        bi.SetText(String(u8"\nABC"));
        REQUIRE(bi.GetCurrent() == String::IndexType(0));

        auto b1 = bi.GetNext();
        REQUIRE(b1.HasValue());
        REQUIRE(*b1 == String::IndexType(1)); // after '\n'
        REQUIRE(bi.GetCurrentBreakCategory() == LineBreakIterator::BreakCategory::Hard);
        auto b2 = bi.GetNext();
        REQUIRE(b2.HasValue());
        REQUIRE(*b2 == String::IndexType(4)); // after 'C'
        REQUIRE(bi.GetCurrentBreakCategory() == LineBreakIterator::BreakCategory::Hard);
        REQUIRE(!bi.GetNext().HasValue());
    }
}
