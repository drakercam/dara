<div align="center">
  <img src="dara_logo.png" alt="Dara logo" width="420">
  <p>
    <a href="https://www.linkedin.com/in/cameron-drake-69668634b/">LinkedIn</a>
    ·
    <a href="https://www.youtube.com/@vIBERScLUB">YouTube</a>
  </p>
</div>

# dara v0.9

dara is a small, extendable interpreted programming language written in C. It combines a compact, statically declared syntax with runtime values, user-defined constructs, namespaces, source modules, and native C integrations.

## Quick Note

The current state of dara is only buildable for linux as I develop on debian 13 trixie. It is currently in progress to get the build system working for windows and web as well via emscripten.

## Quick example

```dara
@import("std:core");

func add(int a, int b) -> int {
    return a + b;
}

func main() -> noval {
    int result = add(20, 22);
    std:core.print(result);
}

main();
```

## Build and run

```sh
make
./dara.out examples/main.dara
```

Build the profiling configuration or release configuration explicitly:

```sh
make debug
make release
```

Install the interpreter:

```sh
sudo make install
```

## Language reference

### Types

| Type | Description |
|---|---|
| `int` | Signed 64-bit integer |
| `float` | Floating-point number |
| `string` | String value |
| `bool` | Boolean value (`true` or `false`) |
| `auto/var` | Infers its type from the initializer; also used for flexible return values |
| `noval` | No-value return type |
| `construct` | Generic construct type |
| `array` | Native array type provided by `std:array` |
| `construct Name` | A user-defined construct type, e.g. `Player` |
| Native types | Types registered by native modules, e.g. `rl:Color`, `rl:Vector2`, `rl:Vector3`, `rl:Rectangle` |

Dara integers use `int64_t` internally. `auto` variables require an initializer.

### Variables and constants

```dara
int health = 100;
float speed = 4.5;
string name = "Player";
bool alive = true;
auto score = 0;

const int MAX_HEALTH = 100;
```

`const` makes a variable binding read-only. Constant constructs cannot have their fields modified through that binding, and constant arrays cannot be changed through mutating array operations.

### Functions

```dara
func multiply(int a, int b) -> int {
    return a * b;
}

func greet(string name) -> noval {
    std:core.print("Hello", name);
}
```

Function form:

```dara
func name(parameters) -> returnType {
    // body
}
```

Supported return types include ordinary Dara types, `auto`, generic `construct`, and a specific construct type. `auto` permits a function to return different supported value types. `construct` permits any construct; a named construct return type restricts the function to that construct.

### Parameters and references

Parameters are passed by value unless declared with `&`.

```dara
func damage(int& health) -> noval {
    health -= 10;
}

func inspect(const int& value) -> noval {
    std:core.print(value);
}
```

- `int value`: receives a copy.
- `const int value`: receives a read-only copy.
- `int& value`: mutable reference; requires a mutable argument.
- `const int& value`: read-only reference; accepts mutable or constant arguments.

### Constructs

Constructs define user data types with fields and methods. Fields can contain other constructs. Methods receive the object explicitly as an argument; there is no implicit `this` or `self`.

```dara
construct Stats {
    int health;
    int stamina;
}

construct Player {
    string name;
    Stats stats;

    func report(Player& player) -> noval {
        std:core.print(player.name);
        std:core.print(player.stats.health);
    }
}

Player player = construct Player(
    .name = "Player",
    .stats = construct Stats(
        .health = 100,
        .stamina = 75
    )
);

Player.report(player);
```

### Namespaces

Namespaces qualify functions and declarations with `:`. Namespace blocks can be extended across declarations and nested.

```dara
namespace math {
    func add(int a, int b) -> int {
        return a + b;
    }
}

int result = math:add(10, 20);
```

Nested example: `game:player:update()`.

### Source modules

Import another Dara source file with `@import`. The `.dara` extension is optional. The imported file's basename becomes its namespace.

```dara
@import("modules/player");

func main() -> noval {
    player:create_player();
}

main();
```

For example, `modules/player.dara` can declare `create_player`, which is then called as `player:create_player()`. Imported modules have their own scope and can import the standard modules they use. Imports are resolved from the program's working directory.

Native modules are imported in the same way:

```dara
@import("std:core");
@import("std:array");
```

### Control flow

Dara supports `if` / `else`, `while`, and `for` loops.

```dara
if (health > 0) {
    alive = true;
}
else {
    alive = false;
}

while (health > 0) {
    health -= 1;
}

for (int i = 0; i < 10; i += 1) {
    std:core.print(i);
}
```

### Operators and numeric behavior

Dara supports arithmetic, numeric comparisons, logical negation (`!`), assignment, and compound assignment.

- Integer-only arithmetic remains integer arithmetic.
- If either arithmetic operand is a `float`, the result is a `float`.
- Numeric comparisons accept mixed `int` and `float` operands.
- Integer division produces an integer result; floating-point division produces a floating-point result.
- Division by zero reports `E2028`; nonnumeric arithmetic operands report `E2027`.

### Comments

Use `#` for line comments.

```dara
# This is a comment.
int count = 10;
```

## Standard modules

Import each module with `@import("module-name")`.

### `std:core`

| Function | Arguments | Returns | Description |
|---|---|---|---|
| `std:core.print(...)` | Zero or more values | `noval` | Prints each value followed by a space, then a newline. |
| `std:core.typeof(value)` | `value` | `string` | Returns the runtime type name. |

`typeof` reports primitive names (`int`, `float`, `string`, `boolean`, `noval`), named construct information, or a native type name.

### `std:array`

Create a typed array with `std:array(capacity) -> ElementType`.

```dara
array numbers = std:array(4) -> int;

std:array.add(numbers, 10);
std:array.add(numbers, 20);

std:core.print(std:array.size(numbers));
std:core.print(std:array.at(numbers, 1));
```

| Function | Arguments | Returns | Description |
|---|---|---|---|
| `std:array.size(array)` | Array | `int` | Number of stored elements. |
| `std:array.capacity(array)` | Array | `int` | Allocated element capacity. |
| `std:array.add(array, value)` | Mutable array, value | `noval` | Appends a copy if capacity permits. |
| `std:array.at(array, index)` | Array, `int` index | Element value | Returns a copy of the selected element. |
| `std:array.erase(array, index)` | Mutable array, `int` index | `noval` | Removes an element and shifts later elements. |
| `std:array.carve(array, start, end)` | Array, `int` start, `int` end | Array | Creates an array containing the selected range. |
| `std:array.mend(destination, source, start, end)` | Mutable destination, source, `int` start, `int` end | `noval` | Appends a copied range from the source array. |
| `std:array.grow(array, factor)` | Mutable array, `int` factor | `noval` | Multiplies capacity by the growth factor. |

Array ranges use an inclusive start and exclusive end. Indices must be nonnegative integers. Arrays have fixed capacity until `grow` is called; `add` and `mend` do not grow automatically. Growth factors must be integers greater than or equal to two.

Typed arrays enforce their element type. `auto` arrays accept any supported runtime value type. Construct arrays can be generic (`construct`) or restricted to a named construct type. Read-only operations can be used on constant arrays; mutating operations cannot.

### `std:string`

| Function | Arguments | Returns | Status |
|---|---|---|---|
| `std:string.length(value)` | `string` | `int` | Implemented |
| `std:string.concat(a, b)` | `string`, `string` | `string` | Implemented |
| `std:string.equals(a, b)` | `string`, `string` | `bool` | Registered; implementation incomplete |
| `std:string.substring(value, start, end)` | `string`, indices | `string` | Registered; implementation incomplete |
| `std:string.char_at(value, index)` | `string`, index | Not finalized | Registered; implementation incomplete |
| `std:string.contains(value, search)` | `string`, `string` | `bool` | Registered; implementation incomplete |
| `std:string.starts_with(value, prefix)` | `string`, `string` | `bool` | Registered; implementation incomplete |
| `std:string.ends_with(value, suffix)` | `string`, `string` | `bool` | Registered; implementation incomplete |
| `std:string.index_of(value, search)` | `string`, `string` | Not finalized | Registered; implementation incomplete |
| `std:string.replace(value, old, new)` | Three strings | `string` | Registered; implementation incomplete |
| `std:string.trim(value)` | `string` | `string` | Registered; implementation incomplete |

Only `length` and `concat` have implementations in the current string module source. The remaining names are registered but their function bodies are not implemented yet.

### `std:timer`

| Function | Arguments | Returns | Description |
|---|---|---|---|
| `std:timer.begin()` | None | `noval` | Starts or restarts the monotonic performance timer. |
| `std:timer.end()` | None | `noval` | Stops the timer and prints elapsed seconds and milliseconds. |

`end()` must be called after `begin()`.

## Raylib module

Import Raylib with:

```dara
@import("rl");
```

### Native types

- `rl:Color`
- `rl:Vector2`
- `rl:Vector3`
- `rl:Rectangle`

### Functions

| Function | Arguments | Returns |
|---|---|---|
| `rl:InitWindow(width, height, title)` | `int`, `int`, `string` | `noval` |
| `rl:WindowShouldClose()` | None | `bool` |
| `rl:BeginDrawing()` | None | `noval` |
| `rl:EndDrawing()` | None | `noval` |
| `rl:CloseWindow()` | None | `noval` |
| `rl:SetTargetFPS(fps)` | `int` | `noval` |
| `rl:DrawFPS(x, y)` | `int`, `int` | `noval` |
| `rl:ClearBackground()` | None | `noval` |
| `rl:DrawRectangle(x, y, width, height)` | Four `int` values | `noval` |

The current wrappers use fixed colors internally for `ClearBackground` and `DrawRectangle`; these wrappers do not currently accept a color argument.

Example:

```dara
@import("rl");

func main() -> noval {
    rl:InitWindow(800, 600, "Dara");

    while (!rl:WindowShouldClose()) {
        rl:BeginDrawing();
        rl:ClearBackground();
        rl:DrawRectangle(350, 250, 100, 100);
        rl:DrawFPS(10, 10);
        rl:EndDrawing();
    }

    rl:CloseWindow();
}

main();
```

Raylib must be installed and available when building/running Dara with the Raylib integration.

## Diagnostics and profiling

Dara diagnostics include an error code, source location, and explanatory message. See `ERROR_CODES.md` for the diagnostic catalogue.

Notable runtime diagnostics:

- `E2001`: uninitialized `auto` variable.
- `E2027`: nonnumeric arithmetic operands.
- `E2028`: division by zero.
- `E2050`: invalid mutation of a constant binding or mutable reference to a constant.

The debug build enables runtime profiling instrumentation. The release build omits profiler instrumentation.

```sh
make debug
./dara.out examples/dara_benchmarks.dara
```

The profiler tracks runtime value allocations, variable and callable lookups, function dispatch, and AST visits.

## Extensibility

Dara's native module system allows C code to register modules, functions, and native types. Source modules allow programs to split code across `.dara` files while exposing declarations through module namespaces. This keeps the language small while allowing its standard library and external integrations to grow independently.
