# Source code organization

This directory holds the C++ source code for the chess engine, grouped into six modules.

## Directory structure

### `core/`

Core chess data structures and rule enforcement:

| Files | Role |
|-------|------|
| `ChessBoard.h`, `ChessBoard.cpp` | Board representation and state management |
| `ChessEngine.h` | Game engine wrapper |
| `ChessPiece.h`, `Move.h` | Piece and move definitions |
| `Bitboard.h`, `BitboardMoves.h`, `BitboardMoves.cpp` | Bitboard representation and move generation |
| `BitboardOnly.h`, `BitboardOnly.cpp` | Bitboard-only board view |
| `MagicBitboards.h`, `MagicBitboards.cpp` | Magic bitboard sliding-piece attacks |
| `GameRules.h`, `GameRules.cpp` | Check, checkmate, stalemate, and draw detection |
| `CastlingConstants.h`, `MaterialValues.h`, `SquareSentinel.h` | Shared constants |

### `search/`

Search algorithms, pruning, and supporting structures:

| Files | Role |
|-------|------|
| `search.h`, `search.cpp`, `search_pvs.cpp`, `search_root.cpp`, `search_move_picker.cpp` | Alpha-beta search with iterative deepening |
| `search_internal.h` | Shared search state, constants, and helpers |
| `ValidMoves.h`, `ValidMoves.cpp`, `ValidMoves_generation.cpp`, `ValidMoves_internal.h` | Legal move generation |
| `AdvancedSearch.h`, `AdvancedSearch.cpp` | Futility pruning, null move, extensions, and aspiration windows |
| `LMR.h`, `LMR.cpp` | Late move reductions |
| `LazySMP.h`, `LazySMP.cpp` | Lazy SMP parallel search |
| `TranspositionTableV2.h`, `TranspositionTableV2.cpp` | Transposition table with Zobrist hashing |
| `BookUtils.h`, `BookUtils.cpp` | Opening book lookup |
| `ZobristKeys.h`, `SearchTuning.h` | Hash keys and tunable search parameters |

### `evaluation/`

Static evaluation and position analysis:

| Files | Role |
|-------|------|
| `Evaluation.h`, `Evaluation.cpp` | Traditional evaluation |
| `HybridEvaluator.h`, `HybridEvaluator.cpp` | Weighted blend of traditional and neural network evaluation |
| `EvaluationTuning.h`, `EvaluationTuning.cpp`, `utils/TunableParams.h` | Texel-style parameter tuning |
| `NNUE.h`, `NNUE.cpp`, `NNUEBitboard.h`, `NNUEBitboard.cpp` | NNUE evaluation |
| `PositionAnalysis.h`, `PositionAnalysis.cpp` | Position analysis for CLI `analyze` mode |
| `GamePhaseConstants.h` | Opening, middlegame, and endgame phase constants |

### `protocol/`

UCI protocol support:

| Files | Role |
|-------|------|
| `uci.h`, `uci.cpp` | UCI protocol options, `position`, `go`, tablebase, and NNUE integration |
| `uci_main.cpp` | UCI binary entry point |
| `uci_output.h` | Structured UCI output helpers |

### `ai/`

Neural networks and tablebases:

| Files | Role |
|-------|------|
| `NeuralNetwork.h`, `NeuralNetwork.cpp` | Neural network evaluation, self-play training, and data generation |
| `SyzygyTablebase.h`, `SyzygyTablebase.cpp` | Syzygy WDL and DTZ probing for search and UCI root moves |
| `EndgameTablebase.h`, `EndgameTablebase.cpp` | Generic endgame tablebase wrapper and endgame knowledge heuristics |

### `utils/`

Shared utilities:

| Files | Role |
|-------|------|
| `engine_globals.h`, `engine_globals.cpp` | Global engine initialization and state |
| `ChessFormat.h` | FEN, move, and display formatting |
| `SearchThread.h` | Search thread helpers |
| `TunableParams.h` | Runtime-tunable engine parameters exposed via UCI |

### Entry points

| File | Role |
|------|------|
| `main.cpp` | Interactive CLI and training or tuning subcommands |
| `protocol/uci_main.cpp` | Dedicated UCI binary |

## Implementation status

### Completed
- Core chess rules, FEN parsing, and board representation
- Bitboard move generation with magic bitboards
- Alpha-beta search with iterative deepening and quiescence search
- Transposition table with Zobrist hashing
- Pruning and search extensions (futility, null move, LMR, and aspiration windows)
- Move ordering (MVV-LVA, history heuristic, and killer moves)
- Opening book support (`BookUtils` and UCI `OwnBook` option)
- Lazy SMP parallel search
- Traditional evaluation with Texel-tunable parameters via CLI
- NNUE evaluation and hybrid evaluator
- Neural network self-play training and data generation (CLI `train` and `generate`)
- Position analysis tooling (CLI `analyze`)
- UCI protocol with `Hash`, `Threads`, `MultiPV`, NNUE, and tablebase options
- Syzygy tablebase probing in search and at the root
- Adaptive time management in CLI and UCI modes

### In progress
- `EndgameTablebase` generic wrapper (Syzygy probing is the primary tablebase integration)
- Neural network training pipeline (model versioning and stronger default networks)
- SIMD-optimized evaluation paths

### Planned
- Tournament and match mode
- Additional neural network architectures
- Lock-free transposition table
- Broader Nalimov and custom tablebase support via `EndgameTablebase`

## Build system

The build uses Bazel with `MODULE.bazel` (bzlmod) for dependency management. It compiles with `-std=c++26` and `-Werror`.

## Module dependencies

```
core  ←  evaluation, search, ai, utils, protocol
evaluation  ←  search, protocol
search  ←  protocol, main
ai  ←  evaluation, search, protocol
utils  ←  search, protocol
protocol  ←  (entry point; depends on search, evaluation, ai)
```

Both `search` and `evaluation` depend on `core`. The UCI and CLI entry points wire the modules together at runtime.

## Usage

Build the binaries:
```bash
bazel build //:engine_cli //:engine_uci
```

Run the tests:
```bash
bazel test //tests/...
```

- `engine_cli` runs interactive play and the `analyze`, `train`, `test`, `generate`, and `tune` subcommands.
- `engine_uci` runs the UCI-only binary for chess GUIs.

See the [root README](../README.md) for benchmarks, CI checks, and IDE setup.
