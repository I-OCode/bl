#include "bl.hpp"
#include "detail.hpp"
#include <algorithm>
#include <ranges>
#include <unordered_set>

// Same as `bl::block_wire` except that world IDs are used to represent the
// blocks instead of unique IDs, since the game uses world IDs for wires.
class pending_wire {
public:
	std::size_t from_blk{};
	std::size_t to_blk{};
	char from_con{};
	char to_con{};
};

static auto gen_world_ids(bl::emplacement const* e) {
	// World IDs don't *have* to begin at 1.
	std::size_t world_id{};

	std::unordered_map<bl::unique_id, std::size_t> world_ids{};
	for (auto const& [id, blk]: e->blks) {
		if (traits(blk.name).component) { world_ids[id] = world_id++; }
	}

	return world_ids;
}

// Generate "incoming wires" for each block and turn it into a map.
static auto gen_incoming_wires(
	bl::emplacement const* e,
	std::unordered_map<bl::unique_id, std::size_t> const& world_ids
) {
	std::vector<bl::block_wire> sorted_wires{};
	sorted_wires.reserve(e->wires.size());

	for (auto const& item: e->wires) {
		sorted_wires.push_back(item.second);
	}

	// Sort wires by their destination. The logic is that this will produce
	// contiguous runs of wires.
	std::ranges::stable_sort(
		sorted_wires,
		[](auto const& a, auto const& b) { return a.to_blk < b.to_blk; }
	);

	std::unordered_map<bl::unique_id, std::vector<bl::block_wire>>
		incoming{};

	// We can then extract the runs.
	std::vector<bl::block_wire> run{};
	std::optional<bl::block_wire> prev{};
	for (auto const& wire: sorted_wires) {
		// Only include wires that actually have a valid source and
		// destination.
		if (!world_ids.contains(wire.to_blk)
			|| !world_ids.contains(wire.from_blk)) {
			continue;
		}

		if (prev.has_value() && wire.to_blk != prev->to_blk) {
			incoming[prev->to_blk] = run;
			run.clear();
		}

		run.push_back(wire);

		prev = wire;
	}

	if (prev.has_value()) { incoming[prev->to_blk] = run; }

	return incoming;
}

bl::emplacement::emplacement(std::string_view src) {
	stream main{src};
	std::unordered_map<std::size_t, unique_id> ids{};
	std::vector<pending_wire> pending_wires{};

	while (!main.eof()) {
		stream blk_beg{main};
		main.read_until(";");

		// Subsection of the `main` stream containing the current block.
		stream blk{
			{blk_beg.i, main.i}
		};

		// Munch the `;`, if there was any.
		main.read_single();

		std::array<char, 3> encoded_name{blk.read_single().value()};
		if (is_one_of(encoded_name[0], "#%")) {
			encoded_name[1] = blk.read_single().value();
		}

		stream encoded_beg{blk};
		blk.read_until("/=>^");

		// Subsection of the `blk` stream containing the encoded name,
		// position, rotation, color, and material.
		stream encoded{
			{encoded_beg.i, blk.i}
		};

		block info{};
		info.name = decode_block_name(encoded_name.data());
		info.pos = vec3(encoded.read<4>().value());

		auto blk_traits{traits(info.name)};

		// Let's say that we have a block `G$BwfA3`, where the rotation
		// and material were specified but the color was not. Well,
		// then...

		// ...the encoded rotation would be read successfully because
		// `A3` is left in the stream, which is enough to read the `A`
		// and decode it into a rotation. This results in the default
		// rotation (`A`) being used, which is correct. Then...
		info.rot = rotation(
			encoded.read_single().value_or(rotation().encode())
		);

		// ...the encoded color could not be read because only `3` is
		// left in the `encoded` stream, which is not enough for a
		// complete encoded color. This results in a default color being
		// used instead, which is correct. Then...
		info.color
			= vec3(encoded.read<4>().value_or(vec3(255).encode()));

		auto default_encoded_mat{traits(material::eDefault).encoded};

		// ...the encoded material would be read successfully because
		// `3` is enough to decode it into a material. This results in
		// the material corresponding to `3` (Diamond Plate) being used,
		// which is correct. Success.
		info.mat = decode_material(
			encoded.read_single().value_or(default_encoded_mat)
		);

		bool slash_found{};
		if (blk.peek_single() == '/') { slash_found = true; }

		bool val_end_sep_found{};
		stream value_beg{blk};
		stream value_cur{blk};
		// This effectively sets the `blk` stream to be positioned
		// at the last `=`, `>`, or `^` in the current block. However if
		// a value separator was found, `>` is ignored.
		for (;;) {
			auto look_for{slash_found ? "=^" : "=>^"};
			if (is_one_of(value_cur.peek_single(), look_for)) {
				blk = value_cur;
				val_end_sep_found = true;
			}

			if (value_cur.eof()) { break; }

			if (value_cur.read_single() == '/'
				&& !blk_traits.component
				&& is_one_of(value_cur.peek_single(), "=^")) {
				value_cur.read_single();
			}
		}

		// If a `=` or `^` wasn't found, then we just use the end of the
		// block.
		if (!val_end_sep_found) { blk = value_cur; }

		stream value{
			{value_beg.i, blk.i}
		};

		pending_wire pending1{};

		// Values.
		if (value.peek_single() == '/') {
			// Consume the `/`.
			value.read_single();

			while (!value.eof()) {
				char c{value.read_single().value()};
				// Value escape.
				if (
					c == '/'
					&& is_one_of(value.peek_single(), "=^")
				) {
					c = value.read_single().value();
				}

				if (c == '\xcd'
					|| value.peek_single() == '\xbe') {
					value.read_single();
					info.value += ';';
					continue;
				}

				info.value += c;
			}
		}

		if (blk.eof()) {
			// Move on if there's nothing left in this block.
			ids[pending1.to_blk] = this->place(info);
			continue;
		}

		// Otherwise we deal with world IDs and wires.

		info.activated = blk.peek_single() == '>';

		// Consume the `=`, `>`, or `^`.
		blk.read_single();

		// `maybe_world_id` can either be a world ID or the first
		// destination connector + world ID.
		stream maybe_world_id{blk.read_until("_-")};

		// We must've consumed a world ID like `=42` or `>42`.
		if (blk.eof()) {
			pending1.to_blk = decode_world_id(
				maybe_world_id.read_until("")
			);
			ids[pending1.to_blk] = this->place(info);
			continue;
		}

		// Otherwise we must've consumed a destination connector + world
		// ID.

		// First destination connector.
		pending1.to_con = maybe_world_id.read_single().value();

		// World ID.
		pending1.to_blk
			= decode_world_id(maybe_world_id.read_until(""));

		bool to_self1{blk.peek_single() == '-'};

		// Consume the `_` or `-`.
		blk.read_single();

		pending1.from_con = blk.read_single().value();

		pending1.from_blk = {
			to_self1 ? pending1.to_blk
				 : decode_world_id(blk.read_until(".*"))
		};

		pending_wires.push_back(pending1);

		// The final stretch.
		while (!blk.eof()) {
			pending_wire pending{};
			bool to_self{blk.peek_single() == '*'};
			// Consume the `.` or `*`.
			blk.read_single();

			pending.to_blk = pending1.to_blk;

			pending.to_con = blk.read_single().value();

			auto from_blk_con{blk.read_until(".*")};

			std::string_view from_blk{
				from_blk_con
				| std::views::take(from_blk_con.length() - 1)
			};

			char from_con{from_blk_con.back()};

			pending.from_blk = to_self
				? pending.to_blk
				: decode_world_id(from_blk);

			pending.from_con = from_con;

			pending_wires.push_back(pending);
		}

		ids[pending1.to_blk] = this->place(info);
	}

	// Now we just need to actually create the pending wires we've
	// accumulated. Wires aren't created immediately after parsing them
	// because they may reference other blocks that haven't been parsed yet.
	for (auto const& wire: pending_wires) {
		auto from{ids.find(wire.from_blk)};
		if (from == ids.cend()) { continue; }
		auto to{ids.find(wire.to_blk)};
		if (to == ids.cend()) { continue; }

		if (from == ids.cend() || to == ids.cend()) { continue; }

		this->connect(
			{from->second, to->second, wire.from_con, wire.to_con}
		);
	}
}

std::string bl::emplacement::save() const {
	auto world_ids{gen_world_ids(this)};
	auto incoming{gen_incoming_wires(this, world_ids)};
	std::string out{};
	out.reserve(this->blks.size() * 6 + this->wires.size() + 3);

	for (auto const& [id, blk]: this->blks) {
		auto blk_traits{traits(blk.name)};

		// Encoded name.
		out += blk_traits.encoded;

		// Then the position.
		out.append(blk.pos.encode().data(), 4);

		// This is where it gets a little interesting. The rotation must
		// be specified if anything after it (color, material, value,
		// world ID, wires) will be specified.

		if (blk.rot != rotation()
			|| blk.color != 255
			|| blk.mat != material::eDefault
			|| !blk.value.empty()
			|| blk_traits.component) {
			out += blk.rot.encode();
		}

		// Colors don't have any particular restriction.
		if (blk.color != vec3(255)) {
			out.append(blk.color.encode().data(), 4);
		}

		// Materials have no restrictions either. This means that you
		// can specify the rotation and the material but not the color,
		// and it'll still work.
		if (blk.mat != material::eDefault) {
			out += traits(blk.mat).encoded;
		}

		if (!blk.value.empty()) {
			// Values begin with a `/`.
			out += '/';
			if (blk_traits.component) {
				out += blk.value;
			} else {
				// Non-component blocks need `=`s and `^`s to be
				// "escaped" using `/`, so to speak.
				for (auto c: blk.value) {
					if (is_one_of(c, "=^")) { out += '/'; }

					if (c == ';') {
						out += "\xcd\xbe";
					} else {
						out += c;
					}
				}
			}
		}

		if (!blk_traits.component) {
			out += ';';
			continue;
		}

		// Encode any wires if the block is a component.

		// `=` introduces a world ID. `>` is the same but indicates that
		// the block is activated. Finally, `^` introduces wires.

		auto cur_incoming_it{incoming.find(id)};
		bool has_wires{cur_incoming_it != incoming.cend()};

		std::span<block_wire const> cur_incoming{};
		if (has_wires) { cur_incoming = cur_incoming_it->second; }

		out += blk.activated ? '>' : (has_wires ? '^' : '=');

		// Destination connector.
		if (has_wires) { out += cur_incoming.front().to_con; }

		std::size_t cur_world_id{world_ids.at(id)};

		// Destination world ID.
		out += encode_world_id(cur_world_id);

		if (!has_wires) {
			out += ';';
			continue;
		}

		auto from_world_id1{
			world_ids.at(cur_incoming.front().from_blk)
		};

		bool to_self1{cur_world_id == from_world_id1};

		out += to_self1 ? '-' : '_';

		// Source connector.
		out += cur_incoming.front().from_con;

		// Source world ID. This is omitted if the wire is targeting
		// itself.
		if (!to_self1) { out += encode_world_id(from_world_id1); }

		// Now for the rest of the wires.
		for (auto const& wire: cur_incoming | std::views::drop(1)) {
			auto from_world_id{world_ids.at(wire.from_blk)};
			bool to_self{cur_world_id == from_world_id};

			out += to_self ? '*' : '.';

			// Destination connector.
			out += wire.to_con;

			// Source world ID. This is omitted if the wire is
			// targeting itself.
			if (!to_self) { out += encode_world_id(from_world_id); }

			// Source connector.
			out += wire.from_con;
		}

		// Block terminator.
		out += ';';
	}

	// Remove the trailing `;`.
	if (!this->blks.empty()) { out.pop_back(); }

	return out;
}

bl::emplacement::emplacement(std::vector<std::uint8_t> const& src) {
	auto it{src.cbegin()};

	auto eof{[&]() { return it == src.cend(); }};

	auto munch{[&]() {
		if (eof()) { throw std::runtime_error("truncated data"); }
		return *it++;
	}};

	std::vector<unique_id> idx2id{};

	while (!eof()) {
		block blk{};
		std::uint64_t val_size{};
		val_size |= std::uint64_t(munch());
		val_size |= std::uint64_t(munch()) << 8;
		val_size |= std::uint64_t(munch()) << 16;
		val_size |= std::uint64_t(munch()) << 24;
		val_size |= std::uint64_t(munch()) << 32;
		val_size |= std::uint64_t(munch()) << 40;
		val_size |= std::uint64_t(munch()) << 48;
		val_size |= std::uint64_t(munch()) << 56;

		if (val_size == 0xffffffffffffffff) { break; }

		blk.name = block_name_from_block_id(munch());

		blk.mat = decode_material(munch());

		blk.pos.x = munch();
		blk.pos.y = munch();
		blk.pos.z = munch();
		blk.color.x = munch();
		blk.color.y = munch();
		blk.color.z = munch();

		auto activated_rot{munch()};
		blk.rot.x = activated_rot & 0x3;
		blk.rot.y = activated_rot >> 2 & 0x3;
		blk.rot.z = activated_rot >> 4 & 0x3;
		blk.activated = activated_rot >> 6;

		for (std::uint64_t i{}; i < val_size; ++i) {
			blk.value += munch();
		}

		idx2id.push_back(this->place(blk));
	}

	while (!eof()) {
		std::uint64_t from{};
		from |= std::uint64_t(munch());
		from |= std::uint64_t(munch()) << 8;
		from |= std::uint64_t(munch()) << 16;
		from |= std::uint64_t(munch()) << 24;
		from |= std::uint64_t(munch()) << 32;
		from |= std::uint64_t(munch()) << 40;
		from |= std::uint64_t(munch()) << 48;
		from |= std::uint64_t(munch()) << 56;

		if (from >= idx2id.size()) { continue; }

		std::uint64_t to{};
		to |= std::uint64_t(munch());
		to |= std::uint64_t(munch()) << 8;
		to |= std::uint64_t(munch()) << 16;
		to |= std::uint64_t(munch()) << 24;
		to |= std::uint64_t(munch()) << 32;
		to |= std::uint64_t(munch()) << 40;
		to |= std::uint64_t(munch()) << 48;
		to |= std::uint64_t(munch()) << 56;

		if (to >= idx2id.size()) { continue; }

		block_wire wire{};
		wire.from_blk = idx2id[from];
		wire.to_blk = idx2id[to];
		wire.from_con = munch();
		wire.to_con = munch();

		this->connect(wire);
	}
}

std::vector<std::uint8_t> bl::emplacement::serialize() const {
	std::vector<std::uint8_t> data{};
	data.reserve(this->blks.size() * 17 + this->wires.size() * 18);

	std::unordered_map<unique_id, std::uint64_t> id2idx{};
	std::uint64_t i{};

	for (auto const& [id, blk]: this->blks) {
		id2idx[id] = i++;

		std::uint64_t val_size{blk.value.size()};
		data.push_back(val_size & 0xff);
		data.push_back(val_size >> 8 & 0xff);
		data.push_back(val_size >> 16 & 0xff);
		data.push_back(val_size >> 24 & 0xff);
		data.push_back(val_size >> 32 & 0xff);
		data.push_back(val_size >> 40 & 0xff);
		data.push_back(val_size >> 48 & 0xff);
		data.push_back(val_size >> 56 & 0xff);

		// 8 bits might not be enough for a block ID in the future, but
		// that's a problem for the future generations.
		data.push_back(traits(blk.name).id);

		data.push_back(traits(blk.mat).encoded);

		data.push_back(blk.pos.x);
		data.push_back(blk.pos.y);
		data.push_back(blk.pos.z);
		data.push_back(blk.color.x);
		data.push_back(blk.color.y);
		data.push_back(blk.color.z);

		data.push_back(
			blk.activated << 6
			| blk.rot.z << 4
			| blk.rot.y << 2
			| blk.rot.x
		);

		data.insert(data.cend(), blk.value.cbegin(), blk.value.cend());
	}

	if (this->wires.empty()) { return data; }

	data.insert(data.cend(), 8, 0xff);

	for (auto const& [id, wire]: this->wires) {
		auto from_it{id2idx.find(wire.from_blk)};
		if (from_it == id2idx.cend()) { continue; }
		auto to_it{id2idx.find(wire.to_blk)};
		if (to_it == id2idx.cend()) { continue; }

		std::uint64_t from{from_it->second};
		std::uint64_t to{to_it->second};

		data.push_back(from & 0xff);
		data.push_back(from >> 8 & 0xff);
		data.push_back(from >> 16 & 0xff);
		data.push_back(from >> 24 & 0xff);
		data.push_back(from >> 32 & 0xff);
		data.push_back(from >> 40 & 0xff);
		data.push_back(from >> 48 & 0xff);
		data.push_back(from >> 56 & 0xff);

		data.push_back(to & 0xff);
		data.push_back(to >> 8 & 0xff);
		data.push_back(to >> 16 & 0xff);
		data.push_back(to >> 24 & 0xff);
		data.push_back(to >> 32 & 0xff);
		data.push_back(to >> 40 & 0xff);
		data.push_back(to >> 48 & 0xff);
		data.push_back(to >> 56 & 0xff);

		data.push_back(wire.from_con);
		data.push_back(wire.to_con);
	}

	return data;
}

std::vector<bl::unique_id> bl::emplacement::multiconnect(
	unique_id const& from_blk, std::string_view from_cons,
	unique_id const& to_blk, std::string_view to_cons
) {
	std::vector<unique_id> ids(std::min(from_cons.size(), to_cons.size()));
	for (std::size_t i{}; i < ids.size(); ++i) {
		ids[i] = this->connect(
			{.from_blk = from_blk,
				.to_blk = to_blk,
				.from_con = from_cons[i],
				.to_con = to_cons[i]}
		);
	}

	return ids;
}

bl::selection::selection(bl::emplacement& e_): e{e_} {
	this->blks.reserve(this->e.blks.size());
	for (auto const& [id, blk]: this->e.blks) { this->blks.push_back(id); }
}

static bool in_region(bl::vec3 p, bl::vec3 a, bl::vec3 b) noexcept {
	return ((p.x >= a.x && p.x <= b.x) || (p.x >= b.x && p.x <= a.x))
		&& ((p.y >= a.y && p.y <= b.y) || (p.y >= b.y && p.y <= a.y))
		&& ((p.z >= a.z && p.z <= b.z) || (p.z >= b.z && p.z <= a.z));
}

bl::selection bl::selection::basic_region(vec3 a, vec3 b) const {
	selection s{this->e, {}};

	for (auto const& id: this->blks) {
		auto it{this->e.blks.find(id)};
		if (it == this->e.blks.cend()) { continue; }
		if (in_region(it->second.pos, a, b)) { s.blks.push_back(id); }
	}

	return s;
}

bl::double3 bl::selection::basic_center() const noexcept {
	double3 sum{};
	std::size_t s{};

	for (auto const& id: this->blks) {
		auto it{this->e.blks.find(id)};
		if (it == this->e.blks.cend()) { continue; }

		sum += double3(it->second.pos.tuple());
		++s;
	}

	return sum / s;
}

std::pair<bl::vec3, bl::vec3> bl::selection::basic_bounds() const noexcept {
	bl::vec3 a{255};
	bl::vec3 b{};

	for (auto const& id: this->blks) {
		auto it{this->e.blks.find(id)};
		if (it == this->e.blks.cend()) { continue; }

		vec3 p{it->second.pos};

		a.x = std::min(a.x, p.x);
		a.y = std::min(a.y, p.y);
		a.z = std::min(a.z, p.z);

		b.x = std::max(b.x, p.x);
		b.y = std::max(b.y, p.y);
		b.z = std::max(b.z, p.z);
	}

	return {a, b};
}

// Get the position of the opposite corner of a block.
static bl::vec3 get_block_corner(bl::block const& blk) {
	auto o{traits(blk.name).off.rotate(bl::offset3(blk.rot.tuple()))};
	return bl::vec3((bl::offset3(blk.pos.tuple()) + o).tuple());
}

bl::selection bl::selection::inclusive_region(vec3 a, vec3 b) const {
	selection s{this->e, {}};

	for (auto const& id: this->blks) {
		auto it{this->e.blks.find(id)};
		if (it == this->e.blks.cend()) { continue; }

		if (in_region(it->second.pos, a, b)
			&& in_region(get_block_corner(it->second), a, b)) {
			s.blks.push_back(id);
		}
	}

	return s;
}

static std::pair<bl::vec3, bl::vec3> minmax_region(bl::vec3 a, bl::vec3 b) {
	using std::max;
	using std::min;

	return {
		bl::vec3(min(a.x, b.x), min(a.y, b.y), min(a.z, b.z)),
		bl::vec3(max(a.x, b.x), max(a.y, b.y), max(a.z, b.z)),
	};
}

bl::selection bl::selection::exclusive_region(vec3 a, vec3 b) const {
	selection s{this->e, {}};

	auto [reg_min, reg_max](minmax_region(a, b));

	// https://github.com/gszauer/GamePhysicsCookbook/blob/master/Code/Geometry3D.cpp#L340
	for (auto const& id: this->blks) {
		auto it{this->e.blks.find(id)};
		if (it == this->e.blks.cend()) { continue; }

		auto [blk_min, blk_max]{minmax_region(
			it->second.pos, get_block_corner(it->second)
		)};

		if ((blk_min.x <= reg_max.x && blk_max.x >= reg_min.x)
			&& (blk_min.y <= reg_max.y && blk_max.y >= reg_min.y)
			&& (blk_min.z <= reg_max.z && blk_max.z >= reg_min.z)) {
			s.blks.push_back(id);
		}
	}

	return s;
}

bl::double3 bl::selection::center() const noexcept {
	double3 sum{};
	std::size_t s{};

	for (auto const& id: this->blks) {
		auto it{this->e.blks.find(id)};
		if (it == this->e.blks.cend()) { continue; }

		vec3 p{it->second.pos};
		vec3 q{get_block_corner(it->second)};

		sum += double3(p.tuple()) + double3(q.tuple());
		++s;
	}

	return sum / (s * 2);
}

std::pair<bl::vec3, bl::vec3> bl::selection::bounds() const noexcept {
	bl::vec3 a{255};
	bl::vec3 b{};

	for (auto const& id: this->blks) {
		auto it{this->e.blks.find(id)};
		if (it == this->e.blks.cend()) { continue; }

		vec3 p{it->second.pos};
		vec3 q{get_block_corner(it->second)};

		a.x = std::min({a.x, p.x, q.x});
		a.y = std::min({a.y, p.y, q.y});
		a.z = std::min({a.z, p.z, q.z});

		b.x = std::max({b.x, p.x, q.x});
		b.y = std::max({b.y, p.y, q.y});
		b.z = std::max({b.z, p.z, q.z});
	}

	return {a, b};
}

bl::selection bl::selection::clone(bl::emplacement& empl) const {
	// Map block IDs to the duplicated blocks' IDs.
	std::unordered_map<unique_id, unique_id> map{};

	selection s{empl, {}};

	for (auto const& id: this->blks) {
		auto it{this->e.blks.find(id)};
		if (it == this->e.blks.cend()) { continue; }

		unique_id new_id{empl.place(it->second)};
		map[id] = new_id;
		s.blks.push_back(new_id);
	}

	for (auto const& [id, wire]: this->e.wires) {
		auto from_it{map.find(wire.from_blk)};
		if (from_it == map.cend()) { continue; }
		auto to_it{map.find(wire.to_blk)};
		if (to_it == map.cend()) { continue; }

		block_wire new_wire{wire};
		new_wire.from_blk = from_it->second;
		new_wire.to_blk = to_it->second;

		empl.connect(new_wire);
	}

	return s;
}

void bl::selection::deduplicate() const {
	std::unordered_set<vec3> set{};
	for (auto const& id: this->blks) {
		auto it{this->e.blks.find(id)};
		if (it == this->e.blks.cend()) { continue; }

		if (!set.insert(it->second.pos).second) { this->e.remove(id); }
	}
}

void bl::selection::smooth_deduplicate() const {
	class map_entry {
	public:
		double3 sum{};
		std::size_t n{};
		std::unordered_map<unique_id, block>::iterator it{};
	};

	std::unordered_map<vec3, map_entry> map{};

	for (auto const& id: this->blks) {
		auto it{this->e.blks.find(id)};
		if (it == this->e.blks.cend()) { continue; }

		auto& entry{map[it->second.pos]};
		entry.sum += double3(it->second.color.tuple());
		if (entry.n++ > 0) {
			this->e.remove(id);
		} else {
			entry.it = it;
		}
	}

	for (auto const& [p, entry]: map) {
		auto avg{entry.sum / entry.n};

		double3 rounded{
			std::round(avg.x), std::round(avg.y), std::round(avg.z)
		};

		double3 clamped{
			std::clamp(rounded.x, 0.0, 255.0),
			std::clamp(rounded.y, 0.0, 255.0),
			std::clamp(rounded.z, 0.0, 255.0)
		};

		entry.it->second.color = vec3(clamped.tuple());
	}
}

void bl::selection::move(offset3 o) const noexcept {
	for (auto const& id: this->blks) {
		auto it{this->e.blks.find(id)};
		if (it == this->e.blks.cend()) { continue; }

		int nx{it->second.pos.x + o.x};
		int ny{it->second.pos.y + o.y};
		int nz{it->second.pos.z + o.z};

		if (nx < 0
			|| nx > 255
			|| ny < 0
			|| ny > 255
			|| nz < 0
			|| nz > 255) {
			this->e.remove(id);
			continue;
		}

		it->second.pos.x = nx;
		it->second.pos.y = ny;
		it->second.pos.z = nz;
	}
}

// Convert a region to a position plus a non-negative offset.
static std::pair<bl::vec3, bl::vec3>
posoff_region(bl::vec3 a, bl::vec3 b) noexcept {
	using std::abs;
	using std::min;

	return {bl::vec3(min(a.x, b.x), min(a.y, b.y), min(a.z, b.z)),
		bl::vec3(abs(a.x - b.x), abs(a.y - b.y), abs(a.z - b.z))};
}

static bl::vec3 block_offset_to_size(bl::offset3 o) noexcept {
	return bl::vec3(std::abs(o.x), std::abs(o.y), std::abs(o.z)) + 1;
}

static void rot(
	std::uint_least8_t& r, std::uint8_t& x, std::uint8_t& y, int d, int o
) noexcept {
	o %= 4;
	if (o < 0) { o += 4; }
	r = (r + o) % 4;

	std::pair<std::uint8_t, std::uint8_t> n{};

	switch (o) {
	case 0: n = {x, y}; break;
	case 1: n = {d - y, x}; break;
	case 2: n = {d - x, d - y}; break;
	case 3: n = {y, d - x}; break;
	}

	std::tie(x, y) = n;
}

void bl::selection::rotate(offset3 o, vec3 a, vec3 b) const {
	auto [reg_p, reg_o]{posoff_region(a, b)};
	if (reg_o.x != reg_o.y || reg_o.y != reg_o.z) {
		throw std::invalid_argument("region must be a cube");
	}

	for (auto const& id: this->blks) {
		auto it{this->e.blks.find(id)};
		if (it == this->e.blks.cend()) { continue; }

		auto& blk{it->second};

		rot(blk.rot.z, blk.pos.x, blk.pos.y, reg_o.x, o.z);
		rot(blk.rot.x, blk.pos.y, blk.pos.z, reg_o.x, o.x);
		rot(blk.rot.y, blk.pos.z, blk.pos.x, reg_o.x, o.y);
	}
}

bool bl::selection::basic_pack(vec3 a, vec3 b) const {
	bool everything_fit{true};
	auto [p, o]{posoff_region(a, b)};
	auto reg_s{offset3(o.tuple()) + 1};
	offset3 c{};
	std::uint8_t height{};
	std::uint8_t depth{};

	for (auto const& id: this->blks) {
		auto it{this->e.blks.find(id)};
		if (it == this->e.blks.cend()) { continue; }

		offset3 blk_o{traits(it->second.name).off};
		vec3 blk_s{block_offset_to_size(blk_o)};

		if (c.x + blk_s.x > reg_s.x) {
			c.x = 0;
			c.y += height;
			height = 0;
			if (c.y + blk_s.y > reg_s.y) {
				c.y = 0;
				c.z += depth;
				depth = 0;
				if (c.z + blk_s.z > reg_s.z) {
					c.z = 0;
					everything_fit = false;
				}
			}
		}

		it->second.pos = p + vec3(c.tuple());
		if (blk_o.x < 0) { it->second.pos.x -= blk_o.x; }
		if (blk_o.y < 0) { it->second.pos.y -= blk_o.y; }
		if (blk_o.z < 0) { it->second.pos.z -= blk_o.z; }

		c.x += blk_s.x;
		height = std::max(height, blk_s.y);
		depth = std::max(depth, blk_s.z);
	}

	return everything_fit;
}
