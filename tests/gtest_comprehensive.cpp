#include "ChessBoard.h"
#include "gtest/gtest.h"
#include "search/ValidMoves.h"
#include "test_helpers.h"

TEST(Comprehensive, CheckDetection) {
    initEngineForTests();
    Board board;
    board.InitializeFromFEN("rnbqkb1r/pppppppp/5N2/8/8/8/PPPPPPPP/R1BQKBNR b KQkq - 0 1");
    ASSERT_TRUE(IsKingInCheck(board, ChessPieceColor::BLACK));
}
