#include "core/ChessBoard.h"
#include "gtest/gtest.h"
#include "search/search.h"
#include "test_helpers.h"

#include <algorithm>
#include <thread>
#include <vector>

namespace {
int getThreadCount() {
    const auto hardwareThreads = std::thread::hardware_concurrency();
    return (hardwareThreads == 0U) ? 4 : static_cast<int>(hardwareThreads);
}

std::vector<int> getThreadOptionsForHardware() {
    const int hardwareThreads = getThreadCount();
    std::vector<int> options = {1, std::min(2, hardwareThreads), std::min(4, hardwareThreads)};
    std::sort(options.begin(), options.end());
    options.erase(std::unique(options.begin(), options.end()), options.end());
    return options;
}
} // namespace

TEST(ParallelSearch, ThreadedSearchReturnsLegalMoveAndNodes) {
    InitZobrist();
    Board board;
    board.InitializeFromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    SearchResult result1 = runSearch(board, 4, 5000, 1);
    int numThreads = getThreadCount();
    SearchResult result2 = runSearch(board, 4, 5000, numThreads);
    ASSERT_GT(result1.nodes, 0);
    ASSERT_GT(result2.nodes, 0);
    ASSERT_TRUE(isSearchMoveLegal(board, result1.bestMove));
    ASSERT_TRUE(isSearchMoveLegal(board, result2.bestMove));
}

TEST(ParallelSearch, RegressionAcrossThreadAndMultiPVMatrix) {
    InitZobrist();
    Board board;
    board.InitializeFromFEN("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");

    const std::vector<int> threadOptions = getThreadOptionsForHardware();
    const std::vector<int> multiPvOptions = {1, 2, 3};

    for (const int threads : threadOptions) {
        for (const int multiPv : multiPvOptions) {
            Board searchBoard = board;
            SearchResult result = runSearch(searchBoard, 3, 1500, threads, 0, multiPv, 1500, 1500);
            ASSERT_TRUE(isSearchMoveLegal(board, result.bestMove))
                << "illegal move for threads=" << threads << " multipv=" << multiPv;
        }
    }
}

TEST(ParallelSearch, DeterministicAcrossRepeatedRuns) {
    InitZobrist();
    Board board;
    board.InitializeFromFEN("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");

    const std::vector<int> multiPvOptions = {1, 3};

    for (const int multiPv : multiPvOptions) {
        Board runOne = board;
        Board runTwo = board;
        SearchResult first = runSearch(runOne, 3, 1800, 1, 0, multiPv, 1800, 1800);
        SearchResult second = runSearch(runTwo, 3, 1800, 1, 0, multiPv, 1800, 1800);
        ASSERT_EQ(first.bestMove, second.bestMove)
            << "non-deterministic best move for single-thread multipv=" << multiPv;
    }
}
