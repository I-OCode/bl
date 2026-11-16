#include "bl.hpp"
#include "detail.hpp"
#include <algorithm>
#include <format>
#include <ranges>

// An extension of `stream` for parsing block values.
class value_stream: public stream {
public:
	std::string_view parse_str();
	double parse_num();
	bl::double3 parse_units();
};

static std::uint8_t bitrev8(std::uint8_t v) {
	// LUT for reversing the bits of a 4-bit nibble.
	std::array<std::uint8_t, 16> rev4{
		0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3,
		0xB, 0x7, 0xF
	};

	return rev4[v & 0xF] << 4 | rev4[v >> 4];
}

static std::uint16_t bitrev16(std::uint16_t v) {
	return bitrev8(v & 0xFF) << 8 | bitrev8(v >> 8);
}

template<class type>
static type from_chars(std::string_view s, char const** ret_ptr = nullptr) {
	type v{};
	auto [ptr, ec]{std::from_chars(s.data(), s.data() + s.size(), v)};

	if (ec != std::errc()) {
		throw std::invalid_argument(std::make_error_code(ec).message());
	}

	if (ret_ptr == nullptr && ptr != s.data() + s.size()) {
		throw std::invalid_argument("invalid number");
	}

	if (ret_ptr != nullptr) { *ret_ptr = ptr; }

	return v;
}

static std::string str_to_value(std::string const& s) {
	if (s.empty()) {
		// The game uses a backtick in place of the length to represent
		// the empty string.
		return "`";
	}

	// If the length is too long to fit in the BL82 charset then the game
	// uses an alternative format where `|` and `~` are the beginning and
	// ending delimiters, respectively.
	if (s.length() > 82) {
		return '|' + bl::encode_world_id(s.length()) + '~' + s;
	}

	return bl::encode_bl82(s.length() - 1) + s;
}

static std::string num_to_value(double v) {
	return str_to_value(std::format("{}", v));
}

static std::string units_to_value(bl::double3 v) {
	std::string s{};
	for (auto num: {v.x, v.y, v.z}) {
		if (num < 0) { s += '-'; }

		std::string num_str{std::format("{}", std::abs(num))};
		auto dot{std::ranges::find(num_str, '.')};

		auto integer{from_chars<std::size_t>({num_str.cbegin(), dot})};
		s += bl::encode_units(integer);

		if (dot != num_str.cend()) {
			std::string frac{dot + 1, num_str.end()};
			std::ranges::reverse(frac);
			s += '\x02';
			s += bl::encode_units(from_chars<std::size_t>(frac));
		}

		s += ',';
	}

	// Remove the trailing `,`.
	s.pop_back();

	return str_to_value(s);
}

std::string_view value_stream::parse_str() {
	if (this->peek_single() == '`') { return ""; }

	if (this->peek_single() == '|') {
		// Consume the `|`.
		this->read_single();

		stream beg{*this};
		this->read_until("~");

		std::size_t len{bl::decode_world_id({beg.i, this->i})};

		// Consume the `~`.
		this->read_single();

		return this->read(len).value();
	}

	std::size_t len{bl::decode_bl82(this->read_single().value()) + 1u};

	return this->read(len).value();
}

double value_stream::parse_num() {
	return from_chars<double>(this->parse_str());
}

bl::double3 value_stream::parse_units() {
	stream main{this->parse_str()};
	std::array<double, 3> nums{};
	std::size_t axis{};

	while (!main.eof()) {
		stream encoded_beg{main};
		main.read_until(",");

		stream encoded{
			{encoded_beg.i, main.i}
		};

		// Consume the `,`, if there was any.
		main.read_single();

		bool neg{};
		if (encoded.peek_single() == '-') {
			// Consume the `-`.
			encoded.read_single();
			neg = true;
		}

		std::string num_str{};
		auto integer{bl::decode_units(encoded.read_until("\x02"))};
		num_str += std::format("{}", integer);

		if (encoded.peek_single() == '\x02') {
			encoded.read_single();
			auto frac{bl::decode_units(encoded.read_until(""))};
			std::string frac_str{std::format("{}", frac)};
			std::ranges::reverse(frac_str);
			num_str += '.';
			num_str += frac_str;
		}

		auto num{from_chars<double>(num_str)};
		if (neg) { num = -num; }

		nums[axis++] = num;
	}

	return {nums[0], nums[1], nums[2]};
}

bl::delay_cfg::delay_cfg(std::string_view v) {
	this->interval = decode_delay_interval(v.front());
}

std::string bl::delay_cfg::to_value() const {
	return {traits(this->interval).encoded};
}

bl::timer_cfg::timer_cfg(std::string_view v) {
	this->interval = decode_timer_interval(v.front());
}

std::string bl::timer_cfg::to_value() const {
	return {traits(this->interval).encoded};
}

bl::text_cfg::text_cfg(std::string_view v) { this->text = v; }

std::string bl::text_cfg::to_value() const {
	std::string s{};
	for (char c: this->text) {
		// We cannot have `;` as-is in the value because then it could
		// be confused for a block terminator. The game originally
		// replaced all `;`s with `:`s (colons) in signs, but now the
		// game replaces them with `;`s instead. Confused? Exactly. The
		// game replaces semicolons with Greek question marks. Very
		// cheeky, Tomtom.

		// Normal semicolon here...
		if (c == ';') {
			// ...and Greek question mark here.
			s += ";";
		} else {
			s += c;
		}
	}

	return s;
}

bl::legacy_kill_module_cfg::legacy_kill_module_cfg(std::string_view v) {
	value_stream s{v};
	this->show_range = s.parse_num();
	this->damage = s.parse_num();
	this->range = s.parse_num();
}

std::string bl::legacy_kill_module_cfg::to_value() const {
	return num_to_value(this->show_range)
		+ num_to_value(this->damage)
		+ num_to_value(this->range);
}

bl::dip_switches_cfg::dip_switches_cfg(std::string_view v) {
	this->val = bl::decode_bl71(v.front());
}

std::string bl::dip_switches_cfg::to_value() const {
	return {bl::encode_bl71(this->val)};
}

bl::eeprom_cfg::eeprom_cfg(std::string_view v) {
	stream s{v};
	while (!s.eof()) {
		std::uint8_t decoded_addr{
			bitrev8(decode_world_id(s.read(2).value()))
		};

		std::uint8_t decoded_val{
			bitrev8(decode_world_id(s.read(2).value()))
		};

		this->mem[decoded_addr] = decoded_val;
	}
}

std::string bl::eeprom_cfg::to_value() const {
	std::string out{};

	for (auto [addr, val]: this->mem) {
		std::string encoded_addr{encode_world_id(bitrev8(addr))};
		std::string encoded_val{encode_world_id(bitrev8(val))};

		out.append(2 - encoded_addr.length(), '0');
		out += encoded_addr;
		out.append(2 - encoded_val.length(), '0');
		out += encoded_val;
	}

	return out;
}

bl::block_placer_cfg::block_placer_cfg(std::string_view v) {
	std::string_view str_id{v | std::views::take(v.length() - 1)};
	if (str_id == "Error") {
		this->name = block_name::eErreur;
	} else {
		auto id{from_chars<std::size_t>(str_id)};
		this->name = block_name_from_block_id(id);
	}

	this->rot = v.back();
}

std::string bl::block_placer_cfg::to_value() const {
	std::string out{};

	out += this->name == block_name::eErreur
		? "Error"
		: std::format("{}", traits(this->name).id);

	out += this->rot.encode();

	return out;
}

bl::tnt_activator_cfg::tnt_activator_cfg(std::string_view v) {
	value_stream s{v};
	this->show_range = s.parse_num();
	this->range = s.parse_num();
}

std::string bl::tnt_activator_cfg::to_value() const {
	return num_to_value(this->show_range) + num_to_value(this->range);
}

bl::eeprom16_cfg::eeprom16_cfg(std::string_view v) {
	stream s{v};
	while (!s.eof()) {
		std::uint16_t decoded_addr{
			bitrev16(decode_world_id(s.read(3).value()))
		};

		std::uint16_t decoded_val{
			bitrev16(decode_world_id(s.read(3).value()))
		};

		this->mem[decoded_addr] = decoded_val;
	}
}

std::string bl::eeprom16_cfg::to_value() const {
	std::string out{};

	for (auto [addr, val]: this->mem) {
		std::string encoded_addr{encode_world_id(bitrev16(addr))};
		std::string encoded_val{encode_world_id(bitrev16(val))};

		out.append(3 - encoded_addr.length(), '0');
		out += encoded_addr;
		out.append(3 - encoded_val.length(), '0');
		out += encoded_val;
	}

	return out;
}

bl::speaker_cfg::speaker_cfg(std::string_view v) {
	value_stream s{v};
	this->looped = s.parse_num();
	this->sound_id = decode_world_id(s.parse_str());
	this->vol = s.parse_num();
	this->pitch = s.parse_num();
}

std::string bl::speaker_cfg::to_value() const {
	return num_to_value(this->looped)
		+ str_to_value(encode_world_id(this->sound_id))
		+ num_to_value(this->vol)
		+ num_to_value(this->pitch);
}

bl::teleport_module_cfg::teleport_module_cfg(std::string_view v) {
	value_stream s{v};
	this->show_range = s.parse_num();
	std::string offset{s.parse_str()};
	this->range = s.parse_num();

	std::string_view view{offset};
	auto p{view.data()};
	std::array<double, 3> arr{};
	for (auto& item: arr) {
		item = from_chars<double>({p, view.data() + view.size()}, &p);
		++p;
	}

	this->tp_offset = {arr[0], arr[1], arr[2]};
}

std::string bl::teleport_module_cfg::to_value() const {
	std::string offset{std::format(
		"{} {} {}", this->tp_offset.x, this->tp_offset.y,
		this->tp_offset.z
	)};

	return num_to_value(this->show_range)
		+ str_to_value(offset)
		+ num_to_value(this->range);
}

bl::legacy_player_detector_cfg::legacy_player_detector_cfg(std::string_view v) {
	value_stream s{v};
	this->show_range = s.parse_num();
	this->activation_perm = s.parse_num();
	this->range = s.parse_num();
}

std::string bl::legacy_player_detector_cfg::to_value() const {
	return num_to_value(this->show_range)
		+ num_to_value(this->activation_perm)
		+ num_to_value(this->range);
}

bl::http_transmitter_cfg::http_transmitter_cfg(std::string_view v) {
	value_stream s{v};
	this->get_requests = s.parse_num();
	this->get_interval = s.parse_num();
	this->headers = s.parse_str();
	this->url = s.parse_str();
}

std::string bl::http_transmitter_cfg::to_value() const {
	return num_to_value(this->get_requests)
		+ num_to_value(this->get_interval)
		+ str_to_value(this->headers)
		+ str_to_value(this->url);
}

bl::legacy_keypad_cfg::legacy_keypad_cfg(std::string_view v) {
	value_stream s{v};
	this->unlock_on_enter_key = s.parse_num();
	this->unlocked_time = s.parse_num();
	this->code_digits = s.parse_str();
	this->show_key_press = s.parse_num();
	this->button_hold_time = s.parse_num();
}

std::string bl::legacy_keypad_cfg::to_value() const {
	return num_to_value(this->unlock_on_enter_key)
		+ num_to_value(this->unlocked_time)
		+ str_to_value(this->code_digits)
		+ num_to_value(this->show_key_press)
		+ num_to_value(this->button_hold_time);
}

bl::precise_randomizer_cfg::precise_randomizer_cfg(std::string_view v) {
	value_stream s{v};
	this->right_percentage = s.parse_num();
}

std::string bl::precise_randomizer_cfg::to_value() const {
	return num_to_value(this->right_percentage);
}

bl::buzzer_cfg::buzzer_cfg(std::string_view v) {
	this->pitch = bl::decode62(v.front());
}

std::string bl::buzzer_cfg::to_value() const {
	return {bl::encode62(this->pitch)};
}

bl::cake_cfg::cake_cfg(std::string_view v) { this->val = decode_world_id(v); }

std::string bl::cake_cfg::to_value() const {
	return encode_world_id(this->val);
}

bl::kill_module_cfg::kill_module_cfg(std::string_view v) {
	value_stream s{v};
	this->show_detection_boundaries = s.parse_num();
	this->kill_when_touched = s.parse_num();
	this->damage = s.parse_num();
	this->detection_size = s.parse_units();
	this->detect_shape = decode_detection_shape(s.parse_num());
	this->shape_orientation = s.parse_units();
	this->shape_offset = s.parse_units();
}

std::string bl::kill_module_cfg::to_value() const {
	return num_to_value(this->show_detection_boundaries)
		+ num_to_value(this->kill_when_touched)
		+ num_to_value(this->damage)
		+ units_to_value(this->detection_size)
		+ num_to_value(traits(this->detect_shape).encoded)
		+ units_to_value(this->shape_orientation)
		+ units_to_value(this->shape_offset);
}

bl::player_detector_cfg::player_detector_cfg(std::string_view v) {
	value_stream s{v};
	this->show_detection_boundaries = s.parse_num();
	this->activation_sel = s.parse_str();
	this->detection_size = s.parse_units();
	this->detect_shape = decode_detection_shape(s.parse_num());
	this->shape_orientation = s.parse_units();
	this->shape_offset = s.parse_units();
}

std::string bl::player_detector_cfg::to_value() const {
	return num_to_value(this->show_detection_boundaries)
		+ str_to_value(this->activation_sel)
		+ units_to_value(this->detection_size)
		+ num_to_value(traits(this->detect_shape).encoded)
		+ units_to_value(this->shape_orientation)
		+ units_to_value(this->shape_offset);
}

bl::keypad_cfg::keypad_cfg(std::string_view v) {
	value_stream s{v};
	this->unlock_on_enter_key = s.parse_num();
	this->unlocked_time = s.parse_num();
	stream code{s.parse_str()};
	this->show_key_press = s.parse_num();
	this->button_hold_time = s.parse_num();

	// Clear code digits before appending.
	this->code_digits.clear();
	while (!code.eof()) {
		stream chunk_beg{code};
		code.read_until(":");
		std::string_view chunk{chunk_beg.i, code.i};

		// Consume the `:`, if there was any.
		code.read_single();

		std::size_t num{bl::decode_world_id(chunk)};
		std::string decoded{std::format("{}", num)};

		// Drop the leading `1` in `decoded` and append it to the code
		// digits.
		this->code_digits.append(decoded, 1);
	}
}

std::string bl::keypad_cfg::to_value() const {
	std::string code{};

	for (std::size_t i{}; i < this->code_digits.length(); i += 8) {
		std::string chunk{this->code_digits.substr(i, 8)};
		code += encode_world_id(from_chars<std::size_t>('1' + chunk));
		code += ':';
	}

	if (code.back() == ':') { code.pop_back(); }

	return num_to_value(this->unlock_on_enter_key)
		+ num_to_value(this->unlocked_time)
		+ str_to_value(code)
		+ num_to_value(this->show_key_press)
		+ num_to_value(this->button_hold_time);
}
