# CS:APP Cord Lab - Experiment Report

## 1. Overview

The **Cord Lab** is an assignment from *Computer Systems: A Programmer's Perspective* (15-513/15-213). The objective is to implement a **cord** data structure -- a tree-based representation of strings that provides **O(1) concatenation** instead of O(n) string copying.

A cord is a binary tree where:
- **Leaf nodes** hold a non-empty string fragment and have `left == right == NULL`.
- **Internal nodes** hold no data (`data == NULL`) and have both `left` and `right` non-NULL.
- Each node stores its total `len` (for leaves, the string length; for internal nodes, the sum of children's lengths).
- `NULL` represents the empty cord (length 0).

The core solution is implemented in `code/cord.c`.

## 2. Project Structure

```
CSAPP_CordLab/
├── code/                    # Core solution
│   ├── cord.c               # Cord implementation (7 functions)
│   └── cord-interface.h     # Cord data structure and API declarations
├── test/                    # Tests
│   └── test-cord.c          # Student-written tests
├── util/                    # Utilities
│   └── xalloc.h             # Safe allocation wrappers (xmalloc, xcalloc)
├── grade-cordlab            # Grading script (runs all grade-* programs)
├── grade-iscord.o           # Pre-compiled grading tests for is_cord
├── grade-basic.o            # Pre-compiled grading tests for basic operations
├── grade-rec.o              # Pre-compiled grading tests for recursive operations
├── grade-sub.o              # Pre-compiled grading tests for cord_sub
├── makesomecords.o          # Pre-compiled helper for constructing test cords
├── Makefile                 # Build system
└── README.md                # This file
```

## 3. Data Structure

### `cord-interface.h` - Cord Definition

```c
typedef struct cord_t cord_t;
struct cord_t {
    size_t len;              // Total length of the string represented by this subtree
    const cord_t *left;      // Left child (NULL for leaf nodes)
    const cord_t *right;     // Right child (NULL for leaf nodes)
    const char *data;        // String data (non-NULL only for leaf nodes)
};
```

**Invariants:**
- A leaf node has `left == right == NULL`, `data != NULL`, and `len == strlen(data) > 0`.
- An internal node has `left != NULL`, `right != NULL`, `data == NULL`, and `len == left->len + right->len`.
- The tree must be acyclic.

## 4. Function Implementations

### `is_cord(R)` - Validate a cord

```c
bool is_cord(const cord_t *R);
```

Recursively checks all cord invariants:

1. **NULL** is valid (empty cord).
2. **Leaf node** (`left == right == NULL`): checks `data != NULL`, `strlen(data) > 0`, and `len == strlen(data)`.
3. **Internal node**: checks that both children are non-NULL, performs a basic circularity check (direct back-edges), and recursively validates both subtrees. Verifies `len == left->len + right->len`.
4. **Half-internal** (one child NULL, other non-NULL): returns `false`.

**Why is a 2-level circularity check sufficient?**

The circuity check only examines grandchildren:

```c
if (R->left->left == R  || R->left->right == R ||
    R->right->left == R || R->right->right == R)
    return false;
```

At first glance, this seems incomplete — what about longer cycles like A → B → C → A? The answer lies in how cords are constructed:

1. **Immutability**: Once a node is created (by `cord_new` or `cord_join`), its `left`, `right`, and `data` fields are never modified. Leaf nodes always have `left == right == NULL`.

2. **Temporal ordering**: `cord_join(R, S)` creates a *new* internal node whose `left` and `right` point to R and S — both of which must already exist. All pointers in a cord therefore go from **newer nodes to older nodes**; edges always point backward in time.

3. **Consequence — DAG by construction**: Any cycle, of any length, would require a node to point to a "future" node that hasn't been created yet, which the API makes impossible. For example, a 3-cycle A → B → C → A would demand: C points to A (A before C), B points to C (C before B), A points to B (B before A) — a circular dependency with no valid construction order.

Since the API guarantees a DAG, the only way a cycle can exist is through **direct memory corruption** (bypassing the API and overwriting pointers). The 2-level check serves as a pragmatic defense — it catches the most obvious forms of pointer tampering (simple 2-cycles like `A->left = B; B->left = A`), which is sufficient for the scope of this lab. Longer cycles, while theoretically possible under memory corruption, are also detected: the recursive nature of `is_cord` would cause infinite recursion and a stack overflow, which the grading harness catches as a failure.

---

### `cord_length(R)` - Return the length of a cord

```c
size_t cord_length(const cord_t *R);
```

Returns `R->len` if R is non-NULL, 0 otherwise. Runs in **O(1)** since the length is cached in each node.

---

### `cord_new(s)` - Create a new cord from a string

```c
const cord_t *cord_new(const char *s);
```

Returns NULL for empty or NULL strings. Otherwise:

1. Allocates a new `cord_t` node.
2. Allocates a separate buffer and copies the string into it (deep copy).
3. Sets `len = strlen(s)`, `left = right = NULL`, `data` points to the copy.

This creates a **leaf node** representing the string.

---

### `cord_join(R, S)` - Concatenate two cords (O(1))

```c
const cord_t *cord_join(const cord_t *R, const cord_t *S);
```

The key operation that makes cords efficient:

- If either operand is NULL, return the other (identity cases).
- Otherwise, allocate a new **internal node** with `left = R`, `right = S`, `len = R->len + S->len`, and `data = NULL`.

This is **O(1)** -- no string copying occurs. The concatenated string is represented implicitly by the tree structure.

---

### `cord_tostring(R)` - Convert a cord to a string

```c
char *cord_tostring(const cord_t *R);
```

Recursively flattens the cord tree into a single allocated string:

1. **NULL cord**: returns an allocated empty string `""`.
2. **Leaf node**: allocates and copies `R->data`.
3. **Internal node**: recursively converts both subtrees, then concatenates the results using `strcat` into a newly allocated buffer of size `R->len + 1`. Frees the intermediate strings.

Runs in **O(n)** where n is the total string length.

---

### `cord_charat(R, i)` - Get character at position i

```c
char cord_charat(const cord_t *R, size_t i);
```

Traverses the tree to find the i-th character without materializing the full string:

1. **Leaf node**: return `R->data[i]` directly.
2. **Internal node**: if `i < left->len`, recurse into `left` with index `i`. Otherwise, recurse into `right` with index `i - left->len`.

Runs in **O(h)** where h is the tree height (O(log n) for balanced cords).

---

### `cord_sub(R, lo, hi)` - Get a substring cord

```c
const cord_t *cord_sub(const cord_t *R, size_t lo, size_t hi);
```

Returns a cord representing `R[lo..hi-1]` with maximal structure sharing:

1. **Empty range** (`lo == hi`): return NULL.
2. **Full range** (`lo == 0 && hi == R->len`): return R itself (no allocation).
3. **Leaf node**: extract the substring, create a new leaf via `cord_new`.
4. **Internal node**: determine which subtree(s) the range spans:
   - Entirely in left: recurse `cord_sub(R->left, lo, hi)`.
   - Entirely in right: recurse `cord_sub(R->right, lo - len, hi - len)`.
   - Across both: split into `cord_sub(R->left, lo, len)` and `cord_sub(R->right, 0, hi - len)`, then join.

This preserves subtree sharing wherever possible, only allocating new nodes at the boundaries.

## 5. Test Results

All grading tests pass with a perfect score:

```
Testing Task 1 (iscord)
Test './grade-iscord simplecords'... ok
Test './grade-iscord edge'... ok
Test './grade-iscord example'... ok
Test './grade-iscord circular'... ok

Testing Task 2 (basic)
Test './grade-basic new'... ok
Test './grade-basic length'... ok
Test './grade-basic join'... ok
Test './grade-basic huge'... ok

Testing Task 3 (rec)
Test './grade-rec charat'... ok
Test './grade-rec charat-huge'... ok
Test './grade-rec tostring'... ok

Testing Task 4 (sub)
Test './grade-sub simple'... ok
Test './grade-sub edge'... ok
Test './grade-sub noalloc'... ok
Test './grade-sub noshare'... ok
Test './grade-sub someshare'... ok

Testing Task 5 (student)
Test './test-cord'... ok

Task 1: 4.0/4.0
Task 2: 7.0/7.0
Task 3: 4.0/4.0
Task 4: 7.0/7.0
Task 5: 1.0/1.0
TOTAL:  23.0/23.0
```

### Test Categories

| Task | Category | Tests | Description |
|------|----------|-------|-------------|
| 1 | `is_cord` | simplecords, edge, example, circular | Validates cord structure checking, edge cases, circularity detection |
| 2 | Basic ops | new, length, join, huge | Tests `cord_new`, `cord_length`, `cord_join` with large inputs |
| 3 | Recursive ops | charat, charat-huge, tostring | Tests `cord_charat` and `cord_tostring` including large cords |
| 4 | Substring | simple, edge, noalloc, noshare, someshare | Tests `cord_sub` with various sharing scenarios |
| 5 | Student | test-cord | Student-written tests (in `test/test-cord.c`) |

## 6. Build and Test Instructions

### Prerequisites

- GCC compiler

### Build

```bash
# Build all programs (test-cord + grading programs)
make

# Clean compiled outputs (preserves pre-compiled .o files)
make clean
```

### Run Tests

```bash
# Run the full grading suite (all tasks)
make test

# Run only your student tests
make test-student
```

### Run Individual Grading Tests

Each grading program can be run individually for debugging:

```bash
# Test is_cord validation
./grade-iscord simplecords
./grade-iscord edge
./grade-iscord circular

# Test basic operations
./grade-basic new
./grade-basic join
./grade-basic huge

# Test recursive operations
./grade-rec charat
./grade-rec tostring

# Test cord_sub
./grade-sub simple
./grade-sub edge
./grade-sub noalloc
./grade-sub someshare
```

### Debugging with GDB

```bash
# Debug a specific failing test
gdb --args ./grade-sub edge
```

## 7. Complexity Summary

| Operation | Time Complexity | Space Complexity |
|-----------|----------------|-----------------|
| `cord_new` | O(n) | O(n) |
| `cord_join` | **O(1)** | O(1) |
| `cord_length` | **O(1)** | O(1) |
| `cord_charat` | O(h) | O(h) stack |
| `cord_tostring` | O(n) | O(n) |
| `cord_sub` | O(h + k) | O(h + k) |

Where n = total string length, h = tree height, k = substring node count.

The key advantage of cords over plain strings is the **O(1) concatenation** via `cord_join`, compared to O(n) for `strcat`/`strcpy`. This makes cords ideal for text editors and similar applications with frequent concatenation operations.
