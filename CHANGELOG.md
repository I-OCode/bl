# Changelog

## 0.11.0

- Removed `bl::selection::wires`.
- Added the `bl::selection::clear()` method.
- Added triangle voxelization (`bl::emplacement::voxelize()`).
- Added `std::tuple` and `std::array` constructors for vectors.
- Added `r`, `g`, and `b` members to `bl::double3`.
- Added arithmetic operator overloads for vectors.
- Made decoding constructors of `bl::vec3` and `bl::rotation` `explicit`.

## 0.10.1

Small fixes to make the code compile on MSVC (again).

## 0.10.0

- Removed the following things:
  - `bl::major`
  - `bl::minor`
  - `bl::patch`
  - `bl::text_cfg`
- Switched `bl::emplacement::remove()` and `bl::emplacement::disconnect()` to
  return `bool`s.
- Added the following things:
  - `BL_SYNTH` CMake option
  - `BL_MAJOR` macro
  - `BL_MINOR` macro
  - `BL_PATCH` macro
  - `BL_VERSION` macro
  - `bl::offset3` class
  - `bl::block_name_traits::off`
  - `bl::emplacement::merge()`
  - `bl::emplacement::synth()`
  - `bl::selection` class
  - `bl::selection::select()`
  - `bl::selection::transform()`
  - `bl::selection::basic_region()`
  - `bl::selection::basic_center()`
  - `bl::selection::basic_bounds()`
  - `bl::selection::inclusive_region()`
  - `bl::selection::exclusive_region()`
  - `bl::selection::center()`
  - `bl::selection::bounds()`
  - `bl::selection::move()`
  - `bl::selection::rotate()`
  - `bl::selection::basic_pack()`
  - `bl::rotate()`
- Fixed handling of semicolons and backticks in block values.
- Made savestring parser and encoder more permissive with wires; wires that
  reference non-existent blocks will not cause an error.
- Several `_cfg` class constructors no longer cause demons to fly out of your
  nose when given truncated data.
- Fixed savestring parser not working on activated blocks with incoming wires.

## 0.9.1

Small fixes to make the code compile on MSVC.

## 0.9.0

- Added Python packaging support.
- Added the `BL_FORMATTER_SPECIALIZATIONS` option. Defining this macro enables
  basic `std::formatter` specializations for `bl::vec3`, `bl::rotation`, and
  `bl::double3`.
- Switched `bl::cake` to be an array and not a namespace.
- Renamed the following things in `bl::block_name`:
  - `e_unknown_188_` -> `eBeam_1x2`
  - `e_unknown_189_` -> `eBeam_1x3`
  - `e_unknown_190_` -> `eBeam_1x5`
  - `e_unknown_191_` -> `eBeam_1x6`
  - `e_unknown_192_` -> `eBeam_1x8`
  - `e8_Bit_Randomizer` -> `e8_Bit_Synchronous_Randomizer`
  - `ePrecise_Randomizer` -> `ePrecise_Synchronous_Randomizer`
- Added `eSynchronous_Randomizer` and `ePrecise_Randomizer` to `bl::block_name`.
- Removed the `<`, `<=`, `>`, and `>=` operators from `bl::vec3` and
  `bl::rotation`.
- Added the `bl::double3` class, which is a basic 3D vector.
- Switched the following things to be a `bl::double3`:
  - `bl::teleport_module_cfg::tp_offset`
  - `bl::kill_module_cfg::detection_size`
  - `bl::kill_module_cfg::shape_orientation`
  - `bl::kill_module_cfg::shape_offset`
  - `bl::player_detector_cfg::detection_size`
  - `bl::player_detector_cfg::shape_orientation`
  - `bl::player_detector_cfg::shape_offset`
- Added the `bl::traits()` function for retrieving the traits of any
  enumeration.
- In `bl::con::eCounter` and `bl::con::e8_Bit_Shifter_Counter`, collapsed `q0`,
  `q1`, `q2`, and so on into a single string named `q`.
- Fixed the following things:
  - `bl::kill_module_cfg` not working
  - `bl::player_detector_cfg` not working
  - `bl::block_placer_cfg` not working with `Erreur` blocks
  - `bl::teleport_module_cfg` not working
- Made `bl::kill_module_cfg` and `bl::player_detector_cfg` work with decimal
  numbers.
- Added the `BL_FORMATTER_SPECIALIZATIONS` CMake option, which is just a
  shorthand for defining the `BL_FORMATTER_SPECIALIZATIONS` macro.
- Added the `bl::bl` CMake alias target.
- Fixed mutable class members not working in the Python bindings.
- Fixed the equality operator not working in the Python bindings.
- Added `__repr__` to all classes in the Python bindings.

## 0.8.2

Fixed a bug that caused the savestring parser to fail on signs containing `=`s
or `^`s. This happened because if you have a savestring like `t$BwfA/a/=123`,
the parser thought that the `=123` part was supposed to be a world ID and not
part of the value. To fix this, the parser was simply tweaked to ignore escaped
`=`s or `^`s.

## 0.8.1

Did some small tweaks that didn't affect the public API.

## 0.8.0

- **Added Python bindings!** :D
- Renamed the following things:
  - `bl::block_type` -> `bl::block_name`
  - `bl::block_type_from_encoded_name()` -> `bl::decode_block_name()`
  - `bl::block_placer_cfg::type` -> `bl::block_placer_cfg::name`
  - `bl::block::type` -> `bl::block::name`
- Changed the "traits" system, i.e., `bl::block_name_traits`,
  `bl::material_traits`, etc. Instead of calling `bl::get_block_name_traits()`,
  you use the constructor of `bl::block_name_traits` itself. Same for all the
  other traits.
- Switched `bl::emplacement::wires` to be a `std::map`. This was done to
  preserve the order of wires, because sometimes the behavior of logic can
  depend upon the order in which wires were made, and I was afraid that if I did
  not add wire order preservation, this problem would bite somebody in the bum
  in the future.
- Changed `bl::vec3::vec3(std::span<char const, 4>)` to
  `bl::vec3::vec3(std::array<char, 4>)`.
- Added a constructor to `bl::text_cfg`.
- Fixed a bug where the contents of value fields with extended field lengths
  were not saved.

## 0.7.1

Fixed `bl::emplacement::save()` not saving wires correctly. This bug was
probably in every version of bl until this.

## 0.7.0

- Added `operator==()` to all classes that didn't have it already.
- Added `std::hash` specializations for `bl::vec3`, `bl::rotation`, and
  `bl::unique_id`.
- Switched `bl::eeprom_cfg`, `bl::eeprom16_cfg`, and `bl::emplacement` to use
  `std::unordered_map`s instead of `std::map`s.

## 0.6.1

- Removed the `bl::emplacement::connect(bl::block_wire&&)` overload.
- Made the `place()`, `connect()`, `remove()`, `disconnect()`, and `clear()`
  methods of `bl::emplacement` inline.

This was a patch version bump because the changes were backward-compatible and
no new functionality was added.

## 0.6.0

- Tweaked the `detection_size` default member initializer of
  `bl::kill_module_cfg` and `bl::player_detector_cfg` to be
  `{15.0, 15.0, 15.0}`.
- Tweaked the `mat` and `color` default member initializers of `bl::block` to be
  `bl::material::eDefault` and `bl::vec3(255)` respectively.
- Tweaked `DOCS.md`.

## 0.5.0

- Removed `bl::encode_bl72()`, `bl::decode_bl72()`, `bl::encode_field_len()`,
  and `bl::decode_field_len()`.
- Fixed extended value field lengths. Previously I thought there was a `#` in
  the charset used for extended value field lengths but no such `#` is actually
  used in the game.
- More work done on `DOCS.md`.

## 0.4.0

- Changed `bl::con::eAND_Gate`'s members to lowercase.
- Added the connectors of 9 more blocks to `bl::con`.
- More work on the docs.

## 0.3.0

- Made the code in `cfg.cpp` a little less crap.
- Added constructor to `bl::rotation`.
- Got a start on the `DOCS.md` file.

## 0.2.1

fix

Okay but seriously, there was a bug in the savestring decoder where the `;`
block terminator was put in the `blk` stream which is wrong. Versions <=0.2.0
were affected with the bug.

## 0.2.0

- Added the `8 Bit Shift Register` block to `bl::block_type`.
- Added the changelog that you are reading right now.

## 0.1.0

Initial commit.
