#include "bl.hpp"

#ifndef BL_SYNTH
	#include <stdexcept>

void bl::emplacement::synth(
	std::vector<std::string> const&, std::function<void(std::string_view)>,
	std::function<void(std::string_view)>, bool, bool
) {
	throw std::logic_error("please enable the BL_SYNTH CMake option");
}
#else
	#ifdef _WIN32
		#define NOMINMAX
		#include <windows.h>
	#else
		#include <unistd.h>
	#endif

	#include "detail.hpp"
	#include <filesystem>
	#include <format>
	#include <fstream>
	#include <picojson.h>
	#include <process.hpp>
	#include <ranges>
	#include <semaphore>
	#include <stdexcept>

inline constexpr std::string_view techmap{
	#include <techmap.v.out>
};

inline constexpr std::string_view memmap{
	#include <memmap.lib.out>
};

// The JSON netlist produced by Yosys represents connections between cells using
// intermediate "signal bits":
//
// ```json
// "cells": {
//   "foo": {
//     "connections": {
//       "Y": [42, 37]
//     }
//   },
//   "bar": {
//     "connections": {
//       "A": [42, 37]
//     }
//   }
// }
// ```
//
// In the above example, 42 and 37 are signal bits. They are represented as
// `std::int64_t`s in the code. The JSON netlist represents constant inputs to
// cells as strings:
//
// ```json
// "A": ["1", "0", "1", "1", "x", "x", "z", "0"]
// ```
//
// In the code, these special signal bits are represented by the special `lit0`,
// `lit1`, `litx`, and `litz` constants.

inline constexpr std::int64_t lit0{-1};
inline constexpr std::int64_t lit1{-2};
inline constexpr std::int64_t litx{-3};
inline constexpr std::int64_t litz{-4};

using val_t = picojson::value;

// Create empty temporary file and return its path.
static std::string tmpname() {
	auto dir{std::filesystem::temp_directory_path()};
	#ifdef _WIN32
	std::array<CHAR, MAX_PATH> buf{};
	if (GetTempFileNameA(dir.string().c_str(), "tmp", 0, buf.data()) == 0) {
		throw std::runtime_error("GetTempFileNameA() failed");
	}

	return buf.data();
	#else
	auto tmpl{(dir / "tmpXXXXXX").string()};
	int fd{mkstemp(tmpl.data())};
	if (fd == -1) { throw std::runtime_error("mkstemp() failed"); }
	close(fd);
	return tmpl;
	#endif
}

// Temporary file.
class tmpfstream: public std::fstream {
private:
	tmpfstream(std::string_view n): std::fstream(std::string(n)), name{n} {}

public:
	std::string name{};
	tmpfstream(): tmpfstream(tmpname()) {}
	~tmpfstream() noexcept { std::remove(this->name.c_str()); }
};

class cell_mapping {
public:
	bl::block_name name{};
	// Map Yosys cell ports to in-game connectors.
	std::unordered_map<std::string, std::string> portmap{};
};

// Represents a connector on a block.
class pin_t {
public:
	bl::unique_id blk{};
	char con{};
};

// Represents a signal bit.
class sigbit_t {
public:
	pin_t driver{};
	std::vector<pin_t> sinks{};
};

// Main class for doing the synthesis.
class synthesizer {
private:
	std::unordered_map<std::int64_t, sigbit_t> sigbits{};
	bl::emplacement* e{};
	// `counter` is used to generate the positions of the LEDs and signs.
	std::size_t counter{};

	void handle_cell(val_t const& cell);

	void handle_port_slice(
		std::span<std::int64_t const> bits, std::string_view name,
		bool single, std::size_t i, bool dir
	);

public:
	synthesizer(bl::emplacement* e, val_t const& json);
};

// Map Yosys cells to in-game logic components.
// clang-format off
static std::unordered_map<std::string, cell_mapping> cellmap{
{"BL_eAND_Gate", {bl::block_name::eAND_Gate, {{"a", "1"}, {"b", "2"}, {"q", "3"}}}},
{"BL_eNAND_Gate", {bl::block_name::eNAND_Gate, {{"a", "1"}, {"b", "2"}, {"q", "3"}}}},
{"BL_eNOR_Gate", {bl::block_name::eNOR_Gate, {{"a", "1"}, {"b", "2"}, {"q", "3"}}}},
{"BL_eNOT_Gate", {bl::block_name::eNOT_Gate, {{"a", "1"}, {"q", "2"}}}},
{"BL_eOR_Gate", {bl::block_name::eOR_Gate, {{"a", "1"}, {"b", "2"}, {"q", "3"}}}},
{"BL_eXNOR_Gate", {bl::block_name::eXNOR_Gate, {{"a", "1"}, {"b", "2"}, {"q", "3"}}}},
{"BL_eXOR_Gate", {bl::block_name::eXOR_Gate, {{"a", "1"}, {"b", "2"}, {"q", "3"}}}},
{"BL_e8_Bit_AND_Gate", {bl::block_name::e8_Bit_AND_Gate, {{"a", "12436587"}, {"q", "9"}}}},
{"BL_e8_Bit_OR_Gate", {bl::block_name::e8_Bit_OR_Gate, {{"a", "12436587"}, {"q", "9"}}}},
{"BL_e8_Bit_XNOR_Gate", {bl::block_name::e8_Bit_XNOR_Gate, {{"a", "12436587"}, {"q", "9"}}}},
{"BL_e8_Bit_XOR_Gate", {bl::block_name::e8_Bit_XOR_Gate, {{"a", "12436587"}, {"q", "9"}}}},
{"BL_e8_Bit_NOR_Gate", {bl::block_name::e8_Bit_NOR_Gate, {{"a", "12436587"}, {"q", "9"}}}},
{"BL_e8_Bit_Buffer", {bl::block_name::e8_Bit_Buffer, {{"a", "a9876543"}, {"en", "1"}, {"inv", "2"}, {"q", "ihgfedcb"}}}},
{"BL_e8_Bit_2_1_Mux", {bl::block_name::e8_Bit_2_1_Mux, {{"a", "12345678"}, {"b", "9abcdefg"}, {"sel", "}"}, {"q", "hijklmno"}}}},
{"BL_eFull_Adder", {bl::block_name::eFull_Adder, {{"a", "2"}, {"b", "1"}, {"cin", "4"}, {"q", "3"}, {"cout", "5"}}}},
{"BL_e8_Bit_Adder", {bl::block_name::e8_Bit_Adder, {{"a", "9abcdefg"}, {"b", "12345678"}, {"cin", "q"}, {"q", "hijklmno"}, {"cout", "p"}}}},
{"BL_e16_Bit_Adder", {bl::block_name::e16_Bit_Adder, {{"a", "hijklmnopqrstuvw"}, {"b", "123456789abcdefg"}, {"cin", "P"}, {"q", "xyzABCDEFGHIJKLM"}, {"cout", "O"}}}},
{"BL_e2_Bit_Multiplier", {bl::block_name::e2_Bit_Multiplier, {{"a", "21"}, {"b", "43"}, {"q", "5678"}}}},
{"BL_e8_Bit_Multiplier", {bl::block_name::e8_Bit_Multiplier, {{"a", "9abcdefg"}, {"b", "12345678"}, {"q", "hijklmnopqrstuvw"}}}},
{"BL_e16_Bit_Multiplier", {bl::block_name::e16_Bit_Multiplier, {{"a", "hijklmnopqrstuvw"}, {"b", "123456789abcdefg"}, {"q", "xyzABCDEFGHIJKLMOPQRSTUVWXYZ!@$&"}}}},
{"BL_e8_Bit_Divider", {bl::block_name::e8_Bit_Divider, {{"a", "9abcdefg"}, {"b", "12345678"}, {"q", "hijklmno"}, {"r", "pqrstuvw"}}}},
{"BL_e16_Bit_Divider", {bl::block_name::e16_Bit_Divider, {{"a", "hijklmnopqrstuvw"}, {"b", "123456789abcdefg"}, {"q", "xyzABCDEFGHIJKLM"}, {"r", "NOPQRSTUVWXYZ!$@"}}}},
{"BL_eEEPROM", {bl::block_name::eEEPROM, {{"addr", "89abcd5e"}, {"in", "f4321gih"}, {"set", "6"}, {"rst", "7"}, {"out", "nqpomjkl"}}}},
{"BL_e16_Bit_EEPROM", {bl::block_name::e16_Bit_EEPROM, {{"addr", "456789abcdefghij"}, {"in", "klmnopqrstuvwxyz"}, {"set", "2"}, {"rst", "3"}, {"out", "ABCDEFGHIJKLMNOP"}}}},
{"BL_e4_Bit_Register", {bl::block_name::e4_Bit_Register, {{"in", "c762"}, {"clk", "1"}, {"set", "3"}, {"load", "4"}, {"rst", "5"}, {"out", "ba98"}}}},
{"BL_e8_Bit_Register", {bl::block_name::e8_Bit_Register, {{"in", "87654321"}, {"clk", "j"}, {"set", "9"}, {"load", "a"}, {"rst", "k"}, {"out", "ihgfedcb"}}}}
};
// clang-format on

static bool is_nul(val_t const& v) { return v.is<picojson::null>(); }
static bool is_str(val_t const& v) { return v.is<std::string>(); }
static bool is_num(val_t const& v) { return v.is<double>(); }
static auto as_str(val_t const& v) { return v.get<std::string>(); }
static auto as_arr(val_t const& v) { return v.get<picojson::array>(); }
static auto as_obj(val_t const& v) { return v.get<picojson::object>(); }
static auto as_num(val_t const& v) { return v.get<double>(); }

// Delicious syntactic sugar.

static val_t operator|(val_t const& a, std::size_t b) { return a.get(b); }

static val_t operator|(val_t const& a, std::string_view b) {
	return a.get(std::string(b));
}

// The `BL_eEEPROM` and `BL_e16_Bit_EEPROM` modules have an `INIT` parameter
// representing the memory init value. This function converts the parameter into
// an EEPROM block value.
static std::string init_param_to_value(std::string_view init, std::size_t w) {
	std::string_view zero{w == 16 ? "0000000000000000" : "00000000"};
	std::size_t max{w == 16 ? 0xffffu : 0xffu};

	bl::eeprom_cfg eeprom{};
	bl::eeprom16_cfg eeprom16{};

	if (init.size() % w != 0) {
		throw std::runtime_error("truncated memory init data");
	}

	for (std::size_t i{}; i < init.size() / w; ++i) {
		std::string chunk{init.data() + i * w, w};
		for (char& c: chunk) {
			if (is_one_of(c, "xz")) { c = '0'; }
		}

		if (chunk == zero) { continue; }

		auto k{max - i};
		auto v{from_chars<std::uint16_t>(chunk, 2)};

		if (w == 16) {
			eeprom16.mem[k] = v;
		} else {
			eeprom.mem[k] = v;
		}
	}

	return w == 16 ? eeprom16.to_value() : eeprom.to_value();
}

// Make a `std::int64_t` from a signal bit ID.
static std::int64_t make_sigbit_id(val_t const& v) {
	if (is_num(v)) {
		return as_num(v);
	} else if (is_str(v)) {
		auto s{as_str(v)};
		if (s.size() != 1) {
			throw std::runtime_error("invalid constant");
		}

		switch (s.front()) {
		case '0': return lit0;
		case '1': return lit1;
		case 'x': return litx;
		case 'z': return litz;
		default: throw std::runtime_error("invalid constant");
		}
	} else {
		throw std::runtime_error("invalid signal bit ID type");
	}
}

// A connector cannot have more than 64 outputs in the game, so this function
// takes in an arbitrary list of sinks and shortens it to be at most 64. This is
// done by using splitter blocks.
static std::vector<pin_t>
split(bl::emplacement* e, std::span<pin_t const> sinks) {
	if (sinks.size() <= 64) { return {sinks.begin(), sinks.end()}; }

	std::vector<pin_t> drivers{};
	for (std::size_t i{}; i < (sinks.size() + 511) / 512; ++i) {
		auto blk{e->place({.name = bl::block_name::e8_Bit_Splitter})};
		drivers.push_back({blk, '1'});
		auto beg_i{sinks.begin() + i * 512};
		auto end_i{
			sinks.begin() + std::min((i + 1) * 512, sinks.size())
		};
		std::span chunk_i{beg_i, end_i};
		for (std::size_t j{}; j < (chunk_i.size() + 63) / 64; ++j) {
			auto beg_j{chunk_i.begin() + j * 64};
			auto end_j{
				chunk_i.begin()
				+ std::min((j + 1) * 64, chunk_i.size())
			};
			std::span chunk_j{beg_j, end_j};
			for (auto const& sink: chunk_j) {
				e->connect(
					{.from_blk = blk,
						.to_blk = sink.blk,
						.from_con = "89246735"[j],
						.to_con = sink.con}
				);
			}
		}
	}

	return split(e, drivers);
}

// Place the corresponding in-game logic component for a cell and set up its
// signal bits.
void synthesizer::handle_cell(val_t const& cell) {
	auto type{as_str(cell | "type")};
	if (!cellmap.contains(type)) {
		std::string s{};
		auto attrs{cell | "attributes"};
		if (attrs.contains("src")) {
			s += " at ";
			s += as_str(attrs | "src");
		}

		throw std::runtime_error(
			std::format("failed to synthesize cell {}{}", type, s)
		);
	}

	auto params{cell | "parameters"};
	std::string value{};
	if (params.contains("INIT")) {
		auto w{type == "BL_e16_Bit_EEPROM" ? 16 : 8};
		value = init_param_to_value(as_str(params | "INIT"), w);
	}

	auto const& [blk_name, portmap]{cellmap.at(type)};
	auto blk_id{this->e->place({.value = value, .name = blk_name})};

	auto port_dirs{cell | "port_directions"};
	auto cons{as_obj(cell | "connections")};

	for (auto const& [name, con]: cons) {
		auto port_dir{as_str(port_dirs | name)};
		std::string_view blk_cons{portmap.at(name)};
		if (port_dir == "input") {
			for (std::size_t i{}; i < blk_cons.size(); ++i) {
				auto id{make_sigbit_id(con | i)};
				pin_t pin{blk_id, blk_cons[i]};
				this->sigbits[id].sinks.push_back(pin);
			}
		} else if (port_dir == "output") {
			for (std::size_t i{}; i < blk_cons.size(); ++i) {
				auto id{make_sigbit_id(con | i)};
				this->sigbits[id].driver
					= {blk_id, blk_cons[i]};
			}
		} else {
			throw std::runtime_error(
				std::format(
					"invalid cell port direction '{}'",
					port_dir
				)
			);
		}
	}
}

// Place a LED and sign and wire it given a slice of a port.
void synthesizer::handle_port_slice(
	std::span<std::int64_t const> bits, std::string_view name, bool single,
	std::size_t i, bool dir
) {
	auto beg{bits.begin() + i * 4};
	auto end{bits.begin() + std::min((i + 1) * 4, bits.size())};
	std::span chunk{beg, end};

	std::string text{name};
	bl::block_name led_name{};

	if (single) {
		led_name = bl::block_name::eLED;
	} else {
		led_name = bl::block_name::e4_LEDs;
		text += std::format("[{}:{}]", i * 4 + chunk.size() - 1, i * 4);
	}

	auto p{bl::vec3(
		this->counter % 256, this->counter / 256 % 256,
		this->counter / 65536
	)};

	++this->counter;

	auto led{this->e->place({.name = led_name, .pos = p})};
	this->e->place(
		{.value = text, .name = bl::block_name::eSign, .pos = p}
	);

	if (dir) {
		for (std::size_t j{}; j < chunk.size(); ++j) {
			sigbit_t& sigbit{this->sigbits[chunk[j]]};
			sigbit.driver.blk = led;
			sigbit.driver.con = single ? '1' : "4567"[j];
		}
	} else {
		for (std::size_t j{}; j < chunk.size(); ++j) {
			sigbit_t& sigbit{this->sigbits[chunk[j]]};
			sigbit.sinks.push_back({led, single ? '2' : "0123"[j]});
		}
	}
}

synthesizer::synthesizer(bl::emplacement* e_, val_t const& json): e{e_} {
	auto modules{as_obj(json | "modules")};
	if (modules.empty()) {
		throw std::runtime_error("no modules to synthesize!");
	}

	val_t top{};
	for (auto const& [name, mod]: modules) {
		auto attribs{mod | "attributes"};
		if (attribs.contains("top")
			&& as_str(attribs | "top")
				== "00000000000000000000000000000001") {
			top = mod;
		}
	}

	if (is_nul(top)) { throw std::runtime_error("no top module found!"); }

	auto ports{as_obj(top | "ports")};
	auto cells{as_obj(top | "cells")};

	for (auto const& [name, cell]: cells) { handle_cell(cell); }

	for (auto const& [name, port]: ports) {
		auto dir{as_str(port | "direction")};
		bool bool_dir{};
		if (dir == "input") {
			bool_dir = true;
		} else if (dir == "output") {
			bool_dir = false;
		} else {
			throw std::runtime_error(
				std::format(
					"invalid module port direction '{}'",
					dir
				)
			);
		}

		auto json_bits{as_arr(port | "bits")};
		std::vector<std::int64_t> bits(json_bits.size());
		for (std::size_t i{}; i < bits.size(); ++i) {
			bits[i] = make_sigbit_id(json_bits[i]);
		}

		bool single{bits.size() == 1};
		for (std::size_t i{}; i < (bits.size() + 3) / 4; ++i) {
			handle_port_slice(bits, name, single, i, bool_dir);
		}
	}

	if (this->sigbits.contains(lit1)) {
		sigbit_t& sigbit{this->sigbits.at(lit1)};
		sigbit.driver.blk = this->e->place(
			{.name = bl::block_name::eLoaded_Gate}
		);
		sigbit.driver.con = '1';
	}

	this->sigbits.erase(lit0);
	this->sigbits.erase(litx);
	this->sigbits.erase(litz);

	for (auto const& [id, sigbit]: this->sigbits) {
		if (sigbit.driver.con == 0 || sigbit.sinks.empty()) {
			continue;
		}

		auto s{split(this->e, sigbit.sinks)};
		for (auto const& sink: s) {
			this->e->connect(
				{.from_blk = sigbit.driver.blk,
					.to_blk = sink.blk,
					.from_con = sigbit.driver.con,
					.to_con = sink.con}
			);
		}
	}
}

void bl::emplacement::synth(
	std::vector<std::string> const& cmd,
	std::function<void(std::string_view)> read_stdout,
	std::function<void(std::string_view)> read_stderr, bool fsm, bool share
) {
	tmpfstream json_file{};
	tmpfstream techmap_file{};
	tmpfstream memmap_file{};

	techmap_file << techmap << std::flush;
	memmap_file << memmap << std::flush;

	// Based upon the Yosys `synth` command.
	std::string arg{std::format(
		"-p read_verilog -lib {}; "
		"proc; "
		"flatten; "
		"opt_expr; "
		"opt_clean; "
		"check; "
		"opt -nodffe -nosdff; "
		"{}"
		"opt; "
		"pmuxtree; "
		"wreduce; "
		"peepopt; "
		"opt_clean; "
		"{}"
		"opt; "
		"memory_libmap -lib {}; "
		"opt -full; "
		"techmap -autoproc -map {}; "
		"opt -fast; "
		"hierarchy -check; "
		"stat; "
		"check; "
		"write_json -noscopeinfo {}",
		techmap_file.name, fsm ? "fsm; " : "", share ? "share; " : "",
		memmap_file.name, techmap_file.name, json_file.name
	)};

	std::vector full_cmd{cmd};
	full_cmd.push_back(arg);

	// tiny-process-library makes a separate thread for polling the output
	// of the process, and it calls the `read_stdout` and `read_stderr`
	// functions from this separate thread. However calling user code from a
	// separate thread may cause deadlocks (especially in Python) so we have
	// a producer-consumer setup where the producer (in the separate thread)
	// passes output to the consumer (current thread), which then actually
	// calls the user code.

	enum class chunk_type { stop, to_stdout, to_stderr };

	// `chunk` is a chunk of output from the process.
	std::pair<std::string_view, chunk_type> chunk{};
	std::binary_semaphore chunk_empty{1};
	std::binary_semaphore chunk_full{0};

	std::function<void(char const*, std::size_t)> read_stdout2{};
	if (read_stdout == nullptr) {
		read_stdout2 = nullptr;
	} else {
		read_stdout2 = [&](char const* s, std::size_t l) {
			chunk_empty.acquire();
			chunk = {
				{s, l},
				chunk_type::to_stdout
			};
			chunk_full.release();
		};
	}

	std::function<void(char const*, std::size_t)> read_stderr2{};
	if (read_stderr == nullptr) {
		read_stderr2 = nullptr;
	} else {
		read_stderr2 = [&](char const* s, std::size_t l) {
			chunk_empty.acquire();
			chunk = {
				{s, l},
				chunk_type::to_stderr
			};
			chunk_full.release();
		};
	}

	TinyProcessLib::Process proc{full_cmd, "", read_stdout2, read_stderr2};
	int status{};

	std::jthread stopper_thread{[&]() {
		status = proc.get_exit_status();
		chunk_empty.acquire();
		chunk = {{}, chunk_type::stop};
		chunk_full.release();
	}};

	for (;;) {
		chunk_full.acquire();
		auto [c, t]{chunk};
		chunk_empty.release();

		if (t == chunk_type::to_stdout) {
			read_stdout(c);
		} else if (t == chunk_type::to_stderr) {
			read_stderr(c);
		} else if (t == chunk_type::stop) {
			break;
		}
	}

	if (status != 0) {
		throw std::runtime_error(
			std::format("Yosys failed with exit code {}", status)
		);
	}

	val_t json{};
	if (auto err{picojson::parse(json, json_file)}; !err.empty()) {
		throw std::runtime_error(err);
	}

	synthesizer s{this, json};
}
#endif
