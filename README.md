# Chess engine

A C++26 chess engine supporting:
- Console play mode in the terminal
- UCI mode for chess GUIs
- Bitboard move generation with magic bitboards
- Alpha-beta search with iterative deepening, transposition table, LMR, and Lazy SMP
- Hybrid evaluation combining traditional evaluation and optional NNUE
- Syzygy endgame tablebase probing

The build uses Bazel (bzlmod), `-Werror`, and C++26 (`-std=c++26` in `.bazelrc`).

## Quick start

### 1) Prerequisites
- [Bazel](https://bazel.build/install) or [Bazelisk](https://github.com/bazelbuild/bazelisk)
- A C++26-capable toolchain available to Bazel (Clang or GCC on Linux and macOS, MSVC on Windows)

### 2) Build
```bash
bazel build //:engine_cli //:engine_uci
```

### 3) Start the engine in console play mode
```bash
bazel run //:engine_cli
```

You play as White and the engine plays as Black.

### 4) Enter moves
Use algebraic notation such as:
- `e4`
- `Nf3`
- `exd5`
- `O-O`
- `O-O-O`
- `e8=Q`

Type `quit` or `exit` to end the game.

## CLI modes

`engine_cli` defaults to interactive play. It also accepts these subcommands:

| Command | Description |
|---------|-------------|
| `bazel run //:engine_cli -- analyze [fen]` | Print a position analysis |
| `bazel run //:engine_cli -- train [games]` | Run self-play neural network training (default 100 games) |
| `bazel run //:engine_cli -- test` | Evaluate sample positions with traditional, neural network, and hybrid evaluators |
| `bazel run //:engine_cli -- generate [games] [path]` | Generate self-play training data |
| `bazel run //:engine_cli -- tune <positions_file> [iterations]` | Run Texel-style evaluation tuning |

The separate `engine_uci` binary implements UCI.

## UCI mode

Run the engine in UCI mode:
```bash
bazel run //:engine_uci
```

If your chess GUI needs a binary path, build first and point it to:
```bash
./bazel-bin/engine_uci
```

Supported UCI options include `Hash`, `Threads`, `MultiPV`, `Use Neural Network`, `EvalFile`, `Use Tablebases`, and `SyzygyPath`. Set `SyzygyPath` to your Syzygy `.rtbw` and `.rtbz` directory to enable tablebase probing.

Run the smoke test:
```bash
./test_engine.sh
```

## Tests

Run all tests:
```bash
bazel test //tests/...
```

Run the full CI check suite (`clang-format`, `clang-tidy`, tests, and dead-code checks):
```bash
./scripts/check.sh --full
```

Run `clang-format` and tests for a faster local loop:
```bash
./scripts/check.sh
```

Install the optional pre-commit formatting hook:
```bash
pip install pre-commit
pre-commit install
```

Run sanitizer tests with ASan and UBSan (skips `gtest_perft`):
```bash
./scripts/check.sh --sanitize
```

Run dead-code checks (unused-warning build and low-reference scan):
```bash
./scripts/check_dead_code.sh
```

CI runs on Ubuntu 24.04 with GCC 14 and Clang 21.

## Benchmarks

Build the benchmark binaries:
```bash
bazel build //benchmarks:search_benchmark //benchmarks:micro_benchmark \
  //benchmarks:multipv_benchmark //benchmarks:lazy_smp_benchmark \
  //benchmarks:perft_benchmark //benchmarks:search_probe
```

Run the search throughput benchmark:
```bash
bazel run //benchmarks:search_benchmark -- --rounds=3 --time_ms=2000 --threads=1 --depth=12
```

Run the microbenchmark:
```bash
bazel run //benchmarks:micro_benchmark -- --iterations=2000000
```

Run the threaded MultiPV scaling benchmark:
```bash
bazel run //benchmarks:multipv_benchmark -- --rounds=2 --time_ms=1200 --depth=10 --multipv=3
```

Run the Lazy SMP scaling benchmark:
```bash
bazel run //benchmarks:lazy_smp_benchmark
```

Run the perft benchmark:
```bash
bazel run //benchmarks:perft_benchmark
```

## Useful targets

| Target | Purpose |
|--------|---------|
| `//:engine_cli` | CLI engine binary |
| `//:engine_uci` | UCI engine binary |
| `//:engine_lib` | Core engine library |
| `//examples:endgame_example` | Endgame example |
| `//benchmarks:search_benchmark` | Search benchmark |
| `//benchmarks:micro_benchmark` | Microbenchmark |
| `//benchmarks:multipv_benchmark` | MultiPV benchmark |
| `//benchmarks:lazy_smp_benchmark` | Lazy SMP benchmark |
| `//benchmarks:perft_benchmark` | Perft benchmark |
| `//benchmarks:search_probe` | Search probe |

## IDE support

Generate `compile_commands.json` for `clangd` and other tools:
```bash
bazel run //:refresh_compile_commands
```

## Repository layout

| Path | Contents |
|------|----------|
| `/src/core` | Board representation, bitboards, piece types, and move types |
| `/src/search` | Move generation, search, transposition table, and opening book |
| `/src/evaluation` | Traditional evaluation, NNUE, hybrid evaluator, and tuning |
| `/src/protocol` | UCI protocol implementation |
| `/src/ai` | Neural network and tablebase components |
| `/src/utils` | Formatting, globals, and search threading helpers |
| `/tests` | GoogleTest targets |
| `/benchmarks` | Search and microbenchmark binaries |
| `/examples` | Standalone example programs |
| `/scripts` | CI checks, tuning utilities, and benchmark helpers |
| `/config` | Dead-code allowlist and related configuration |

See [`src/README.md`](src/README.md) for a module-level overview of the source tree.

## Notes

- Use Bazel outputs (`bazel run`, `./bazel-bin/engine_cli`, or `./bazel-bin/engine_uci`) rather than prebuilt binaries.
