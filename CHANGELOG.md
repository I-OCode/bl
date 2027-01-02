<!-- markdownlint-configure-file {"MD024": {"siblings_only": true}} -->

# Changelog

## [Unreleased]

### Changed

- Made emplacement serializer and deserializer more permissive with wires; wires
  that reference non-existent blocks will not cause an error.

### Fixed

- Creating an iterator from another iterating using its `__iter__()` method,
  `del`-eting the parent iterator, and then using the new iterator causing nasal
  demons (Python).

## [0.11.11] - 2026/12/31

### Fixed

- PyPI publish job.

## [0.11.10] - 2026/12/31

### Fixed

- Give up on wheel testing job.

## [0.11.9] - 2026/12/31

### Fixed

- Wheel testing job in workflow (yet again).

## [0.11.8] - 2026/12/31

### Fixed

- Wheel testing job in workflow (again).

## [0.11.7] - 2026/12/31

### Fixed

- Wheel testing job in workflow.

## [0.11.6] - 2026/12/31

### Fixed

- A typo.

## [0.11.5] - 2026/12/30

### Fixed

- Something.

## [0.11.4] - 2026/12/30

### Fixed

- cibuildwheel failing on Windows.

## [0.11.3] - 2026/12/30

### Fixed

- cibuildwheel failing on RISC-V.

## [0.11.2] - 2026/12/30

### Fixed

- cibuildwheel failing on macOS.

## [0.11.1] - 2026/12/30

### Fixed

- `bl::selection::exclusive_region()`.
- `repr(bl.selection)` failing with an "unregistered type" error (Python).
- Using members of `bl.emplacement`, `bl.selection`, `bl.eeprom_cfg`, and
  `bl.eeprom16_cfg` objects after they have been `del`-eted resulting in nasal
  demons (Python).

## [0.11.0] - 2026/12/29

### Added

- Thread-safety for the Python bindings.
- The `bl::selection::clear()` method, which removes all blocks in the
  selection.
- Triangle voxelization (`bl::voxelize()`).
- Emplacement serialization (`bl::emplacement::serialize()`).
- Cloning (`bl::selection::clone()`).
- Duplicate block removal (`deduplicate()` and `smooth_deduplicate()` methods of
  `bl::selection`).
- `bl::emplacement::multiconnect()` method for easier connecting.
- The connectors of 32 more blocks to `bl::con`.
- `std::tuple` and `std::array` conversions for vectors.
- `r`, `g`, and `b` members to `bl::double3`.
- Arithmetic operator overloads for vectors.
- `hash()` support for `bl.vec3`, `bl.rotation`, and `bl.unique_id` in Python.

### Changed

- Made decoding constructors of `bl::vec3` and `bl::rotation` `explicit`.
- Made `bl::emplacement::synth()` call `read_stdout` and `read_stderr` from the
  calling thread and not a separate thread.
- Made `bl::rotate()` a method of `bl::offset3`.
- Default-constructed `bl::unique_id`s compare as less than all other IDs.

### Removed

- Removed the `bl::selection::wires` member as I didn't see any usefulness in
  it.

## [0.10.1] - 2026/12/09

### Fixed

- Small fixes to make the code compile on MSVC (again).

## [0.10.0] - 2026/12/08

### Added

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

### Changed

- Switched `bl::emplacement::remove()` and `bl::emplacement::disconnect()` to
  return `bool`s.
- Made savestring parser and encoder more permissive with wires; wires that
  reference non-existent blocks will not cause an error.

### Removed

- `bl::major`
- `bl::minor`
- `bl::patch`
- `bl::text_cfg`

### Fixed

- Fixed handling of semicolons and backticks in block values.
- Several `_cfg` class constructors no longer cause demons to fly out of your
  nose when given truncated data.
- Fixed savestring parser not working on activated blocks with incoming wires.

## [0.9.1] - 2026/11/16

### Fixed

- Small fixes to make the code compile on MSVC.

## [0.9.0] - 2026/11/15

### Added

- Python packaging support.
- The `bl::double3` class, which is a basic 3D vector.
- The `BL_FORMATTER_SPECIALIZATIONS` option. Defining this macro enables basic
  `std::formatter` specializations for `bl::vec3`, `bl::rotation`, and
  `bl::double3`.
- `eSynchronous_Randomizer` and `ePrecise_Randomizer` to `bl::block_name`.
- Added the `bl::traits()` function for retrieving the traits of any
  enumeration.
- Made `bl::kill_module_cfg` and `bl::player_detector_cfg` work with decimal
  numbers.
- Added the `BL_FORMATTER_SPECIALIZATIONS` CMake option, which is just a
  shorthand for defining the `BL_FORMATTER_SPECIALIZATIONS` macro.
- Added the `bl::bl` CMake alias target.
- Added `__repr__` to all classes in the Python bindings.

### Changed

- Switched `bl::cake` to be an array and not a namespace.
- Renamed the following things in `bl::block_name`:
  - `e_unknown_188_` -> `eBeam_1x2`
  - `e_unknown_189_` -> `eBeam_1x3`
  - `e_unknown_190_` -> `eBeam_1x5`
  - `e_unknown_191_` -> `eBeam_1x6`
  - `e_unknown_192_` -> `eBeam_1x8`
  - `e8_Bit_Randomizer` -> `e8_Bit_Synchronous_Randomizer`
  - `ePrecise_Randomizer` -> `ePrecise_Synchronous_Randomizer`
- Switched the following things to be a `bl::double3`:
  - `bl::teleport_module_cfg::tp_offset`
  - `bl::kill_module_cfg::detection_size`
  - `bl::kill_module_cfg::shape_orientation`
  - `bl::kill_module_cfg::shape_offset`
  - `bl::player_detector_cfg::detection_size`
  - `bl::player_detector_cfg::shape_orientation`
  - `bl::player_detector_cfg::shape_offset`
- In `bl::con::eCounter` and `bl::con::e8_Bit_Shifter_Counter`, collapsed `q0`,
  `q1`, `q2`, and so on into a single string named `q`.

### Removed

- Removed the `<`, `<=`, `>`, and `>=` operators from `bl::vec3` and
  `bl::rotation`.

### Fixed

- `bl::kill_module_cfg` not working
- `bl::player_detector_cfg` not working
- `bl::block_placer_cfg` not working with `Erreur` blocks
- `bl::teleport_module_cfg` not working
- Fixed mutable class members not working in the Python bindings.
- Fixed the equality operator not working in the Python bindings.

## [0.8.2] - 2026/07/07

### Fixed

- Fixed a bug that caused the savestring parser to fail on signs containing `=`s
  or `^`s. This happened because if you have a savestring like `t$BwfA/a/=123`,
  the parser thought that the `=123` part was supposed to be a world ID and not
  part of the value. To fix this, the parser was simply tweaked to ignore
  escaped `=`s or `^`s.

## [0.8.1] - 2026/07/03

### Added

- Nothing significant.

## [0.8.0] - 2026/07/02

### Added

- Python bindings.
- A constructor to `bl::text_cfg`.

### Changed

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

### Fixed

- Fixed a bug where the contents of value fields with extended field lengths
  were not saved.

## [0.7.1] - 2026/06/08

### Fixed

- `bl::emplacement::save()` not saving wires correctly. This bug was probably in
  every version of bl until this.

## [0.7.0] - 2026/06/07

### Added

- `operator==()` to all classes that didn't have it already.
- `std::hash` specializations for `bl::vec3`, `bl::rotation`, and
  `bl::unique_id`.

### Changed

- Switched `bl::eeprom_cfg`, `bl::eeprom16_cfg`, and `bl::emplacement` to use
  `std::unordered_map`s instead of `std::map`s.

## [0.6.1] - 2026/06/02

### Changed

- Made the `place()`, `connect()`, `remove()`, `disconnect()`, and `clear()`
  methods of `bl::emplacement` inline.

### Removed

- The `bl::emplacement::connect(bl::block_wire&&)` overload.

## [0.6.0] - 2026/06/02

### Changed

- Tweaked the `detection_size` default member initializer of
  `bl::kill_module_cfg` and `bl::player_detector_cfg` to be
  `{15.0, 15.0, 15.0}`.
- Tweaked the `mat` and `color` default member initializers of `bl::block` to be
  `bl::material::eDefault` and `bl::vec3(255)` respectively.

## [0.5.0] - 2026/06/01

### Removed

- `bl::encode_bl72()`, `bl::decode_bl72()`, `bl::encode_field_len()`, and
  `bl::decode_field_len()`.

### Fixed

- Fixed extended value field lengths. Previously I thought there was a `#` in
  the charset used for extended value field lengths but no such `#` is actually
  used in the game.

## [0.4.0] - 2026/05/28

### Added

- The connectors of 9 more blocks to `bl::con`.

### Changed

- Made `bl::con::eAND_Gate`'s members lowercase.

## [0.3.0] - 2026/05/27

### Added

- A constructor to `bl::rotation`.

## [0.2.1] - 2026/05/26

### Fixed

- fix
- Okay but seriously, there was a bug in the savestring decoder where the `;`
  block terminator was put in the `blk` stream which is wrong. Versions <=0.2.0
  were affected with the bug.

## [0.2.0] - 2026/05/26

### Added

- A `8 Bit Shift Register` block to `bl::block_type`.
- The changelog that you are reading right now.

## [0.1.0] - 2026/05/26

### Added

- Everything.

[unreleased]: https://github.com/I-OCode/bl/compare/v0.11.11...HEAD
[0.11.11]: https://github.com/I-OCode/bl/compare/v0.11.10...v0.11.11
[0.11.10]: https://github.com/I-OCode/bl/compare/v0.11.9...v0.11.10
[0.11.9]: https://github.com/I-OCode/bl/compare/v0.11.8...v0.11.9
[0.11.8]: https://github.com/I-OCode/bl/compare/v0.11.7...v0.11.8
[0.11.7]: https://github.com/I-OCode/bl/compare/v0.11.6...v0.11.7
[0.11.6]: https://github.com/I-OCode/bl/compare/v0.11.5...v0.11.6
[0.11.5]: https://github.com/I-OCode/bl/compare/v0.11.4...v0.11.5
[0.11.4]: https://github.com/I-OCode/bl/compare/v0.11.3...v0.11.4
[0.11.3]: https://github.com/I-OCode/bl/compare/v0.11.2....v0.11.3
[0.11.2]: https://github.com/I-OCode/bl/compare/v0.11.1....v0.11.2
[0.11.1]: https://github.com/I-OCode/bl/compare/v0.11.0....v0.11.1
[0.11.0]: https://github.com/I-OCode/bl/compare/v0.10.1....v0.11.0
[0.10.1]: https://github.com/I-OCode/bl/compare/v0.10.0....v0.10.1
[0.10.0]: https://github.com/I-OCode/bl/compare/v0.9.1...v0.10.0
[0.9.1]: https://github.com/I-OCode/bl/compare/v0.9.0...v0.9.1
[0.9.0]: https://github.com/I-OCode/bl/compare/v0.8.2...v0.9.0
[0.8.2]: https://github.com/I-OCode/bl/compare/v0.8.1...v0.8.2
[0.8.1]: https://github.com/I-OCode/bl/compare/v0.8.0...v0.8.1
[0.8.0]: https://github.com/I-OCode/bl/compare/v0.7.1...v0.8.0
[0.7.1]: https://github.com/I-OCode/bl/compare/v0.7.0...v0.7.1
[0.7.0]: https://github.com/I-OCode/bl/compare/v0.6.1...v0.7.0
[0.6.1]: https://github.com/I-OCode/bl/compare/v0.6.0...v0.6.1
[0.6.0]: https://github.com/I-OCode/bl/compare/v0.5.0...v0.6.0
[0.5.0]: https://github.com/I-OCode/bl/compare/v0.4.0...v0.5.0
[0.4.0]: https://github.com/I-OCode/bl/compare/v0.3.0...v0.4.0
[0.3.0]: https://github.com/I-OCode/bl/compare/v0.2.1...v0.3.0
[0.2.1]: https://github.com/I-OCode/bl/compare/v0.2.0...v0.2.1
[0.2.0]: https://github.com/I-OCode/bl/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/I-OCode/bl/releases/tag/v0.1.0
