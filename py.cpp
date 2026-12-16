#include "bl.hpp"
#include <format>
#include <pybind11/functional.h>
#include <pybind11/native_enum.h>
#include <pybind11/stl.h>
#include <pybind11/stl_bind.h>

namespace py = pybind11;

static std::string repr(auto const& x) {
	return py::repr(py::cast(x)).template cast<std::string>();
}

template<class type>
static type operate(auto const& a, auto const& b, auto&& op) {
	auto x{py::cast(a)};
	auto y{py::cast(b)};

	auto r{py::reinterpret_steal<py::object>(op(x.ptr(), y.ptr()))};
	if (r.ptr() == nullptr) { throw py::error_already_set(); }

	return r.template cast<type>();
}

template<
	class a_t, class b_t,
	class res_type = bl::_::both_vector_convertible_t<a_t, b_t>
>
static res_type vector_operate(a_t const& a, b_t const& b, auto&& op) {
	using type = bl::_::both_vector_convertible_t<a_t, b_t>;
	using res_comp_type = decltype(res_type::x);

	auto l{type(a)};
	auto r{type(b)};

	return res_type(
		operate<res_comp_type>(l.x, r.x, op),
		operate<res_comp_type>(l.y, r.y, op),
		operate<res_comp_type>(l.z, r.z, op)
	);
}

template<class a_t, class b_t>
static auto vector_add(a_t const& a, b_t const& b) {
	return vector_operate<a_t, b_t>(a, b, PyNumber_Add);
}

template<class a_t, class b_t>
static auto vector_sub(a_t const& a, b_t const& b) {
	return vector_operate<a_t, b_t>(a, b, PyNumber_Subtract);
}

template<class a_t, class b_t>
static auto vector_mul(a_t const& a, b_t const& b) {
	return vector_operate<a_t, b_t>(a, b, PyNumber_Multiply);
}

template<class a_t, class b_t>
static auto vector_truediv(a_t const& a, b_t const& b) {
	return vector_operate<a_t, b_t, bl::double3>(a, b, PyNumber_TrueDivide);
}

template<class a_t, class b_t>
static auto vector_floordiv(a_t const& a, b_t const& b) {
	return vector_operate<a_t, b_t>(a, b, PyNumber_FloorDivide);
}

template<class a_t, class b_t>
static auto vector_mod(a_t const& a, b_t const& b) {
	return vector_operate<a_t, b_t>(a, b, PyNumber_Remainder);
}

template<class type>
static auto vector_pos(type const& v) {
	return v;
}

template<class type>
static auto vector_neg(type const& v) {
	return vector_sub(type(), v);
}

template<class a_t, class b_t>
static auto& vector_iadd(a_t& a, b_t const& b) {
	return a = vector_add(a, b);
}

template<class a_t, class b_t>
static auto& vector_isub(a_t& a, b_t const& b) {
	return a = vector_sub(a, b);
}

template<class a_t, class b_t>
static auto& vector_imul(a_t& a, b_t const& b) {
	return a = vector_mul(a, b);
}

template<class a_t, class b_t>
static auto& vector_itruediv(a_t& a, b_t const& b) {
	return a = vector_truediv(a, b);
}

template<class a_t, class b_t>
static auto& vector_ifloordiv(a_t& a, b_t const& b) {
	return a = vector_floordiv(a, b);
}

template<class a_t, class b_t>
static auto& vector_imod(a_t& a, b_t const& b) {
	return a = vector_mod(a, b);
}

template<class a_t, class b_t>
static auto vector_radd(a_t const& a, b_t const& b) {
	return vector_add(b, a);
}

template<class a_t, class b_t>
static auto vector_rsub(a_t const& a, b_t const& b) {
	return vector_sub(b, a);
}

template<class a_t, class b_t>
static auto vector_rmul(a_t const& a, b_t const& b) {
	return vector_mul(b, a);
}

template<class a_t, class b_t>
static auto vector_rtruediv(a_t const& a, b_t const& b) {
	return vector_truediv(b, a);
}

template<class a_t, class b_t>
static auto vector_rfloordiv(a_t const& a, b_t const& b) {
	return vector_floordiv(b, a);
}

template<class a_t, class b_t>
static auto vector_rmod(a_t const& a, b_t const& b) {
	return vector_mod(b, a);
}

using namespace py::literals;

using opaque0_t = std::unordered_map<std::uint8_t, std::uint8_t>;
using opaque1_t = std::unordered_map<std::uint16_t, std::uint16_t>;
using opaque2_t = std::unordered_map<bl::unique_id, bl::block>;
using opaque3_t = std::map<bl::unique_id, bl::block_wire>;
using opaque4_t = std::vector<bl::unique_id>;

PYBIND11_MAKE_OPAQUE(opaque0_t)
PYBIND11_MAKE_OPAQUE(opaque1_t)
PYBIND11_MAKE_OPAQUE(opaque2_t)
PYBIND11_MAKE_OPAQUE(opaque3_t)
PYBIND11_MAKE_OPAQUE(opaque4_t)

PYBIND11_MODULE(pybl, m, py::mod_gil_not_used()) {
	m.doc() = "Python bindings for the bl C++ library.";

	m.attr("cake") = bl::cake;
	m.attr("__version__") = BL_VERSION;

	py::bind_map<opaque0_t>(m, "_pybl_opaque0");
	py::bind_map<opaque1_t>(m, "_pybl_opaque1");
	py::bind_map<opaque2_t>(m, "_pybl_opaque2");
	py::bind_map<opaque3_t>(m, "_pybl_opaque3");
	py::bind_vector<opaque4_t>(m, "_pybl_opaque4");

	py::native_enum<bl::block_name>(m, "block_name", "enum.Enum")
		.value("eErreur", bl::block_name::eErreur)
		.value("eAND_Gate", bl::block_name::eAND_Gate)
		.value("eNAND_Gate", bl::block_name::eNAND_Gate)
		.value("eNOR_Gate", bl::block_name::eNOR_Gate)
		.value("eNOT_Gate", bl::block_name::eNOT_Gate)
		.value("eOR_Gate", bl::block_name::eOR_Gate)
		.value("eSplitter", bl::block_name::eSplitter)
		.value("eXNOR_Gate", bl::block_name::eXNOR_Gate)
		.value("eXOR_Gate", bl::block_name::eXOR_Gate)
		.value("eCounter", bl::block_name::eCounter)
		.value("e8_Bit_Shifter_Counter",
			bl::block_name::e8_Bit_Shifter_Counter)
		.value("eNumber_Counter", bl::block_name::eNumber_Counter)
		.value("eColor_No_Light", bl::block_name::eColor_No_Light)
		.value("eGated_SR_Latch", bl::block_name::eGated_SR_Latch)
		.value("eFull_Adder", bl::block_name::eFull_Adder)
		.value("eSR_Latch", bl::block_name::eSR_Latch)
		.value("eToggle_Output", bl::block_name::eToggle_Output)
		.value("eDelay", bl::block_name::eDelay)
		.value("eTimer", bl::block_name::eTimer)
		.value("eRandomizer", bl::block_name::eRandomizer)
		.value("eWifi", bl::block_name::eWifi)
		.value("eButton", bl::block_name::eButton)
		.value("eSign", bl::block_name::eSign)
		.value("eLever", bl::block_name::eLever)
		.value("eToggle_Button", bl::block_name::eToggle_Button)
		.value("eInstant_Button", bl::block_name::eInstant_Button)
		.value("eHEX_Color_Display", bl::block_name::eHEX_Color_Display)
		.value("eHEX_Squared_Color_Display",
			bl::block_name::eHEX_Squared_Color_Display)
		.value("eHEX_LCD_Display", bl::block_name::eHEX_LCD_Display)
		.value("eHEX_Pixel_Color_Display",
			bl::block_name::eHEX_Pixel_Color_Display)
		.value("eBarrier", bl::block_name::eBarrier)
		.value("eRead_Output", bl::block_name::eRead_Output)
		.value("eColor_Neon_Light", bl::block_name::eColor_Neon_Light)
		.value("eColor_Light", bl::block_name::eColor_Light)
		.value("eRGB_Light", bl::block_name::eRGB_Light)
		.value("eBarrier_Block", bl::block_name::eBarrier_Block)
		.value("eInvisible_Block", bl::block_name::eInvisible_Block)
		.value("eTorchWATT_Down", bl::block_name::eTorchWATT_Down)
		.value("eSignWATT_Down", bl::block_name::eSignWATT_Down)
		.value("eSignWATT", bl::block_name::eSignWATT)
		.value("eTorchWATT", bl::block_name::eTorchWATT)
		.value("eDay_Controller", bl::block_name::eDay_Controller)
		.value(
			"e_Legacy_Kill_Module", bl::block_name::e_Legacy_Kill_Module
		)
		.value("eBlock", bl::block_name::eBlock)
		.value("eStair", bl::block_name::eStair)
		.value("eLadder", bl::block_name::eLadder)
		.value("eTorch", bl::block_name::eTorch)
		.value("eGreen_Screen", bl::block_name::eGreen_Screen)
		.value("eSlab", bl::block_name::eSlab)
		.value("eInner_Stair", bl::block_name::eInner_Stair)
		.value("eOuter_Stair", bl::block_name::eOuter_Stair)
		.value("eColor_Neon_Light_2",
			bl::block_name::eColor_Neon_Light_2)
		.value("eFull_Subtractor", bl::block_name::eFull_Subtractor)
		.value("ePlate", bl::block_name::ePlate)
		.value("ePiston", bl::block_name::ePiston)
		.value("e4_Bit_Register", bl::block_name::e4_Bit_Register)
		.value("eDip_Switches", bl::block_name::eDip_Switches)
		.value("e8x8_RGB2_Panel", bl::block_name::e8x8_RGB2_Panel)
		.value("eInterval_Calculator",
			bl::block_name::eInterval_Calculator)
		.value("e8_Bit_Splitter", bl::block_name::e8_Bit_Splitter)
		.value("eEEPROM", bl::block_name::eEEPROM)
		.value("eLED", bl::block_name::eLED)
		.value("e8_Bit_AND_Gate", bl::block_name::e8_Bit_AND_Gate)
		.value("e8_Bit_NOR_Gate", bl::block_name::e8_Bit_NOR_Gate)
		.value("e8_Bit_OR_Gate", bl::block_name::e8_Bit_OR_Gate)
		.value("e8_Bit_XOR_Gate", bl::block_name::e8_Bit_XOR_Gate)
		.value("e8_Bit_NAND_Gate", bl::block_name::e8_Bit_NAND_Gate)
		.value("e8_Bit_XNOR_Gate", bl::block_name::e8_Bit_XNOR_Gate)
		.value("eText_Button", bl::block_name::eText_Button)
		.value("eCommand_Block", bl::block_name::eCommand_Block)
		.value("e4_Bit_Shifter_Counter",
			bl::block_name::e4_Bit_Shifter_Counter)
		.value("eChair", bl::block_name::eChair)
		.value(
			"eHEX_Color_Display_2", bl::block_name::eHEX_Color_Display_2
		)
		.value("eText_Panel", bl::block_name::eText_Panel)
		.value("e2_Bit_Multiplier", bl::block_name::e2_Bit_Multiplier)
		.value("eDoor", bl::block_name::eDoor)
		.value("eElectric_Door", bl::block_name::eElectric_Door)
		.value("eSticky_Piston", bl::block_name::eSticky_Piston)
		.value("eTNT", bl::block_name::eTNT)
		.value("eEmpty_Block", bl::block_name::eEmpty_Block)
		.value("eRGB2_Light", bl::block_name::eRGB2_Light)
		.value("eCorner_Pane", bl::block_name::eCorner_Pane)
		.value("ePane", bl::block_name::ePane)
		.value("eRGB2_Light_Panel", bl::block_name::eRGB2_Light_Panel)
		.value("eBlock_Placer", bl::block_name::eBlock_Placer)
		.value("e8_Bit_Buffer", bl::block_name::e8_Bit_Buffer)
		.value("e4_Sides_Pole", bl::block_name::e4_Sides_Pole)
		.value("e5_Sides_Pole", bl::block_name::e5_Sides_Pole)
		.value("e6_Sides_Pole", bl::block_name::e6_Sides_Pole)
		.value("e4_LEDs", bl::block_name::e4_LEDs)
		.value("eTNT_Activator", bl::block_name::eTNT_Activator)
		.value("e4_Bit_Comparator", bl::block_name::e4_Bit_Comparator)
		.value("e8_Bit_Register", bl::block_name::e8_Bit_Register)
		.value("e16x16_RGB2_Panel", bl::block_name::e16x16_RGB2_Panel)
		.value(
			"e4_RGB_Lights_Panels", bl::block_name::e4_RGB_Lights_Panels
		)
		.value("eD_Flip_Flop", bl::block_name::eD_Flip_Flop)
		.value("eBeam_1x4", bl::block_name::eBeam_1x4)
		.value("eBeam_1x7", bl::block_name::eBeam_1x7)
		.value("e16_Bit_EEPROM", bl::block_name::e16_Bit_EEPROM)
		.value("eDouble_Dabble_Chip",
			bl::block_name::eDouble_Dabble_Chip)
		.value("eLaser", bl::block_name::eLaser)
		.value("eLaser_Detector", bl::block_name::eLaser_Detector)
		.value("eTransmitter", bl::block_name::eTransmitter)
		.value("eD_Latch", bl::block_name::eD_Latch)
		.value("eT_Flip_Flop", bl::block_name::eT_Flip_Flop)
		.value("e4_Sides_Pole_2", bl::block_name::e4_Sides_Pole_2)
		.value("eColor_Light_Panel", bl::block_name::eColor_Light_Panel)
		.value("eCorner_Pole", bl::block_name::eCorner_Pole)
		.value("ePole", bl::block_name::ePole)
		.value("eT_Pole", bl::block_name::eT_Pole)
		.value("e3_Sides_Pole", bl::block_name::e3_Sides_Pole)
		.value("eRGB_Light_Panel", bl::block_name::eRGB_Light_Panel)
		.value("eBuzzer", bl::block_name::eBuzzer)
		.value("eSpawn", bl::block_name::eSpawn)
		.value("eEMERGENCY", bl::block_name::eEMERGENCY)
		.value("eSpeaker", bl::block_name::eSpeaker)
		.value("eTeleport_Module_A", bl::block_name::eTeleport_Module_A)
		.value("eTeleport_Module_B", bl::block_name::eTeleport_Module_B)
		.value("ePressure_Plate", bl::block_name::ePressure_Plate)
		.value("eDont_Press_Button", bl::block_name::eDont_Press_Button)
		.value("ePlate_Button", bl::block_name::ePlate_Button)
		.value("eControllable_Color_Display",
			bl::block_name::eControllable_Color_Display)
		.value("eLoaded_Gate", bl::block_name::eLoaded_Gate)
		.value("eLight_Button", bl::block_name::eLight_Button)
		.value("eComplex_Counter", bl::block_name::eComplex_Counter)
		.value("eNUCLEAR_TNT", bl::block_name::eNUCLEAR_TNT)
		.value("ePhosphor_Light", bl::block_name::ePhosphor_Light)
		.value("eTrap_Door", bl::block_name::eTrap_Door)
		.value("eElectric_Trap_Door",
			bl::block_name::eElectric_Trap_Door)
		.value("eRGB_Neon_Light", bl::block_name::eRGB_Neon_Light)
		.value("eRGB2_Neon_Light", bl::block_name::eRGB2_Neon_Light)
		.value("eInverted_Double_Dabble_Chip",
			bl::block_name::eInverted_Double_Dabble_Chip)
		.value("eTriangular_Stair", bl::block_name::eTriangular_Stair)
		.value("e_unknown_133_", bl::block_name::e_unknown_133_)
		.value("eSticky_Block", bl::block_name::eSticky_Block)
		.value("e8_Bit_Multiplier", bl::block_name::e8_Bit_Multiplier)
		.value("e16_Bit_Multiplier", bl::block_name::e16_Bit_Multiplier)
		.value("e8_Bit_Divider", bl::block_name::e8_Bit_Divider)
		.value("e16_Bit_Divider", bl::block_name::e16_Bit_Divider)
		.value("eObsidian", bl::block_name::eObsidian)
		.value("eAir_Block", bl::block_name::eAir_Block)
		.value("e_Legacy_Player_Detector",
			bl::block_name::e_Legacy_Player_Detector)
		.value("eQuick_NOT", bl::block_name::eQuick_NOT)
		.value("eReinforced_Block", bl::block_name::eReinforced_Block)
		.value("eClay_Block", bl::block_name::eClay_Block)
		.value("eColor_Detector", bl::block_name::eColor_Detector)
		.value("e8_Bit_Adder", bl::block_name::e8_Bit_Adder)
		.value("e16_Bit_Adder", bl::block_name::e16_Bit_Adder)
		.value("eD_Flip", bl::block_name::eD_Flip)
		.value("eMini_HEX_Color_Display",
			bl::block_name::eMini_HEX_Color_Display)
		.value("eHTTP_Transmitter", bl::block_name::eHTTP_Transmitter)
		.value("e_unknown_151_", bl::block_name::e_unknown_151_)
		.value("e_unknown_152_", bl::block_name::e_unknown_152_)
		.value("e_unknown_153_", bl::block_name::e_unknown_153_)
		.value("eStair_Chair", bl::block_name::eStair_Chair)
		.value("eSolid_Chair", bl::block_name::eSolid_Chair)
		.value("eSlab_Chair", bl::block_name::eSlab_Chair)
		.value("eFirework_Module", bl::block_name::eFirework_Module)
		.value("e_Legacy_Keypad", bl::block_name::e_Legacy_Keypad)
		.value("eKeypad", bl::block_name::eKeypad)
		.value("e16_Bit_Shifter_Counter",
			bl::block_name::e16_Bit_Shifter_Counter)
		.value("eIllegal_Piston", bl::block_name::eIllegal_Piston)
		.value(
			"eIllegal_Sticky_Piston", bl::block_name::eIllegal_Sticky_Piston
		)
		.value("e_unknown_163_", bl::block_name::e_unknown_163_)
		.value("e1_Bit_1_16_Demux", bl::block_name::e1_Bit_1_16_Demux)
		.value("e1_Bit_1_8_Demux", bl::block_name::e1_Bit_1_8_Demux)
		.value("e4_Bit_4_1_Mux", bl::block_name::e4_Bit_4_1_Mux)
		.value("e8_Bit_2_1_Mux", bl::block_name::e8_Bit_2_1_Mux)
		.value("e8_Bit_8_1_Mux", bl::block_name::e8_Bit_8_1_Mux)
		.value("e4_Bit_16_1_Mux", bl::block_name::e4_Bit_16_1_Mux)
		.value("e4_Bit_Wifi", bl::block_name::e4_Bit_Wifi)
		.value("ePerfect_TNT", bl::block_name::ePerfect_TNT)
		.value("ePlayer_Detector", bl::block_name::ePlayer_Detector)
		.value("eKill_Module", bl::block_name::eKill_Module)
		.value("e_unknown_174_", bl::block_name::e_unknown_174_)
		.value("eSign_1x2", bl::block_name::eSign_1x2)
		.value("eSign_1x2WATT", bl::block_name::eSign_1x2WATT)
		.value("eSign_1x2WATT_Down", bl::block_name::eSign_1x2WATT_Down)
		.value("eCake", bl::block_name::eCake)
		.value("eComplex_Number_Counter",
			bl::block_name::eComplex_Number_Counter)
		.value("e_unknown_180_", bl::block_name::e_unknown_180_)
		.value("e8_Bit_Synchronous_Randomizer",
			bl::block_name::e8_Bit_Synchronous_Randomizer)
		.value("ePrecise_Synchronous_Randomizer",
			bl::block_name::ePrecise_Synchronous_Randomizer)
		.value("e_unknown_183_", bl::block_name::e_unknown_183_)
		.value("eSlab_Spawn", bl::block_name::eSlab_Spawn)
		.value("eCheckpoint", bl::block_name::eCheckpoint)
		.value("eSlab_Checkpoint", bl::block_name::eSlab_Checkpoint)
		.value("eSpotlight", bl::block_name::eSpotlight)
		.value("eBeam_1x2", bl::block_name::eBeam_1x2)
		.value("eBeam_1x3", bl::block_name::eBeam_1x3)
		.value("eBeam_1x5", bl::block_name::eBeam_1x5)
		.value("eBeam_1x6", bl::block_name::eBeam_1x6)
		.value("eBeam_1x8", bl::block_name::eBeam_1x8)
		.value(
			"eRGB2_Phosphor_Light", bl::block_name::eRGB2_Phosphor_Light
		)
		.value("e8_Bit_Shift_Register",
			bl::block_name::e8_Bit_Shift_Register)
		.value("eSynchronous_Randomizer",
			bl::block_name::eSynchronous_Randomizer)
		.value("ePrecise_Randomizer",
			bl::block_name::ePrecise_Randomizer)
		.finalize();

	py::native_enum<bl::material>(m, "material", "enum.Enum")
		.value("eDefault", bl::material::eDefault)
		.value("eGlass", bl::material::eGlass)
		.value("eDiamond_Plate", bl::material::eDiamond_Plate)
		.value("eFabric", bl::material::eFabric)
		.value("eGrass", bl::material::eGrass)
		.value("eIce", bl::material::eIce)
		.value("eSand", bl::material::eSand)
		.value("eWood", bl::material::eWood)
		.value("eWooden_Planks", bl::material::eWooden_Planks)
		.value("eFoil", bl::material::eFoil)
		.value("eMetal", bl::material::eMetal)
		.value("eBrick", bl::material::eBrick)
		.value("eConcrete", bl::material::eConcrete)
		.value("eCobblestone", bl::material::eCobblestone)
		.value("eMarble", bl::material::eMarble)
		.value("eGranite", bl::material::eGranite)
		.value("eSlate", bl::material::eSlate)
		.value("eCorroded_Metal", bl::material::eCorroded_Metal)
		.value("eForce_Field", bl::material::eForce_Field)
		.value("eAerogel", bl::material::eAerogel)
		.finalize();

	py::native_enum<bl::delay_interval>(m, "delay_interval", "enum.Enum")
		.value("e0_01s", bl::delay_interval::e0_01s)
		.value("e0_05s", bl::delay_interval::e0_05s)
		.value("e0_1s", bl::delay_interval::e0_1s)
		.value("e0_2s", bl::delay_interval::e0_2s)
		.value("e0_5s", bl::delay_interval::e0_5s)
		.value("e1s", bl::delay_interval::e1s)
		.value("e5s", bl::delay_interval::e5s)
		.finalize();

	py::native_enum<bl::timer_interval>(m, "timer_interval", "enum.Enum")
		.value("e0_05s", bl::timer_interval::e0_05s)
		.value("e0_1s", bl::timer_interval::e0_1s)
		.value("e0_2s", bl::timer_interval::e0_2s)
		.value("e0_5s", bl::timer_interval::e0_5s)
		.value("e1s", bl::timer_interval::e1s)
		.value("e2s", bl::timer_interval::e2s)
		.value("e5s", bl::timer_interval::e5s)
		.value("e10s", bl::timer_interval::e10s)
		.value("e30s", bl::timer_interval::e30s)
		.value("e60s", bl::timer_interval::e60s)
		.value("e120s", bl::timer_interval::e120s)
		.value("e300s", bl::timer_interval::e300s)
		.finalize();

	py::native_enum<bl::detection_shape>(m, "detection_shape", "enum.Enum")
		.value("eSphere", bl::detection_shape::eSphere)
		.value("eBox", bl::detection_shape::eBox)
		.value("eCylinder", bl::detection_shape::eCylinder)
		.value("eWedge", bl::detection_shape::eWedge)
		.value("ePyramid", bl::detection_shape::ePyramid)
		.finalize();

	py::classh<bl::vec3>(m, "vec3")
		.def_readwrite("x", &bl::vec3::x)
		.def_readwrite("y", &bl::vec3::y)
		.def_readwrite("z", &bl::vec3::z)
		.def_readwrite("r", &bl::vec3::r)
		.def_readwrite("g", &bl::vec3::g)
		.def_readwrite("b", &bl::vec3::b)
		.def(py::init())
		.def(py::init<bl::vec3 const&>())
		.def(py::init<std::uint8_t, std::uint8_t, std::uint8_t>())
		.def(py::init<
			std::tuple<std::uint8_t, std::uint8_t, std::uint8_t>
		>())
		.def(py::init<std::array<std::uint8_t, 3>>())
		.def(py::init<std::uint8_t>())
		.def(py::init<std::array<char, 4>>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("__pos__", vector_pos<bl::vec3>, py::is_operator())
		.def("__neg__", vector_neg<bl::vec3>, py::is_operator())
		.def("__add__", vector_add<bl::vec3, bl::vec3>,
			py::is_operator())
		.def("__add__", vector_add<bl::vec3, std::uint8_t>,
			py::is_operator())
		.def("__radd__", vector_radd<bl::vec3, std::uint8_t>,
			py::is_operator())
		.def("__sub__", vector_sub<bl::vec3, bl::vec3>,
			py::is_operator())
		.def("__sub__", vector_sub<bl::vec3, std::uint8_t>,
			py::is_operator())
		.def("__rsub__", vector_rsub<bl::vec3, std::uint8_t>,
			py::is_operator())
		.def("__mul__", vector_mul<bl::vec3, bl::vec3>,
			py::is_operator())
		.def("__mul__", vector_mul<bl::vec3, std::uint8_t>,
			py::is_operator())
		.def("__rmul__", vector_rmul<bl::vec3, std::uint8_t>,
			py::is_operator())
		.def("__truediv__", vector_truediv<bl::vec3, bl::vec3>,
			py::is_operator())
		.def("__truediv__", vector_truediv<bl::vec3, std::uint8_t>,
			py::is_operator())
		.def("__rtruediv__", vector_rtruediv<bl::vec3, std::uint8_t>,
			py::is_operator())
		.def("__floordiv__", vector_floordiv<bl::vec3, bl::vec3>,
			py::is_operator())
		.def("__floordiv__", vector_floordiv<bl::vec3, std::uint8_t>,
			py::is_operator())
		.def("__rfloordiv__", vector_rfloordiv<bl::vec3, std::uint8_t>,
			py::is_operator())
		.def("__mod__", vector_mod<bl::vec3, bl::vec3>,
			py::is_operator())
		.def("__mod__", vector_mod<bl::vec3, std::uint8_t>,
			py::is_operator())
		.def("__rmod__", vector_rmod<bl::vec3, std::uint8_t>,
			py::is_operator())
		.def("__iadd__", vector_iadd<bl::vec3, bl::vec3>,
			py::is_operator())
		.def("__iadd__", vector_iadd<bl::vec3, std::uint8_t>,
			py::is_operator())
		.def("__isub__", vector_isub<bl::vec3, bl::vec3>,
			py::is_operator())
		.def("__isub__", vector_isub<bl::vec3, std::uint8_t>,
			py::is_operator())
		.def("__imul__", vector_imul<bl::vec3, bl::vec3>,
			py::is_operator())
		.def("__imul__", vector_imul<bl::vec3, std::uint8_t>,
			py::is_operator())
		.def("__ifloordiv__", vector_ifloordiv<bl::vec3, bl::vec3>,
			py::is_operator())
		.def("__ifloordiv__", vector_ifloordiv<bl::vec3, std::uint8_t>,
			py::is_operator())
		.def("__imod__", vector_imod<bl::vec3, bl::vec3>,
			py::is_operator())
		.def("__imod__", vector_imod<bl::vec3, std::uint8_t>,
			py::is_operator())
		.def("encode", &bl::vec3::encode)
		.def("__repr__", [](bl::vec3 const& v) {
			return std::format(
				"vec3({}, {}, {})", repr(v.x), repr(v.y),
				repr(v.z)
			);
		});

	py::classh<bl::rotation>(m, "rotation")
		.def_readwrite("x", &bl::rotation::x)
		.def_readwrite("y", &bl::rotation::y)
		.def_readwrite("z", &bl::rotation::z)
		.def(py::init())
		.def(py::init<bl::rotation const&>())
		.def(py::init<
			std::uint_least8_t, std::uint_least8_t,
			std::uint_least8_t
		>())
		.def(py::init<std::
				tuple<std::uint_least8_t, std::uint_least8_t,
					std::uint_least8_t>>())
		.def(py::init<std::array<std::uint_least8_t, 3>>())
		.def(py::init<std::uint_least8_t>())
		.def(py::init<char>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("__pos__", vector_pos<bl::rotation>, py::is_operator())
		.def("__neg__", vector_neg<bl::rotation>, py::is_operator())
		.def("__add__", vector_add<bl::rotation, bl::rotation>,
			py::is_operator())
		.def("__sub__", vector_sub<bl::rotation, bl::rotation>,
			py::is_operator())
		.def("__mul__", vector_mul<bl::rotation, bl::rotation>,
			py::is_operator())
		.def("__truediv__", vector_truediv<bl::rotation, bl::rotation>,
			py::is_operator())
		.def("__floordiv__",
			vector_floordiv<bl::rotation, bl::rotation>,
			py::is_operator())
		.def("__mod__", vector_mod<bl::rotation, bl::rotation>,
			py::is_operator())
		.def("__iadd__", vector_iadd<bl::rotation, bl::rotation>,
			py::is_operator())
		.def("__isub__", vector_isub<bl::rotation, bl::rotation>,
			py::is_operator())
		.def("__imul__", vector_imul<bl::rotation, bl::rotation>,
			py::is_operator())
		.def("__ifloordiv__",
			vector_ifloordiv<bl::rotation, bl::rotation>,
			py::is_operator())
		.def("__imod__", vector_imod<bl::rotation, bl::rotation>,
			py::is_operator())
		.def("encode", &bl::rotation::encode)
		.def("__repr__", [](bl::rotation const& v) {
			return std::format(
				"rotation({}, {}, {})", repr(v.x), repr(v.y),
				repr(v.z)
			);
		});

	py::classh<bl::double3>(m, "double3")
		.def_readwrite("x", &bl::double3::x)
		.def_readwrite("y", &bl::double3::y)
		.def_readwrite("z", &bl::double3::z)
		.def_readwrite("r", &bl::double3::r)
		.def_readwrite("g", &bl::double3::g)
		.def_readwrite("b", &bl::double3::b)
		.def(py::init())
		.def(py::init<bl::double3 const&>())
		.def(py::init<double, double, double>())
		.def(py::init<std::tuple<double, double, double>>())
		.def(py::init<std::array<double, 3>>())
		.def(py::init<double>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("__pos__", vector_pos<bl::double3>, py::is_operator())
		.def("__neg__", vector_neg<bl::double3>, py::is_operator())
		.def("__add__", vector_add<bl::double3, bl::double3>,
			py::is_operator())
		.def("__add__", vector_add<bl::double3, double>,
			py::is_operator())
		.def("__radd__", vector_radd<bl::double3, double>,
			py::is_operator())
		.def("__sub__", vector_sub<bl::double3, bl::double3>,
			py::is_operator())
		.def("__sub__", vector_sub<bl::double3, double>,
			py::is_operator())
		.def("__rsub__", vector_rsub<bl::double3, double>,
			py::is_operator())
		.def("__mul__", vector_mul<bl::double3, bl::double3>,
			py::is_operator())
		.def("__mul__", vector_mul<bl::double3, double>,
			py::is_operator())
		.def("__rmul__", vector_rmul<bl::double3, double>,
			py::is_operator())
		.def("__truediv__", vector_truediv<bl::double3, bl::double3>,
			py::is_operator())
		.def("__truediv__", vector_truediv<bl::double3, double>,
			py::is_operator())
		.def("__rtruediv__", vector_rtruediv<bl::double3, double>,
			py::is_operator())
		.def("__floordiv__", vector_floordiv<bl::double3, bl::double3>,
			py::is_operator())
		.def("__floordiv__", vector_floordiv<bl::double3, double>,
			py::is_operator())
		.def("__rfloordiv__", vector_rfloordiv<bl::double3, double>,
			py::is_operator())
		.def("__mod__", vector_mod<bl::double3, bl::double3>,
			py::is_operator())
		.def("__mod__", vector_mod<bl::double3, double>,
			py::is_operator())
		.def("__rmod__", vector_rmod<bl::double3, double>,
			py::is_operator())
		.def("__iadd__", vector_iadd<bl::double3, bl::double3>,
			py::is_operator())
		.def("__iadd__", vector_iadd<bl::double3, double>,
			py::is_operator())
		.def("__isub__", vector_isub<bl::double3, bl::double3>,
			py::is_operator())
		.def("__isub__", vector_isub<bl::double3, double>,
			py::is_operator())
		.def("__imul__", vector_imul<bl::double3, bl::double3>,
			py::is_operator())
		.def("__imul__", vector_imul<bl::double3, double>,
			py::is_operator())
		.def("__itruediv__", vector_itruediv<bl::double3, bl::double3>,
			py::is_operator())
		.def("__itruediv__", vector_itruediv<bl::double3, double>,
			py::is_operator())
		.def("__ifloordiv__",
			vector_ifloordiv<bl::double3, bl::double3>,
			py::is_operator())
		.def("__ifloordiv__", vector_ifloordiv<bl::double3, double>,
			py::is_operator())
		.def("__imod__", vector_imod<bl::double3, bl::double3>,
			py::is_operator())
		.def("__imod__", vector_imod<bl::double3, double>,
			py::is_operator())
		.def("__repr__", [](bl::double3 const& v) {
			return std::format(
				"double3({}, {}, {})", repr(v.x), repr(v.y),
				repr(v.z)
			);
		});

	py::classh<bl::offset3>(m, "offset3")
		.def_readwrite("x", &bl::offset3::x)
		.def_readwrite("y", &bl::offset3::y)
		.def_readwrite("z", &bl::offset3::z)
		.def(py::init())
		.def(py::init<bl::offset3 const&>())
		.def(py::init<
			std::int_least16_t, std::int_least16_t,
			std::int_least16_t
		>())
		.def(py::init<std::
				tuple<std::int_least16_t, std::int_least16_t,
					std::int_least16_t>>())
		.def(py::init<std::array<std::int_least16_t, 3>>())
		.def(py::init<std::int_least16_t>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("__pos__", vector_pos<bl::offset3>, py::is_operator())
		.def("__neg__", vector_neg<bl::offset3>, py::is_operator())
		.def("__add__", vector_add<bl::offset3, bl::offset3>,
			py::is_operator())
		.def("__add__", vector_add<bl::offset3, std::int_least16_t>,
			py::is_operator())
		.def("__radd__", vector_radd<bl::offset3, std::int_least16_t>,
			py::is_operator())
		.def("__sub__", vector_sub<bl::offset3, bl::offset3>,
			py::is_operator())
		.def("__sub__", vector_sub<bl::offset3, std::int_least16_t>,
			py::is_operator())
		.def("__rsub__", vector_rsub<bl::offset3, std::int_least16_t>,
			py::is_operator())
		.def("__mul__", vector_mul<bl::offset3, bl::offset3>,
			py::is_operator())
		.def("__mul__", vector_mul<bl::offset3, std::int_least16_t>,
			py::is_operator())
		.def("__rmul__", vector_rmul<bl::offset3, std::int_least16_t>,
			py::is_operator())
		.def("__truediv__", vector_truediv<bl::offset3, bl::offset3>,
			py::is_operator())
		.def("__truediv__",
			vector_truediv<bl::offset3, std::int_least16_t>,
			py::is_operator())
		.def("__rtruediv__",
			vector_rtruediv<bl::offset3, std::int_least16_t>,
			py::is_operator())
		.def("__floordiv__", vector_floordiv<bl::offset3, bl::offset3>,
			py::is_operator())
		.def("__floordiv__",
			vector_floordiv<bl::offset3, std::int_least16_t>,
			py::is_operator())
		.def("__rfloordiv__",
			vector_rfloordiv<bl::offset3, std::int_least16_t>,
			py::is_operator())
		.def("__mod__", vector_mod<bl::offset3, bl::offset3>,
			py::is_operator())
		.def("__mod__", vector_mod<bl::offset3, std::int_least16_t>,
			py::is_operator())
		.def("__rmod__", vector_rmod<bl::offset3, std::int_least16_t>,
			py::is_operator())
		.def("__iadd__", vector_iadd<bl::offset3, bl::offset3>,
			py::is_operator())
		.def("__iadd__", vector_iadd<bl::offset3, std::int_least16_t>,
			py::is_operator())
		.def("__isub__", vector_isub<bl::offset3, bl::offset3>,
			py::is_operator())
		.def("__isub__", vector_isub<bl::offset3, std::int_least16_t>,
			py::is_operator())
		.def("__imul__", vector_imul<bl::offset3, bl::offset3>,
			py::is_operator())
		.def("__imul__", vector_imul<bl::offset3, std::int_least16_t>,
			py::is_operator())
		.def("__ifloordiv__",
			vector_ifloordiv<bl::offset3, bl::offset3>,
			py::is_operator())
		.def("__ifloordiv__",
			vector_ifloordiv<bl::offset3, std::int_least16_t>,
			py::is_operator())
		.def("__imod__", vector_imod<bl::offset3, bl::offset3>,
			py::is_operator())
		.def("__imod__", vector_imod<bl::offset3, std::int_least16_t>,
			py::is_operator())
		.def("__repr__", [](bl::offset3 const& v) {
			return std::format(
				"offset3({}, {}, {})", repr(v.x), repr(v.y),
				repr(v.z)
			);
		});

	py::classh<bl::block_name_traits>(m, "block_name_traits")
		.def(py::init<bl::block_name>())
		.def(py::init<bl::block_name const&>())
		.def_readonly("name", &bl::block_name_traits::name)
		.def_readonly("encoded", &bl::block_name_traits::encoded)
		.def_readonly("id", &bl::block_name_traits::id)
		.def_readonly("off", &bl::block_name_traits::off)
		.def_readonly("component", &bl::block_name_traits::component)
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("__repr__", [](bl::block_name_traits const& v) {
			return std::format(
				"block_name_traits(name={}, encoded={}, id={}, "
				"component={})",
				repr(v.name), repr(v.encoded), repr(v.id),
				repr(v.component)
			);
		});

	py::classh<bl::material_traits>(m, "material_traits")
		.def(py::init<bl::material>())
		.def(py::init<bl::material_traits const&>())
		.def_readonly("name", &bl::material_traits::name)
		.def_readonly("encoded", &bl::material_traits::encoded)
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("__repr__", [](bl::material_traits const& v) {
			return std::format(
				"material_traits(name={}, encoded={})",
				repr(v.name), repr(v.encoded)
			);
		});

	py::classh<bl::delay_interval_traits>(m, "delay_interval_traits")
		.def(py::init<bl::delay_interval>())
		.def(py::init<bl::delay_interval_traits const&>())
		.def_readonly("name", &bl::delay_interval_traits::name)
		.def_readonly("encoded", &bl::delay_interval_traits::encoded)
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("__repr__", [](bl::delay_interval_traits const& v) {
			return std::format(
				"delay_interval_traits(name={}, encoded={})",
				repr(v.name), repr(v.encoded)
			);
		});

	py::classh<bl::timer_interval_traits>(m, "timer_interval_traits")
		.def(py::init<bl::timer_interval>())
		.def(py::init<bl::timer_interval_traits const&>())
		.def_readonly("name", &bl::timer_interval_traits::name)
		.def_readonly("encoded", &bl::timer_interval_traits::encoded)
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("__repr__", [](bl::timer_interval_traits const& v) {
			return std::format(
				"timer_interval_traits(name={}, encoded={})",
				repr(v.name), repr(v.encoded)
			);
		});

	py::classh<bl::detection_shape_traits>(m, "detection_shape_traits")
		.def(py::init<bl::detection_shape>())
		.def(py::init<bl::detection_shape_traits const&>())
		.def_readonly("name", &bl::detection_shape_traits::name)
		.def_readonly("encoded", &bl::detection_shape_traits::encoded)
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("__repr__", [](bl::detection_shape_traits const& v) {
			return std::format(
				"detection_shape_traits(name={}, encoded={})",
				repr(v.name), repr(v.encoded)
			);
		});

	py::classh<bl::delay_cfg>(m, "delay_cfg")
		.def_readwrite("interval", &bl::delay_cfg::interval)
		.def(py::init())
		.def(py::init<bl::delay_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("to_value", &bl::delay_cfg::to_value)
		.def("__repr__", [](bl::delay_cfg const& v) {
			return std::format(
				"delay_cfg(interval={})", repr(v.interval)
			);
		});

	py::classh<bl::timer_cfg>(m, "timer_cfg")
		.def_readwrite("interval", &bl::timer_cfg::interval)
		.def(py::init())
		.def(py::init<bl::timer_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("to_value", &bl::timer_cfg::to_value)
		.def("__repr__", [](bl::timer_cfg const& v) {
			return std::format(
				"timer_cfg(interval={})", repr(v.interval)
			);
		});

	py::classh<bl::legacy_kill_module_cfg>(m, "legacy_kill_module_cfg")
		.def_readwrite(
			"show_range", &bl::legacy_kill_module_cfg::show_range
		)
		.def_readwrite("damage", &bl::legacy_kill_module_cfg::damage)
		.def_readwrite("range", &bl::legacy_kill_module_cfg::range)
		.def(py::init())
		.def(py::init<bl::legacy_kill_module_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("to_value", &bl::legacy_kill_module_cfg::to_value)
		.def("__repr__", [](bl::legacy_kill_module_cfg const& v) {
			return std::format(
				"legacy_kill_module_cfg(show_range={}, "
				"damage={}, range={})",
				repr(v.show_range), repr(v.damage),
				repr(v.range)
			);
		});

	py::classh<bl::dip_switches_cfg>(m, "dip_switches_cfg")
		.def_readwrite("val", &bl::dip_switches_cfg::val)
		.def(py::init())
		.def(py::init<bl::dip_switches_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("to_value", &bl::dip_switches_cfg::to_value)
		.def("__repr__", [](bl::dip_switches_cfg const& v) {
			return std::format(
				"dip_switches_cfg(val={})", repr(v.val)
			);
		});

	py::classh<bl::eeprom_cfg>(m, "eeprom_cfg")
		.def_readwrite("mem", &bl::eeprom_cfg::mem)
		.def(py::init())
		.def(py::init<bl::eeprom_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("to_value", &bl::eeprom_cfg::to_value)
		.def("__repr__", [](bl::eeprom_cfg const& v) {
			return std::format("eeprom_cfg(mem={})", repr(v.mem));
		});

	py::classh<bl::block_placer_cfg>(m, "block_placer_cfg")
		.def_readwrite("name", &bl::block_placer_cfg::name)
		.def_readwrite("rot", &bl::block_placer_cfg::rot)
		.def(py::init())
		.def(py::init<bl::block_placer_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("to_value", &bl::block_placer_cfg::to_value)
		.def("__repr__", [](bl::block_placer_cfg const& v) {
			return std::format(
				"block_placer_cfg(name={}, rot={})",
				repr(v.name), repr(v.rot)
			);
		});

	py::classh<bl::tnt_activator_cfg>(m, "tnt_activator_cfg")
		.def_readwrite("show_range", &bl::tnt_activator_cfg::show_range)
		.def_readwrite("range", &bl::tnt_activator_cfg::range)
		.def(py::init())
		.def(py::init<bl::tnt_activator_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("to_value", &bl::tnt_activator_cfg::to_value)
		.def("__repr__", [](bl::tnt_activator_cfg const& v) {
			return std::format(
				"tnt_activator_cfg(show_range={}, range={})",
				repr(v.show_range), repr(v.range)
			);
		});

	py::classh<bl::eeprom16_cfg>(m, "eeprom16_cfg")
		.def_readwrite("mem", &bl::eeprom16_cfg::mem)
		.def(py::init())
		.def(py::init<bl::eeprom16_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("to_value", &bl::eeprom16_cfg::to_value)
		.def("__repr__", [](bl::eeprom16_cfg const& v) {
			return std::format("eeprom16_cfg(mem={})", repr(v.mem));
		});

	py::classh<bl::speaker_cfg>(m, "speaker_cfg")
		.def_readwrite("looped", &bl::speaker_cfg::looped)
		.def_readwrite("sound_id", &bl::speaker_cfg::sound_id)
		.def_readwrite("vol", &bl::speaker_cfg::vol)
		.def_readwrite("pitch", &bl::speaker_cfg::pitch)
		.def(py::init())
		.def(py::init<bl::speaker_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("to_value", &bl::speaker_cfg::to_value)
		.def("__repr__", [](bl::speaker_cfg const& v) {
			return std::format(
				"speaker_cfg(looped={}, sound_id={}, vol={}, "
				"pitch={})",
				repr(v.looped), repr(v.sound_id), repr(v.vol),
				repr(v.pitch)
			);
		});

	py::classh<bl::teleport_module_cfg>(m, "teleport_module_cfg")
		.def_readwrite(
			"show_range", &bl::teleport_module_cfg::show_range
		)
		.def_readwrite("tp_offset", &bl::teleport_module_cfg::tp_offset)
		.def_readwrite("range", &bl::teleport_module_cfg::range)
		.def(py::init())
		.def(py::init<bl::teleport_module_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("to_value", &bl::teleport_module_cfg::to_value)
		.def("__repr__", [](bl::teleport_module_cfg const& v) {
			return std::format(
				"teleport_module_cfg(show_range={}, "
				"tp_offset={}, range={})",
				repr(v.show_range), repr(v.tp_offset),
				repr(v.range)
			);
		});

	py::classh<bl::legacy_player_detector_cfg>(
		m, "legacy_player_detector_cfg"
	)
		.def_readwrite(
			"show_range",
			&bl::legacy_player_detector_cfg::show_range
		)
		.def_readwrite(
			"activation_perm",
			&bl::legacy_player_detector_cfg::activation_perm
		)
		.def_readwrite("range", &bl::legacy_player_detector_cfg::range)
		.def(py::init())
		.def(py::init<bl::legacy_player_detector_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("to_value", &bl::legacy_player_detector_cfg::to_value)
		.def("__repr__", [](bl::legacy_player_detector_cfg const& v) {
			return std::format(
				"legacy_player_detector_cfg(show_range={}, "
				"activation_perm={}, range={})",
				repr(v.show_range), repr(v.activation_perm),
				repr(v.range)
			);
		});

	py::classh<bl::http_transmitter_cfg>(m, "http_transmitter_cfg")
		.def_readwrite(
			"get_requests", &bl::http_transmitter_cfg::get_requests
		)
		.def_readwrite(
			"get_interval", &bl::http_transmitter_cfg::get_interval
		)
		.def_readwrite("headers", &bl::http_transmitter_cfg::headers)
		.def_readwrite("url", &bl::http_transmitter_cfg::url)
		.def(py::init())
		.def(py::init<bl::http_transmitter_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("to_value", &bl::http_transmitter_cfg::to_value)
		.def("__repr__", [](bl::http_transmitter_cfg const& v) {
			return std::format(
				"http_transmitter_cfg(get_requests={}, "
				"get_interval={}, headers={}, url={})",
				repr(v.get_requests), repr(v.get_interval),
				repr(v.headers), repr(v.url)
			);
		});

	py::classh<bl::legacy_keypad_cfg>(m, "legacy_keypad_cfg")
		.def_readwrite(
			"unlock_on_enter_key",
			&bl::legacy_keypad_cfg::unlock_on_enter_key
		)
		.def_readwrite(
			"unlocked_time", &bl::legacy_keypad_cfg::unlocked_time
		)
		.def_readwrite(
			"code_digits", &bl::legacy_keypad_cfg::code_digits
		)
		.def_readwrite(
			"show_key_press", &bl::legacy_keypad_cfg::show_key_press
		)
		.def_readwrite(
			"button_hold_time",
			&bl::legacy_keypad_cfg::button_hold_time
		)
		.def(py::init())
		.def(py::init<bl::legacy_keypad_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("to_value", &bl::legacy_keypad_cfg::to_value)
		.def("__repr__", [](bl::legacy_keypad_cfg const& v) {
			return std::format(
				"legacy_keypad_cfg(unlock_on_enter_key={}, "
				"unlocked_time={}, code_digits={}, "
				"show_key_press={}, button_hold_time={})",
				repr(v.unlock_on_enter_key),
				repr(v.unlocked_time), repr(v.code_digits),
				repr(v.show_key_press), repr(v.button_hold_time)
			);
		});

	py::classh<bl::precise_randomizer_cfg>(m, "precise_randomizer_cfg")
		.def_readwrite(
			"right_percentage",
			&bl::precise_randomizer_cfg::right_percentage
		)
		.def(py::init())
		.def(py::init<bl::precise_randomizer_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("to_value", &bl::precise_randomizer_cfg::to_value)
		.def("__repr__", [](bl::precise_randomizer_cfg const& v) {
			return std::format(
				"precise_randomizer_cfg(right_percentage={})",
				repr(v.right_percentage)
			);
		});

	py::classh<bl::buzzer_cfg>(m, "buzzer_cfg")
		.def_readwrite("pitch", &bl::buzzer_cfg::pitch)
		.def(py::init())
		.def(py::init<bl::buzzer_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("to_value", &bl::buzzer_cfg::to_value)
		.def("__repr__", [](bl::buzzer_cfg const& v) {
			return std::format(
				"buzzer_cfg(pitch={})", repr(v.pitch)
			);
		});

	py::classh<bl::cake_cfg>(m, "cake_cfg")
		.def_readwrite("val", &bl::cake_cfg::val)
		.def(py::init())
		.def(py::init<bl::cake_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("to_value", &bl::cake_cfg::to_value)
		.def("__repr__", [](bl::cake_cfg const& v) {
			return std::format("cake_cfg(val={})", repr(v.val));
		});

	py::classh<bl::kill_module_cfg>(m, "kill_module_cfg")
		.def_readwrite(
			"show_detection_boundaries",
			&bl::kill_module_cfg::show_detection_boundaries
		)
		.def_readwrite(
			"kill_when_touched",
			&bl::kill_module_cfg::kill_when_touched
		)
		.def_readwrite("damage", &bl::kill_module_cfg::damage)
		.def_readwrite(
			"detection_size", &bl::kill_module_cfg::detection_size
		)
		.def_readwrite(
			"detect_shape", &bl::kill_module_cfg::detect_shape
		)
		.def_readwrite(
			"shape_orientation",
			&bl::kill_module_cfg::shape_orientation
		)
		.def_readwrite(
			"shape_offset", &bl::kill_module_cfg::shape_offset
		)
		.def(py::init())
		.def(py::init<bl::kill_module_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("to_value", &bl::kill_module_cfg::to_value)
		.def("__repr__", [](bl::kill_module_cfg const& v) {
			return std::format(
				"kill_module_cfg(show_detection_boundaries={}, "
				"kill_when_touched={}, damage={}, "
				"detection_size={}, detect_shape={}, "
				"shape_orientation={}, shape_offset={})",
				repr(v.show_detection_boundaries),
				repr(v.kill_when_touched), repr(v.damage),
				repr(v.detection_size), repr(v.detect_shape),
				repr(v.shape_orientation), repr(v.shape_offset)
			);
		});

	py::classh<bl::player_detector_cfg>(m, "player_detector_cfg")
		.def_readwrite(
			"show_detection_boundaries",
			&bl::player_detector_cfg::show_detection_boundaries
		)
		.def_readwrite(
			"activation_sel",
			&bl::player_detector_cfg::activation_sel
		)
		.def_readwrite(
			"detection_size",
			&bl::player_detector_cfg::detection_size
		)
		.def_readwrite(
			"detect_shape", &bl::player_detector_cfg::detect_shape
		)
		.def_readwrite(
			"shape_orientation",
			&bl::player_detector_cfg::shape_orientation
		)
		.def_readwrite(
			"shape_offset", &bl::player_detector_cfg::shape_offset
		)
		.def(py::init())
		.def(py::init<bl::player_detector_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("to_value", &bl::player_detector_cfg::to_value)
		.def("__repr__", [](bl::player_detector_cfg const& v) {
			return std::format(
				"player_detector_cfg(show_detection_boundaries="
				"{}, activation_sel={}, detection_size={}, "
				"detect_shape={}, shape_orientation={}, "
				"shape_offset={})",
				repr(v.show_detection_boundaries),
				repr(v.activation_sel), repr(v.detection_size),
				repr(v.detect_shape), repr(v.shape_orientation),
				repr(v.shape_offset)
			);
		});

	py::classh<bl::keypad_cfg>(m, "keypad_cfg")
		.def_readwrite(
			"unlock_on_enter_key",
			&bl::keypad_cfg::unlock_on_enter_key
		)
		.def_readwrite("unlocked_time", &bl::keypad_cfg::unlocked_time)
		.def_readwrite("code_digits", &bl::keypad_cfg::code_digits)
		.def_readwrite(
			"show_key_press", &bl::keypad_cfg::show_key_press
		)
		.def_readwrite(
			"button_hold_time", &bl::keypad_cfg::button_hold_time
		)
		.def(py::init())
		.def(py::init<bl::keypad_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("to_value", &bl::keypad_cfg::to_value)
		.def("__repr__", [](bl::keypad_cfg const& v) {
			return std::format(
				"keypad_cfg(unlock_on_enter_key={}, "
				"unlocked_time={}, code_digits={}, "
				"show_key_press={}, button_hold_time={})",
				repr(v.unlock_on_enter_key),
				repr(v.unlocked_time), repr(v.code_digits),
				repr(v.show_key_press), repr(v.button_hold_time)
			);
		});

	py::classh<bl::block>(m, "block")
		.def_readwrite("value", &bl::block::value)
		.def_readwrite("name", &bl::block::name)
		.def_readwrite("mat", &bl::block::mat)
		.def_readwrite("pos", &bl::block::pos)
		.def_readwrite("color", &bl::block::color)
		.def_readwrite("rot", &bl::block::rot)
		.def_readwrite("activated", &bl::block::activated)
		.def(py::init())
		.def(py::init<bl::block const&>())
		.def(py::init<
			     std::string const&, bl::block_name, bl::material,
			     bl::vec3, bl::vec3, bl::rotation, bool
		     >(),
			"value"_a = "", "name"_a = bl::block_name(),
			"mat"_a = bl::material::eDefault, "pos"_a = bl::vec3(),
			"color"_a = bl::vec3(255), "rot"_a = bl::rotation(),
			"activated"_a = false)
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("__repr__", [](bl::block const& v) {
			return std::format(
				"block(value={}, name={}, mat={}, pos={}, "
				"color={}, rot={}, activated={})",
				repr(v.value), repr(v.name), repr(v.mat),
				repr(v.pos), repr(v.color), repr(v.rot),
				repr(v.activated)
			);
		});

	py::classh<bl::unique_id>(m, "unique_id")
		.def(py::init())
		.def(py::init<bl::unique_id const&>())
		.def_static("create", &bl::unique_id::create)
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def(py::self < py::self)
		.def(py::self <= py::self)
		.def(py::self > py::self)
		.def(py::self >= py::self)
		.def("__repr__", [](bl::unique_id const& v) {
			return "unique_id()";
		});

	py::classh<bl::block_wire>(m, "block_wire")
		.def_readwrite("from_blk", &bl::block_wire::from_blk)
		.def_readwrite("to_blk", &bl::block_wire::to_blk)
		.def_readwrite("from_con", &bl::block_wire::from_con)
		.def_readwrite("to_con", &bl::block_wire::to_con)
		.def(py::init())
		.def(py::init<bl::block_wire const&>())
		.def(py::init<bl::unique_id, bl::unique_id, char, char>(),
			"from_blk"_a = bl::unique_id(),
			"to_blk"_a = bl::unique_id(), "from_con"_a = 0,
			"to_con"_a = 0)
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("__repr__", [](bl::block_wire const& v) {
			return std::format(
				"block_wire(from_blk={}, to_blk={}, "
				"from_con={}, to_con={})",
				repr(v.from_blk), repr(v.to_blk),
				repr(v.from_con), repr(v.to_con)
			);
		});

	py::classh<bl::emplacement>(m, "emplacement")
		.def_readwrite("blks", &bl::emplacement::blks)
		.def_readwrite("wires", &bl::emplacement::wires)
		.def(py::init())
		.def(py::init<bl::emplacement const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def(py::self != py::self)
		.def("place",
			py::overload_cast<bl::block const&>(&bl::emplacement::
					place))
		.def("connect",
			py::overload_cast<bl::block_wire const&>(&bl::
					emplacement::connect))
		.def("remove", &bl::emplacement::remove)
		.def("disconnect", &bl::emplacement::disconnect)
		.def("clear", &bl::emplacement::clear)
		.def("save", &bl::emplacement::save)
		// GCC doesn't like `py::overload_cast` in this specific place
		// for some reason.
		.def("merge",
			static_cast<void (bl::emplacement::*)(bl::
					emplacement&)>(&bl::emplacement::merge))
		.def("synth", &bl::emplacement::synth,
			py::call_guard<py::gil_scoped_release>(), "cmd"_a,
			"read_stdout"_a
			= std::function<void(std::string_view)>(),
			"read_stderr"_a
			= std::function<void(std::string_view)>(),
			"fsm"_a = true, "share"_a = true, py::pos_only())
		.def("voxelize",
			[](bl::emplacement& v, bl::double3 a, bl::double3 b,
				bl::double3 c,
				std::function<void(
					bl::vec3 const&, bl::double3 const&
				)>
					fn) { v.voxelize(a, b, c, fn); })
		.def("__repr__", [](bl::emplacement const& v) {
			return std::format(
				"emplacement(blks={}, wires={})", repr(v.blks),
				repr(v.wires)
			);
		});

	py::classh<bl::selection>(m, "selection")
		.def_property(
			"e",
			[](bl::selection& v) -> bl::emplacement& {
				return v.e;
			},
			[](bl::selection& v, bl::emplacement& e) { v.e = e; }
		)
		.def_readwrite("blks", &bl::selection::blks)
		.def(py::init<bl::selection const&>())
		.def(py::init<bl::emplacement&>(), py::keep_alive<1, 2>())
		.def(py::init<
			     bl::emplacement&, std::vector<bl::unique_id> const&
		     >(),
			py::keep_alive<1, 2>())
		.def("select",
			[](bl::selection const& v,
				std::function<bool(bl::block const&)> pred) {
				return v.select(pred);
			})
		.def("transform",
			[](bl::selection const& v,
				std::function<void(bl::block&)> fn) {
				v.transform(fn);
			})
		.def("basic_region", &bl::selection::basic_region)
		.def("basic_center", &bl::selection::basic_center)
		.def("basic_bounds", &bl::selection::basic_bounds)
		.def("inclusive_region", &bl::selection::inclusive_region)
		.def("exclusive_region", &bl::selection::exclusive_region)
		.def("center", &bl::selection::center)
		.def("bounds", &bl::selection::bounds)
		.def("clear", &bl::selection::clear)
		.def("move", &bl::selection::move)
		.def("rotate", &bl::selection::rotate, "o"_a,
			"a"_a = bl::vec3(), "b"_a = bl::vec3(255),
			py::pos_only())
		.def("basic_pack", &bl::selection::basic_pack,
			"a"_a = bl::vec3(), "b"_a = bl::vec3(255),
			py::pos_only())
		.def("__repr__", [](bl::selection const& v) {
			return std::format(
				"selection(e={}, blks={})", repr(v.e),
				repr(v.blks)
			);
		});

	m.def("traits", py::overload_cast<bl::block_name>(bl::traits));
	m.def("traits", py::overload_cast<bl::material>(bl::traits));
	m.def("traits", py::overload_cast<bl::delay_interval>(bl::traits));
	m.def("traits", py::overload_cast<bl::timer_interval>(bl::traits));
	m.def("traits", py::overload_cast<bl::detection_shape>(bl::traits));
	m.def("decode_block_name", bl::decode_block_name);
	m.def("block_name_from_block_id", bl::block_name_from_block_id);
	m.def("decode_material", bl::decode_material);
	m.def("decode_delay_interval", bl::decode_delay_interval);
	m.def("decode_timer_interval", bl::decode_timer_interval);
	m.def("decode_detection_shape", bl::decode_detection_shape);
	m.def("encode_world_id", bl::encode_world_id);
	m.def("decode_world_id", bl::decode_world_id);
	m.def("encode_units", bl::encode_units);
	m.def("decode_units", bl::decode_units);
	m.def("encode62", bl::encode62);
	m.def("encode_bl64", bl::encode_bl64);
	m.def("encode_bl71", bl::encode_bl71);
	m.def("encode_bl75", bl::encode_bl75);
	m.def("encode_bl82", bl::encode_bl82);
	m.def("decode62", bl::decode62);
	m.def("decode_bl64", bl::decode_bl64);
	m.def("decode_bl71", bl::decode_bl71);
	m.def("decode_bl75", bl::decode_bl75);
	m.def("decode_bl82", bl::decode_bl82);
	m.def("rotate", bl::rotate);

	auto con{m.def_submodule("con")};

	auto eAND_Gate{con.def_submodule("eAND_Gate")};
	eAND_Gate.attr("a") = bl::con::eAND_Gate::a;
	eAND_Gate.attr("b") = bl::con::eAND_Gate::b;
	eAND_Gate.attr("q") = bl::con::eAND_Gate::q;

	auto eNAND_Gate{con.def_submodule("eNAND_Gate")};
	eNAND_Gate.attr("a") = bl::con::eNAND_Gate::a;
	eNAND_Gate.attr("b") = bl::con::eNAND_Gate::b;
	eNAND_Gate.attr("q") = bl::con::eNAND_Gate::q;

	auto eNOR_Gate{con.def_submodule("eNOR_Gate")};
	eNOR_Gate.attr("a") = bl::con::eNOR_Gate::a;
	eNOR_Gate.attr("b") = bl::con::eNOR_Gate::b;
	eNOR_Gate.attr("q") = bl::con::eNOR_Gate::q;

	auto eNOT_Gate{con.def_submodule("eNOT_Gate")};
	eNOT_Gate.attr("a") = bl::con::eNOT_Gate::a;
	eNOT_Gate.attr("q") = bl::con::eNOT_Gate::q;

	auto eOR_Gate{con.def_submodule("eOR_Gate")};
	eOR_Gate.attr("a") = bl::con::eOR_Gate::a;
	eOR_Gate.attr("b") = bl::con::eOR_Gate::b;
	eOR_Gate.attr("q") = bl::con::eOR_Gate::q;

	auto eSplitter{con.def_submodule("eSplitter")};
	eSplitter.attr("a") = bl::con::eSplitter::a;
	eSplitter.attr("q") = bl::con::eSplitter::q;
	eSplitter.attr("r") = bl::con::eSplitter::r;

	auto eXNOR_Gate{con.def_submodule("eXNOR_Gate")};
	eXNOR_Gate.attr("a") = bl::con::eXNOR_Gate::a;
	eXNOR_Gate.attr("b") = bl::con::eXNOR_Gate::b;
	eXNOR_Gate.attr("q") = bl::con::eXNOR_Gate::q;

	auto eXOR_Gate{con.def_submodule("eXOR_Gate")};
	eXOR_Gate.attr("a") = bl::con::eXOR_Gate::a;
	eXOR_Gate.attr("b") = bl::con::eXOR_Gate::b;
	eXOR_Gate.attr("q") = bl::con::eXOR_Gate::q;

	auto eCounter{con.def_submodule("eCounter")};
	eCounter.attr("q") = bl::con::eCounter::q;
	eCounter.attr("inc_out") = bl::con::eCounter::inc_out;
	eCounter.attr("dec_out") = bl::con::eCounter::dec_out;
	eCounter.attr("inc_in") = bl::con::eCounter::inc_in;
	eCounter.attr("dec_in") = bl::con::eCounter::dec_in;
	eCounter.attr("reset") = bl::con::eCounter::reset;

	auto e8_Bit_Shifter_Counter{
		con.def_submodule("e8_Bit_Shifter_Counter")
	};
	e8_Bit_Shifter_Counter.attr("q") = bl::con::e8_Bit_Shifter_Counter::q;
	e8_Bit_Shifter_Counter.attr("left")
		= bl::con::e8_Bit_Shifter_Counter::left;
	e8_Bit_Shifter_Counter.attr("reset")
		= bl::con::e8_Bit_Shifter_Counter::reset;
	e8_Bit_Shifter_Counter.attr("output")
		= bl::con::e8_Bit_Shifter_Counter::output;
	e8_Bit_Shifter_Counter.attr("right")
		= bl::con::e8_Bit_Shifter_Counter::right;
}
