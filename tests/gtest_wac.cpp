#include "ChessBoard.h"
#include "gtest/gtest.h"
#include "search/search.h"
#include "test_helpers.h"

class WACTest : public ::testing::Test {
protected:
    void SetUp() override {
        initEngineForTests();
    }
};

TEST_F(WACTest, MateInTwo_WhiteToPlay) {
    Board board;
    board.InitializeFromFEN("2bqkbn1/2pppp2/np2N3/r3P1p1/p2N2B1/5Q2/PPPPPPPP/R1B1K2R w KQ - 0 1");
    SearchResult result = runSearch(board, 8, 5000, 1, 0, 1);
    EXPECT_GT(result.score, 9000);
}

TEST_F(WACTest, RookEndgame) {
    Board board;
    board.InitializeFromFEN("8/5k2/8/8/8/8/R4K2/8 w - - 0 1");
    SearchResult result = runSearch(board, 10, 5000, 1, 0, 1);
    EXPECT_GT(result.score, 0);
}

TEST_F(WACTest, DoubleRookMate) {
    Board board;
    board.InitializeFromFEN("6k1/8/8/8/8/8/8/RR2K3 w Q - 0 1");
    SearchResult result = runSearch(board, 10, 5000, 1, 0, 1);
    EXPECT_GT(result.score, 500);
}
