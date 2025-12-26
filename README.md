# Sudoku Solver (C++): Constraint‑guided backtracking

A compact, fast 9×9 Sudoku solver written in C++ that combines constraint propagation with targeted backtracking. The solver models each 3×3 subregion (box) as a `subReg` object, keeps bitmask‑encoded pencil marks for candidates, and applies deduction rules similar to naked singles, pointing pairs/triples (box-line reduction) and naked subsets before resorting to recursion.

---

## Quick start

**Build**

```bash
g++ -std=c++17 -O2 -Wall sudoku.cpp -o sudoku
```

**Run**

```bash
./sudoku
```

The program's `main()` contains a sample puzzle (9×9 `vvll` grid). Set `sudokuboi.msgs = 1;` to enable verbose tracing of the solving process; set it to `0` for a quiet run.

Suggested file name for this README: `README.md`.

---

## Purpose and high level description

This solver aims to be compact and explainable while solving typical Sudoku puzzles quickly. It uses two complementary techniques:

1. **Constraint propagation** — maintain candidate sets (pencil marks) for every empty cell using efficient bitmasks and apply deterministic deduction rules until no more progress can be made.
2. **Backtracking search** — when propagation stalls, pick a single empty cell and recursively try each remaining candidate until a solution is found or all candidates fail.

The solver treats each 3×3 subregion as the fundamental unit (`subReg`). Many Sudoku deduction rules are implemented inside `subReg` so that local constraints (inside a subregion) are discovered and then propagated to neighbouring subregions (via row/column coupling).

---

## Data types and major fields

All types are defined near the top of the source for readability. Important typedefs and macros in the code:

* `ll` — `long long` (used for convenience in vector/array sizes)
* `vvll` — `vector<vector<ll>>` representing the main 9×9 Sudoku grid

### `struct subReg`

Models a single 3×3 box. Key members:

* `Solver* s` — pointer to the parent solver instance.
* `int regid` — 0..8 index of the subregion (left→right, top→bottom).
* `array<int,10> filled` — `filled[num]` stores the 1‑based index (1..9) of the cell inside the box where `num` is placed; `0` means not yet placed. Note index `num` runs 1..9.
* `array<int,10> prob_num` — for each number 1..9, a bitmask of the cells inside this box that could host the number. Each bit in the low 9 bits corresponds to a cell index 0..8 inside the box: bit `1<<k` means cell `k` is possible.
* `array<int,10> prob_cells` — for each cell index 0..8 inside the box, a bitmask of candidate numbers; bit `1<<n` means number `n` (1..9) is a candidate for that cell.
* `bool vldflg` — flag set to `false` if a contradiction/invalid state is detected in the subregion.

Helper methods implement initialization and deduction operations (`init_fill`, `prob_fill`, `notice`, and the three core operations `op1`, `op2`, `op5`).

### `struct Solver`

The main solver object for a full 9×9 grid.

Key members:

* `vvll sudoku` — the working 9×9 board (0 for empty)
* `array<subReg,9> sr` — nine `subReg` objects, one for each 3×3 box
* `array<int,10> locofr, locofc` — for each number 1..9, bitmask of rows (`locofr[num]`) and columns (`locofc[num]`) where that number is already placed. Each uses the bit `1<<rowIndex` or `1<<colIndex`.
* `stack<vector<int>> notice_st` — stack of pending deduction operations (notices) to execute. Each notice is encoded as a small `vector<int>`: the first element is the operation code (1,2,5) followed by operation‑specific parameters.
* `map<vector<int>,bool> seen_notice` — dedupes notices to avoid infinite repetition.
* `int rem` — number of remaining empty cells.
* `int given` — number of initially filled cells.
* `int need_notice` — bitmask (9 bits) indicating which subregions need re‑noticing (re‑running `notice()`)
* `bool msgs` — when `true`, verbose progress prints are enabled.
* `Solver *par_solver` — parent solver used during recursion; `nullptr` at root.

---

## Key functions & how they work

The implementation organizes logic inside `subReg` to keep local reasoning together, and inside `Solver` to manage cross‑box interactions and search.

### `subReg::init_fill(Solver* s, int id)`

Parses the parent's global `s->sudoku` and initializes `filled[]` for already provided entries in that box. Also updates the solver's global `rem`, `locofr`, `locofc`, and `given` counters.

### `subReg::prob_fill()`

Builds initial pencil marks. For each missing number `num` in the subregion, every cell in the box that is empty and not excluded by `locofr[num]`/`locofc[num]` is marked as a possible position: this updates both `prob_cells[cell]` (adds number) and `prob_num[num]` (adds cell).

### `subReg::notice()`

Scans the box and pushes deduction notices on `s->notice_st`. It looks for several patterns:

* **Naked single** (op code `1`): a cell with exactly one candidate, or a number that can go in exactly one cell.
* **Box‑line reduction** / pointing pair/triple (op code `2`): if all candidate cells for a number lie on the same row/column inside this box, that number can be removed from the rest of that row/column in other boxes.
* **Naked subsets or exact cover within box** (op code `5`): if a group of cells share the exact same candidate set and the size of the set equals the number of cells (e.g. two cells with the same two candidates), they form a naked subset. The function compresses both `prob_num` and `prob_cells` patterns into notices to force mutual restrictions.

The `notice()` function uses helper counting and bit operations to detect these patterns. Detected notices are encoded as small integer vectors and pushed on the stack unless already seen.

### `subReg::op1(int num, int spot)` — place `num` into cell `spot`

This performs a deterministic fill:

1. Validate the placement isn't already contradicted by `filled[]` or `locofr/locofc`.
2. Clear all candidates from that spot and remove the number from other candidates in the box.
3. Mark `filled[num]`, update global `locofr`/`locofc`, set the value into `s->sudoku`, decrement `s->rem`.
4. Push focused `op2` notices to remove the number from the corresponding row/column across neighboring boxes.

If a contradiction is found during validation, it sets `vldflg=false` so the solver prunes this branch.

### `subReg::op2(int num, int dir)` — propagate that `num` must be in a particular row/col of the box

`dir` encodes whether the pointing is vertical (columns) or horizontal (rows) and which cross‑box line to target. This removes `num` from candidate cells in the corresponding row/column in other boxes. After removals, affected boxes are marked in `need_notice`.

### `subReg::op5(int nseq, int cseq)` — restrict candidates to a subset

`op5` enforces that the numbers represented by the bitmask `nseq` can only occupy the cells represented by `cseq` in this box. It updates both `prob_num` and `prob_cells` accordingly and flags the subregion for re‑noticing if anything changed.

### `Solver::Solver(Solver *par, vvll sudoku)` (constructor)

* Initializes `sudoku` and `par_solver`.
* Calls `sr[i].init_fill(this,i)` to populate each box state.
* Calls `sr[i].prob_fill()` to build initial pencil marks.
* Calls `sr[i].notice()` to seed initial deductions.

### `Solver::start()` — driving routine

1. While `need_notice` indicates boxes to re‑examine, call `notice()` on them.
2. While `notice_st` is not empty, pop a notice and execute the appropriate `op` (1, 2 or 5). Notices may push more notices or change `need_notice` for later passes.
3. If a contradiction is detected (`!valid()`), return `false` to prune the current branch.
4. If the puzzle is solved (`rem == 0`), print the grid and return `true`.
5. Otherwise, choose the first empty cell and try each candidate in `sr[reg].prob_cells[cell]` recursively by constructing child `Solver` objects and calling `start()` on them. If any child returns success, propagate `true` upward; otherwise return `false`.

`start()` therefore combines aggressive local deduction with systematic search.

---

## Bitmask encodings and helper utilities

The implementation relies heavily on integer bitmasks for speed and concision:

* Candidate sets for cells (`prob_cells[cell]`) are stored as integer bitmasks where bit `1<<n` corresponds to number `n`. (Note: bit `1<<0` is unused; numbers range 1..9.)
* Candidate cell sets for numbers inside a box (`prob_num[num]`) use the low 9 bits, one per internal cell index 0..8.
* `locofr[num]`/`locofc[num]` track rows/columns already containing `num` using `1<<rowIndex`/`1<<colIndex`.
* `bpos(int a)` returns the zero‑based index of the single set bit in `a` (used when a mask has exactly one bit set).

These bit operations lead to concise checks like `bits(prob_cells[i])==1` (single candidate) and fast set operations using `&`, `|`, `^`.

---

## Algorithmic complexity and practical performance

* Worst‑case time complexity is still exponential because Sudoku is NP‑complete in general — the solver uses backtracking when deterministic reduction stalls.
* In practice, constraint propagation (naked singles, pointing pairs/triples, and naked subsets inside each box) dramatically reduces the branching factor for typical puzzles.
* Memory usage is modest: each `Solver` node holds the 9×9 grid and nine subregions; recursion depth is bounded by the number of undetermined cells.

---

## Limitations and possible enhancements

* Current implementation focuses on box‑centric patterns. It handles naked singles, pointing pairs/triples (box‑line reductions), and naked subsets within a box, but it does **not** currently implement all advanced techniques (X‑wing, swordfish, coloring, chaining) which are sometimes required for very hard puzzles.
* The solver chooses the *first* empty cell for branching; switching to a heuristic such as MRV (minimum remaining values — the cell with the fewest candidates) will typically reduce search.
* Additional global strategies (scan rows/cols for naked subsets, or implement graph coloring / chain techniques) can be added for harder puzzles.

---

## Project structure suggestions for GitHub

```
Sudoku-Solver/
├─ sudoku.cpp        # single-file solver (the code you provided)
└─ README.md         # this README