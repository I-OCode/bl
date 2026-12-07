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

~~bl is versioned in accordance with
[Semantic Versioning 2.0.0](https://semver.org/spec/v2.0.0.html).~~ Currently,
bl is versioned in accordance with [ZeroVer 0.0.1](https://0ver.org/).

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
- Full support for encoding/decoding block values.
- Synthesize Verilog/SystemVerilog into logic components.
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
against the `bl::bl` target. Then simply `#include <bl.hpp>`.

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

### Basics

This is basically the "Hello, world!" of bl:

```cpp
bl::emplacement empl{};
empl.place({.name = bl::block_name::eBlock, .pos = {127, 0, 127}});
std::print("{}", empl.save());
```

This prints `G$Bwf` (without a newline), which means "a Block at position (127,
0, 127)". Explanation:

`bl::emplacement`s store the saved state of a world. The `place()` method adds a
block to the emplacement. The `{...}` is a `bl::block`, which stores the saved
state of a block. Finally, the `save()` method returns a savestring. `bl::block`
has the following members, which you can use:

```cpp
class block {
public:
    std::string value;
    bl::block_name name;
    bl::material mat; // Material.
    bl::vec3 pos; // Position.
    bl::vec3 color;
    bl::rotation rot; // Rotation.
    bool activated;
};
```

`bl::block_name` and `bl::material` are enumerations. `bl::vec3` is a simple 3D
vector with `uint8_t` components. `bl::rotation`s are intrinsic Tait–Bryan
angles (I think) with 90 degree units. Thus an angle of `0` means 0°, `1` means
90°, `2` means 180° and so on.

### Wires and other stuff

This is the basic flow to creating wires:

```cpp
bl::unique_id id1{empl.place(foo_blk)};
bl::unique_id id2{empl.place(bar_blk)};

empl.connect({.from_blk = id1, .to_blk = id2, .from_con = '6', .to_con = '9'});
```

The `place()` method returns a `bl::unique_id` that uniquely identifies the
placed block. The `{...}` is a `bl::block_wire`, which stores the saved state of
a wire. Finally the `connect()` method adds wires just like `place()`. There is
a more convenient way to type out connectors:

```cpp
bl::con::eAND_Gate::a; // Same as '1'.
bl::con::eAND_Gate::b; // Same as '2'.
bl::con::eAND_Gate::q; // Same as '3'.
bl::con::eCounter::q; // Same as "5678".
```

The global namespace contains the `bl` namespace which contains the `con`
namespace which also contains namespaces containing human-readable constants
which then in turn contain connector(s). This means you can type
`bl::con::eCounter::q[1]` instead of just `'6'`, which is handy.

Loading from savestrings and removing blocks and wires is straightforward:

```cpp
bl::emplacement empl2{"G$Bwf"};
empl.remove(id123);
empl.disconnect(id456);
empl.clear();
```

Emplacements can be constructed from savestrings. The `remove()` method tries to
remove a block and returns `true` if a block was actually removed and `false`
otherwise. Same deal for `disconnect()`. The `clear()` method deletes all blocks
and wires.

By the way, emplacements have the `blks` and `wires` members, which you can use
directly.

### Handy utilities

Manually putting `"010G3100002"` in the `value` member of blocks to make a
speaker is annoying. This can be solved quite simply:

```cpp
bl::speaker_cfg cfg{};
cfg.sound_id = 42;
cfg.vol = 1000;
cfg.pitch = 2;
cfg.to_value();
bl::speaker_cfg cfg2{"010G3100002"};
```

There are a bunch of classes with their names ending with `_cfg`. These are
called "configurations." All configurations have a `to_value()` method for
converting the configuration to a value (to then be put in `bl::block::value`).
Just like with emplacements, all configurations can be constructed from a
string.

By the way there is a `bl::cake_cfg` class for cakes. When using it, consider
using the `bl::cake` constant as well.

Sometimes you might want to find out the block ID or some other property of a
particular `bl::block_name`. This can be achieved like so:

```cpp
bl::block_name_traits traits{bl::block_name::eBlock};
std::println("Block ID: {}", traits.id);
```

The above code snippet prints `43`. There are a bunch of classes with their
names ending with `_traits`. These are called "traits." All traits can be
constructed from an enumeration. For example, `bl::block_name_traits` has the
following members:

```cpp
class block_name_traits {
public:
    std::string_view const name;
    std::string_view const encoded; // Encoded name.
    std::size_t const id; // Block ID.
    bl::offset3 const off; // Offset from the block origin to the opposite
                           // corner of the block.
    bool const component;
};
```

There is also a `bl::traits()` helper function for retrieving the traits of any
enumeration, and also a `bl::rotate()` function for rotating 3D positions. You
can find many other helper functions in the `bl.hpp` header.

### Advanced utilities

This is a small bit of code demonstrating selections:

```cpp
bl::selection sel{empl};
sel.move({0, 42, 0});
sel.rotate({0, 1, 0});
bl::selection another_sel{sel.basic_region({}, {3, 3, 3})};
```

`bl::selection`s are non-owning views into emplacements. They are pretty simple:

```cpp
class selection {
public:
    bl::emplacement& e;
    std::vector<bl::unique_id> blks;
    std::vector<bl::unique_id> wires;
};
```

`bl::selection`s have several methods that you can use. The `move()` and
`rotate()` methods do what you think they do. `basic_region()` creates a new
selection of the blocks in a region. A region is simply two `bl::vec3`s that
represent the two opposite corners of a 3D box-shaped region.

You can also synthesize Verilog/SystemVerilog into logic components:

```cpp
bl::emplacement empl{};
empl.synth({"yosys", "-p read_verilog -sv test.sv; hierarchy -auto-top"});
bl::selection sel{empl};

auto logic_sel{sel.select([](bl::block const& blk) {
    return blk.name != bl::block_name::eLED
        && blk.name != bl::block_name::e4_LEDs
        && blk.name != bl::block_name::eSign;
})};

logic_sel.basic_pack();
```

This requires you to have [Yosys](https://github.com/YosysHQ/yosys) first.
Install it or grab the binaries. If you didn't install it then replace `"yosys"`
with the path to the Yosys executable.

The `synth()` method accepts a list of command-line arguments (the first
argument being the Yosys executable path), appends its own synthesis script to
it, and runs it. It then produces a bunch of logic components at position (0, 0,
0), so the `select()` method is used to select only the logic and the
`basic_pack()` method is used to pack the logic. The `select()` method simply
selects block satisfying a predicate.

The top module's ports are synthesized into LEDs or 4 LEDs's and signs. Every
LED/4 LEDs has a sign in the same position describing the port's name and the
bits of the port corresponding to the LED/4 LEDs block.

You can omit the `-sv` if your code is not SystemVerilog. You can also use
`hierarchy -top <name of top module>` instead of `hierarchy -auto-top` to
manually specify the top module.

> [!NOTE]
>
> Division or modulo wider than 16 bits is not supported. Exponentiation with
> non-constants is also not supported. Non-zero reset values for async-reset
> DFFs are not supported.

### Macros

You can define the following macros before `#include`ing bl:

- `BL_FORMATTER_SPECIALIZATIONS`: Enable basic `std::formatter` specializations
  for `bl::vec3`, `bl::rotation`, and `bl::double3`.

bl itself defines the following macros which you can use after `#include`ing bl:

- `BL_MAJOR`: Major version component.
- `BL_MINOR`: Minor version component.
- `BL_PATCH`: Patch version component.
- `BL_VERSION`: String representation of the full version (major.minor.patch).

### Python

The Python bindings are pretty straightforward. For example:

```cpp
#include <bl.hpp>
bl::emplacement();
bl::con::eAND_Gate::a;
bl::traits(bl::block_name::eBlock).id;
bl::block(.name = bl::block_name::eBlock, .pos = bl::vec3(127, 0, 127));

bl::emplacement empl{};
empl.synth({"yosys", "-p read_verilog -sv test.sv; hierarchy -auto-top"});
bl::selection sel{empl};

auto logic_sel{sel.select([](bl::block const& blk) {
    return blk.name != bl::block_name::eLED
        && blk.name != bl::block_name::e4_LEDs
        && blk.name != bl::block_name::eSign;
})};

logic_sel.basic_pack();
```

is equivalent to:

```python
import pybl as bl
bl.emplacement()
bl.con.eAND_Gate.a
bl.traits(bl.block_name.eBlock).id
bl.block(name = bl.block_name.eBlock, pos = bl.vec3(127, 0, 127))

empl = bl.emplacement()
empl.synth(["yosys", "-p read_verilog -sv test.sv; hierarchy -auto-top"])
sel = bl.selection(empl)

logic_sel = sel.select(
    lambda blk: blk.name != bl.block_name.eLED
    and blk.name != bl.block_name.e4_LEDs
    and blk.name != bl.block_name.eSign
)

logic_sel.basic_pack()
```

> [!CAUTION]
>
> `bl.selection`s are non-owning and therefore you should watch out for
> dangling selections that reference non-existent emplacements:
>
> ```python
> e = bl.emplacement()
> s = bl.selection(e)
> e = bl.emplacement()
> # `s` is now dangling
> # doing `del e` would also cause the selection to dangle
> ```
>
> If you use a dangling selection, your hard drive may get formatted, your
> computer may explode, or demons may fly out of your nose.

Here's the "Hello, world!" of bl, but in Python:

```python
empl = bl.emplacement()
empl.place(bl.block(name = bl.block_name.eBlock, pos = bl.vec3(127, 0, 127)))
print(empl.save(), end="")
```

I'm sure you can figure out the rest. You can do that, right?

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

These dependencies are optionally fetched and used by bl automatically:

- [pybind11](https://github.com/pybind/pybind11)
- [scikit-build-core](https://github.com/scikit-build/scikit-build-core)
- [tiny-process-library](https://gitlab.com/eidheim/tiny-process-library.git)
- [picojson](https://github.com/kazuho/picojson)

Other dependencies:

- [Yosys](https://github.com/YosysHQ/yosys) (see the
  "Using bl/Advanced utilities" section for details)

## Contributing

To contribute you could just open an issue, or you could open pull requests. To
do this, make a fork of bl, put your changes in there, and make a pull request
to bl from your fork.

Important: You should follow the
[coding style](https://github.com/I-OCode/c-cpp-coding-style) when contributing
code. If you don't follow the coding style, you are a heretic.

## License

bl is licensed under the MIT license. See `LICENSE.txt` for the details.
