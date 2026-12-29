#pragma once

#include <algorithm>
#include <array>
#include <bitset>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>

#ifdef BL_FORMATTER_SPECIALIZATIONS
	#include <format>
#endif

/// \brief
///  The main namespace for the bl library. For a thorough explanation of how
///  Build Logic's savestring format works, see the `DOCS.md` file.
namespace bl {
	/// \brief
	///  Array of cake slices, for convenience. Bitwise OR these slices
	///  together to make combinations of slices, which you can then put
	///  into `bl::cake_cfg`.
	///
	///  The slices are in clockwise order when viewing a default rotation
	///  cake along the positive Z axis.
	inline constexpr std::array<std::uint8_t, 8> cake{
		1 << 5, 1 << 3, 1 << 4, 1 << 1, 1 << 2, 1 << 7, 1 << 0, 1 << 6
	};

	/// \brief Block names.
	/// \note
	///  `bl::block_name::eErreur` has a block ID of 0. See `DOCS.md` for
	///  why.
	/// \note
	///  Beam blocks may contain control characters when encoded, which can
	///  be problematic. See `DOCS.md` for details.
	enum class block_name {
		// Fun fact about why these enum names begin with `e`:
		//
		// Things like "_Legacy Keypad" can't just have the enum name
		// `_Legacy_Keypad` because any identifier beginning with an
		// underscore followed by an uppercase letter is ill-formed
		// according to the C++ standard. So I had to put *some* letter
		// before the underscore. And that letter was `e`. Just like the
		// Vulkan-Hpp enum naming style.

		eErreur,		      ///< Erreur
		eAND_Gate,		      ///< AND Gate
		eNAND_Gate,		      ///< NAND Gate
		eNOR_Gate,		      ///< NOR Gate
		eNOT_Gate,		      ///< NOT Gate
		eOR_Gate,		      ///< OR Gate
		eSplitter,		      ///< Splitter
		eXNOR_Gate,		      ///< XNOR Gate
		eXOR_Gate,		      ///< XOR Gate
		eCounter,		      ///< Counter
		e8_Bit_Shifter_Counter,	      ///< 8 Bit Shifter Counter
		eNumber_Counter,	      ///< Number Counter
		eColor_No_Light,	      ///< Color No Light
		eGated_SR_Latch,	      ///< Gated SR Latch
		eFull_Adder,		      ///< Full Adder
		eSR_Latch,		      ///< SR Latch
		eToggle_Output,		      ///< Toggle Output
		eDelay,			      ///< Delay
		eTimer,			      ///< Timer
		eRandomizer,		      ///< Randomizer
		eWifi,			      ///< Wifi
		eButton,		      ///< Button
		eSign,			      ///< Sign
		eLever,			      ///< Lever
		eToggle_Button,		      ///< Toggle Button
		eInstant_Button,	      ///< Instant Button
		eHEX_Color_Display,	      ///< HEX Color Display
		eHEX_Squared_Color_Display,   ///< HEX Squared Color Display
		eHEX_LCD_Display,	      ///< HEX LCD Display
		eHEX_Pixel_Color_Display,     ///< HEX Pixel Color Display
		eBarrier,		      ///< Barrier
		eRead_Output,		      ///< Read Output
		eColor_Neon_Light,	      ///< Color Neon Light
		eColor_Light,		      ///< Color Light
		eRGB_Light,		      ///< RGB Light
		eBarrier_Block,		      ///< Barrier Block
		eInvisible_Block,	      ///< Invisible Block
		eTorchWATT_Down,	      ///< TorchWATT_Down
		eSignWATT_Down,		      ///< SignWATT_Down
		eSignWATT,		      ///< SignWATT
		eTorchWATT,		      ///< TorchWATT
		eDay_Controller,	      ///< Day Controller
		e_Legacy_Kill_Module,	      ///< _Legacy Kill Module
		eBlock,			      ///< Block
		eStair,			      ///< Stair
		eLadder,		      ///< Ladder
		eTorch,			      ///< Torch
		eGreen_Screen,		      ///< Green Screen
		eSlab,			      ///< Slab
		eInner_Stair,		      ///< Inner Stair
		eOuter_Stair,		      ///< Outer Stair
		eColor_Neon_Light_2,	      ///< Color Neon Light 2
		eFull_Subtractor,	      ///< Full Subtractor
		ePlate,			      ///< Plate
		ePiston,		      ///< Piston
		e4_Bit_Register,	      ///< 4 Bit Register
		eDip_Switches,		      ///< Dip Switches
		e8x8_RGB2_Panel,	      ///< 8x8 RGB2 Panel
		eInterval_Calculator,	      ///< Interval Calculator
		e8_Bit_Splitter,	      ///< 8 Bit Splitter
		eEEPROM,		      ///< EEPROM
		eLED,			      ///< LED
		e8_Bit_AND_Gate,	      ///< 8 Bit AND Gate
		e8_Bit_NOR_Gate,	      ///< 8 Bit NOR Gate
		e8_Bit_OR_Gate,		      ///< 8 Bit OR Gate
		e8_Bit_XOR_Gate,	      ///< 8 Bit XOR Gate
		e8_Bit_NAND_Gate,	      ///< 8 Bit NAND Gate
		e8_Bit_XNOR_Gate,	      ///< 8 Bit XNOR Gate
		eText_Button,		      ///< Text Button
		eCommand_Block,		      ///< Command Block
		e4_Bit_Shifter_Counter,	      ///< 4 Bit Shifter Counter
		eChair,			      ///< Chair
		eHEX_Color_Display_2,	      ///< HEX Color Display 2
		eText_Panel,		      ///< Text Panel
		e2_Bit_Multiplier,	      ///< 2 Bit Multiplier
		eDoor,			      ///< Door
		eElectric_Door,		      ///< Electric Door
		eSticky_Piston,		      ///< Sticky Piston
		eTNT,			      ///< TNT
		eEmpty_Block,		      ///< Empty Block
		eRGB2_Light,		      ///< RGB2 Light
		eCorner_Pane,		      ///< Corner Pane
		ePane,			      ///< Pane
		eRGB2_Light_Panel,	      ///< RGB2 Light Panel
		eBlock_Placer,		      ///< Block Placer
		e8_Bit_Buffer,		      ///< 8 Bit Buffer
		e4_Sides_Pole,		      ///< 4 Sides Pole
		e5_Sides_Pole,		      ///< 5 Sides Pole
		e6_Sides_Pole,		      ///< 6 Sides Pole
		e4_LEDs,		      ///< 4 LEDs
		eTNT_Activator,		      ///< TNT Activator
		e4_Bit_Comparator,	      ///< 4 Bit Comparator
		e8_Bit_Register,	      ///< 8 Bit Register
		e16x16_RGB2_Panel,	      ///< 16x16 RGB2 Panel
		e4_RGB_Lights_Panels,	      ///< 4 RGB Lights Panels
		eD_Flip_Flop,		      ///< D Flip Flop
		eBeam_1x4,		      ///< Beam 1x4
		eBeam_1x7,		      ///< Beam 1x7
		e16_Bit_EEPROM,		      ///< 16 Bit EEPROM
		eDouble_Dabble_Chip,	      ///< Double Dabble Chip
		eLaser,			      ///< Laser
		eLaser_Detector,	      ///< Laser Detector
		eTransmitter,		      ///< Transmitter
		eD_Latch,		      ///< D Latch
		eT_Flip_Flop,		      ///< T Flip Flop
		e4_Sides_Pole_2,	      ///< 4 Sides Pole 2
		eColor_Light_Panel,	      ///< Color Light Panel
		eCorner_Pole,		      ///< Corner Pole
		ePole,			      ///< Pole
		eT_Pole,		      ///< T Pole
		e3_Sides_Pole,		      ///< 3 Sides Pole
		eRGB_Light_Panel,	      ///< RGB Light Panel
		eBuzzer,		      ///< Buzzer
		eSpawn,			      ///< Spawn
		eEMERGENCY,		      ///< EMERGENCY
		eSpeaker,		      ///< Speaker
		eTeleport_Module_A,	      ///< Teleport Module A
		eTeleport_Module_B,	      ///< Teleport Module B
		ePressure_Plate,	      ///< Pressure Plate
		eDont_Press_Button,	      ///< Don't Press Button
		ePlate_Button,		      ///< Plate Button
		eControllable_Color_Display,  ///< Controllable Color Display
		eLoaded_Gate,		      ///< Loaded Gate
		eLight_Button,		      ///< Light Button
		eComplex_Counter,	      ///< Complex Counter
		eNUCLEAR_TNT,		      ///< NUCLEAR TNT
		ePhosphor_Light,	      ///< Phosphor Light
		eTrap_Door,		      ///< Trap Door
		eElectric_Trap_Door,	      ///< Electric Trap Door
		eRGB_Neon_Light,	      ///< RGB Neon Light
		eRGB2_Neon_Light,	      ///< RGB2 Neon Light
		eInverted_Double_Dabble_Chip, ///< Inverted Double Dabble Chip
		eTriangular_Stair,	      ///< Triangular Stair
		e_unknown_133_,
		eSticky_Block,		  ///< Sticky Block
		e8_Bit_Multiplier,	  ///< 8 Bit Multiplier
		e16_Bit_Multiplier,	  ///< 16 Bit Multiplier
		e8_Bit_Divider,		  ///< 8 Bit Divider
		e16_Bit_Divider,	  ///< 16 Bit Divider
		eObsidian,		  ///< Obsidian
		eAir_Block,		  ///< Air Block
		e_Legacy_Player_Detector, ///< _Legacy Player Detector
		eQuick_NOT,		  ///< Quick NOT
		eReinforced_Block,	  ///< Reinforced Block
		eClay_Block,		  ///< Clay Block
		eColor_Detector,	  ///< Color Detector
		e8_Bit_Adder,		  ///< 8 Bit Adder
		e16_Bit_Adder,		  ///< 16 Bit Adder
		eD_Flip,		  ///< D Flip
		eMini_HEX_Color_Display,  ///< Mini HEX Color Display
		eHTTP_Transmitter,	  ///< HTTP Transmitter
		e_unknown_151_,
		e_unknown_152_,
		e_unknown_153_,
		eStair_Chair,		 ///< Stair Chair
		eSolid_Chair,		 ///< Solid Chair
		eSlab_Chair,		 ///< Slab Chair
		eFirework_Module,	 ///< Firework Module
		e_Legacy_Keypad,	 ///< _Legacy Keypad
		eKeypad,		 ///< Keypad
		e16_Bit_Shifter_Counter, ///< 16 Bit Shifter Counter
		eIllegal_Piston,	 ///< Illegal Piston
		eIllegal_Sticky_Piston,	 ///< Illegal Sticky Piston
		e_unknown_163_,
		e1_Bit_1_16_Demux, ///< 1 Bit 1:16 Demux
		e1_Bit_1_8_Demux,  ///< 1 Bit 1:8 Demux
		e4_Bit_4_1_Mux,	   ///< 4 Bit 4:1 Mux
		e8_Bit_2_1_Mux,	   ///< 8 Bit 2:1 Mux
		e8_Bit_8_1_Mux,	   ///< 8 Bit 8:1 Mux
		e4_Bit_16_1_Mux,   ///< 4 Bit 16:1 Mux
		e4_Bit_Wifi,	   ///< 4 Bit Wifi
		ePerfect_TNT,	   ///< Perfect TNT
		ePlayer_Detector,  ///< Player Detector
		eKill_Module,	   ///< Kill Module
		e_unknown_174_,
		eSign_1x2,		 ///< Sign 1x2
		eSign_1x2WATT,		 ///< Sign 1x2WATT
		eSign_1x2WATT_Down,	 ///< Sign 1x2WATT_Down
		eCake,			 ///< Cake
		eComplex_Number_Counter, ///< Complex Number Counter
		e_unknown_180_,
		e8_Bit_Synchronous_Randomizer, ///< 8 Bit Synchronous Randomizer
		ePrecise_Synchronous_Randomizer, ///< Precise Synchronous
						 ///< Randomizer
		e_unknown_183_,
		eSlab_Spawn,		 ///< Slab Spawn
		eCheckpoint,		 ///< Checkpoint
		eSlab_Checkpoint,	 ///< Slab Checkpoint
		eSpotlight,		 ///< Spotlight
		eBeam_1x2,		 ///< Beam 1x2
		eBeam_1x3,		 ///< Beam 1x3
		eBeam_1x5,		 ///< Beam 1x5
		eBeam_1x6,		 ///< Beam 1x6
		eBeam_1x8,		 ///< Beam 1x8
		eRGB2_Phosphor_Light,	 ///< RGB2 Phosphor Light
		e8_Bit_Shift_Register,	 ///< 8 Bit Shift Register
		eSynchronous_Randomizer, ///< Synchronous Randomizer
		ePrecise_Randomizer	 ///< Precise Randomizer
	};

	/// \brief Block materials.
	/// \note
	///  `eCobblestone` and `eAerogel` aren't listed in the game's material
	///  selector, so I had to improvise the names myself. A material named
	///  "Cobblestone" does exist in the world baseplate material selector
	///  though, so I guess the improvisation worked out for that at least.
	enum class material {
		eDefault,	 ///< Default
		eGlass,		 ///< Glass
		eDiamond_Plate,	 ///< Diamond Plate
		eFabric,	 ///< Fabric
		eGrass,		 ///< Grass
		eIce,		 ///< Ice
		eSand,		 ///< Sand
		eWood,		 ///< Wood
		eWooden_Planks,	 ///< Wooden Planks
		eFoil,		 ///< Foil
		eMetal,		 ///< Metal
		eBrick,		 ///< Brick
		eConcrete,	 ///< Concrete
		eCobblestone,	 ///< Cobblestone
		eMarble,	 ///< Marble
		eGranite,	 ///< Granite
		eSlate,		 ///< Slate
		eCorroded_Metal, ///< Corroded Metal
		eForce_Field,	 ///< Force Field
		eAerogel	 ///< Aerogel
	};

	/// \brief Configurations of the `Delay` block.
	enum class delay_interval {
		e0_01s, ///< 0.01s
		e0_05s, ///< 0.05s
		e0_1s,	///< 0.1s
		e0_2s,	///< 0.2s
		e0_5s,	///< 0.5s
		e1s,	///< 1s
		e5s	///< 5s
	};

	/// \brief Configurations of the `Timer` block.
	enum class timer_interval {
		e0_05s, ///< 0.05s
		e0_1s,	///< 0.1s
		e0_2s,	///< 0.2s
		e0_5s,	///< 0.5s
		e1s,	///< 1s
		e2s,	///< 2s
		e5s,	///< 5s
		e10s,	///< 10s
		e30s,	///< 30s
		e60s,	///< 60s
		e120s,	///< 120s
		e300s	///< 300s
	};

	/// \brief Detection shape for `Kill Module`s and `Player Detector`s.
	enum class detection_shape {
		eSphere,   ///< Sphere
		eBox,	   ///< Box
		eCylinder, ///< Cylinder
		eWedge,	   ///< Wedge
		ePyramid   ///< Pyramid
	};

	/// \brief
	///  Represents a 3D position in the Build Logic world or a R8G8B8
	///  color. The Build Logic world is 256x256x256, by the way.
	class vec3 {
	public:
		union {
			std::uint8_t x{}; ///< X-axis.
			std::uint8_t r;	  ///< Red.
		};

		union {
			std::uint8_t y{}; ///< Y-axis.
			std::uint8_t g;	  ///< Green.
		};

		union {
			std::uint8_t z{}; ///< Z-axis.
			std::uint8_t b;	  ///< Blue.
		};

		vec3() noexcept = default;

		/// \brief Constructor.
		/// \param[in] a First component.
		/// \param[in] b Second component.
		/// \param[in] c Third component.
		vec3(std::uint8_t a, std::uint8_t b, std::uint8_t c) noexcept:
			x{a}, y{b}, z{c} {}

		/// \brief Construct from a tuple.
		/// \param[in] v A tuple.
		vec3(std::tuple<
			std::uint8_t, std::uint8_t, std::uint8_t
		> const& v) noexcept {
			std::tie(this->x, this->y, this->z) = v;
		}

		/// \brief Construct from an array.
		/// \param[in] v An array.
		vec3(std::array<std::uint8_t, 3> const& v) noexcept:
			vec3(v[0], v[1], v[2]) {}

		/// \brief
		///  Shorthand constructor for filling the entire vector to a
		///  single value.
		/// \param[in] v The value.
		vec3(std::uint8_t v) noexcept: vec3(v, v, v) {}

		/// \brief
		///  Constructor to create the vector from an encoded
		///  position/color.
		/// \param[in] v The encoded value.
		explicit vec3(std::array<char, 4> v);

		bool operator==(vec3 const& v) const noexcept {
			return this->x == v.x
				&& this->y == v.y
				&& this->z == v.z;
		}

		/// \brief Return the vector as a tuple.
		/// \returns A tuple.
		std::tuple<std::uint8_t, std::uint8_t, std::uint8_t>
		tuple() const noexcept {
			return {this->x, this->y, this->z};
		}

		/// \brief Return the vector as an array.
		/// \returns An array.
		std::array<std::uint8_t, 3> array() const noexcept {
			return {this->x, this->y, this->z};
		}

		/// \brief Encode the vector.
		/// \returns The encoded vector.
		std::array<char, 4> encode() const;
	};
}

template<>
struct std::hash<bl::vec3> {
	std::size_t operator()(bl::vec3 const& v) const {
		return v.z << 16 | v.y << 8 | v.x;
	}
};

namespace bl {
	/// \brief The rotation of a block, measured in right angles.
	class rotation {
	public:
		std::uint_least8_t x{}; ///< X-axis. Each unit is worth 90
					///< degrees.
		std::uint_least8_t y{}; ///< Y-axis. Each unit is worth 90
					///< degrees.
		std::uint_least8_t z{}; ///< Z-axis. Each unit is worth 90
					///< degrees.

		rotation() noexcept = default;

		/// \brief Constructor.
		/// \param[in] a First component.
		/// \param[in] b Second component.
		/// \param[in] c Third component.
		rotation(
			std::uint_least8_t a, std::uint_least8_t b,
			std::uint_least8_t c
		) noexcept: x{a}, y{b}, z{c} {}

		/// \brief Construct from a tuple.
		/// \param[in] v A tuple.
		rotation(
			std::
				tuple<std::uint_least8_t, std::uint_least8_t,
					std::uint_least8_t> const& v
		) noexcept {
			std::tie(this->x, this->y, this->z) = v;
		}

		/// \brief Construct from an array.
		/// \param[in] v An array.
		rotation(std::array<std::uint_least8_t, 3> const& v) noexcept:
			rotation(v[0], v[1], v[2]) {}

		/// \brief Construct the rotation from an encoded rotation.
		/// \param[in] v The encoded value to decode.
		explicit rotation(char v);

		bool operator==(rotation const&) const noexcept = default;

		/// \brief Return the rotation as a tuple.
		/// \returns A tuple.
		std::tuple<
			std::uint_least8_t, std::uint_least8_t,
			std::uint_least8_t
		>
		tuple() const noexcept {
			return {this->x, this->y, this->z};
		}

		/// \brief Return the rotation as an array.
		/// \returns An array.
		std::array<std::uint_least8_t, 3> array() const noexcept {
			return {this->x, this->y, this->z};
		}

		/// \brief Encode the rotation.
		/// \returns The encoded rotation.
		char encode() const;
	};
}

template<>
struct std::hash<bl::rotation> {
	std::size_t operator()(bl::rotation const& v) const {
		return v.z << 4 | v.y << 2 | v.x;
	}
};

namespace bl {
	/// \brief Basic 3D vector with `double` components.
	class double3 {
	public:
		union {
			double x{}; ///< X-axis.
			double r;   ///< Red.
		};

		union {
			double y{}; ///< Y-axis.
			double g;   ///< Green.
		};

		union {
			double z{}; ///< Z-axis.
			double b;   ///< Blue.
		};

		double3() noexcept = default;

		/// \brief Constructor.
		/// \param[in] a First component.
		/// \param[in] b Second component.
		/// \param[in] c Third component.
		double3(double a, double b, double c) noexcept:
			x{a}, y{b}, z{c} {}

		/// \brief Construct from a tuple.
		/// \param[in] v A tuple.
		double3(std::tuple<double, double, double> const& v) noexcept {
			std::tie(this->x, this->y, this->z) = v;
		}

		/// \brief Construct from an array.
		/// \param[in] v An array.
		double3(std::array<double, 3> const& v) noexcept:
			double3(v[0], v[1], v[2]) {}

		/// \brief
		///  Shorthand constructor for filling the entire vector to a
		///  single value.
		/// \param[in] v The value.
		double3(double v) noexcept: double3(v, v, v) {}

		bool operator==(double3 const& v) const noexcept {
			return this->x == v.x
				&& this->y == v.y
				&& this->z == v.z;
		}

		/// \brief Return the vector as a tuple.
		/// \returns A tuple.
		std::tuple<double, double, double> tuple() const noexcept {
			return {this->x, this->y, this->z};
		}

		/// \brief Return the vector as an array.
		/// \returns An array.
		std::array<double, 3> array() const noexcept {
			return {this->x, this->y, this->z};
		}
	};

	/// \brief
	///  Basic 3D vector with `std::int_least16_t` components. This is
	///  basically a signed version of `bl::vec3` just for calculations.
	class offset3 {
	public:
		std::int_least16_t x{}; ///< X-axis.
		std::int_least16_t y{}; ///< Y-axis.
		std::int_least16_t z{}; ///< Z-axis.

		offset3() noexcept = default;

		/// \brief Constructor.
		/// \param[in] a First component.
		/// \param[in] b Second component.
		/// \param[in] c Third component.
		offset3(std::int_least16_t a, std::int_least16_t b,
			std::int_least16_t c) noexcept: x{a}, y{b}, z{c} {}

		/// \brief Construct from a tuple.
		/// \param[in] v A tuple.
		offset3(std::tuple<
			std::int_least16_t, std::int_least16_t,
			std::int_least16_t
		> const& v) noexcept {
			std::tie(this->x, this->y, this->z) = v;
		}

		/// \brief Construct from an array.
		/// \param[in] v An array.
		offset3(std::array<std::int_least16_t, 3> const& v) noexcept:
			offset3(v[0], v[1], v[2]) {}

		/// \brief
		///  Shorthand constructor for filling the entire vector to a
		///  single value.
		/// \param[in] v The value.
		offset3(std::int_least16_t v) noexcept: offset3(v, v, v) {}

		bool operator==(offset3 const&) const noexcept = default;

		/// \brief Return the vector as a tuple.
		/// \returns A tuple.
		std::tuple<
			std::int_least16_t, std::int_least16_t,
			std::int_least16_t
		>
		tuple() const noexcept {
			return {this->x, this->y, this->z};
		}

		/// \brief Return the vector as an array.
		/// \returns An array.
		std::array<std::int_least16_t, 3> array() const noexcept {
			return {this->x, this->y, this->z};
		}

		/// \brief Rotate the vector about (0, 0, 0).
		/// \param[in] o A rotation offset.
		/// \returns A new vector.
		offset3 rotate(offset3 o) const noexcept;
	};

	// Implementation detail namespace. Not part of the public API so the
	// contents may change at any time.
	namespace _ {
		// A normal person would add operator overloads for each
		// combination of vectors and scalars:
		//
		// vec3 + vec3
		// vec3 + scalar
		// scalar + vec3
		// ...
		//
		// Instead, I chose to write 50 lines of template
		// metaprogramming.

		template<class a_t, class b_t, class to_t>
		concept both_convertible_to = std::convertible_to<a_t, to_t>
			&& std::convertible_to<b_t, to_t>;

		template<class a_t, class b_t>
		class both_vector_convertible {
		public:
			static constexpr bool value = false;
		};

		template<class a_t, class b_t>
			requires both_convertible_to<a_t, b_t, vec3>
		class both_vector_convertible<a_t, b_t> {
		public:
			static constexpr bool value = true;
			using type = vec3;
		};

		template<class a_t, class b_t>
			requires both_convertible_to<a_t, b_t, rotation>
		class both_vector_convertible<a_t, b_t> {
		public:
			static constexpr bool value = true;
			using type = rotation;
		};

		template<class a_t, class b_t>
			requires both_convertible_to<a_t, b_t, double3>
		class both_vector_convertible<a_t, b_t> {
		public:
			static constexpr bool value = true;
			using type = double3;
		};

		template<class a_t, class b_t>
			requires both_convertible_to<a_t, b_t, offset3>
		class both_vector_convertible<a_t, b_t> {
		public:
			static constexpr bool value = true;
			using type = offset3;
		};

		template<class a_t, class b_t>
		using both_vector_convertible_t
			= both_vector_convertible<a_t, b_t>::type;

		template<class a_t, class b_t>
		constexpr bool both_vector_convertible_v
			= both_vector_convertible<a_t, b_t>::value;

		template<class a_t, class b_t>
		concept both_convertible_to_vector
			= both_vector_convertible_v<a_t, b_t>;

		template<class type>
		concept vector_like = std::same_as<type, vec3>
			|| std::same_as<type, rotation>
			|| std::same_as<type, double3>
			|| std::same_as<type, offset3>;

		template<class a_t, class b_t>
		concept vector_compound_op_suitable
			= both_convertible_to_vector<a_t, b_t>
			&& vector_like<a_t>;
	}

	auto operator+(_::vector_like auto v) noexcept {
		return decltype(v)(+v.x, +v.y, +v.z);
	}

	auto operator-(_::vector_like auto v) noexcept {
		return decltype(v)(-v.x, -v.y, -v.z);
	}

	template<class a_t, class b_t>
		requires _::both_convertible_to_vector<a_t, b_t>
	auto operator+(a_t const& a, b_t const& b) noexcept {
		using type = _::both_vector_convertible_t<a_t, b_t>;
		auto l{type(a)};
		auto r{type(b)};

		return type(l.x + r.x, l.y + r.y, l.z + r.z);
	}

	template<class a_t, class b_t>
		requires _::both_convertible_to_vector<a_t, b_t>
	auto operator-(a_t const& a, b_t const& b) noexcept {
		using type = _::both_vector_convertible_t<a_t, b_t>;
		auto l{type(a)};
		auto r{type(b)};

		return type(l.x - r.x, l.y - r.y, l.z - r.z);
	}

	template<class a_t, class b_t>
		requires _::both_convertible_to_vector<a_t, b_t>
	auto operator*(a_t const& a, b_t const& b) noexcept {
		using type = _::both_vector_convertible_t<a_t, b_t>;
		auto l{type(a)};
		auto r{type(b)};

		return type(l.x * r.x, l.y * r.y, l.z * r.z);
	}

	template<class a_t, class b_t>
		requires _::both_convertible_to_vector<a_t, b_t>
	auto operator/(a_t const& a, b_t const& b) noexcept {
		using type = _::both_vector_convertible_t<a_t, b_t>;
		auto l{type(a)};
		auto r{type(b)};

		return type(l.x / r.x, l.y / r.y, l.z / r.z);
	}

	template<class a_t, class b_t>
		requires _::both_convertible_to_vector<a_t, b_t>
		&& (!std::same_as<
			_::both_vector_convertible_t<a_t, b_t>, double3
		>)
	auto operator%(a_t const& a, b_t const& b) noexcept {
		using type = _::both_vector_convertible_t<a_t, b_t>;
		auto l{type(a)};
		auto r{type(b)};

		return type(l.x % r.x, l.y % r.y, l.z % r.z);
	}

	template<class a_t, class b_t>
		requires _::vector_compound_op_suitable<a_t, b_t>
	auto& operator+=(a_t& a, b_t const& b) noexcept {
		return a = a + b;
	}

	template<class a_t, class b_t>
		requires _::vector_compound_op_suitable<a_t, b_t>
	auto& operator-=(a_t& a, b_t const& b) noexcept {
		return a = a - b;
	}

	template<class a_t, class b_t>
		requires _::vector_compound_op_suitable<a_t, b_t>
	auto& operator*=(a_t& a, b_t const& b) noexcept {
		return a = a * b;
	}

	template<class a_t, class b_t>
		requires _::vector_compound_op_suitable<a_t, b_t>
	auto& operator/=(a_t& a, b_t const& b) noexcept {
		return a = a / b;
	}

	template<class a_t, class b_t>
		requires _::vector_compound_op_suitable<a_t, b_t>
		&& (!std::same_as<
			_::both_vector_convertible_t<a_t, b_t>, double3
		>)
	auto& operator%=(a_t& a, b_t const& b) noexcept {
		return a = a % b;
	}

	/// \brief
	///  Some constant properties and info that is associated with every
	///  block name.
	class block_name_traits {
	private:
		block_name_traits(
			std::string_view name_, std::string_view encoded_,
			std::size_t id_, offset3 off_, bool component_
		) noexcept:
			name{name_}, encoded{encoded_}, id{id_}, off{off_},
			component{component_} {}

		static block_name_traits doit(block_name name);

	public:
		std::string_view const name{}; ///< The full in-game name of the
					       ///< block.
		std::string_view const encoded{}; ///< The encoded version of
						  ///< the block.
		std::size_t const id{};		  ///< Block ID.
		offset3 const off{};	///< Offset from the block origin to the
					///< opposite corner of the block.
		bool const component{}; ///< `true` if the block is a component,
					///< `false` otherwise.

		block_name_traits(block_name name_):
			block_name_traits(doit(name_)) {}

		bool
		operator==(block_name_traits const&) const noexcept = default;
	};

	/// \brief
	///  Some constant properties and info that is associated with every
	///  material.
	class material_traits {
	private:
		material_traits(std::string_view name_, char encoded_) noexcept:
			name{name_}, encoded{encoded_} {}

		static material_traits doit(material mat);

	public:
		std::string_view const name{}; ///< The name of the material.
		char const encoded{}; ///< The encoded version of the material.

		material_traits(material mat): material_traits(doit(mat)) {}

		bool
		operator==(material_traits const&) const noexcept = default;
	};

	/// \brief
	///  Some constant properties and info that is associated with every
	///  delay interval.
	class delay_interval_traits {
	private:
		delay_interval_traits(
			std::string_view name_, char encoded_
		) noexcept: name{name_}, encoded{encoded_} {}

		static delay_interval_traits doit(delay_interval interval);

	public:
		std::string_view const name{}; ///< The name of the delay
					       ///< interval.
		char const encoded{}; ///< The encoded version of the delay
				      ///< interval.

		delay_interval_traits(delay_interval interval):
			delay_interval_traits(doit(interval)) {}

		bool operator==(delay_interval_traits const&) const noexcept
			= default;
	};

	/// \brief
	///  Some constant properties and info that is associated with every
	///  timer interval.
	class timer_interval_traits {
	private:
		timer_interval_traits(
			std::string_view name_, char encoded_
		) noexcept: name{name_}, encoded{encoded_} {}

		static timer_interval_traits doit(timer_interval interval);

	public:
		std::string_view const name{}; ///< The name of the timer
					       ///< interval.
		char const encoded{}; ///< The encoded version of the timer
				      ///< interval.

		timer_interval_traits(timer_interval interval):
			timer_interval_traits(doit(interval)) {}

		bool operator==(timer_interval_traits const&) const noexcept
			= default;
	};

	/// \brief
	///  Some constant properties and info that is associated with every
	///  detection shape.
	class detection_shape_traits {
	private:
		detection_shape_traits(
			std::string_view name_, std::size_t encoded_
		) noexcept: name{name_}, encoded{encoded_} {}

		static detection_shape_traits doit(detection_shape shape);

	public:
		std::string_view const name{}; ///< The name of the detection
					       ///< shape.
		std::size_t const encoded{};   ///< The encoded version of the
					       ///< detection shape.

		detection_shape_traits(detection_shape shape):
			detection_shape_traits(doit(shape)) {}

		bool operator==(detection_shape_traits const&) const noexcept
			= default;
	};

	/// \brief Configuration for `Delay`s.
	class delay_cfg {
	public:
		delay_interval interval{delay_interval::e0_1s}; ///< Interval.

		delay_cfg() noexcept = default;

		/// \brief Construct from a value.
		/// \param[in] v A value.
		delay_cfg(std::string_view v);

		bool operator==(delay_cfg const&) const noexcept = default;

		/// \brief Convert the configuration to a value.
		/// \returns The stringified configuration.
		std::string to_value() const;
	};

	/// \brief Configuration for `Timer`s.
	class timer_cfg {
	public:
		timer_interval interval{timer_interval::e1s}; ///< Interval.

		timer_cfg() noexcept = default;

		/// \brief Construct from a value.
		/// \param[in] v A value.
		timer_cfg(std::string_view v);

		bool operator==(timer_cfg const&) const noexcept = default;

		/// \brief Convert the configuration to a value.
		/// \returns The stringified configuration.
		std::string to_value() const;
	};

	/// \brief Configuration for `_Legacy Kill Module`s.
	class legacy_kill_module_cfg {
	public:
		bool show_range{};   ///< Show Range
		double damage{25};   ///< Damages
		double range{13.33}; ///< Range

		legacy_kill_module_cfg() noexcept = default;

		/// \brief Construct from a value.
		/// \param[in] v A value.
		legacy_kill_module_cfg(std::string_view v);

		bool operator==(legacy_kill_module_cfg const&) const noexcept
			= default;

		/// \brief Convert the configuration to a value.
		/// \returns The stringified configuration.
		std::string to_value() const;
	};

	/// \brief Configuration for `Dip Switches`.
	class dip_switches_cfg {
	public:
		std::uint_least8_t val{};

		dip_switches_cfg() noexcept = default;

		/// \brief Construct from a value.
		/// \param[in] v A value.
		dip_switches_cfg(std::string_view v);

		bool
		operator==(dip_switches_cfg const&) const noexcept = default;

		/// \brief Convert the configuration to a value.
		/// \returns The stringified configuration.
		std::string to_value() const;
	};

	/// \brief Configuration for `EEPROM`s.
	class eeprom_cfg {
	public:
		std::unordered_map<std::uint8_t, std::uint8_t> mem{};

		eeprom_cfg() = default;

		/// \brief Construct from a value.
		/// \param[in] v A value.
		eeprom_cfg(std::string_view v);

		bool operator==(eeprom_cfg const&) const = default;

		/// \brief Convert the configuration to a value.
		/// \returns The stringified configuration.
		std::string to_value() const;
	};

	/// \brief Configuration for `Block Placer`s.
	class block_placer_cfg {
	public:
		block_name name{block_name::eBlock}; ///< Block name.
		rotation rot{};			     ///< Rotation.

		block_placer_cfg() noexcept = default;

		/// \brief Construct from a value.
		/// \param[in] v A value.
		block_placer_cfg(std::string_view v);

		bool
		operator==(block_placer_cfg const&) const noexcept = default;

		/// \brief Convert the configuration to a value.
		/// \returns The stringified configuration.
		std::string to_value() const;
	};

	/// \brief Configuration for `TNT Activator`s.
	class tnt_activator_cfg {
	public:
		bool show_range{};  ///< Show Range
		double range{3.33}; ///< Range

		tnt_activator_cfg() noexcept = default;

		/// \brief Construct from a value.
		/// \param[in] v A value.
		tnt_activator_cfg(std::string_view v);

		bool
		operator==(tnt_activator_cfg const&) const noexcept = default;

		/// \brief Convert the configuration to a value.
		/// \returns The stringified configuration.
		std::string to_value() const;
	};

	/// \brief Configuration for `16 Bit EEPROM`s.
	class eeprom16_cfg {
	public:
		std::unordered_map<std::uint16_t, std::uint16_t> mem{};

		eeprom16_cfg() = default;

		/// \brief Construct from a value.
		/// \param[in] v A value.
		eeprom16_cfg(std::string_view v);

		bool operator==(eeprom16_cfg const&) const = default;

		/// \brief Convert the configuration to a value.
		/// \returns The stringified configuration.
		std::string to_value() const;
	};

	/// \brief Configuration for `Speaker`s.
	class speaker_cfg {
	public:
		bool looped{true};			 ///< Looped
		std::uint_least64_t sound_id{542343755}; ///< Sound Id
		double vol{0.5};			 ///< Volume
		double pitch{1.0};			 ///< Pitch

		speaker_cfg() noexcept = default;

		/// \brief Construct from a value.
		/// \param[in] v A value.
		speaker_cfg(std::string_view v);

		bool operator==(speaker_cfg const&) const noexcept = default;

		/// \brief Convert the configuration to a value.
		/// \returns The stringified configuration.
		std::string to_value() const;
	};

	/// \brief Configuration for `Teleport Module A`s and
	///        `Teleport Module B`s.
	class teleport_module_cfg {
	public:
		bool show_range{false}; ///< Show Range
		double3 tp_offset{};	///< TP Offset
		double range{13.33};	///< Range

		teleport_module_cfg() noexcept = default;

		/// \brief Construct from a value.
		/// \param[in] v A value.
		teleport_module_cfg(std::string_view v);

		bool
		operator==(teleport_module_cfg const&) const noexcept = default;

		/// \brief Convert the configuration to a value.
		/// \returns The stringified configuration.
		std::string to_value() const;
	};

	/// \brief Configuration for `_Legacy Player Detector`s.
	class legacy_player_detector_cfg {
	public:
		bool show_range{};		///< Show Range
		std::size_t activation_perm{2}; ///< Activation Permission
		double range{13.33};		///< Range

		legacy_player_detector_cfg() noexcept = default;

		/// \brief Construct from a value.
		/// \param[in] v A value.
		legacy_player_detector_cfg(std::string_view v);

		bool operator==(
			legacy_player_detector_cfg const&
		) const noexcept = default;

		/// \brief Convert the configuration to a value.
		/// \returns The stringified configuration.
		std::string to_value() const;
	};

	/// \brief Configuration for `HTTP Transmitter`s.
	class http_transmitter_cfg {
	public:
		bool get_requests{};	  ///< GET Requests
		double get_interval{0.1}; ///< GET Interval
		std::string headers{};	  ///< Headers
		std::string url{};	  ///< Url

		http_transmitter_cfg() = default;

		/// \brief Construct from a value.
		/// \param[in] v A value.
		http_transmitter_cfg(std::string_view v);

		bool operator==(http_transmitter_cfg const&) const noexcept
			= default;

		/// \brief Convert the configuration to a value.
		/// \returns The stringified configuration.
		std::string to_value() const;
	};

	/// \brief Configuration for `_Legacy Keypad`s.
	class legacy_keypad_cfg {
	public:
		bool unlock_on_enter_key{}; ///< Unlock on Enter Key
		double unlocked_time{2};    ///< Unlocked Time (seconds, 0 =
					    ///< infinite)
		std::string code_digits{"1234"}; ///< Code Digits
		bool show_key_press{true};	 ///< Show Key Press
		double button_hold_time{0.05};	 ///< Button Hold time

		legacy_keypad_cfg() = default;

		/// \brief Construct from a value.
		/// \param[in] v A value.
		legacy_keypad_cfg(std::string_view v);

		bool
		operator==(legacy_keypad_cfg const&) const noexcept = default;

		/// \brief Convert the configuration to a value.
		/// \returns The stringified configuration.
		std::string to_value() const;
	};

	/// \brief
	///  Configuration for `Precise Randomizer`s and
	///  `Precise Synchronous Randomizer`s.
	class precise_randomizer_cfg {
	public:
		double right_percentage{50.0}; ///< Right Percentage

		precise_randomizer_cfg() noexcept = default;

		/// \brief Construct from a value.
		/// \param[in] v A value.
		precise_randomizer_cfg(std::string_view v);

		bool operator==(precise_randomizer_cfg const&) const noexcept
			= default;

		/// \brief Convert the configuration to a value.
		/// \returns The stringified configuration.
		std::string to_value() const;
	};

	/// \brief Configuration for `Buzzer`s.
	class buzzer_cfg {
	public:
		std::uint8_t pitch{6};

		buzzer_cfg() noexcept = default;

		/// \brief Construct from a value.
		/// \param[in] v A value.
		buzzer_cfg(std::string_view v);

		bool operator==(buzzer_cfg const&) const noexcept = default;

		/// \brief Convert the configuration to a value.
		/// \returns The stringified configuration.
		std::string to_value() const;
	};

	/// \brief Configuration for `Cake`s.
	class cake_cfg {
	public:
		std::uint8_t val{0xFF};

		cake_cfg() noexcept = default;

		/// \brief Construct from a value.
		/// \param[in] v A value.
		cake_cfg(std::string_view v);

		bool operator==(cake_cfg const&) const noexcept = default;

		/// \brief Convert the configuration to a value.
		/// \returns The stringified configuration.
		std::string to_value() const;
	};

	/// \brief Configuration for `Kill Module`s.
	class kill_module_cfg {
	public:
		bool show_detection_boundaries{}; ///< Show Detection Boundaries
		bool kill_when_touched{};	  ///< Kill When Touched
		double damage{25.0};		  ///< Damages
		double3 detection_size{15.0, 15.0, 15.0}; ///< Detection Size in
							  ///< Blocks
		detection_shape detect_shape{
			detection_shape::eSphere
		}; ///< Detection Shape
		double3 shape_orientation{}; ///< Shape Orientation (degrees)
		double3 shape_offset{};	     ///< Shape Offset in Blocks

		kill_module_cfg() = default;

		/// \brief Construct from a value.
		/// \param[in] v A value.
		kill_module_cfg(std::string_view v);

		bool
		operator==(kill_module_cfg const&) const noexcept = default;

		/// \brief Convert the configuration to a value.
		/// \returns The stringified configuration.
		/// \note
		///  The value may contain control characters which can be
		///  problematic. See `DOCS.md` for details.
		std::string to_value() const;
	};

	/// \brief Configuration for `Player Detector`s.
	class player_detector_cfg {
	public:
		bool show_detection_boundaries{}; ///< Show Detection Boundaries
		std::string activation_sel{"@perm>=2"}; ///< Activation Selector
		double3 detection_size{15.0, 15.0, 15.0}; ///< Detection Size in
							  ///< Blocks
		detection_shape detect_shape{
			detection_shape::eSphere
		}; ///< Detection Shape
		double3 shape_orientation{}; ///< Shape Orientation (degrees)
		double3 shape_offset{};	     ///< Shape Offset in  Blocks

		player_detector_cfg() = default;

		/// \brief Construct from a value.
		/// \param[in] v A value.
		player_detector_cfg(std::string_view v);

		bool
		operator==(player_detector_cfg const&) const noexcept = default;

		/// \brief Convert the configuration to a value.
		/// \returns The stringified configuration.
		/// \note
		///  The value may contain control characters which can be
		///  problematic. See `DOCS.md` for details.
		std::string to_value() const;
	};

	/// \brief Configuration for `Keypad`s.
	class keypad_cfg {
	public:
		bool unlock_on_enter_key{true}; ///< Unlock on Enter Key
		double unlocked_time{2.0};	///< Unlocked Time (seconds, 0 =
						///< infinite)
		std::string code_digits{"1234"}; ///< Code Digits
		bool show_key_press{true};	 ///< Show Key Press
		double button_hold_time{0.05};	 ///< Button Hold time

		keypad_cfg() = default;

		/// \brief Construct from a value.
		/// \param[in] v A value.
		keypad_cfg(std::string_view v);

		bool operator==(keypad_cfg const&) const noexcept = default;

		/// \brief Convert the configuration to a value.
		/// \returns The stringified configuration.
		std::string to_value() const;
	};

	/// \brief Represents the saved state of a block.
	class block {
	public:
		std::string value{};		  ///< Value.
		block_name name{};		  ///< Name.
		material mat{material::eDefault}; ///< Material.
		vec3 pos{};			  ///< Position.
		vec3 color{255};		  ///< Color.
		rotation rot{};			  ///< Rotation.
		bool activated{};		  ///< Activated-ness.

		bool operator==(block const&) const noexcept = default;
	};

	/// \brief
	///  Class that stores an "ID" that is unique for every object of this
	///  class created with `bl::unique_id::create()`.
	class unique_id {
	private:
		// `_a` is the least significant and `_d` is the most
		// significant. There's probably no need to use a 256-bit
		// integer like this, but might as well really really make sure
		// it won't overflow.

		// The default `operator<=>` treats the first member as the most
		// significant so we put `_d` first.

		std::uint_least64_t _d{};
		std::uint_least64_t _c{};
		std::uint_least64_t _b{};
		std::uint_least64_t _a{};

	public:
		static unique_id create();
		auto operator<=>(unique_id const&) const noexcept = default;

		// Let the C++ stdlib figure out how to squash a 256-bit number
		// into a 64-bit hash.
		std::size_t hash() const noexcept {
			using t = std::bitset<256>;
			return std::hash<t>()(
				t(this->_d) << 192
				| t(this->_c) << 128
				| t(this->_b) << 64
				| t(this->_a)
			);
		}
	};
}

template<>
struct std::hash<bl::unique_id> {
	std::size_t operator()(bl::unique_id const& v) const {
		return v.hash();
	}
};

namespace bl {
	/// \brief Wires.
	class block_wire {
	public:
		unique_id from_blk{}; ///< The source block of the wire.
		unique_id to_blk{};   ///< The destination block of the wire.
		char from_con{};      ///< The source connector of the wire.
		char to_con{};	      ///< The destination block of the wire.

		bool operator==(block_wire const&) const noexcept = default;
	};

	/// \brief
	///  Emplacements. This represents the saved state of an entire Build
	///  Logic world.
	class emplacement {
	public:
		std::unordered_map<unique_id, block> blks{}; ///< Blocks.
		std::map<unique_id, block_wire> wires{};     ///< Wires.

		emplacement() = default;

		/// \brief Constructor.
		/// \param[in] src
		///  An encoded emplacement (savestring) to load from.
		emplacement(std::string_view src);

		/// \brief Constructor.
		/// \param[in] src A serialized emplacement to load from.
		emplacement(std::vector<std::uint8_t> const& src);

		bool operator==(emplacement const&) const = default;

		/// \brief Create a new block.
		/// \param[in] blk The block.
		/// \returns The ID of the newly-created block.
		unique_id place(block const& blk) {
			return this->blks.emplace(unique_id::create(), blk)
				.first->first;
		}

		/// \brief Create a new block.
		/// \param[in] blk The block.
		/// \returns The ID of the newly-created block.
		unique_id place(block&& blk) {
			return this->blks.emplace(unique_id::create(), blk)
				.first->first;
		}

		/// \brief Connect two blocks with a wire.
		/// \param[in] wire The wire.
		/// \returns The ID of the newly-created wire.
		unique_id connect(block_wire const& wire) {
			return this->wires.emplace(unique_id::create(), wire)
				.first->first;
		}

		/// \brief Connect multiple connectors together.
		/// \param[in] from_blk Source block.
		/// \param[in] from_cons Source connectors.
		/// \param[in] to_blk Destination block.
		/// \param[in] to_cons Destination connectors.
		/// \returns The IDs of the new wires.
		std::vector<unique_id> multiconnect(
			unique_id const& from_blk, std::string_view from_cons,
			unique_id const& to_blk, std::string_view to_cons
		);

		/// \brief Remove a block.
		/// \param[in] blk The block `unique_id` to remove.
		/// \returns `true` if a block was removed, `false` otherwise.
		bool remove(unique_id const& blk) noexcept {
			return this->blks.erase(blk);
		}

		/// \brief Remove a wire.
		/// \param[in] wire The wire `unique_id` to remove.
		/// \returns `true` if a wire was removed, `false` otherwise.
		bool disconnect(unique_id const& wire) noexcept {
			return this->wires.erase(wire);
		}

		/// \brief Remove all blocks and wires.
		void clear() noexcept {
			this->blks.clear();
			this->wires.clear();
		}

		/// \brief Convert the emplacement into a savestring.
		/// \returns The savestring.
		std::string save() const;

		/// \brief
		///  Convert the emplacement into a custom binary format. The
		///  binary format does not include a magic number, so add one
		///  yourself if needed. The format has no version. Recommended
		///  magic number: `0xb1BE` (stands for "Build Logic Binary
		///  Emplacement").
		/// \returns The serialized emplacement.
		std::vector<std::uint8_t> serialize() const;

		/// \brief
		///  Merge another emplacement into the emplacement. This is
		///  equivalent to using `merge()` on the `blks` and `wires`
		///  members.
		/// \param[in] src An emplacement.
		void merge(emplacement& src) {
			this->blks.merge(src.blks);
			this->wires.merge(src.wires);
		}

		/// \brief
		///  Merge another emplacement into the emplacement. This is
		///  equivalent to using `merge()` on the `blks` and `wires`
		///  members.
		/// \param[in] src An emplacement.
		void merge(emplacement&& src) {
			this->blks.merge(src.blks);
			this->wires.merge(src.wires);
		}

		/// \brief
		///  Append `-p ...` (where `...` is the synthesis script) to
		///  `cmd`, run it, and then convert the synthesized design to
		///  logic components. The first element of `cmd` should be the
		///  path to the Yosys executable. The top module's ports are
		///  converted to `LED`s and `4 LEDs`'s. Each `LED` or `4 LEDs`
		///  has a `Sign` in the same position with the port name and
		///  the bit slice written on it. The logic components are
		///  placed at (0, 0, 0) and the LEDs and signs are placed in a
		///  monotonically increasing order. The module with the 'top'
		///  attribute set to 1 is used as the top module.
		/// \param[in] cmd A list of arguments.
		/// \param[in] read_stdout
		///  A function that is called with Yosys output.
		/// \param[in] read_stderr
		///  A function that is called with Yosys output.
		/// \param[in] fsm Whether to run the `fsm` Yosys command.
		/// \param[in] share Whether to run the `share` Yosys command.
		void
		synth(std::vector<std::string> const& cmd,
			std::function<void(std::string_view)> read_stdout
			= nullptr,
			std::function<void(std::string_view)> read_stderr
			= nullptr,
			bool fsm = true, bool share = true);
	};

	/// \brief
	///  Selections. This represents a non-owning view/slice/selection into
	///  an emplacement.
	class selection {
	public:
		emplacement& e;
		std::vector<unique_id> blks{};

		/// \brief
		///  Construct from an emplacement. All blocks in the
		///  emplacement are added to the selection.
		/// \param[in] e_ An emplacement.
		selection(emplacement& e_);

		/// \brief Construct from an emplacement.
		/// \param[in] e_ An emplacement.
		/// \param[in] blks_ A list of IDs of blocks.
		selection(emplacement& e_, std::vector<unique_id> const& blks_):
			e{e_}, blks{blks_} {}

		/// \brief
		///  Make a new selection of the blocks that satisfy a predicate
		///  in the selection.
		/// \param[in] pred A predicate accepting a `bl::block`.
		/// \returns A selection.
		selection
		select(std::predicate<block const&> auto&& pred) const {
			selection s{this->e, {}};

			for (auto const& id: this->blks) {
				auto it{this->e.blks.find(id)};
				if (it == this->e.blks.cend()) { continue; }
				if (pred(it->second)) { s.blks.push_back(id); }
			}

			return s;
		}

		/// \brief Execute a function on every block in the selection.
		/// \param[in] fn A function accepting a `bl::block&`.
		void transform(std::invocable<block&> auto&& fn) const {
			for (auto const& id: this->blks) {
				auto it{this->e.blks.find(id)};
				if (it == this->e.blks.cend()) { continue; }
				fn(it->second);
			}
		}

		/// \brief
		///  Make a new selection of the blocks in a region. This
		///  function only considers block positions and not block
		///  sizes.
		/// \param[in] a A corner of the region.
		/// \param[in] b An oppposite of the region.
		/// \returns A selection.
		selection basic_region(vec3 a, vec3 b) const;

		/// \brief
		///  Calculate the center of the selection by getting the
		///  average of all block positions. This function doesn't
		///  consider block sizes so the result may be slightly wrong.
		/// \returns A position.
		double3 basic_center() const noexcept;

		/// \brief
		///  Make a bounding box of the blocks in the selection. This
		///  function doesn't consider block sizes so the result may be
		///  slightly wrong. Given `auto [a, b]{sel.basic_bounds()};`,
		///  `b.x >= a.x && b.y >= a.y && b.z >= a.z`, except if there
		///  are no blocks, in which case
		///  `a == bl::vec3(255) && b == bl::vec3()`.
		/// \returns
		///  A pair of positions representing the two opposite corners
		///  of the bounding box.
		std::pair<vec3, vec3> basic_bounds() const noexcept;

		/// \brief
		///  `bl::selection::basic_region()` but block sizes and
		///  rotations are considered. Blocks have to be fully inside
		///  the region to be selected.
		/// \param[in] a A corner of the region.
		/// \param[in] b An oppposite of the region.
		/// \returns A selection.
		selection inclusive_region(vec3 a, vec3 b) const;

		/// \brief
		///  `bl::selection::basic_region()` but block sizes and
		///  rotations are considered. Blocks only have to be partially
		///  inside the region to be selected.
		/// \param[in] a A corner of the region.
		/// \param[in] b An oppposite of the region.
		/// \returns A selection.
		selection exclusive_region(vec3 a, vec3 b) const;

		/// \brief
		///  `bl::selection::basic_center()` but block sizes and
		///  rotations are considered.
		/// \returns A position.
		double3 center() const noexcept;

		/// \brief
		///  `bl::selection::basic_bounds()` but block sizes and
		///  rotations are considered.
		/// \returns
		///  A pair of positions representing the two opposite corners
		///  of the bounding box.
		std::pair<vec3, vec3> bounds() const noexcept;

		/// \brief Remove all blocks in the selection.
		void clear() const noexcept {
			for (auto const& id: this->blks) { this->e.remove(id); }
		}

		/// \brief
		///  Duplicate the blocks in the selection (and the wires) into
		///  an emplacement and make a new selection of the duplicated
		///  blocks.
		selection clone(bl::emplacement& empl) const;

		/// \brief
		///  Shorthand method for cloning into the selection's
		///  emplacement and not a different emplacement.
		selection clone() const { return this->clone(this->e); }

		/// \brief
		///  Remove blocks with duplicate positions. Thus, if two blocks
		///  share the same position, one of them will be removed. This
		///  is meant to be used with `bl::voxelize()`.
		void deduplicate() const;

		/// \brief
		///  Remove blocks with duplicate positions. Thus, if two blocks
		///  share the same position, one of them will be removed. The
		///  block that was not removed has the average color of both
		///  blocks. This is meant to be used with `bl::voxelize()`.
		void smooth_deduplicate() const;

		/// \brief
		///  Move the blocks in the selection. Blocks moved outside the
		///  world's bounds are removed.
		/// \param[in] o An offset.
		void move(offset3 o) const noexcept;

		/// \brief
		///  Rotate blocks about the center of a region. The region must
		///  be a cube.
		/// \param[in] o A rotation offset.
		/// \param[in] a A corner of the region.
		/// \param[in] b Another corner of the region.
		void rotate(offset3 o, vec3 a = {}, vec3 b = {255}) const;

		/// \brief
		///  Pack all blocks into a region. Blocks that didn't fit in
		///  the region are clipped into the other blocks.
		/// \param[in] a A corner of the region.
		/// \param[in] b An opposite corner of the region.
		/// \returns `true` if all blocks fit, `false` otherwise.
		bool basic_pack(vec3 a = {}, vec3 b = {255}) const;
	};

	/// \brief Helper function to retrieve the traits of a block name.
	/// \param[in] x The block name.
	/// \returns The traits.
	inline block_name_traits traits(block_name x) { return x; }

	/// \brief Helper function to retrieve the traits of a material.
	/// \param[in] x The material.
	/// \returns The traits.
	inline material_traits traits(material x) { return x; }

	/// \brief Helper function to retrieve the traits of a delay interval.
	/// \param[in] x The delay interval.
	/// \returns The traits.
	inline delay_interval_traits traits(delay_interval x) { return x; }

	/// \brief Helper function to retrieve the traits of a timer interval.
	/// \param[in] x The timer interval.
	/// \returns The traits.
	inline timer_interval_traits traits(timer_interval x) { return x; }

	/// \brief Helper function to retrieve the traits of a detection shape.
	/// \param[in] x The detection shape.
	/// \returns The traits.
	inline detection_shape_traits traits(detection_shape x) { return x; }

	/// \brief Create a block name from an encoded name.
	/// \param[in] v An encoded name.
	/// \returns A block name.
	block_name decode_block_name(std::string_view v);

	/// \brief Create a block name from a block ID.
	/// \param[in] v A block ID.
	/// \returns A block name.
	block_name block_name_from_block_id(std::size_t v);

	/// \brief Create a material from an encoded material.
	/// \param[in] v An encoded material.
	/// \returns A material.
	material decode_material(char v);

	/// \brief Create a delay interval from an encoded delay interval.
	/// \param[in] v An encoded delay interval.
	/// \returns A delay interval.
	delay_interval decode_delay_interval(char v);

	/// \brief Create a timer interval from an encoded timer interval.
	/// \param[in] v An encoded timer interval.
	/// \returns A timer interval.
	timer_interval decode_timer_interval(char v);

	/// \brief Create a detection shape from an encoded detection shape.
	/// \param[in] v An encoded detection shape.
	/// \returns A detection shape.
	detection_shape decode_detection_shape(std::size_t v);

	/// \brief Encode a world ID.
	/// \param[in] v An unsigned integer.
	/// \returns A string.
	std::string encode_world_id(std::size_t v);

	/// \brief Decode a world ID.
	/// \param[in] v A string.
	/// \returns An unsigned integer.
	std::size_t decode_world_id(std::string_view v);

	/// \brief Encode units.
	/// \param[in] v An unsigned integer.
	/// \returns A string.
	std::string encode_units(std::size_t v);

	/// \brief Decode units.
	/// \param[in] v A string.
	/// \returns An unsigned integer.
	std::size_t decode_units(std::string_view v);

	/// \brief
	///  Encode according to [0-9a-zA-Z]. This character set is not used
	///  directly by the game, but it's a common subset found in other
	//   character sets.
	/// \param[in] v An unsigned integer.
	/// \returns A character.
	char encode62(std::uint8_t v);

	/// \brief Encode according to the BL64 character set.
	/// \param[in] v An unsigned integer.
	/// \returns A character.
	char encode_bl64(std::uint8_t v);

	/// \brief Encode according to the BL71 character set.
	/// \param[in] v An unsigned integer.
	/// \returns A character.
	char encode_bl71(std::uint8_t v);

	/// \brief Encode according to the BL75 character set.
	/// \param[in] v An unsigned integer.
	/// \returns A character.
	char encode_bl75(std::uint8_t v);

	/// \brief Encode according to the BL82 character set.
	/// \param[in] v An unsigned integer.
	/// \returns A character.
	char encode_bl82(std::uint8_t v);

	/// \brief Opposite of `bl::encode62()`.
	/// \param[in] v A character.
	/// \returns An unsigned integer.
	std::uint8_t decode62(char v);

	/// \brief Opposite of `bl::encode_bl64()`.
	/// \param[in] v A character.
	/// \returns An unsigned integer.
	std::uint8_t decode_bl64(char v);

	/// \brief Opposite of `bl::encode_bl71()`.
	/// \param[in] v A character.
	/// \returns An unsigned integer.
	std::uint8_t decode_bl71(char v);

	/// \brief Opposite of `bl::encode_bl75()`.
	/// \param[in] v A character.
	/// \returns An unsigned integer.
	std::uint8_t decode_bl75(char v);

	/// \brief Opposite of `bl::encode_bl82()`.
	/// \param[in] v A character.
	/// \returns An unsigned integer.
	std::uint8_t decode_bl82(char v);

	/// \brief
	///  Voxelize a triangle into blocks. This function doesn't actually
	///  place any blocks; that task is delegated to an user-provided
	///  function. The function is called with a block position and
	///  barycentric coordinates.
	/// \param[in] a A vertex.
	/// \param[in] b A vertex.
	/// \param[in] c A vertex.
	/// \param[in] fn A function accepting a `bl::vec3` and `bl::double3`.
	void voxelize(
		double3 a, double3 b, double3 c,
		std::invocable<vec3 const&, double3 const&> auto&& fn
	);
}

void bl::voxelize(
	double3 a, double3 b, double3 c,
	std::invocable<vec3 const&, double3 const&> auto&& fn
) {
	constexpr auto inf{std::numeric_limits<double>::infinity()};

	auto dot([](double3 l, double3 r) {
		return l.x * r.x + l.y * r.y + l.z * r.z;
	});

	auto cross{[](double3 l, double3 r) {
		return double3(
			l.y * r.z - l.z * r.y, l.z * r.x - l.x * r.z,
			l.x * r.y - l.y * r.x
		);
	}};

	auto norm{[](double3 v) {
		return v * (1 / std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z));
	}};

	auto get_interval_tri([&](double3 axis) {
		double min{+inf};
		double max{-inf};

		for (auto v: {a, b, c}) {
			double value{dot(axis, v)};
			min = std::min(min, value);
			max = std::max(max, value);
		}

		return std::pair(min, max);
	});

	auto get_interval_vox([&](vec3 p, offset3 s, double3 axis) {
		double3 i{p.tuple()};
		auto a{i + double3(s.tuple())};

		double min{+inf};
		double max{-inf};

		for (auto v: {
			     double3(i.x, a.y, a.z), double3(i.x, a.y, i.z),
			     double3(i.x, i.y, a.z), double3(i.x, i.y, i.z),
			     double3(a.x, a.y, a.z), double3(a.x, a.y, i.z),
			     double3(a.x, i.y, a.z), double3(a.x, i.y, i.z)
		     }) {
			double proj{dot(axis, v)};
			min = std::min(min, proj);
			max = std::max(max, proj);
		}

		return std::pair(min, max);
	});

	auto overlap_on_axis([&](vec3 p, offset3 s, double3 axis) {
		auto [a_min, a_max]{get_interval_vox(p, s, axis)};
		auto [b_min, b_max]{get_interval_tri(axis)};
		return b_min <= a_max && a_min <= b_max;
	});

	double3 f0{b - a};
	double3 f1{c - b};
	double3 f2{a - c};

	double3 u0{1, 0, 0};
	double3 u1{0, 1, 0};
	double3 u2{0, 0, 1};

	std::array axes{
		u0, u1, u2, cross(f0, f1), cross(u0, f0), cross(u0, f1),
		cross(u0, f2), cross(u1, f0), cross(u1, f1), cross(u1, f2),
		cross(u2, f0), cross(u2, f1), cross(u2, f2)
	};

	// https://github.com/gszauer/GamePhysicsCookbook/blob/master/Code/Geometry3D.cpp#L1004
	auto test([&](vec3 p, offset3 s) {
		for (auto axis: axes) {
			if (!overlap_on_axis(p, s, axis)) { return false; }
		}

		return true;
	});

	double3 e0{b - a};
	double3 e1{c - a};
	double d00{dot(e0, e0)};
	double d01{dot(e0, e1)};
	double d11{dot(e1, e1)};
	double3 tri_norm{norm(cross(e0, e1))};

	auto barycentric([&](double3 p) {
		// Not fully sure how this works.

		double3 d{p - a};
		double d20{dot(d, e0)};
		double d21{dot(d, e1)};

		double inv_denom{1 / (d00 * d11 - d01 * d01)};
		double v{(d11 * d20 - d01 * d21) * inv_denom};
		double w{(d00 * d21 - d01 * d20) * inv_denom};
		double u{1 - v - w};

		return double3(u, v, w);
	});

	// The naive approach would be to loop through all voxels in the
	// bounding box and do the intersection test. A better approach would be
	// to do divide-and-conquer where we recursively split the bounding box
	// into 8 octants. If an octant doesn't intersect with the triangle then
	// stop right there. If it does intersect then keep dividing. Then
	// finally stop once the octant is as big as one block.

	auto doit([&](auto&& self, vec3 p, offset3 s) {
		s.x = std::max(s.x, offset3(1).x);
		s.y = std::max(s.y, offset3(1).y);
		s.z = std::max(s.z, offset3(1).z);

		if (!test(p, s)) { return; }

		if (s == 1) {
			double3 pv{p.tuple()};
			double3 p_proj{pv - dot(pv - a, tri_norm) * tri_norm};
			fn(p, barycentric(p_proj));
			return;
		}

		auto f{s / 2};	   // `floor(s / 2)`.
		auto g{f + s % 2}; // `ceil(s / 2)`.

		self(self, p + vec3(0, 0, 0), offset3(f.x, f.y, f.z));
		self(self, p + vec3(0, 0, f.z), offset3(f.x, f.y, g.z));
		self(self, p + vec3(0, f.y, 0), offset3(f.x, g.y, f.z));
		self(self, p + vec3(0, f.y, f.z), offset3(f.x, g.y, g.z));
		self(self, p + vec3(f.x, 0, 0), offset3(g.x, f.y, f.z));
		self(self, p + vec3(f.x, 0, f.z), offset3(g.x, f.y, g.z));
		self(self, p + vec3(f.x, f.y, 0), offset3(g.x, g.y, f.z));
		self(self, p + vec3(f.x, f.y, f.z), offset3(g.x, g.y, g.z));
	});

	auto min{vec3(
		std::floor(std::min({a.x, b.x, c.x})),
		std::floor(std::min({a.y, b.y, c.y})),
		std::floor(std::min({a.z, b.z, c.z}))
	)};

	auto max{vec3(
		std::ceil(std::max({a.x, b.x, c.x})),
		std::ceil(std::max({a.y, b.y, c.y})),
		std::ceil(std::max({a.z, b.z, c.z}))
	)};

	doit(doit, min, offset3(max.tuple()) - offset3(min.tuple()) + 1);
}

#ifdef BL_FORMATTER_SPECIALIZATIONS
template<>
class std::formatter<bl::vec3> {
public:
	constexpr auto parse(std::format_parse_context& ctx) {
		return ctx.begin();
	}

	auto format(bl::vec3 v, std::format_context& ctx) const {
		return std::format_to(ctx.out(), "({}, {}, {})", v.x, v.y, v.z);
	}
};

template<>
class std::formatter<bl::rotation> {
public:
	constexpr auto parse(std::format_parse_context& ctx) {
		return ctx.begin();
	}

	auto format(bl::rotation v, std::format_context& ctx) const {
		return std::format_to(ctx.out(), "({}, {}, {})", v.x, v.y, v.z);
	}
};

template<>
class std::formatter<bl::double3> {
public:
	constexpr auto parse(std::format_parse_context& ctx) {
		return ctx.begin();
	}

	auto format(bl::double3 v, std::format_context& ctx) const {
		return std::format_to(ctx.out(), "({}, {}, {})", v.x, v.y, v.z);
	}
};

template<>
class std::formatter<bl::offset3> {
public:
	constexpr auto parse(std::format_parse_context& ctx) {
		return ctx.begin();
	}

	auto format(bl::offset3 v, std::format_context& ctx) const {
		return std::format_to(ctx.out(), "({}, {}, {})", v.x, v.y, v.z);
	}
};
#endif

/// \brief
///  Namespace dedicated to connectors, for convenience. This way you can type
///  `bl::con::eAND_Gate::a` instead of `'1'`.
namespace bl::con {}

/// \brief AND Gate
namespace bl::con::eAND_Gate {
	inline constexpr char a{'1'}; ///< First input.
	inline constexpr char b{'2'}; ///< Second input.
	inline constexpr char q{'3'}; ///< Output.
}

/// \brief NAND Gate
namespace bl::con::eNAND_Gate {
	inline constexpr char a{'1'}; ///< First input.
	inline constexpr char b{'2'}; ///< Second input.
	inline constexpr char q{'3'}; ///< Output.
}

/// \brief NOR Gate
namespace bl::con::eNOR_Gate {
	inline constexpr char a{'1'}; ///< First input.
	inline constexpr char b{'2'}; ///< Second input.
	inline constexpr char q{'3'}; ///< Output.
}

/// \brief NOT Gate
namespace bl::con::eNOT_Gate {
	inline constexpr char a{'1'}; ///< Input.
	inline constexpr char q{'2'}; ///< Output.
}

/// \brief OR Gate
namespace bl::con::eOR_Gate {
	inline constexpr char a{'1'}; ///< First input.
	inline constexpr char b{'2'}; ///< Second input.
	inline constexpr char q{'3'}; ///< Output.
}

/// \brief Splitter
namespace bl::con::eSplitter {
	inline constexpr char a{'1'}; ///< Input.
	inline constexpr char q{'2'}; ///< First output.
	inline constexpr char r{'3'}; ///< Second output.
}

/// \brief XNOR Gate
namespace bl::con::eXNOR_Gate {
	inline constexpr char a{'1'}; ///< First input.
	inline constexpr char b{'2'}; ///< Second input.
	inline constexpr char q{'3'}; ///< Output.
}

/// \brief XOR Gate
namespace bl::con::eXOR_Gate {
	inline constexpr char a{'1'}; ///< First input.
	inline constexpr char b{'2'}; ///< Second input.
	inline constexpr char q{'3'}; ///< Output.
}

/// \brief Counter
namespace bl::con::eCounter {
	inline constexpr std::string_view q{"5678"}; ///< Output.

	inline constexpr char inc_out{'1'}; ///< Carry-out/overflow output.
	inline constexpr char dec_out{'2'}; ///< Underflow output.
	inline constexpr char inc_in{'3'};  ///< Increment input.
	inline constexpr char dec_in{'4'};  ///< Decrement input.
	inline constexpr char reset{'9'};   ///< Reset input.
}

/// \brief 8 Bit Shifter Counter
namespace bl::con::e8_Bit_Shifter_Counter {
	inline constexpr std::string_view q{"56789abc"}; ///< Output.

	inline constexpr char left{'1'};   ///< Increment/shift left input.
	inline constexpr char reset{'2'};  ///< Reset input.
	inline constexpr char output{'3'}; ///< Input for whether to output.
	inline constexpr char right{'4'};  ///< Decrement/shift right input.
}

/// \brief Number Counter
namespace bl::con::eNumber_Counter {
	inline constexpr std::string_view q{"5678"}; ///< Output.

	inline constexpr char inc_out{'1'}; ///< Carry-out/overflow output.
	inline constexpr char dec_out{'2'}; ///< Underflow output.
	inline constexpr char inc_in{'3'};  ///< Increment input.
	inline constexpr char dec_in{'4'};  ///< Decrement input.
	inline constexpr char reset{'9'};   ///< Reset input.
}

/// \brief Color No Light
namespace bl::con::eColor_No_Light {
	inline constexpr char a{'1'}; ///< Input.
	inline constexpr char q{'2'}; ///< Output.
}

/// \brief Gated SR Latch
namespace bl::con::eGated_SR_Latch {
	inline constexpr char clk{'5'}; ///< Clock.
	inline constexpr char s{'4'}; ///< Set.
	inline constexpr char r{'1'}; ///< Reset.
	inline constexpr char q{'2'}; ///< Output.
	inline constexpr char nq{'3'}; ///< Inverse output.
}

/// \brief Full Adder
namespace bl::con::eFull_Adder {
	inline constexpr char a{'2'}; ///< A.
	inline constexpr char b{'1'}; ///< B.
	inline constexpr char cin{'4'}; ///< Carry-in.
	inline constexpr char q{'3'}; ///< Sum.
	inline constexpr char cout{'5'}; ///< Carry-out.
}

/// \brief SR Latch
namespace bl::con::eSR_Latch {
	inline constexpr char s{'4'}; ///< Set.
	inline constexpr char r{'1'}; ///< Reset.
	inline constexpr char q{'2'}; ///< Output.
	inline constexpr char nq{'3'}; ///< Inverse output.
}

/// \brief Toggle Output
namespace bl::con::eToggle_Output {
	inline constexpr char a{'1'}; ///< Input.
	inline constexpr char q{'2'}; ///< First output.
	inline constexpr char r{'3'}; ///< Second output.
}

/// \brief Delay
namespace bl::con::eDelay {
	inline constexpr char a{'1'}; ///< Input.
	inline constexpr char l{'3'}; ///< Lock.
	inline constexpr char q{'2'}; ///< Output.
}

/// \brief Timer
namespace bl::con::eTimer {
	inline constexpr char a{'1'}; ///< Input.
	inline constexpr char q{'2'}; ///< Output.
}

/// \brief Randomizer
namespace bl::con::eRandomizer {
	inline constexpr char a{'1'}; ///< Input.
	inline constexpr char q{'2'}; ///< First output.
	inline constexpr char r{'3'}; ///< Second output.
}

/// \brief Wifi
namespace bl::con::eWifi {
	inline constexpr std::string_view a{"651"}; ///< Input.
	inline constexpr std::string_view q{"432"}; ///< Output.
}

/// \brief Button
namespace bl::con::eButton {
	inline constexpr char q{'1'}; ///< Output.
}

/// \brief Lever
namespace bl::con::eLever {
	inline constexpr char q{'1'}; ///< Output.
}

/// \brief Toggle Button
namespace bl::con::eToggle_Button {
	inline constexpr char q{'1'}; ///< Output.
}

/// \brief Instant Button
namespace bl::con::eInstant_Button {
	inline constexpr char q{'1'}; ///< Output.
}

/// \brief HEX Color Display
namespace bl::con::eHEX_Color_Display {
	inline constexpr std::string_view a{"1234"}; ///< Input.

	inline constexpr char on{'6'}; ///< On.
	inline constexpr char dot{'5'}; ///< Decimal point.
}

/// \brief HEX Squared Color Display
namespace bl::con::eHEX_Squared_Color_Display {
	inline constexpr std::string_view a{"1234"}; ///< Input.

	inline constexpr char on{'6'}; ///< On.
	inline constexpr char dot{'5'}; ///< Decimal point.
}

/// \brief HEX LCD Display
namespace bl::con::eHEX_LCD_Display {
	inline constexpr std::string_view a{"1234"}; ///< Input.

	inline constexpr char on{'6'}; ///< On.
	inline constexpr char dot{'5'}; ///< Decimal point.
}

/// \brief HEX Pixel Color Display
namespace bl::con::eHEX_Pixel_Color_Display {
	inline constexpr std::string_view a{"1234"}; ///< Input.

	inline constexpr char on{'6'}; ///< On.
}

/// \brief Read Output
namespace bl::con::eRead_Output {
	inline constexpr char a{'1'}; ///< Input.
}

/// \brief Color Neon Light
namespace bl::con::eColor_Neon_Light {
	inline constexpr char a{'1'}; ///< Input.
	inline constexpr char q{'2'}; ///< Output.
}

/// \brief Color Light
namespace bl::con::eColor_Light {
	inline constexpr char a{'1'}; ///< Input.
	inline constexpr char q{'2'}; ///< Output.
}

/// \brief RGB Light
namespace bl::con::eRGB_Light {
	inline constexpr char r_in{'1'}; ///< Red input.
	inline constexpr char g_in{'3'}; ///< Green input.
	inline constexpr char b_in{'5'}; ///< Blue input.
	inline constexpr char r_out{'2'}; ///< Red output.
	inline constexpr char g_out{'4'}; ///< Green output.
	inline constexpr char b_out{'6'}; ///< Blue output.
}

/// \brief Day Controller
namespace bl::con::eDay_Controller {
	inline constexpr char day{'1'}; ///< Day.
	inline constexpr char night{'2'}; ///< Night.
}

/// \brief _Legacy Kill Module
namespace bl::con::e_Legacy_Kill_Module {
	inline constexpr char a{'1'}; ///< Input.
}

/// \brief Color Neon Light 2
namespace bl::con::eColor_Neon_Light_2 {
	inline constexpr char a{'1'}; ///< Input.
	inline constexpr char q{'2'}; ///< Output.
}

/// \brief Full Subtractor
namespace bl::con::eFull_Subtractor {
	inline constexpr char a{'1'}; ///< A.
	inline constexpr char b{'2'}; ///< B.
	inline constexpr char bin{'4'}; ///< Borrow-in.
	inline constexpr char q{'3'}; ///< Sum.
	inline constexpr char bout{'5'}; ///< Borrow-out.
}

/// \brief Piston
namespace bl::con::ePiston {
	inline constexpr char a{'1'}; ///< Input.
	inline constexpr char q{'2'}; ///< Output.
}

/// \brief 4 Bit Register
namespace bl::con::e4_Bit_Register {
	inline constexpr std::string_view a{"c762"}; ///< Input.
	inline constexpr std::string_view q{"ba98"}; ///< Output.

	inline constexpr char clk{'j'}; ///< Clock.
	inline constexpr char set{'9'}; ///< Set.
	inline constexpr char load{'a'}; ///< Load.
	inline constexpr char rst{'k'}; ///< Reset.
}

/// \brief Dip Switches
namespace bl::con::eDip_Switches {
	inline constexpr std::string_view q{"1234"}; ///< Output.
}

/// \brief 8x8 RGB2 Panel
namespace bl::con::e8x8_RGB2_Panel {
	inline constexpr std::string_view chr{"nmlkji"}; ///< Character.
	inline constexpr std::string_view pos{"879645"}; ///< Cursor position.
	inline constexpr std::string_view r{"1g"}; ///< Red.
	inline constexpr std::string_view g{"3h"}; ///< Green.
	inline constexpr std::string_view b{"2f"}; ///< Blue.

	inline constexpr char shift{'o'}; ///< Shift.
	inline constexpr char clk{'d'}; ///< Clock.
	inline constexpr char rst{'c'}; ///< Reset.
	inline constexpr char en{'b'}; ///< Set enabled.
	inline constexpr char set_mode{'e'}; ///< Set position mode.
	inline constexpr char inc_mode{'a'}; ///< Increment position mode.
}

/// \brief Interval Calculator
namespace bl::con::eInterval_Calculator {
	inline constexpr char a{'1'}; ///< Input.
}

/// \brief 8 Bit Splitter
namespace bl::con::e8_Bit_Splitter {
	inline constexpr std::string_view q{"89246735"}; ///< Output.

	inline constexpr char a{'1'}; ///< Input.
}
