#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/text/internal/piece_table.hpp"

#include <stdexcept>

namespace
{
    using gran::text::internal::PieceTable;

    void testPieceTableLines()
    {
        PieceTable table;
        TEST_ASSERT(table.size() == 0 && table.lineCount() == 1);
        TEST_ASSERT(table.lineStart(0) == 0 && table.lineOf(0) == 0);
        TEST_ASSERT(table.replace(0, 0, "Line1\r\nLine3"));
        TEST_ASSERT(table.replace(7, 0, "Line2\n"));
        TEST_ASSERT(table.read(0, table.size()) == "Line1\r\nLine2\nLine3");
        TEST_ASSERT(table.lineCount() == 3);
        TEST_ASSERT(table.lineText(0) == "Line1" && table.lineText(1) == "Line2");
        TEST_ASSERT(table.lineStart(2) == 13 && table.lineOf(12) == 1 && table.lineOf(13) == 2);

        TEST_ASSERT(table.replace(5, 8, "|"));
        TEST_ASSERT(table.read(0, table.size()) == "Line1|Line3");
        TEST_ASSERT(table.lineCount() == 1);
        TEST_ASSERT(table.replace(table.size(), 0, "\n"));
        TEST_ASSERT(table.lineCount() == 2 && table.lineStart(1) == table.size());
        TEST_ASSERT(table.lineOf(table.size()) == 1 && table.lineText(1).empty());

        PieceTable split("Line1\rLine3");
        TEST_ASSERT(split.replace(6, 0, "\n"));
        TEST_ASSERT(split.lineCount() == 2 && split.lineStart(1) == 7);
        TEST_ASSERT(split.lineText(0) == "Line1" && split.lineText(1) == "Line3");
        TEST_ASSERT(split.undo() && split.lineCount() == 1);
        TEST_ASSERT(split.redo() && split.lineText(0) == "Line1");
    }

    void testPieceTableUndoRedo()
    {
        PieceTable table("Initial\nText");
        TEST_ASSERT(!table.undo() && !table.redo());
        TEST_ASSERT(table.replace(8, 4, "Content"));
        TEST_ASSERT(table.lineText(1) == "Content");
        TEST_ASSERT(table.undo());
        TEST_ASSERT(table.lineText(1) == "Text");
        TEST_ASSERT(table.redo());
        TEST_ASSERT(table.lineText(1) == "Content");

        TEST_ASSERT(table.undo());
        TEST_ASSERT(!table.replace(8, 4, "Text"));
        TEST_ASSERT(table.redo());
        TEST_ASSERT(table.undo());
        TEST_ASSERT(table.replace(0, 8, "New"));
        TEST_ASSERT(table.lineCount() == 1 && table.lineText(0) == "NewText");
        TEST_ASSERT(!table.redo());
        TEST_ASSERT(table.undo() && table.lineCount() == 2 && table.lineText(1) == "Text");
        TEST_ASSERT(table.redo() && table.lineText(0) == "NewText");
        PieceTable::Selection selection{3, 0};
        TEST_ASSERT(table.replaceSelection(selection, "X"));
        TEST_ASSERT(selection.anchor == 1 && selection.caret == 1);
        TEST_ASSERT(table.undo(&selection));
        TEST_ASSERT(selection.anchor == 3 && selection.caret == 0);
        TEST_ASSERT(table.redo(&selection));
        TEST_ASSERT(selection.anchor == 1 && selection.caret == 1);
    }

    void testPieceTableSearch()
    {
        PieceTable table("ababa\nlast");
        TEST_ASSERT(table.find("aba", 1) == 2);
        TEST_ASSERT(table.find("missing") == std::string::npos);
        TEST_ASSERT(table.replace(2, 0, "XY"));
        TEST_ASSERT(table.find("bXYab") == 1);
        TEST_ASSERT(table.find("aba\nlast") == 4);
        TEST_ASSERT(table.find("bXYab", 2) == std::string::npos);
        TEST_ASSERT(table.find("", table.size()) == table.size());
        TEST_ASSERT(table.find("", table.size() + 1) == std::string::npos);
    }

    void testPieceTableUtf8()
    {
        const std::string original = "\xc3\xa9\xf0\x9f\x99\x82";
        const std::string replacement = "\xef\xbf\xbd";
        PieceTable table(original);
        TEST_ASSERT_THROWS(table.replace(1, 0, "x"), std::invalid_argument);
        TEST_ASSERT_THROWS(table.replace(0, 3, ""), std::invalid_argument);
        TEST_ASSERT_THROWS(table.replace(2, 0, "\xc0\xaf"), std::invalid_argument);
        TEST_ASSERT_THROWS(table.replace(table.size(), 1, ""), std::out_of_range);
        TEST_ASSERT(table.read(0, table.size()) == original);
        TEST_ASSERT(!table.undo());

        TEST_ASSERT(table.replace(2, 0, replacement));
        TEST_ASSERT(table.read(2, replacement.size()) == replacement);
        TEST_ASSERT_THROWS(table.replace(3, 0, "x"), std::invalid_argument);
        TEST_ASSERT(table.undo() && table.read(0, table.size()) == original);
        TEST_ASSERT(!table.undo());
        TEST_ASSERT(table.redo() && table.find(replacement) == 2);
    }
}

namespace suites
{
    void registerPieceTableTests(test::TestRunner& runner)
    {
        runner.add("piece table: line index across pieces", testPieceTableLines);
        runner.add("piece table: undo, redo and history branching", testPieceTableUndoRedo);
        runner.add("piece table: cross-piece search", testPieceTableSearch);
        runner.add("piece table: UTF-8 boundaries and atomic failures", testPieceTableUtf8);
    }
}
