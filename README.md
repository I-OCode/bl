# ![bl](https://raw.githubusercontent.com/I-OCode/bl/refs/heads/main/bl.png)

![PyPI version](https://img.shields.io/pypi/v/python-bl)
![Python versions](https://img.shields.io/pypi/pyversions/python-bl)
![PyPI status](https://img.shields.io/pypi/status/python-bl)
![PyPI license](https://img.shields.io/pypi/l/python-bl)

A C++20 library primarily for encoding and decoding Build Logic savestrings. I
reverse-engineered the format myself without any external help so keep that in
mind.

Note that this library is still a WIP. In the future I plan to add more
sophisticated features and also clean up the code a bit more.

See `DOCS.md` for information on how the savestring format works.

From version 0.10.0 onwards, ~~bl is versioned in accordance with
[Semantic Versioning 2.0.0](https://semver.org/spec/v2.0.0.html)~~ bl is
versioned in accordance with [ZeroVer 0.0.1](https://0ver.org/). From version
0.11.0 onwards, bl's changelog adheres to
[Keep a Changelog 1.1.0](https://keepachangelog.com/en/1.1.0/).

## What is Build Logic?

`Build Logic!` is a Roblox game. It's basically a mishmash of Minecraft and
digital logic. The Build Logic world is a 256x256x256 grid in which you can
place "blocks". Blocks can be larger than 1 unit. Blocks can be rotated in 90
degree steps, have basic materials/textures, and be painted. Some blocks can
have connectors, which are basically pins. You can connect connectors together
with wires. Finally, there is a save/load mechanic where you can encode the
world into a "savestring" and load from it later. The bl library's job is to
encode/decode these savestrings.

## Features

- Encode/decode any savestring (except for restricted blocks).
- Full support for encoding/decoding block values (including the new keypads).
- Synthesize Verilog/SystemVerilog into logic components.
- Voxelize triangles into blocks.
- Rudimentary bin packing (useful for packing synthesized logic components).
- Retrieve basic properties of any (non-restricted) block.

More features may be added in the future.

## Limitations

- You can't encode/decode restricted blocks like `Loki Spawner`s (yet).

## Getting bl

You can easily install the Python bindings using pip (Python 3.9+ is required):

```sh
pip install python-bl
```

To use bl in your project, you can download the source and use
`add_subdirectory()` or you could use FetchContent. Once that is done, link
against the `bl::bl` target.

> [!NOTE]
>
> Don't forget `--recurse-submodules` when `git clone`ing!

You can set these CMake options (make sure to set them before
`add_subdirectory()` or `FetchContent_MakeAvailable()`):

- `BL_PYTHON_BINDINGS`: Build a Python extension module.
- `BL_FORMATTER_SPECIALIZATIONS`: Enable basic `std::formatter` specializations
  for `bl::vec3`, `bl::rotation`, and `bl::double3`.
- `BL_SYNTH`: Enable support for the `bl::emplacement::synth()` method.

## Using bl

> [!NOTE]
>
> Savestring encode/decode and value encode/decode assume UTF-8 encoding.
> pybind11 assumes that C++ strings are encoded in UTF-8, so if you're using the
> Python bindings, Unicode characters should work fine.
>
> Also be aware that beams, kill modules, and player detectors may contain
> control characters like `\x02` when encoded. This may make copying/pasting the
> savestrings difficult on some systems.

The Python bindings are fully thread-safe on both GIL-enabled and free-threading
Python. The GIL is released for savestring encode/decode, emplacement
serialize/deserialize, synthesis, and triangle voxelization so they can be
parallelized across multiple threads.

In the code snippets, C++ code is on the left and the corresponding Python code
is on the right.

See [bldemos](https://github.com/I-OCode/bldemos) for Python demos and examples.

### Basics

This is basically the "Hello, world!" of bl:

```cpp
#include <bl.hpp>                               import pybl as bl
bl::emplacement empl{};                         empl = bl.emplacement()
empl.place({                                    empl.place(bl.block(
    .name = bl::block_name::eBlock,                 name = bl.block_name.eBlock,
    .pos = {127, 0, 127}                            pos = bl.vec3(127, 0, 127)
});                                             ))
std::print("{}", empl.save());                  print(empl.save(), end="")
```

This prints `G$Bwf` (without a newline), which means "a Block at position (127,
0, 127)". Explanation:

`emplacement`s store the saved state of a world. The `place()` method adds a
block to the emplacement. The `{...}` is a `block`, which stores the saved state
of a block. Finally, the `save()` method returns a savestring. `block` has the
following members, which you can use:

```cpp
class block {                                   class block:
public:                                             # public members
    std::string value;                              value: str
    bl::block_name name;                            name: bl.block_name
    bl::material mat; /* Material. */               mat: bl.material # Material.
    bl::vec3 pos; /* Position. */                   pos: bl.vec3 # Position.
    bl::vec3 color;                                 color: bl.vec3
    bl::rotation rot; /* Rotation. */               rot: bl.rotation # Rotation.
    bool activated;                                 activated: bool
};
```

`block_name` and `material` are enumerations. `vec3` is a simple 3D vector with
unsigned 8-bit integer components. `rotation`s are intrinsic Tait–Bryan angles
(I think) with 90 degree units. Thus an angle of `0` means 0°, `1` means 90°,
`2` means 180° and so on.

`vec3`, `rotation`, `offset3` (used later on), and `double3` (used later on) are
all basic 3D vectors. Vector arithmetic is supported. In Python, doing division
on integer vectors produces a `double3`. `//` and `%` behave in the Python
style. Overflow or division by zero causes an error.

### Wires and other stuff

This is the basic flow to creating wires:

```cpp
bl::unique_id id1{empl.place(foo_blk)};              id1 = empl.place(foo_blk)
bl::unique_id id2{empl.place(bar_blk)};              id2 = empl.place(bar_blk)

empl.connect({                                       empl.connect(bl.block_wire(
    .from_blk = id1,                                     from_blk = id1,
    .to_blk = id2,                                       to_blk = id2,
    .from_con = '6',                                     from_con = "6",
    .to_con = '9'                                        to_con = "9"
});                                                  ))
```

The `place()` method returns a `unique_id` that uniquely identifies the placed
block. The `{...}` is a `block_wire`, which stores the saved state of a wire.
Finally the `connect()` method adds wires just like `place()`. There is a more
human-readable way to type out connectors:

```cpp
/* Same as '1'. */                                            # Same as "1".
bl::con::eAND_Gate::a;                                        bl.con.eAND_Gate.a
/* Same as '2'. */                                            # Same as "2".
bl::con::eAND_Gate::b;                                        bl.con.eAND_Gate.b
/* Same as '3'. */                                            # Same as "3".
bl::con::eAND_Gate::q;                                        bl.con.eAND_Gate.q
/* Same as "5678". */                                         # Same as "5678".
bl::con::eCounter::q;                                         bl.con.eCounter.q
```

The global namespace contains the `bl` namespace which contains the `con`
namespace which also contains namespaces containing constants which then in turn
contain connector(s).

Loading from savestrings and removing blocks and wires is straightforward:

```cpp
bl::emplacement empl2{"G$Bwf"};                  empl2 = bl.emplacement("G$Bwf")
empl.remove(id123);                              empl.remove(id123)
empl.disconnect(id456);                          empl.disconnect(id456)
empl.clear();                                    empl.clear()
```

Emplacements can be constructed from savestrings. The `remove()` method tries to
remove a block and returns `true` if a block was actually removed and `false`
otherwise. Same deal for `disconnect()`. The `clear()` method deletes all blocks
and wires. Emplacements can also be serialized to a binary form using the
`serialize()` method and deserialized using the constructor. Serialized
emplacements are much less compact than savestrings (~3x larger), however
when both are compressed they are basically the same.

Tired of typing `connect()` 8 times to connect two 8-bit buses? No problem!

```cpp
empl.multiconnect(                                          empl.multiconnect(
    id1, "12345678",                                            id1, "12345678",
    id2, "abcdefgh"                                             id2, "abcdefgh"
);                                                          )
```

The `multiconnect()` method connects multiple connectors in one go. If one set
of connectors is longer than the other then the surplus connectors are ignored.

By the way, emplacements have the `blks` and `wires` members, which you can use
directly.

### Handy utilities

Manually putting `"010G3100002"` in the `value` member of blocks to make a
speaker is annoying. This can be solved quite simply:

```cpp
bl::speaker_cfg cfg{};                      cfg = bl.speaker_cfg()
cfg.sound_id = 42;                          cfg.sound_id = 42
cfg.vol = 1000;                             cfg.vol = 1000
cfg.pitch = 2;                              cfg.pitch = 2
cfg.to_value();                             cfg.to_value()
bl::speaker_cfg cfg2{"010G3100002"};        cfg2 = bl.speaker_cfg("010G3100002")
```

There are a bunch of classes with their names ending with `_cfg`. These are
called "configurations." All configurations have a `to_value()` method for
converting the configuration to a value (to then be put in the `value` member of
`block`). Just like with emplacements, all configurations can be constructed
from a string.

By the way there is a `cake_cfg` class for cakes. When using it, consider using
the `cake` constant as well.

Sometimes you might want to find out the block ID or some other property of a
particular `block_name`. This can be achieved like so:

```cpp
auto e{bl::block_name::eBlock};                 e = bl.block_name.eBlock
bl::block_name_traits traits{e};                traits = bl.block_name_traits(e)
std::println("Block ID: {}", traits.id);        print("Block ID:", traits.id)
```

The above code snippet prints `43`. There are a bunch of classes with their
names ending with `_traits`. These are called "traits." All traits can be
constructed from an enumeration. For example, `block_name_traits` has the
following members:

```cpp
class block_name_traits {                           class block_name_traits:
public:                                                 # public members
    std::string_view const name;                        name: str
    /* Encoded name. */                                 # Encoded name.
    std::string_view const encoded;                     encoded: str
    /* Block ID. */                                     # Block ID.
    std::size_t const id;                               id: int
    /* Offset from the block */                         # Offset from the block
    /* origin to the opposite */                        # origin to the opposite
    /* corner of the block. */                          # corner of the block.
    bl::offset3 const off;                              off: bl.offset3
    bool const component;                               component: bool
};
```

There is also a `traits()` helper function for retrieving the traits of any
enumeration, and also the `rotate()` method of `offset3`s for rotating 3D
positions. You can find many other helper functions in the `bl.hpp` file.

### Advanced utilities

This is a small bit of code demonstrating selections:

```cpp
bl::selection sel{empl};                         sel = bl.selection(empl)
sel.move({0, 42, 0});                            sel.move(bl.offset3(0, 42, 0))
sel.rotate({0, 1, 0});                           sel.rotate(bl.offset3(0, 1, 0))
bl::emplacement empl2{};                         empl2 = bl.emplacement()
sel.clone();                                     sel.clone()
sel.clone(empl2);                                sel.clone(empl2)
bl::vec3 a{0, 0, 0};                             a = bl.vec3()
bl::vec3 b{42, 42, 42};                          b = bl.vec3(42, 42, 42)
auto sel2{sel.basic_region(a, b)};               sel2 = sel.basic_region(a, b)
```

`selection`s are non-owning views into emplacements. They are pretty simple:

```cpp
class selection {                                  class selection:
public:                                                # public members
    bl::emplacement& e;                                e: bl.emplacement
    std::vector<bl::unique_id> blks;                   blks: list[bl.unique_id]
};
```

> [!NOTE]
>
> Unlike in C++, Python `selection`s keep their emplacement alive. This means
> that the following code will not cause any nasal demons:
>
> ```python
> e = bl.emplacement()
> s = bl.selection(e)
> del e
> s.e.place(bl.block())
> ```

`selection`s have several methods that you can use. The `move()` and `rotate()`
methods do what you think they do. `clone()` clones blocks and wires into an
emplacement and returns a new selection of the cloned blocks. Calling `clone()`
with no argument clones into the selection's emplacement. `basic_region()`
creates a new selection of the blocks in a region. A region is simply two
`vec3`s that represent the two opposite corners of a 3D box-shaped region.

Another cool thing you can do is triangle voxelization. The following code
snippet makes a colorful triangle and prints the savestring:

```cpp
void normalize(double x) {                  def normalize(x):
    auto v{std::round(x * 255)};                v = round(x * 255)
    return std::clamp(v, 0, 255);               return min(max(v, 0), 255)
}

bl::double3 a{100, 0, 100};                 a = bl.double3(100, 0, 100)
bl::double3 b{150, 5, 75};                  b = bl.double3(150, 5, 75)
bl::double3 c{125, 10, 150};                c = bl.double3(125, 10, 150)

bl::emplacement e{};                        e = bl.emplacement()

auto fn{[&e](auto p, auto b) {              fn = lambda p, b: (
    e.place({                                   e.place(bl.block(
        .name = bl::block_name::eBlock,             name = bl.block_name.eBlock,
        .pos = p,                                   pos = p,
        .color = bl::vec3(                          color = bl.vec3(
            normalize(b.x),                             normalize(b.x),
            normalize(b.y),                             normalize(b.y),
            normalize(b.z)                              normalize(b.z)
        )                                           )
    });                                         ))
}};                                         )

bl::voxelize(a, b, c, fn);                  bl.voxelize(a, b, c, fn)
std::print("{}", e.save());                 print(e.save(), end="")
```

In the lambda, `b` are barycentric coordinates. See
[this helpful tutorial](https://jtsorlinis.github.io/rendering-tutorial/) for
what barycentric coordinates are. You can also use the `deduplicate()` or
`smooth_deduplicate()` methods to get rid of clipped/overlapping blocks after
voxelization.

Also, consider utilizing multiple threads to boost performance.

#### Synthesis

You can also synthesize Verilog/SystemVerilog into logic components:

```cpp
bl::emplacement empl{};                     empl = bl.emplacement()
empl.synth({                                empl.synth([
    "yosys", "-p "                              "yosys", "-p " +
    "read_verilog -sv test.sv; "                "read_verilog -sv test.sv; " +
    "hierarchy -auto-top"                       "hierarchy -auto-top"
});                                         ])

bl::selection sel{empl};                    sel = bl.selection(empl)

auto is_logic{[](auto const& blk) {         is_logic = lambda blk: (
    return blk.name                             blk.name
            != bl::block_name::eLED                 != bl.block_name.eLED and
        && blk.name                             blk.name
            != bl::block_name::e4_LEDs              != bl.block_name.e4_LEDs and
        && blk.name                             blk.name
            != bl::block_name::eSign;               != bl.block_name.eSign
}};                                         )

auto logic_sel{sel.select(is_logic)};       logic_sel = sel.select(is_logic)
logic_sel.basic_pack();                     logic_sel.basic_pack()
```

This requires you to have [Yosys](https://github.com/YosysHQ/yosys) first.
Install it or grab the binaries. If you didn't install it then replace `"yosys"`
with the path to the Yosys executable.

The `synth()` method accepts a list of command-line arguments (the first
argument being the Yosys executable path), appends its own synthesis script to
it, and runs it. It then produces a bunch of logic components at position (0, 0,
0), so the `select()` method is used to select only the logic and the
`basic_pack()` method is used to pack the logic. The `select()` method simply
selects blocks satisfying a predicate.

The top module's ports are synthesized into LEDs or 4 LEDs's and signs. Every
LED/4 LEDs has a sign in the same position describing the port's name and the
bits of the port corresponding to the LED/4 LEDs block.

You can omit the `-sv` if your code is not SystemVerilog. You can also use
`hierarchy -top <name of top module>` instead of `hierarchy -auto-top` to
manually specify the top module.

The `read_verilog` Yosys command isn't very good at parsing SystemVerilog so
consider using the `read_slang` command instead, which has excellent
SystemVerilog support (Yosys 0.67+ built-in, Yosys 0.59+ with the
[`slang`](https://github.com/povik/sv-elab) plugin).

> [!NOTE]
>
> Division or modulo wider than 16 bits is not supported. Exponentiation with
> non-constants is also not supported. Non-zero reset values for async-reset
> DFFs are not supported.

### Macros (C++ only)

You can define the following macros before `#include`ing bl:

- `BL_FORMATTER_SPECIALIZATIONS`: Enable basic `std::formatter` specializations
  for `bl::vec3`, `bl::rotation`, and `bl::double3`.

bl itself defines the following macros which you can use after `#include`ing bl:

- `BL_MAJOR`: Major version component.
- `BL_MINOR`: Minor version component.
- `BL_PATCH`: Patch version component.
- `BL_VERSION`: String representation of the full version (major.minor.patch).

## Demos/Examples

Build Logic's first 100 block long nuclear PP:

![Nuclear PP](https://raw.githubusercontent.com/I-OCode/bl/refs/heads/main/nuclear_pp.png)

The same PP except now it's exploding:

![Exploding Nuclear PP](https://raw.githubusercontent.com/I-OCode/bl/refs/heads/main/exploding_nuclear_pp.png)

## Time to do some trolling

I also reverse-engineered the keypad value encoding format. And bl is
open-source. So you can crack any keypad in Build Logic for free!

```python
import pybl
pybl.keypad_cfg(input()).code_digits
```

How 2 use:

1. Run the code snippet in the Python interactive console.
2. In game, tap the `Toggle Debug Menu` key (`L` by default) and then hold for a
   second.
3. Find the white bold text that says `Value` and copy the green text to the
   right of it.
4. Paste the text in the console and press enter/return.
5. The code digits will get spit out and you can then enter the digits into the
   keypad and do whatever I guess.

## Dependencies

These dependencies are optionally used by bl. You do not have to install them.

- [pybind11](https://github.com/pybind/pybind11)
- [scikit-build-core](https://github.com/scikit-build/scikit-build-core)
- [tiny-process-library](https://gitlab.com/eidheim/tiny-process-library)
- [picojson](https://github.com/kazuho/picojson)

Other dependencies:

- [Yosys](https://github.com/YosysHQ/yosys) (see the
  [Using bl/Synthesis](#synthesis) section for details)

## Contributing

To contribute you could just open an issue, or you could open pull requests. To
do this, make a fork of bl, put your changes in there, and make a pull request
to bl from your fork.

Important: You should follow the
[coding style](https://github.com/I-OCode/c-cpp-coding-style) when contributing
code. If you don't follow the coding style, you are a heretic.

## License

bl is licensed under the MIT license. See `LICENSE.txt` for the details.
