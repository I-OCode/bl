#include "bl.hpp"
#include <format>
#include <pybind11/functional.h>
#include <pybind11/native_enum.h>
#include <pybind11/operators.h>
#include <pybind11/stl.h>

namespace py = pybind11;
using namespace py::literals;

// Opposite of `std::scoped_lock`.
template<class... types>
class scoped_unlock {
private:
	std::tuple<types&...> mtxes;

public:
	scoped_unlock(types&... mtxes_): mtxes{std::tie(mtxes_...)} {
		std::apply([](auto&... m) { (m.unlock(), ...); }, this->mtxes);
	}

	~scoped_unlock() {
		std::apply([](auto&... m) { std::lock(m...); }, this->mtxes);
	}
};

// Thread-safe wrapper for STL vectors. Note that this is non-owning.
template<class type>
class safe_vector {
public:
	type& v;
	std::mutex& mtx;
};

template<class type>
class safe_map {
public:
	type& v;
	std::mutex& mtx;
};

// Thread-safe wrapper for `bl::emplacement`.
class safe_emplacement: public bl::emplacement {
public:
	// Return thread-safe wrappers for the STL data structures. When an
	// operation is performed on a data structure, its corresponding mutex
	// is acquired.
	auto get_blks() { return safe_map(this->blks, this->blks_mtx); }
	auto get_wires() { return safe_map(this->wires, this->wires_mtx); }

	void set_blks(std::unordered_map<bl::unique_id, bl::block> const& v) {
		std::scoped_lock lk{this->blks_mtx};
		this->blks = v;
	}

	void set_wires(std::map<bl::unique_id, bl::block_wire> const& v) {
		std::scoped_lock lk{this->wires_mtx};
		this->wires = v;
	}

	mutable std::mutex blks_mtx{};
	mutable std::mutex wires_mtx{};

	using emplacement::emplacement;
	safe_emplacement(safe_emplacement const& e): emplacement(e) {}

	bool operator==(safe_emplacement const& e) const {
		// Self comparison check to avoid deadlock.
		if (this == &e) { return true; }
		std::scoped_lock lk{
			this->blks_mtx, this->wires_mtx, e.blks_mtx, e.wires_mtx
		};
		return this->emplacement::operator==(e);
	}

	bl::unique_id place(bl::block const& blk) {
		std::scoped_lock lk{this->blks_mtx};
		return this->emplacement::place(blk);
	}

	bl::unique_id connect(bl::block_wire const& wire) {
		std::scoped_lock lk{this->wires_mtx};
		return this->emplacement::connect(wire);
	}

	std::vector<bl::unique_id> multiconnect(
		bl::unique_id const& from_blk, std::string_view from_cons,
		bl::unique_id const& to_blk, std::string_view to_cons
	) {
		std::scoped_lock lk{this->wires_mtx};
		return this->emplacement::multiconnect(
			from_blk, from_cons, to_blk, to_cons
		);
	}

	bool remove(bl::unique_id const& blk) {
		std::scoped_lock lk{this->blks_mtx};
		return this->emplacement::remove(blk);
	}

	bool disconnect(bl::unique_id const& wire) {
		std::scoped_lock lk{this->wires_mtx};
		return this->emplacement::disconnect(wire);
	}

	void clear() {
		std::scoped_lock lk{this->blks_mtx, this->wires_mtx};
		this->emplacement::clear();
	}

	std::string save() const {
		std::scoped_lock lk{this->blks_mtx, this->wires_mtx};
		return this->emplacement::save();
	}

	std::vector<std::uint8_t> serialize() const {
		std::scoped_lock lk{this->blks_mtx, this->wires_mtx};
		return this->emplacement::serialize();
	}

	void merge(safe_emplacement& src) {
		std::scoped_lock lk{
			this->blks_mtx, this->wires_mtx, src.blks_mtx,
			src.wires_mtx
		};
		this->emplacement::merge(src);
	}

	void
	synth(std::vector<std::string> const& cmd,
		std::function<void(std::string_view)> read_stdout = nullptr,
		std::function<void(std::string_view)> read_stderr = nullptr,
		bool fsm = true, bool share = true) {
		std::function<void(std::string_view)> read_stdout2{};
		if (read_stdout == nullptr) {
			read_stdout2 = nullptr;
		} else {
			read_stdout2 = [&](std::string_view s) {
				scoped_unlock unlk{
					this->blks_mtx, this->wires_mtx
				};
				read_stdout(s);
			};
		}

		std::function<void(std::string_view)> read_stderr2{};
		if (read_stderr == nullptr) {
			read_stderr2 = nullptr;
		} else {
			read_stderr2 = [&](std::string_view s) {
				scoped_unlock unlk{
					this->blks_mtx, this->wires_mtx
				};
				read_stderr(s);
			};
		}

		std::scoped_lock lk{this->blks_mtx, this->wires_mtx};
		this->emplacement::synth(
			cmd, read_stdout2, read_stderr2, fsm, share
		);
	}
};

class safe_selection: public bl::selection {
public:
	auto& get_e() { return this->se; }
	auto get_blks() { return safe_vector(this->blks, this->blks_mtx); }

	void set_e(safe_emplacement const& v) {
		std::scoped_lock lk{this->se.blks_mtx, this->se.wires_mtx};
		this->e = v;
	}

	void set_blks(std::vector<bl::unique_id> const& v) {
		std::scoped_lock lk{this->blks_mtx};
		this->blks = v;
	}

	mutable std::mutex blks_mtx{};
	safe_emplacement& se;

	safe_selection(safe_emplacement& e_): selection(e_), se{e_} {}
	safe_selection(
		safe_emplacement& e_, std::vector<bl::unique_id> const& blks_
	): selection(e_, blks_), se{e_} {}
	safe_selection(safe_selection const& s): selection(s), se{s.se} {}

	safe_selection
	select(std::predicate<bl::block const&> auto&& pred) const {
		std::scoped_lock lk{this->se.blks_mtx, this->blks_mtx};
		return {this->se, this->selection::select(pred).blks};
	}

	void transform(std::invocable<bl::block&> auto&& fn) const {
		std::scoped_lock lk{this->se.blks_mtx, this->blks_mtx};
		this->selection::transform(fn);
	}

	safe_selection basic_region(bl::vec3 a, bl::vec3 b) const {
		std::scoped_lock lk{this->se.blks_mtx, this->blks_mtx};
		return {this->se, this->selection::basic_region(a, b).blks};
	}

	bl::double3 basic_center() const {
		std::scoped_lock lk{this->se.blks_mtx, this->blks_mtx};
		return this->selection::basic_center();
	}

	std::pair<bl::vec3, bl::vec3> basic_bounds() const {
		std::scoped_lock lk{this->se.blks_mtx, this->blks_mtx};
		return this->selection::basic_bounds();
	}

	safe_selection inclusive_region(bl::vec3 a, bl::vec3 b) const {
		std::scoped_lock lk{this->se.blks_mtx, this->blks_mtx};
		return {this->se, this->selection::inclusive_region(a, b).blks};
	}

	safe_selection exclusive_region(bl::vec3 a, bl::vec3 b) const {
		std::scoped_lock lk{this->se.blks_mtx, this->blks_mtx};
		return {this->se, this->selection::exclusive_region(a, b).blks};
	}

	bl::double3 center() const {
		std::scoped_lock lk{this->se.blks_mtx, this->blks_mtx};
		return this->selection::center();
	}

	std::pair<bl::vec3, bl::vec3> bounds() const {
		std::scoped_lock lk{this->se.blks_mtx, this->blks_mtx};
		return this->selection::bounds();
	}

	void clear() const {
		std::scoped_lock lk{this->se.blks_mtx, this->blks_mtx};
		this->selection::clear();
	}

	safe_selection clone() const {
		std::scoped_lock lk{
			this->se.blks_mtx, this->se.wires_mtx, this->blks_mtx
		};
		return {this->se, this->selection::clone().blks};
	}

	safe_selection clone(safe_emplacement& empl) const {
		if (&this->se == &empl) { return this->clone(); }
		std::scoped_lock lk{
			this->se.blks_mtx, this->se.wires_mtx, empl.blks_mtx,
			empl.wires_mtx, this->blks_mtx
		};
		return {this->se, this->selection::clone(empl).blks};
	}

	void deduplicate() const {
		std::scoped_lock lk{this->se.blks_mtx, this->blks_mtx};
		return this->selection::deduplicate();
	}

	void smooth_deduplicate() const {
		std::scoped_lock lk{this->se.blks_mtx, this->blks_mtx};
		return this->selection::smooth_deduplicate();
	}

	void move(bl::offset3 o) const {
		std::scoped_lock lk{this->se.blks_mtx, this->blks_mtx};
		this->selection::move(o);
	}

	void rotate(bl::offset3 o, bl::vec3 a = {}, bl::vec3 b = {255}) const {
		std::scoped_lock lk{this->se.blks_mtx, this->blks_mtx};
		this->selection::rotate(o, a, b);
	}

	bool basic_pack(bl::vec3 a = {}, bl::vec3 b = {255}) const {
		std::scoped_lock lk{this->se.blks_mtx, this->blks_mtx};
		return this->selection::basic_pack(a, b);
	}
};

class safe_eeprom_cfg: public bl::eeprom_cfg {
public:
	mutable std::mutex mem_mtx{};

	auto get_mem() { return safe_map(this->mem, this->mem_mtx); }

	void set_mem(std::unordered_map<std::uint8_t, std::uint8_t> const& v) {
		std::scoped_lock lk{this->mem_mtx};
		this->mem = v;
	}

	using eeprom_cfg::eeprom_cfg;
	safe_eeprom_cfg(safe_eeprom_cfg const& c): eeprom_cfg(c) {}

	bool operator==(safe_eeprom_cfg const& c) const {
		if (this == &c) { return true; }
		std::scoped_lock lk{this->mem_mtx, c.mem_mtx};
		return this->eeprom_cfg::operator==(c);
	}

	std::string to_value() const {
		std::scoped_lock lk{this->mem_mtx};
		return this->eeprom_cfg::to_value();
	}
};

class safe_eeprom16_cfg: public bl::eeprom16_cfg {
public:
	mutable std::mutex mem_mtx{};

	auto get_mem() { return safe_map(this->mem, this->mem_mtx); }

	void
	set_mem(std::unordered_map<std::uint16_t, std::uint16_t> const& v) {
		std::scoped_lock lk{this->mem_mtx};
		this->mem = v;
	}

	using eeprom16_cfg::eeprom16_cfg;
	safe_eeprom16_cfg(safe_eeprom16_cfg const& c): eeprom16_cfg(c) {}

	bool operator==(safe_eeprom16_cfg const& c) const {
		if (this == &c) { return true; }
		std::scoped_lock lk{this->mem_mtx, c.mem_mtx};
		return this->eeprom16_cfg::operator==(c);
	}

	std::string to_value() const {
		std::scoped_lock lk{this->mem_mtx};
		return this->eeprom16_cfg::to_value();
	}
};

// Same as `pybind11::detail::keys_view`.
class keys_view {
public:
	virtual std::size_t len() = 0;
	virtual py::iterator iter() = 0;
	virtual bool contains(py::handle const& k) = 0;
	virtual ~keys_view() = default;
};

class values_view {
public:
	virtual std::size_t len() = 0;
	virtual py::iterator iter() = 0;
	virtual ~values_view() = default;
};

class items_view {
public:
	virtual std::size_t len() = 0;
	virtual py::iterator iter() = 0;
	virtual ~items_view() = default;
};

class first_access {
public:
	auto operator()(auto& v) { return v.first; }
};

class second_access {
public:
	auto operator()(auto& v) { return v.second; }
};

class identity_access {
public:
	auto operator()(auto& v) { return v; }
};

template<class container>
class safe_vector_iterator {
public:
	using base_type = std::remove_reference_t<decltype(container::v)>;
	using iter_type = base_type::iterator;

	container c;
	std::size_t i{};

	explicit safe_vector_iterator(container c_): c{c_} {}
};

template<class container, class access>
class safe_map_iterator {
public:
	using base_type = std::remove_reference_t<decltype(container::v)>;
	using iter_type = base_type::iterator;
	using access_type = access;

	container c;
	iter_type it;
	std::size_t size;
	bool useless{};

	explicit safe_map_iterator(container c_):
		c{c_}, it{c_.v.begin()}, size{c_.v.size()} {}
};

template<class type>
class safe_keys_view_impl: public keys_view {
public:
	using base_type = std::remove_reference_t<decltype(type::v)>;
	using iterator = base_type::iterator;
	using key_type = base_type::key_type;

	type v;
	explicit safe_keys_view_impl(type v_) noexcept: v{v_} {}

	std::size_t len() override {
		std::scoped_lock lk{this->v.mtx};
		return this->v.v.size();
	}

	py::iterator iter() override {
		std::scoped_lock lk{this->v.mtx};
		return py::cast(safe_map_iterator<type, first_access>(this->v));
	}

	bool contains(py::handle const& k) override {
		std::scoped_lock lk{this->v.mtx};
		try {
			return this->v.v.contains(k.cast<key_type>());
		} catch (py::cast_error const&) { return false; }
	}
};

template<class type>
class safe_values_view_impl: public values_view {
public:
	using base_type = std::remove_reference_t<decltype(type::v)>;
	using iterator = base_type::iterator;

	type v;
	explicit safe_values_view_impl(type v_) noexcept: v{v_} {}

	std::size_t len() override {
		std::scoped_lock lk{this->v.mtx};
		return this->v.v.size();
	}

	py::iterator iter() override {
		std::scoped_lock lk{this->v.mtx};
		return py::cast(
			safe_map_iterator<type, second_access>(this->v)
		);
	}
};

template<class type>
class safe_items_view_impl: public items_view {
public:
	using base_type = std::remove_reference_t<decltype(type::v)>;
	using iterator = base_type::iterator;

	type v;
	explicit safe_items_view_impl(type v_) noexcept: v{v_} {}

	std::size_t len() override {
		std::scoped_lock lk{this->v.mtx};
		return this->v.v.size();
	}

	py::iterator iter() override {
		std::scoped_lock lk{this->v.mtx};
		return py::cast(
			safe_map_iterator<type, identity_access>(this->v)
		);
	}
};

static auto wrap_index(auto i, auto n) {
	if (i < 0) { i += n; }
	if (i < 0 || i >= n) { throw py::index_error(); }
	return i;
}

template<class type>
py::classh<type> safe_bind_vector_iterator() {
	py::classh<type> c{py::handle(), "iterator", py::module_local()};

	c.def("__iter__", [](type& v) { return v; });
	c.def(
		"__next__",
		[](type& v) {
			std::scoped_lock lk{v.c.mtx};
			if (v.i >= v.c.v.size()) { throw py::stop_iteration(); }

			return v.c.v[v.i++];
		},
		py::return_value_policy::reference_internal
	);

	return c;
}

template<class type>
py::classh<type> safe_bind_map_iterator() {
	py::classh<type> c{py::handle(), "iterator", py::module_local()};

	c.def("__iter__", [](type& v) { return v; });
	c.def(
		"__next__",
		[](type& v) {
			auto e{"dictionary changed size during iteration"};
			std::scoped_lock lk{v.c.mtx};

			if (v.size != v.c.v.size() || v.useless) {
				v.useless = true;
				throw std::runtime_error(e);
			}

			if (v.it == v.c.v.end()) { throw py::stop_iteration(); }

			return typename type::access_type()(*v.it++);
		},
		py::return_value_policy::reference_internal
	);

	return c;
}

// Create Python bindings for `safe_vector`s. These functions are partially
// derived from the `stl_bind.h` pybind11 header.
template<class type>
py::classh<type> safe_bind_vector(py::handle scope, char const* name) {
	using base_type = std::remove_reference_t<decltype(type::v)>;
	using value_type = base_type::value_type;
	using difference_type = base_type::difference_type;
	using iterator = base_type::iterator;

	py::classh<type> c{scope, name, py::module_local()};

	c.def(
		"__eq__",
		[](type const& a, type const& b) {
			if (&a == &b) { return true; }
			std::scoped_lock lk{a.mtx, b.mtx};
			return a.v == b.v;
		},
		py::is_operator()
	);

	c.def("__repr__", [](type const& v) {
		std::scoped_lock lk{v.mtx};
		return py::repr(py::cast(v.v));
	});

	c.def("__bool__", [](type const& v) {
		std::scoped_lock lk{v.mtx};
		return !v.v.empty();
	});

	c.def("__len__", [](type const& v) {
		std::scoped_lock lk{v.mtx};
		return v.v.size();
	});

	c.def("__contains__", [](type& v, value_type const& x) {
		std::scoped_lock lk{v.mtx};
		return std::ranges::find(v.v, x) != v.v.cend();
	});

	c.def(
		"__getitem__",
		[](type& v, difference_type i) {
			std::scoped_lock lk{v.mtx};
			return v.v[wrap_index(i, v.v.size())];
		},
		py::return_value_policy::reference_internal
	);

	c.def("__setitem__",
		[](type& v, difference_type i, value_type const& x) {
			std::scoped_lock lk{v.mtx};
			v.v[wrap_index(i, v.v.size())] = x;
		});

	c.def("__delitem__", [](type& v, difference_type i) {
		std::scoped_lock lk{v.mtx};
		v.v.erase(v.v.cbegin() + wrap_index(i, v.v.size()));
	});

	c.def(
		"__iter__",
		[](type& v) {
			std::scoped_lock lk{v.mtx};
			return py::cast(safe_vector_iterator<type>(v));
		},
		py::keep_alive<0, 1>()
	);

	c.def("append", [](type& v, value_type const& x) {
		std::scoped_lock lk{v.mtx};
		v.v.push_back(x);
	});

	c.def("clear", [](type& v) {
		std::scoped_lock lk{v.mtx};
		v.v.clear();
	});

	c.def("copy", [](type const& v) {
		std::scoped_lock lk{v.mtx};
		return v;
	});

	c.def("count", [](type const& v, value_type const& x) {
		std::scoped_lock lk{v.mtx};
		return std::ranges::count(v.v, x);
	});

	c.def("extend", [](type& v, py::iterable const& it) {
		std::scoped_lock lk{v.mtx};
		auto old_size{v.v.size()};
		v.v.reserve(old_size + py::len_hint(it));

		try {
			for (py::handle h: it) {
				v.v.push_back(h.cast<value_type>());
			}
		} catch (py::cast_error const&) {
			v.v.erase(v.v.begin() + old_size, v.v.end());
			try {
				v.v.shrink_to_fit();
			} catch (std::exception const&) {
				// Do nothing
			}
			throw;
		}
	});

	c.def("insert", [](type& v, difference_type i, value_type const& x) {
		std::scoped_lock lk{v.mtx};
		if (i < 0) { i += v.v.size(); }
		if (i < 0) { i = 0; }
		if (i > v.v.size()) { i = v.v.size(); }
		v.v.insert(v.v.cbegin() + i, x);
	});

	c.def(
		"pop",
		[](type& v, difference_type i) {
			std::scoped_lock lk{v.mtx};
			i = wrap_index(i, v.v.size());
			value_type x{std::move(v.v[i])};
			v.v.erase(v.v.cbegin() + i);
			return x;
		},
		"index"_a = -1, py::pos_only()
	);

	c.def("remove", [](type& v, value_type const& x) {
		std::scoped_lock lk{v.mtx};
		if (auto it{std::ranges::find(v.v, x)}; it == v.v.cend()) {
			throw py::value_error();
		} else {
			v.v.erase(it);
		}
	});

	c.def("reverse", [](type& v) {
		std::scoped_lock lk{v.mtx};
		std::ranges::reverse(v.v);
	});

	safe_bind_vector_iterator<safe_vector_iterator<type>>();

	return c;
}

template<class type>
py::classh<type> safe_bind_map(py::handle scope, char const* name) {
	using base_type = std::remove_reference_t<decltype(type::v)>;
	using key_type = base_type::key_type;
	using mapped_type = base_type::mapped_type;
	using iterator = base_type::iterator;

	py::classh<type> c{scope, name, py::module_local()};

	c.def(
		"__eq__",
		[](type const& a, type const& b) {
			if (&a == &b) { return true; }
			std::scoped_lock lk{a.mtx, b.mtx};
			return a.v == b.v;
		},
		py::is_operator()
	);

	c.def("__repr__", [](type const& v) {
		std::scoped_lock lk{v.mtx};
		return py::repr(py::cast(v.v));
	});

	c.def("__bool__", [](type const& v) {
		std::scoped_lock lk{v.mtx};
		return !v.v.empty();
	});

	c.def("__len__", [](type const& v) {
		std::scoped_lock lk{v.mtx};
		return v.v.size();
	});

	c.def(
		"__iter__",
		[](type& v) {
			std::scoped_lock lk{v.mtx};
			return py::cast(
				safe_map_iterator<type, first_access>(v)
			);
		},
		py::keep_alive<0, 1>()
	);

	c.def("__contains__", [](type const& v, key_type const& k) {
		std::scoped_lock lk{v.mtx};
		return v.v.contains(k);
	});

	c.def(
		"__getitem__",
		[](type& v, key_type const& k) {
			std::scoped_lock lk{v.mtx};
			if (auto it{v.v.find(k)}; it == v.v.cend()) {
				py::set_error(PyExc_KeyError, py::cast(k));
				throw py::error_already_set();
			} else {
				return it->second;
			}
		},
		py::return_value_policy::reference_internal
	);

	c.def("__setitem__",
		[](type& v, key_type const& k, mapped_type const& x) {
			std::scoped_lock lk{v.mtx};
			v.v[k] = x;
		});

	c.def("__delitem__", [](type& v, key_type const& k) {
		std::scoped_lock lk{v.mtx};
		if (auto it{v.v.find(k)}; it == v.v.cend()) {
			py::set_error(PyExc_KeyError, py::cast(k));
			throw py::error_already_set();
		} else {
			v.v.erase(it);
		}
	});

	c.def(
		"keys",
		[](type& v) {
			std::scoped_lock lk{v.mtx};
			return std::unique_ptr<keys_view>(
				new safe_keys_view_impl<type>(v)
			);
		},
		py::keep_alive<0, 1>()
	);

	c.def(
		"values",
		[](type& v) {
			std::scoped_lock lk{v.mtx};
			return std::unique_ptr<values_view>(
				new safe_values_view_impl<type>(v)
			);
		},
		py::keep_alive<0, 1>()
	);

	c.def(
		"items",
		[](type& v) {
			std::scoped_lock lk{v.mtx};
			return std::unique_ptr<items_view>(
				new safe_items_view_impl<type>(v)
			);
		},
		py::keep_alive<0, 1>()
	);

	safe_bind_map_iterator<safe_map_iterator<type, first_access>>();
	safe_bind_map_iterator<safe_map_iterator<type, second_access>>();
	safe_bind_map_iterator<safe_map_iterator<type, identity_access>>();

	return c;
}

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

PYBIND11_MODULE(pybl, m, py::mod_gil_not_used()) {
	m.doc() = "Python bindings for the bl C++ library.";

	m.attr("cake") = bl::cake;
	m.attr("__version__") = BL_VERSION;

	py::classh<keys_view>(m, "KeysView", pybind11::module_local())
		.def("__len__", &keys_view::len)
		.def("__iter__", &keys_view::iter, py::keep_alive<0, 1>())
		.def("__contains__", &keys_view::contains);

	py::classh<values_view>(m, "ValuesView", pybind11::module_local())
		.def("__len__", &values_view::len)
		.def("__iter__", &values_view::iter, py::keep_alive<0, 1>());

	py::classh<items_view>(m, "ItemsView", pybind11::module_local())
		.def("__len__", &items_view::len)
		.def("__iter__", &items_view::iter, py::keep_alive<0, 1>());

	safe_bind_map<safe_map<std::unordered_map<std::uint8_t, std::uint8_t>>>(
		m, "_pybl_stl0"
	);
	safe_bind_map<
		safe_map<std::unordered_map<std::uint16_t, std::uint16_t>>
	>(m, "_pybl_stl1");
	safe_bind_map<safe_map<std::unordered_map<bl::unique_id, bl::block>>>(
		m, "_pybl_stl2"
	);
	safe_bind_map<safe_map<std::map<bl::unique_id, bl::block_wire>>>(
		m, "_pybl_stl3"
	);
	safe_bind_vector<safe_vector<std::vector<bl::unique_id>>>(
		m, "_pybl_stl4"
	);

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

	py::classh<bl::vec3>(m, "vec3", py::module_local())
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
		.def("tuple", &bl::vec3::tuple)
		.def("array", &bl::vec3::array)
		.def("encode", &bl::vec3::encode)
		.def("__hash__",
			[](bl::vec3 const& v) {
				return std::hash<bl::vec3>()(v);
			})
		.def("__repr__", [](bl::vec3 const& v) {
			return std::format(
				"vec3({}, {}, {})", repr(v.x), repr(v.y),
				repr(v.z)
			);
		});

	py::classh<bl::rotation>(m, "rotation", py::module_local())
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
		.def(py::init<char>())
		.def(py::self == py::self)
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
		.def("tuple", &bl::rotation::tuple)
		.def("array", &bl::rotation::array)
		.def("encode", &bl::rotation::encode)
		.def("__hash__",
			[](bl::rotation const& v) {
				return std::hash<bl::rotation>()(v);
			})
		.def("__repr__", [](bl::rotation const& v) {
			return std::format(
				"rotation({}, {}, {})", repr(v.x), repr(v.y),
				repr(v.z)
			);
		});

	py::classh<bl::double3>(m, "double3", py::module_local())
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
		.def("tuple", &bl::double3::tuple)
		.def("array", &bl::double3::array)
		.def("__repr__", [](bl::double3 const& v) {
			return std::format(
				"double3({}, {}, {})", repr(v.x), repr(v.y),
				repr(v.z)
			);
		});

	py::classh<bl::offset3>(m, "offset3", py::module_local())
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
		.def("tuple", &bl::offset3::tuple)
		.def("array", &bl::offset3::array)
		.def("rotate", &bl::offset3::rotate)
		.def("__repr__", [](bl::offset3 const& v) {
			return std::format(
				"offset3({}, {}, {})", repr(v.x), repr(v.y),
				repr(v.z)
			);
		});

	py::classh<bl::block_name_traits>(
		m, "block_name_traits", py::module_local()
	)
		.def(py::init<bl::block_name>())
		.def(py::init<bl::block_name const&>())
		.def_readonly("name", &bl::block_name_traits::name)
		.def_readonly("encoded", &bl::block_name_traits::encoded)
		.def_readonly("id", &bl::block_name_traits::id)
		.def_readonly("off", &bl::block_name_traits::off)
		.def_readonly("component", &bl::block_name_traits::component)
		.def(py::self == py::self)
		.def("__repr__", [](bl::block_name_traits const& v) {
			return std::format(
				"block_name_traits(name={}, encoded={}, id={}, "
				"component={})",
				repr(v.name), repr(v.encoded), repr(v.id),
				repr(v.component)
			);
		});

	py::classh<bl::material_traits>(
		m, "material_traits", py::module_local()
	)
		.def(py::init<bl::material>())
		.def(py::init<bl::material_traits const&>())
		.def_readonly("name", &bl::material_traits::name)
		.def_readonly("encoded", &bl::material_traits::encoded)
		.def(py::self == py::self)
		.def("__repr__", [](bl::material_traits const& v) {
			return std::format(
				"material_traits(name={}, encoded={})",
				repr(v.name), repr(v.encoded)
			);
		});

	py::classh<bl::delay_interval_traits>(
		m, "delay_interval_traits", py::module_local()
	)
		.def(py::init<bl::delay_interval>())
		.def(py::init<bl::delay_interval_traits const&>())
		.def_readonly("name", &bl::delay_interval_traits::name)
		.def_readonly("encoded", &bl::delay_interval_traits::encoded)
		.def(py::self == py::self)
		.def("__repr__", [](bl::delay_interval_traits const& v) {
			return std::format(
				"delay_interval_traits(name={}, encoded={})",
				repr(v.name), repr(v.encoded)
			);
		});

	py::classh<bl::timer_interval_traits>(
		m, "timer_interval_traits", py::module_local()
	)
		.def(py::init<bl::timer_interval>())
		.def(py::init<bl::timer_interval_traits const&>())
		.def_readonly("name", &bl::timer_interval_traits::name)
		.def_readonly("encoded", &bl::timer_interval_traits::encoded)
		.def(py::self == py::self)
		.def("__repr__", [](bl::timer_interval_traits const& v) {
			return std::format(
				"timer_interval_traits(name={}, encoded={})",
				repr(v.name), repr(v.encoded)
			);
		});

	py::classh<bl::detection_shape_traits>(
		m, "detection_shape_traits", py::module_local()
	)
		.def(py::init<bl::detection_shape>())
		.def(py::init<bl::detection_shape_traits const&>())
		.def_readonly("name", &bl::detection_shape_traits::name)
		.def_readonly("encoded", &bl::detection_shape_traits::encoded)
		.def(py::self == py::self)
		.def("__repr__", [](bl::detection_shape_traits const& v) {
			return std::format(
				"detection_shape_traits(name={}, encoded={})",
				repr(v.name), repr(v.encoded)
			);
		});

	py::classh<bl::delay_cfg>(m, "delay_cfg", py::module_local())
		.def_readwrite("interval", &bl::delay_cfg::interval)
		.def(py::init())
		.def(py::init<bl::delay_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def("to_value", &bl::delay_cfg::to_value)
		.def("__repr__", [](bl::delay_cfg const& v) {
			return std::format(
				"delay_cfg(interval={})", repr(v.interval)
			);
		});

	py::classh<bl::timer_cfg>(m, "timer_cfg", py::module_local())
		.def_readwrite("interval", &bl::timer_cfg::interval)
		.def(py::init())
		.def(py::init<bl::timer_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def("to_value", &bl::timer_cfg::to_value)
		.def("__repr__", [](bl::timer_cfg const& v) {
			return std::format(
				"timer_cfg(interval={})", repr(v.interval)
			);
		});

	py::classh<bl::legacy_kill_module_cfg>(
		m, "legacy_kill_module_cfg", py::module_local()
	)
		.def_readwrite(
			"show_range", &bl::legacy_kill_module_cfg::show_range
		)
		.def_readwrite("damage", &bl::legacy_kill_module_cfg::damage)
		.def_readwrite("range", &bl::legacy_kill_module_cfg::range)
		.def(py::init())
		.def(py::init<bl::legacy_kill_module_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def("to_value", &bl::legacy_kill_module_cfg::to_value)
		.def("__repr__", [](bl::legacy_kill_module_cfg const& v) {
			return std::format(
				"legacy_kill_module_cfg(show_range={}, "
				"damage={}, range={})",
				repr(v.show_range), repr(v.damage),
				repr(v.range)
			);
		});

	py::classh<bl::dip_switches_cfg>(
		m, "dip_switches_cfg", py::module_local()
	)
		.def_readwrite("val", &bl::dip_switches_cfg::val)
		.def(py::init())
		.def(py::init<bl::dip_switches_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def("to_value", &bl::dip_switches_cfg::to_value)
		.def("__repr__", [](bl::dip_switches_cfg const& v) {
			return std::format(
				"dip_switches_cfg(val={})", repr(v.val)
			);
		});

	py::classh<safe_eeprom_cfg>(m, "eeprom_cfg", py::module_local())
		.def_property(
			"mem",
			py::cpp_function(
				&safe_eeprom_cfg::get_mem,
				py::return_value_policy::move,
				py::keep_alive<0, 1>()
			),
			&safe_eeprom_cfg::set_mem
		)
		.def(py::init())
		.def(py::init<safe_eeprom_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def("to_value", &safe_eeprom_cfg::to_value)
		.def("__repr__", [](safe_eeprom_cfg const& v) {
			std::scoped_lock lk{v.mem_mtx};
			return std::format("eeprom_cfg(mem={})", repr(v.mem));
		});

	py::classh<bl::block_placer_cfg>(
		m, "block_placer_cfg", py::module_local()
	)
		.def_readwrite("name", &bl::block_placer_cfg::name)
		.def_readwrite("rot", &bl::block_placer_cfg::rot)
		.def(py::init())
		.def(py::init<bl::block_placer_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def("to_value", &bl::block_placer_cfg::to_value)
		.def("__repr__", [](bl::block_placer_cfg const& v) {
			return std::format(
				"block_placer_cfg(name={}, rot={})",
				repr(v.name), repr(v.rot)
			);
		});

	py::classh<bl::tnt_activator_cfg>(
		m, "tnt_activator_cfg", py::module_local()
	)
		.def_readwrite("show_range", &bl::tnt_activator_cfg::show_range)
		.def_readwrite("range", &bl::tnt_activator_cfg::range)
		.def(py::init())
		.def(py::init<bl::tnt_activator_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def("to_value", &bl::tnt_activator_cfg::to_value)
		.def("__repr__", [](bl::tnt_activator_cfg const& v) {
			return std::format(
				"tnt_activator_cfg(show_range={}, range={})",
				repr(v.show_range), repr(v.range)
			);
		});

	py::classh<safe_eeprom16_cfg>(m, "eeprom16_cfg", py::module_local())
		.def_property(
			"mem",
			py::cpp_function(
				&safe_eeprom16_cfg::get_mem,
				py::return_value_policy::move,
				py::keep_alive<0, 1>()
			),
			&safe_eeprom16_cfg::set_mem
		)
		.def(py::init())
		.def(py::init<safe_eeprom16_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def("to_value", &safe_eeprom16_cfg::to_value)
		.def("__repr__", [](safe_eeprom16_cfg const& v) {
			std::scoped_lock lk{v.mem_mtx};
			return std::format("eeprom16_cfg(mem={})", repr(v.mem));
		});

	py::classh<bl::speaker_cfg>(m, "speaker_cfg", py::module_local())
		.def_readwrite("looped", &bl::speaker_cfg::looped)
		.def_readwrite("sound_id", &bl::speaker_cfg::sound_id)
		.def_readwrite("vol", &bl::speaker_cfg::vol)
		.def_readwrite("pitch", &bl::speaker_cfg::pitch)
		.def(py::init())
		.def(py::init<bl::speaker_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def("to_value", &bl::speaker_cfg::to_value)
		.def("__repr__", [](bl::speaker_cfg const& v) {
			return std::format(
				"speaker_cfg(looped={}, sound_id={}, vol={}, "
				"pitch={})",
				repr(v.looped), repr(v.sound_id), repr(v.vol),
				repr(v.pitch)
			);
		});

	py::classh<bl::teleport_module_cfg>(
		m, "teleport_module_cfg", py::module_local()
	)
		.def_readwrite(
			"show_range", &bl::teleport_module_cfg::show_range
		)
		.def_readwrite("tp_offset", &bl::teleport_module_cfg::tp_offset)
		.def_readwrite("range", &bl::teleport_module_cfg::range)
		.def(py::init())
		.def(py::init<bl::teleport_module_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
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
		m, "legacy_player_detector_cfg", py::module_local()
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
		.def("to_value", &bl::legacy_player_detector_cfg::to_value)
		.def("__repr__", [](bl::legacy_player_detector_cfg const& v) {
			return std::format(
				"legacy_player_detector_cfg(show_range={}, "
				"activation_perm={}, range={})",
				repr(v.show_range), repr(v.activation_perm),
				repr(v.range)
			);
		});

	py::classh<bl::http_transmitter_cfg>(
		m, "http_transmitter_cfg", py::module_local()
	)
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
		.def("to_value", &bl::http_transmitter_cfg::to_value)
		.def("__repr__", [](bl::http_transmitter_cfg const& v) {
			return std::format(
				"http_transmitter_cfg(get_requests={}, "
				"get_interval={}, headers={}, url={})",
				repr(v.get_requests), repr(v.get_interval),
				repr(v.headers), repr(v.url)
			);
		});

	py::classh<bl::legacy_keypad_cfg>(
		m, "legacy_keypad_cfg", py::module_local()
	)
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

	py::classh<bl::precise_randomizer_cfg>(
		m, "precise_randomizer_cfg", py::module_local()
	)
		.def_readwrite(
			"right_percentage",
			&bl::precise_randomizer_cfg::right_percentage
		)
		.def(py::init())
		.def(py::init<bl::precise_randomizer_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def("to_value", &bl::precise_randomizer_cfg::to_value)
		.def("__repr__", [](bl::precise_randomizer_cfg const& v) {
			return std::format(
				"precise_randomizer_cfg(right_percentage={})",
				repr(v.right_percentage)
			);
		});

	py::classh<bl::buzzer_cfg>(m, "buzzer_cfg", py::module_local())
		.def_readwrite("pitch", &bl::buzzer_cfg::pitch)
		.def(py::init())
		.def(py::init<bl::buzzer_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def("to_value", &bl::buzzer_cfg::to_value)
		.def("__repr__", [](bl::buzzer_cfg const& v) {
			return std::format(
				"buzzer_cfg(pitch={})", repr(v.pitch)
			);
		});

	py::classh<bl::cake_cfg>(m, "cake_cfg", py::module_local())
		.def_readwrite("val", &bl::cake_cfg::val)
		.def(py::init())
		.def(py::init<bl::cake_cfg const&>())
		.def(py::init<std::string_view>())
		.def(py::self == py::self)
		.def("to_value", &bl::cake_cfg::to_value)
		.def("__repr__", [](bl::cake_cfg const& v) {
			return std::format("cake_cfg(val={})", repr(v.val));
		});

	py::classh<bl::kill_module_cfg>(
		m, "kill_module_cfg", py::module_local()
	)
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

	py::classh<bl::player_detector_cfg>(
		m, "player_detector_cfg", py::module_local()
	)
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

	py::classh<bl::keypad_cfg>(m, "keypad_cfg", py::module_local())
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

	py::classh<bl::block>(m, "block", py::module_local())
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
		.def("__repr__", [](bl::block const& v) {
			return std::format(
				"block(value={}, name={}, mat={}, pos={}, "
				"color={}, rot={}, activated={})",
				repr(v.value), repr(v.name), repr(v.mat),
				repr(v.pos), repr(v.color), repr(v.rot),
				repr(v.activated)
			);
		});

	py::classh<bl::unique_id>(m, "unique_id", py::module_local())
		.def(py::init())
		.def(py::init<bl::unique_id const&>())
		.def_static("create", &bl::unique_id::create)
		.def(py::self == py::self)
		.def(py::self < py::self)
		.def(py::self <= py::self)
		.def(py::self > py::self)
		.def(py::self >= py::self)
		.def("__hash__",
			[](bl::unique_id const& v) {
				return std::hash<bl::unique_id>()(v);
			})
		.def("__repr__", [](bl::unique_id const& v) {
			return "unique_id()";
		});

	py::classh<bl::block_wire>(m, "block_wire", py::module_local())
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
		.def("__repr__", [](bl::block_wire const& v) {
			return std::format(
				"block_wire(from_blk={}, to_blk={}, "
				"from_con={}, to_con={})",
				repr(v.from_blk), repr(v.to_blk),
				repr(v.from_con), repr(v.to_con)
			);
		});

	py::classh<safe_emplacement>(m, "emplacement", py::module_local())
		.def_property(
			"blks",
			py::cpp_function(
				&safe_emplacement::get_blks,
				py::return_value_policy::move,
				py::keep_alive<0, 1>()
			),
			&safe_emplacement::set_blks
		)
		.def_property(
			"wires",
			py::cpp_function(
				&safe_emplacement::get_wires,
				py::return_value_policy::move,
				py::keep_alive<0, 1>()
			),
			&safe_emplacement::set_wires
		)
		.def(py::init())
		.def(py::init<safe_emplacement const&>())
		.def(py::init<std::string_view>(),
			py::call_guard<py::gil_scoped_release>())
		.def(py::init<std::vector<std::uint8_t> const&>(),
			py::call_guard<py::gil_scoped_release>())
		.def(py::self == py::self)
		.def("place",
			py::overload_cast<bl::block const&>(&safe_emplacement::
					place))
		.def("connect",
			py::overload_cast<bl::block_wire const&>(
				&safe_emplacement::connect
			))
		.def("multiconnect", &safe_emplacement::multiconnect)
		.def("remove", &safe_emplacement::remove)
		.def("disconnect", &safe_emplacement::disconnect)
		.def("clear", &safe_emplacement::clear)
		.def("save", &safe_emplacement::save,
			py::call_guard<py::gil_scoped_release>())
		.def("serialize", &safe_emplacement::serialize,
			py::call_guard<py::gil_scoped_release>())
		.def("merge", &safe_emplacement::merge)
		.def("synth", &safe_emplacement::synth,
			py::call_guard<py::gil_scoped_release>(), "cmd"_a,
			"read_stdout"_a
			= std::function<void(std::string_view)>(),
			"read_stderr"_a
			= std::function<void(std::string_view)>(),
			"fsm"_a = true, "share"_a = true, py::pos_only())
		.def("__repr__", [](safe_emplacement const& v) {
			std::scoped_lock lk{v.blks_mtx, v.wires_mtx};
			return std::format(
				"emplacement(blks={}, wires={})", repr(v.blks),
				repr(v.wires)
			);
		});

	py::classh<safe_selection>(m, "selection", py::module_local())
		.def_property(
			"e",
			py::cpp_function(
				&safe_selection::get_e,
				py::return_value_policy::move,
				py::keep_alive<0, 1>()
			),
			&safe_selection::set_e
		)
		.def_property(
			"blks",
			py::cpp_function(
				&safe_selection::get_blks,
				py::return_value_policy::move,
				py::keep_alive<0, 1>()
			),
			&safe_selection::set_blks
		)
		.def(py::init<safe_selection const&>())
		.def(py::init<safe_emplacement&>(), py::keep_alive<1, 2>())
		.def(py::init<
			     safe_emplacement&,
			     std::vector<bl::unique_id> const&
		     >(),
			py::keep_alive<1, 2>())
		.def("select",
			[](safe_selection& v,
				std::function<bool(bl::block const&)> pred) {
				return v.select(pred);
			})
		.def("transform",
			[](safe_selection& v,
				std::function<void(bl::block&)> fn) {
				v.transform(fn);
			})
		.def("basic_region", &safe_selection::basic_region)
		.def("basic_center", &safe_selection::basic_center)
		.def("basic_bounds", &safe_selection::basic_bounds)
		.def("inclusive_region", &safe_selection::inclusive_region)
		.def("exclusive_region", &safe_selection::exclusive_region)
		.def("center", &safe_selection::center)
		.def("bounds", &safe_selection::bounds)
		.def("clear", &safe_selection::clear)
		.def("clone",
			py::overload_cast<safe_emplacement&>(
				&safe_selection::clone, py::const_
			))
		.def("clone",
			py::overload_cast<>(&safe_selection::clone, py::const_))
		.def("deduplicate", &safe_selection::deduplicate)
		.def("smooth_deduplicate", &safe_selection::smooth_deduplicate)
		.def("move", &safe_selection::move)
		.def("rotate", &safe_selection::rotate, "o"_a,
			"a"_a = bl::vec3(), "b"_a = bl::vec3(255),
			py::pos_only())
		.def("basic_pack", &safe_selection::basic_pack,
			"a"_a = bl::vec3(), "b"_a = bl::vec3(255),
			py::pos_only())
		.def("__repr__", [](safe_selection const& v) {
			std::scoped_lock lk{v.blks_mtx};
			return std::format(
				"selection(e={}, blks={})", repr(v.se),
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
	m.def(
		"voxelize",
		[](bl::double3 a, bl::double3 b, bl::double3 c,
			std::function<void(bl::vec3 const&, bl::double3 const&)>
				fn) { bl::voxelize(a, b, c, fn); },
		py::call_guard<py::gil_scoped_release>()
	);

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

	auto eNumber_Counter{con.def_submodule("eNumber_Counter")};
	eNumber_Counter.attr("q") = bl::con::eNumber_Counter::q;
	eNumber_Counter.attr("inc_out") = bl::con::eNumber_Counter::inc_out;
	eNumber_Counter.attr("dec_out") = bl::con::eNumber_Counter::dec_out;
	eNumber_Counter.attr("inc_in") = bl::con::eNumber_Counter::inc_in;
	eNumber_Counter.attr("dec_in") = bl::con::eNumber_Counter::dec_in;
	eNumber_Counter.attr("reset") = bl::con::eNumber_Counter::reset;

	auto eColor_No_Light{con.def_submodule("eColor_No_Light")};
	eColor_No_Light.attr("a") = bl::con::eColor_No_Light::a;
	eColor_No_Light.attr("q") = bl::con::eColor_No_Light::q;

	auto eGated_SR_Latch{con.def_submodule("eGated_SR_Latch")};
	eGated_SR_Latch.attr("clk") = bl::con::eGated_SR_Latch::clk;
	eGated_SR_Latch.attr("s") = bl::con::eGated_SR_Latch::s;
	eGated_SR_Latch.attr("r") = bl::con::eGated_SR_Latch::r;
	eGated_SR_Latch.attr("q") = bl::con::eGated_SR_Latch::q;
	eGated_SR_Latch.attr("nq") = bl::con::eGated_SR_Latch::nq;

	auto eFull_Adder{con.def_submodule("eFull_Adder")};
	eFull_Adder.attr("a") = bl::con::eFull_Adder::a;
	eFull_Adder.attr("b") = bl::con::eFull_Adder::b;
	eFull_Adder.attr("cin") = bl::con::eFull_Adder::cin;
	eFull_Adder.attr("q") = bl::con::eFull_Adder::q;
	eFull_Adder.attr("cout") = bl::con::eFull_Adder::cout;

	auto eSR_Latch{con.def_submodule("eSR_Latch")};
	eSR_Latch.attr("s") = bl::con::eSR_Latch::s;
	eSR_Latch.attr("r") = bl::con::eSR_Latch::r;
	eSR_Latch.attr("q") = bl::con::eSR_Latch::q;
	eSR_Latch.attr("nq") = bl::con::eSR_Latch::nq;

	auto eToggle_Output{con.def_submodule("eToggle_Output")};
	eToggle_Output.attr("a") = bl::con::eToggle_Output::a;
	eToggle_Output.attr("q") = bl::con::eToggle_Output::q;
	eToggle_Output.attr("r") = bl::con::eToggle_Output::r;

	auto eDelay{con.def_submodule("eDelay")};
	eDelay.attr("a") = bl::con::eDelay::a;
	eDelay.attr("l") = bl::con::eDelay::l;
	eDelay.attr("q") = bl::con::eDelay::q;

	auto eTimer{con.def_submodule("eTimer")};
	eTimer.attr("a") = bl::con::eTimer::a;
	eTimer.attr("q") = bl::con::eTimer::q;

	auto eRandomizer{con.def_submodule("eRandomizer")};
	eRandomizer.attr("a") = bl::con::eRandomizer::a;
	eRandomizer.attr("q") = bl::con::eRandomizer::q;
	eRandomizer.attr("r") = bl::con::eRandomizer::r;

	auto eWifi{con.def_submodule("eWifi")};
	eWifi.attr("a") = bl::con::eWifi::a;
	eWifi.attr("q") = bl::con::eWifi::q;

	auto eButton{con.def_submodule("eButton")};
	eButton.attr("q") = bl::con::eButton::q;

	auto eLever{con.def_submodule("eLever")};
	eLever.attr("q") = bl::con::eLever::q;

	auto eToggle_Button{con.def_submodule("eToggle_Button")};
	eToggle_Button.attr("q") = bl::con::eToggle_Button::q;

	auto eInstant_Button{con.def_submodule("eInstant_Button")};
	eInstant_Button.attr("q") = bl::con::eInstant_Button::q;

	auto eHEX_Color_Display{con.def_submodule("eHEX_Color_Display")};
	eHEX_Color_Display.attr("a") = bl::con::eHEX_Color_Display::a;
	eHEX_Color_Display.attr("on") = bl::con::eHEX_Color_Display::on;
	eHEX_Color_Display.attr("dot") = bl::con::eHEX_Color_Display::dot;

	auto eHEX_Squared_Color_Display{
		con.def_submodule("eHEX_Squared_Color_Display")
	};
	eHEX_Squared_Color_Display.attr("a")
		= bl::con::eHEX_Squared_Color_Display::a;
	eHEX_Squared_Color_Display.attr("on")
		= bl::con::eHEX_Squared_Color_Display::on;
	eHEX_Squared_Color_Display.attr("dot")
		= bl::con::eHEX_Squared_Color_Display::dot;

	auto eHEX_LCD_Display{con.def_submodule("eHEX_LCD_Display")};
	eHEX_LCD_Display.attr("a") = bl::con::eHEX_LCD_Display::a;
	eHEX_LCD_Display.attr("on") = bl::con::eHEX_LCD_Display::on;
	eHEX_LCD_Display.attr("dot") = bl::con::eHEX_LCD_Display::dot;

	auto eHEX_Pixel_Color_Display{
		con.def_submodule("eHEX_Pixel_Color_Display")
	};
	eHEX_Pixel_Color_Display.attr("a")
		= bl::con::eHEX_Pixel_Color_Display::a;
	eHEX_Pixel_Color_Display.attr("on")
		= bl::con::eHEX_Pixel_Color_Display::on;

	auto eRead_Output{con.def_submodule("eRead_Output")};
	eRead_Output.attr("a") = bl::con::eRead_Output::a;

	auto eColor_Neon_Light{con.def_submodule("eColor_Neon_Light")};
	eColor_Neon_Light.attr("a") = bl::con::eColor_Neon_Light::a;
	eColor_Neon_Light.attr("q") = bl::con::eColor_Neon_Light::q;

	auto eColor_Light{con.def_submodule("eColor_Light")};
	eColor_Light.attr("a") = bl::con::eColor_Light::a;
	eColor_Light.attr("q") = bl::con::eColor_Light::q;

	auto eRGB_Light{con.def_submodule("eRGB_Light")};
	eRGB_Light.attr("r_in") = bl::con::eRGB_Light::r_in;
	eRGB_Light.attr("g_in") = bl::con::eRGB_Light::g_in;
	eRGB_Light.attr("b_in") = bl::con::eRGB_Light::b_in;
	eRGB_Light.attr("r_out") = bl::con::eRGB_Light::r_out;
	eRGB_Light.attr("g_out") = bl::con::eRGB_Light::g_out;
	eRGB_Light.attr("b_out") = bl::con::eRGB_Light::b_out;

	auto eDay_Controller{con.def_submodule("eDay_Controller")};
	eDay_Controller.attr("day") = bl::con::eDay_Controller::day;
	eDay_Controller.attr("night") = bl::con::eDay_Controller::night;

	auto e_Legacy_Kill_Module{con.def_submodule("e_Legacy_Kill_Module")};
	e_Legacy_Kill_Module.attr("a") = bl::con::e_Legacy_Kill_Module::a;

	auto eColor_Neon_Light_2{con.def_submodule("eColor_Neon_Light_2")};
	eColor_Neon_Light_2.attr("a") = bl::con::eColor_Neon_Light_2::a;
	eColor_Neon_Light_2.attr("q") = bl::con::eColor_Neon_Light_2::q;

	auto eFull_Subtractor{con.def_submodule("eFull_Subtractor")};
	eFull_Subtractor.attr("a") = bl::con::eFull_Subtractor::a;
	eFull_Subtractor.attr("b") = bl::con::eFull_Subtractor::b;
	eFull_Subtractor.attr("bin") = bl::con::eFull_Subtractor::bin;
	eFull_Subtractor.attr("q") = bl::con::eFull_Subtractor::q;
	eFull_Subtractor.attr("bout") = bl::con::eFull_Subtractor::bout;

	auto ePiston{con.def_submodule("ePiston")};
	ePiston.attr("a") = bl::con::ePiston::a;
	ePiston.attr("q") = bl::con::ePiston::q;

	auto e4_Bit_Register{con.def_submodule("e4_Bit_Register")};
	e4_Bit_Register.attr("a") = bl::con::e4_Bit_Register::a;
	e4_Bit_Register.attr("q") = bl::con::e4_Bit_Register::q;
	e4_Bit_Register.attr("clk") = bl::con::e4_Bit_Register::clk;
	e4_Bit_Register.attr("set") = bl::con::e4_Bit_Register::set;
	e4_Bit_Register.attr("load") = bl::con::e4_Bit_Register::load;
	e4_Bit_Register.attr("rst") = bl::con::e4_Bit_Register::rst;

	auto eDip_Switches{con.def_submodule("eDip_Switches")};
	eDip_Switches.attr("q") = bl::con::eDip_Switches::q;

	auto e8x8_RGB2_Panel{con.def_submodule("e8x8_RGB2_Panel")};
	e8x8_RGB2_Panel.attr("chr") = bl::con::e8x8_RGB2_Panel::chr;
	e8x8_RGB2_Panel.attr("pos") = bl::con::e8x8_RGB2_Panel::pos;
	e8x8_RGB2_Panel.attr("r") = bl::con::e8x8_RGB2_Panel::r;
	e8x8_RGB2_Panel.attr("g") = bl::con::e8x8_RGB2_Panel::g;
	e8x8_RGB2_Panel.attr("b") = bl::con::e8x8_RGB2_Panel::b;
	e8x8_RGB2_Panel.attr("shift") = bl::con::e8x8_RGB2_Panel::shift;
	e8x8_RGB2_Panel.attr("clk") = bl::con::e8x8_RGB2_Panel::clk;
	e8x8_RGB2_Panel.attr("rst") = bl::con::e8x8_RGB2_Panel::rst;
	e8x8_RGB2_Panel.attr("en") = bl::con::e8x8_RGB2_Panel::en;
	e8x8_RGB2_Panel.attr("set_mode") = bl::con::e8x8_RGB2_Panel::set_mode;
	e8x8_RGB2_Panel.attr("inc_mode") = bl::con::e8x8_RGB2_Panel::inc_mode;

	auto eInterval_Calculator{con.def_submodule("eInterval_Calculator")};
	eInterval_Calculator.attr("a") = bl::con::eInterval_Calculator::a;

	auto e8_Bit_Splitter{con.def_submodule("e8_Bit_Splitter")};
	e8_Bit_Splitter.attr("q") = bl::con::e8_Bit_Splitter::q;
	e8_Bit_Splitter.attr("a") = bl::con::e8_Bit_Splitter::a;
}
