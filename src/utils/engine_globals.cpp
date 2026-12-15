#include "engine_globals.h"
#include "Bitboard.h"
#include "ChessBoard.h"
#include "ChessPiece.h"
#include "search/search.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <expected>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace {
constexpr int kBottomRank = 0;
constexpr int kTopRank = BOARD_SIZE - 1;
constexpr int kLeftFile = 0;
constexpr int kRightFile = BOARD_SIZE - 1;
constexpr int kKingStartFile = 4;
constexpr int kKingsideCastleFile = 6;
constexpr int kQueensideCastleFile = 2;
constexpr int kPieceNotationPrefixLength = 1;
constexpr int kDestinationLength = 2;
constexpr int kPawnCaptureNotationLength = 4;
constexpr int kWhitePawnStartRank = 1;
constexpr int kWhitePawnIntermediateRank = 2;
constexpr int kWhiteDoublePushDestinationRank = 3;
constexpr int kBlackPawnDoublePushDestinationRank = 4;
constexpr int kBlackPawnIntermediateRank = 5;
constexpr int kBlackPawnStartRank = 6;
constexpr int kWhitePromotionRank = kTopRank;
constexpr int kBlackPromotionRank = kBottomRank;
constexpr int kWhiteCaptureLeftOffset = 7;
constexpr int kWhiteCaptureRightOffset = 9;
constexpr int kBlackCaptureLeftOffset = -9;
constexpr int kBlackCaptureRightOffset = -7;
constexpr int kKnightLongStep = 2;
constexpr int kKnightShortStep = 1;
constexpr int kKingReach = 1;
constexpr int kFirstCandidateIndex = 0;
constexpr char kFileCharOffset = 'a';
constexpr char kRankCharOffset = '1';
constexpr char kCaptureMarker = 'x';
constexpr char kPromotionMarker = '=';
constexpr char kCheckMarker = '+';
constexpr char kMateMarker = '#';
constexpr const char* kKingsideCastleNotation = "O-O";
constexpr const char* kKingsideCastleNotationAlt = "0-0";
constexpr const char* kQueensideCastleNotation = "O-O-O";
constexpr const char* kQueensideCastleNotationAlt = "0-0-0";

int toBoardIndex(const int row, const int col) {
    return (row * BOARD_SIZE) + col;
}

int parseFile(const char fileChar) {
    return fileChar - kFileCharOffset;
}

int parseRank(const char rankChar) {
    return rankChar - kRankCharOffset;
}

bool isWithinBoard(const int col, const int row) {
    return col >= kLeftFile && col <= kRightFile && row >= kBottomRank && row <= kTopRank;
}

bool isRayClear(const Board& board, const int row, const int col, const int destRow,
                const int destCol) {
    if (row == destRow && col == destCol) {
        return false;
    }
    int rowStep = 0;
    if (destRow > row) {
        rowStep = 1;
    } else if (destRow < row) {
        rowStep = -1;
    }
    int colStep = 0;
    if (destCol > col) {
        colStep = 1;
    } else if (destCol < col) {
        colStep = -1;
    }
    int r = row + rowStep;
    int c = col + colStep;
    while (r != destRow || c != destCol) {
        if (board.squares[toBoardIndex(r, c)].piece.PieceType != ChessPieceType::NONE) {
            return false;
        }
        r += rowStep;
        c += colStep;
    }
    return true;
}
} // namespace

std::unordered_map<std::string, std::vector<std::string>> OpeningBookOptions = {

    {"rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1", {"e5", "c5", "e6", "c6", "Nf6"}},

    {"rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2", {"Nf3"}},
    {"rnbqkbnr/pppp1ppp/8/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R b KQkq - 1 2", {"Nc6"}},
    {"r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 2 3", {"Bc4"}},
    {"r1bqkbnr/pppp1ppp/2n5/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R b KQkq - 3 3", {"Bc5"}},
    {"r1bqk1nr/pppp1ppp/2n5/2b1p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 4 4", {"O-O"}},

    {"r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 2 3", {"Bb5"}},
    {"r1bqkbnr/pppp1ppp/2n5/1B2p3/4P3/5N2/PPPP1PPP/RNBQK2R b KQkq - 3 3", {"a6"}},
    {"r1bqkbnr/1ppp1ppp/p1n5/1B2p3/4P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 0 4", {"Ba4"}},
    {"r1bqkbnr/1ppp1ppp/p1n5/4p3/B3P3/5N2/PPPP1PPP/RNBQK2R b KQkq - 1 4", {"Nf6"}},
    {"r1bqkb1r/1ppp1ppp/p1n2n2/4p3/B3P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 2 5", {"O-O"}},
    {"r1bqkb1r/1ppp1ppp/p1n2n2/4p3/B3P3/5N2/PPPP1PPP/RNBQ1RK1 b kq - 3 5", {"Be7"}},

    {"rnbqkbnr/pppppppp/8/8/3P4/8/PPP1PPPP/RNBQKBNR b KQkq - 0 1", {"d5"}},
    {"rnbqkbnr/ppp1pppp/8/3p4/3P4/8/PPP1PPPP/RNBQKBNR w KQkq - 0 2", {"c4"}},
    {"rnbqkbnr/ppp1pppp/8/3p4/2PP4/8/PP2PPPP/RNBQKBNR b KQkq - 0 2", {"e6"}},
    {"rnbqkbnr/ppp2ppp/4p3/3p4/2PP4/8/PP2PPPP/RNBQKBNR w KQkq - 0 3", {"Nc3"}},
    {"rnbqkbnr/ppp2ppp/4p3/3p4/2PP4/2N5/PP2PPPP/R1BQKBNR b KQkq - 1 3", {"Nf6"}},
    {"rnbqkb1r/ppp2ppp/4pn2/3p4/2PP4/2N5/PP2PPPP/R1BQKBNR w KQkq - 2 4", {"Bg5"}},

    {"rnbqkbnr/pp1ppppp/8/2p5/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2", {"Nf3"}},
    {"rnbqkbnr/pp1ppppp/8/2p5/4P3/5N2/PPPP1PPP/RNBQKB1R b KQkq - 1 2", {"d6"}},
    {"rnbqkbnr/pp2pppp/3p4/2p5/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 0 3", {"d4"}},
    {"rnbqkbnr/pp2pppp/3p4/2p5/3PP3/5N2/PPP2PPP/RNBQKB1R b KQkq - 0 3", {"cxd4"}},
    {"rnbqkbnr/pp2pppp/3p4/8/3pP3/5N2/PPP2PPP/RNBQKB1R w KQkq - 0 4", {"Nxd4"}},
    {"rnbqkbnr/pp2pppp/3p4/8/3NP3/8/PPP2PPP/RNBQKB1R b KQkq - 0 4", {"Nf6"}},

    {"rnbqkbnr/pppp1ppp/4p3/8/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2", {"d4"}},
    {"rnbqkbnr/pppp1ppp/4p3/8/3PP3/8/PPP2PPP/RNBQKBNR b KQkq - 0 2", {"d5"}},
    {"rnbqkbnr/ppp2ppp/4p3/3p4/3PP3/8/PPP2PPP/RNBQKBNR w KQkq - 0 3", {"Nc3"}},
    {"rnbqkbnr/ppp2ppp/4p3/3p4/3PP3/2N5/PPP2PPP/R1BQKBNR b KQkq - 1 3", {"Bb4"}},

    {"rnbqkbnr/pp1ppppp/2p5/8/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2", {"d4"}},
    {"rnbqkbnr/pp1ppppp/2p5/8/3PP3/8/PPP2PPP/RNBQKBNR b KQkq - 0 2", {"d5"}},
    {"rnbqkbnr/pp2pppp/2p5/3p4/3PP3/8/PPP2PPP/RNBQKBNR w KQkq - 0 3", {"Nc3"}},
    {"rnbqkbnr/pp2pppp/2p5/3p4/3PP3/2N5/PPP2PPP/R1BQKBNR b KQkq - 1 3", {"dxe4"}},

    {"rnbqkbnr/pppppppp/8/8/3P4/8/PPP1PPPP/RNBQKBNR b KQkq - 0 1", {"Nf6"}},
    {"rnbqkb1r/pppppppp/5n2/8/3P4/8/PPP1PPPP/RNBQKBNR w KQkq - 1 2", {"c4"}},
    {"rnbqkb1r/pppppppp/5n2/8/2PP4/8/PP2PPPP/RNBQKBNR b KQkq - 0 2", {"g6"}},
    {"rnbqkb1r/pppppp1p/5np1/8/2PP4/8/PP2PPPP/RNBQKBNR w KQkq - 0 3", {"Nc3"}},
    {"rnbqkb1r/pppppp1p/5np1/8/2PP4/2N5/PP2PPPP/R1BQKBNR b KQkq - 1 3", {"Bg7"}},
    {"rnbqk2r/ppppppbp/5np1/8/2PP4/2N5/PP2PPPP/R1BQKBNR w KQkq - 2 4", {"e4"}},

    {"rnbqkbnr/pppppppp/8/8/2P5/8/PP1PPPPP/RNBQKBNR b KQkq - 0 1", {"e5"}},
    {"rnbqkbnr/pppp1ppp/8/4p3/2P5/8/PP1PPPPP/RNBQKBNR w KQkq - 0 2", {"Nc3"}},
    {"rnbqkbnr/pppp1ppp/8/4p3/2P5/2N5/PP1PPPPP/R1BQKBNR b KQkq - 1 2", {"Nf6"}},
    {"rnbqkb1r/pppp1ppp/5n2/4p3/2P5/2N5/PP1PPPPP/R1BQKBNR w KQkq - 2 3", {"g3"}},
    {"rnbqkb1r/pppp1ppp/5n2/4p3/2P5/2N3P1/PP1PPP1P/R1BQKBNR b KQkq - 0 3", {"d5"}},

    {"rnbqkb1r/pppppppp/5n2/8/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 1 2", {"e5"}},
    {"rnbqkb1r/pppppppp/5n2/4P3/8/8/PPPP1PPP/RNBQKBNR b KQkq - 2 2", {"Nd5"}},
    {"rnbqkb1r/pppppppp/8/3nP3/8/8/PPPP1PPP/RNBQKBNR w KQkq - 3 3", {"d4"}},
    {"rnbqkb1r/pppppppp/8/3nP3/3P4/8/PPP2PPP/RNBQKBNR b KQkq - 0 3", {"d6"}},

    {"rnbqkb1r/pppppppp/5n2/8/3P4/8/PPP1PPPP/RNBQKBNR w KQkq - 1 2", {"c4"}},
    {"rnbqkb1r/pppppppp/5n2/8/2PP4/8/PP2PPPP/RNBQKBNR b KQkq - 0 2", {"e6"}},
    {"rnbqkb1r/pppp1ppp/4pn2/8/2PP4/8/PP2PPPP/RNBQKBNR w KQkq - 0 3", {"Nc3"}},
    {"rnbqkb1r/pppp1ppp/4pn2/8/2PP4/2N5/PP2PPPP/R1BQKBNR b KQkq - 1 3", {"Bb4"}},
    {"rnbqk2r/pppp1ppp/4pn2/8/1bPP4/2N5/PP2PPPP/R1BQKBNR w KQkq - 2 4", {"e3"}}};

std::unordered_map<std::string, std::string> OpeningBook;

std::string getFEN(const Board& board) {
    return board.toFEN();
}

std::expected<ParsedAlgebraicMove, ParseAlgebraicMoveError> parseAlgebraicMove(
    std::string_view move, const Board& board) {
    const auto invalid = std::unexpected(ParseAlgebraicMoveError::InvalidNotation);
    std::string cleanMove(move);
    if (!cleanMove.empty() &&
        (cleanMove.back() == kCheckMarker || cleanMove.back() == kMateMarker)) {
        cleanMove.pop_back();
    }

    const bool isWhite = (board.turn == ChessPieceColor::WHITE);
    if (cleanMove == kKingsideCastleNotation || cleanMove == kKingsideCastleNotationAlt) {
        const int castleRank = isWhite ? kBottomRank : kTopRank;
        return ParsedAlgebraicMove{kKingStartFile, castleRank, kKingsideCastleFile, castleRank};
    }
    if (cleanMove == kQueensideCastleNotation || cleanMove == kQueensideCastleNotationAlt) {
        const int castleRank = isWhite ? kBottomRank : kTopRank;
        return ParsedAlgebraicMove{kKingStartFile, castleRank, kQueensideCastleFile, castleRank};
    }

    ChessPieceType pieceType = ChessPieceType::PAWN;
    size_t startPos = kBottomRank;
    bool isCapture = false;
    if (!cleanMove.empty()) {
        switch (cleanMove[kBottomRank]) {
            case 'N':
                pieceType = ChessPieceType::KNIGHT;
                startPos = kPieceNotationPrefixLength;
                break;
            case 'B':
                pieceType = ChessPieceType::BISHOP;
                startPos = kPieceNotationPrefixLength;
                break;
            case 'R':
                pieceType = ChessPieceType::ROOK;
                startPos = kPieceNotationPrefixLength;
                break;
            case 'Q':
                pieceType = ChessPieceType::QUEEN;
                startPos = kPieceNotationPrefixLength;
                break;
            case 'K':
                pieceType = ChessPieceType::KING;
                startPos = kPieceNotationPrefixLength;
                break;
            default:
                pieceType = ChessPieceType::PAWN;
                startPos = kBottomRank;
                break;
        }
    }

    size_t xPos = cleanMove.find(kCaptureMarker);
    if (xPos != std::string::npos) {
        isCapture = true;
    }

    if (cleanMove.length() == kDestinationLength && pieceType == ChessPieceType::PAWN) {
        const int destCol = parseFile(cleanMove[kBottomRank]);
        const int destRow = parseRank(cleanMove[kPieceNotationPrefixLength]);

        if (!isWithinBoard(destCol, destRow)) {
            return invalid;
        }

        const int destPos = toBoardIndex(destRow, destCol);
        if (board.squares[destPos].piece.PieceType != ChessPieceType::NONE) {
            return invalid;
        }

        const int singleStepRow = isWhite ? (destRow - 1) : (destRow + 1);
        if (singleStepRow >= kBottomRank && singleStepRow <= kTopRank) {
            const Piece& piece = board.squares[toBoardIndex(singleStepRow, destCol)].piece;
            if (piece.PieceType == ChessPieceType::PAWN && piece.PieceColor == board.turn) {
                return ParsedAlgebraicMove{destCol, singleStepRow, destCol, destRow};
            }
        }

        const int doublePushDestRow =
            isWhite ? kWhiteDoublePushDestinationRank : kBlackPawnDoublePushDestinationRank;
        if (destRow == doublePushDestRow) {
            const int startRow = isWhite ? kWhitePawnStartRank : kBlackPawnStartRank;
            const int intermediateRow =
                isWhite ? kWhitePawnIntermediateRank : kBlackPawnIntermediateRank;
            const Piece& piece = board.squares[toBoardIndex(startRow, destCol)].piece;
            const int intermediatePos = toBoardIndex(intermediateRow, destCol);
            if (piece.PieceType == ChessPieceType::PAWN && piece.PieceColor == board.turn &&
                board.squares[intermediatePos].piece.PieceType == ChessPieceType::NONE) {
                return ParsedAlgebraicMove{destCol, startRow, destCol, destRow};
            }
        }
        return invalid;
    }

    if (pieceType == ChessPieceType::PAWN && cleanMove.length() >= kPawnCaptureNotationLength &&
        cleanMove[kPieceNotationPrefixLength] == kCaptureMarker) {
        const int destCol = parseFile(cleanMove[kKnightLongStep]);
        const int destRow = parseRank(cleanMove[kWhiteDoublePushDestinationRank]);
        const int srcCol = parseFile(cleanMove[kBottomRank]);
        if (!isWithinBoard(destCol, destRow) || srcCol < kLeftFile || srcCol > kRightFile) {
            return invalid;
        }

        const int leftOffset = isWhite ? kWhiteCaptureLeftOffset : kBlackCaptureLeftOffset;
        const int rightOffset = isWhite ? kWhiteCaptureRightOffset : kBlackCaptureRightOffset;
        const ChessPieceColor enemyColor =
            isWhite ? ChessPieceColor::BLACK : ChessPieceColor::WHITE;
        const int to = toBoardIndex(destRow, destCol);

        for (int row = kBottomRank; row < BOARD_SIZE; row++) {
            const int from = toBoardIndex(row, srcCol);
            const Piece& piece = board.squares[from].piece;
            const bool validCaptureOffset = (to == from + leftOffset && srcCol > kLeftFile) ||
                                            (to == from + rightOffset && srcCol < kRightFile);
            if (piece.PieceType == ChessPieceType::PAWN && piece.PieceColor == board.turn &&
                validCaptureOffset && board.squares[to].piece.PieceType != ChessPieceType::NONE &&
                board.squares[to].piece.PieceColor == enemyColor) {
                return ParsedAlgebraicMove{srcCol, row, destCol, destRow};
            }
        }
        return invalid;
    }

    if (pieceType == ChessPieceType::PAWN && cleanMove.length() >= kPawnCaptureNotationLength) {
        size_t equalPos = cleanMove.find(kPromotionMarker);
        if (equalPos != std::string::npos && equalPos >= kDestinationLength) {
            const int destCol = parseFile(cleanMove[equalPos - kDestinationLength]);
            const int destRow = parseRank(cleanMove[equalPos - kPieceNotationPrefixLength]);

            if (!isWithinBoard(destCol, destRow)) {
                return invalid;
            }

            const bool isPromotionRank = (destRow == kWhitePromotionRank && isWhite) ||
                                         (destRow == kBlackPromotionRank && !isWhite);

            if (!isPromotionRank) {
                return invalid;
            }

            const int checkRow = isWhite ? (destRow - 1) : (destRow + 1);
            const Piece& piece = board.squares[toBoardIndex(checkRow, destCol)].piece;
            const int destPos = toBoardIndex(destRow, destCol);
            if (piece.PieceType == ChessPieceType::PAWN && piece.PieceColor == board.turn &&
                board.squares[destPos].piece.PieceType == ChessPieceType::NONE) {
                return ParsedAlgebraicMove{destCol, checkRow, destCol, destRow};
            }
            return invalid;
        }
    }

    if (pieceType != ChessPieceType::PAWN) {
        if (cleanMove.length() < startPos + kDestinationLength) {
            return invalid;
        }

        int destCol = 0;
        int destRow = 0;
        if (isCapture) {
            size_t destStart = xPos + kPieceNotationPrefixLength;
            if (destStart + kPieceNotationPrefixLength >= cleanMove.length()) {
                return invalid;
            }
            destCol = parseFile(cleanMove[destStart]);
            destRow = parseRank(cleanMove[destStart + kPieceNotationPrefixLength]);
        } else {
            destCol = parseFile(cleanMove[startPos]);
            destRow = parseRank(cleanMove[startPos + kPieceNotationPrefixLength]);
        }

        if (!isWithinBoard(destCol, destRow)) {
            return invalid;
        }

        int destPos = toBoardIndex(destRow, destCol);
        const Piece& destPiece = board.squares[destPos].piece;

        if (isCapture) {
            if (destPiece.PieceType == ChessPieceType::NONE || destPiece.PieceColor == board.turn) {
                return invalid;
            }
        } else {
            if (destPiece.PieceType != ChessPieceType::NONE) {
                return invalid;
            }
        }

        std::vector<Move> candidates;

        for (int row = kBottomRank; row < BOARD_SIZE; row++) {
            for (int col = kLeftFile; col < BOARD_SIZE; col++) {
                int pos = toBoardIndex(row, col);
                const Piece& piece = board.squares[pos].piece;

                if (piece.PieceType == pieceType && piece.PieceColor == board.turn) {
                    bool canReach = false;

                    switch (pieceType) {
                        case ChessPieceType::KNIGHT: {
                            int rowDiff = abs(destRow - row);
                            int colDiff = abs(destCol - col);
                            canReach =
                                (rowDiff == kKnightLongStep && colDiff == kKnightShortStep) ||
                                (rowDiff == kKnightShortStep && colDiff == kKnightLongStep);
                            break;
                        }
                        case ChessPieceType::BISHOP: {
                            int rowDiff = abs(destRow - row);
                            int colDiff = abs(destCol - col);
                            if (rowDiff == colDiff && rowDiff > kBottomRank) {
                                canReach = isRayClear(board, row, col, destRow, destCol);
                            }
                            break;
                        }
                        case ChessPieceType::ROOK: {
                            if (row == destRow || col == destCol) {
                                canReach = isRayClear(board, row, col, destRow, destCol);
                            }
                            break;
                        }
                        case ChessPieceType::QUEEN: {
                            int rowDiff = abs(destRow - row);
                            int colDiff = abs(destCol - col);
                            if (row == destRow || col == destCol || rowDiff == colDiff) {
                                canReach = isRayClear(board, row, col, destRow, destCol);
                            }
                            break;
                        }
                        case ChessPieceType::KING: {
                            int rowDiff = abs(destRow - row);
                            int colDiff = abs(destCol - col);
                            canReach = rowDiff <= kKingReach && colDiff <= kKingReach &&
                                       (rowDiff + colDiff) > kBottomRank;
                            break;
                        }
                        default:
                            break;
                    }

                    if (canReach) {
                        candidates.emplace_back(col, row);
                    }
                }
            }
        }

        if (!candidates.empty()) {
            return ParsedAlgebraicMove{candidates[kFirstCandidateIndex].first,
                                       candidates[kFirstCandidateIndex].second, destCol, destRow};
        }
    }

    return invalid;
}

ChessPieceType getPromotionPiece(std::string_view move) {
    std::string cleanMove(move);
    if (!cleanMove.empty() &&
        (cleanMove.back() == kCheckMarker || cleanMove.back() == kMateMarker)) {
        cleanMove.pop_back();
    }

    size_t equalPos = cleanMove.find(kPromotionMarker);
    if (equalPos != std::string::npos &&
        equalPos + kPieceNotationPrefixLength < cleanMove.length()) {
        char promotionChar = cleanMove[equalPos + kPieceNotationPrefixLength];
        switch (promotionChar) {
            case 'Q':
            case 'q':
                return ChessPieceType::QUEEN;
            case 'R':
            case 'r':
                return ChessPieceType::ROOK;
            case 'B':
            case 'b':
                return ChessPieceType::BISHOP;
            case 'N':
            case 'n':
                return ChessPieceType::KNIGHT;
            default:
                return ChessPieceType::QUEEN;
        }
    }
    return ChessPieceType::QUEEN;
}
