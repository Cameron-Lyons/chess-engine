#include "core/ChessBoard.h"
#include "gtest/gtest.h"
#include "search/search.h"
#include "test_helpers.h"

TEST(TacticalSuite, MateInOne) {
    initEngineForTests();
    Board board;
    board.InitializeFromFEN("6k1/5ppp/8/8/8/8/8/R3K3 w - - 0 1");
    SearchResult result = runSearch(board, 3, 5000, 1);
    ASSERT_GT(result.score, 9000);
}
