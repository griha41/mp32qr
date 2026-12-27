#ifdef _WIN32
	#define NOMINMAX
	#include <windows.h>
	#include <shellapi.h>
	#ifdef _MSC_VER
		#pragma comment(lib, "shell32.lib")
	#endif
#endif

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <unordered_set>
#include <vector>
#include <zlib.h>
#include <string>

namespace fs = std::filesystem;
static const std::string NUX_HEADER = "nux://MightyAmp:";

struct VersionInfo {
	int total_cw;
	int data_cw;
	int ec_per_block;
	int g1_blocks;
	int g1_len;
	int g2_blocks;
	int g2_len;
};
static constexpr std::array<VersionInfo, 13> QR_VERSION_L = {{
	{0, 0, 0, 0, 0, 0, 0},
	{26, 19, 7, 1, 19, 0, 0},
	{44, 34, 10, 1, 34, 0, 0},
	{70, 55, 15, 1, 55, 0, 0},
	{100, 80, 20, 1, 80, 0, 0},
	{134, 108, 26, 1, 108, 0, 0},
	{172, 136, 18, 2, 68, 0, 0},
	{196, 156, 20, 2, 78, 0, 0},
	{242, 194, 24, 2, 97, 0, 0},
	{292, 232, 30, 2, 116, 0, 0},
	{346, 274, 18, 2, 68, 2, 69},
	{404, 324, 20, 4, 81, 0, 0},
	{466, 370, 24, 2, 92, 2, 93}
}};
static std::vector<int> get_align_coords(int version) {
	if (version < 2) return {};
	int num = version / 7 + 2;
	int first = 6;
	int last = version * 4 + 10;
	if (num == 2) return {first, last};
	int step = (((last - first) / (num - 1)) + 1) & ~1;
	std::vector<int> coords;
	coords.reserve(num);
	coords.push_back(first);
	for (int i = num - 2; i >= 0; --i) {
		coords.push_back(last - i * step);
	}
	return coords;
}
static std::string base64_encode(const std::vector<uint8_t>& data) {
	static constexpr char tbl[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
	std::string out;
	out.reserve(((data.size() + 2) / 3) * 4);
	for (size_t i = 0; i < data.size(); i += 3) {
		uint32_t v = static_cast<uint32_t>(data[i]) << 16;
		if (i + 1 < data.size()) v |= static_cast<uint32_t>(data[i + 1]) << 8;
		if (i + 2 < data.size()) v |= static_cast<uint32_t>(data[i + 2]);
		out.push_back(tbl[(v >> 18) & 0x3F]);
		out.push_back(tbl[(v >> 12) & 0x3F]);
		out.push_back((i + 1 < data.size()) ? tbl[(v >> 6) & 0x3F] : '=');
		out.push_back((i + 2 < data.size()) ? tbl[v & 0x3F] : '=');
	}
	return out;
}
struct GaloisField {
	std::array<uint8_t, 512> exp{};
	std::array<uint8_t, 256> log{};
	GaloisField() {
		int x = 1;
		for (int i = 0; i < 255; ++i) {
			exp[i] = static_cast<uint8_t>(x);
			log[x] = static_cast<uint8_t>(i);
			x <<= 1;
			if (x & 0x100) x ^= 0x11D;
		}
		for (int i = 255; i < 512; ++i) {
			exp[i] = exp[i - 255];
		}
	}
	uint8_t mul(uint8_t x, uint8_t y) const {
		if (x == 0 || y == 0) return 0;
		return exp[log[x] + log[y]];
	}
};
static const GaloisField GF;
static std::vector<uint8_t> rs_encode(const std::vector<uint8_t>& data, int ec_len) {
	std::vector<uint8_t> poly = {1};
	for (int i = 0; i < ec_len; ++i) {
		std::vector<uint8_t> nxt(poly.size() + 1, 0);
		uint8_t f = GF.exp[i];
		for (size_t j = 0; j < poly.size(); ++j) {
			nxt[j] ^= poly[j];
			nxt[j + 1] ^= GF.mul(poly[j], f);
		}
		poly = std::move(nxt);
	}
	std::vector<uint8_t> res = data;
	res.resize(data.size() + ec_len, 0);
	for (size_t i = 0; i < data.size(); ++i) {
		uint8_t coef = res[i];
		if (coef != 0) {
			for (size_t j = 1; j < poly.size(); ++j) {
				res[i + j] ^= GF.mul(poly[j], coef);
			}
		}
	}
	return std::vector<uint8_t>(res.begin() + data.size(), res.end());
}
static int choose_version(size_t data_len) {
	for (int v = 1; v <= 12; ++v) {
		int cap = QR_VERSION_L[v].data_cw;
		int header_bits = 4 + (v <= 9 ? 8 : 16);
		if (header_bits + static_cast<int>(data_len) * 8 <= cap * 8) return v;
	}
	throw std::runtime_error("FATAL ERROR: TOO MUCH DATA FOR VERSION 1..12");
}
static std::vector<uint8_t> build_stream(const std::string& payload, int version) {
	const auto& info = QR_VERSION_L[version];
	std::vector<uint8_t> bits;
	auto push = [&](uint32_t val, int n) {
		for (int s = n - 1; s >= 0; --s) {
			bits.push_back((val >> s) & 1);
		}
	};
	push(0b0100, 4);
	push(static_cast<uint32_t>(payload.size()), version <= 9 ? 8 : 16);
	for (unsigned char b : payload) push(b, 8);
	int rem_bits = info.data_cw * 8 - static_cast<int>(bits.size());
	push(0, std::min(4, rem_bits));
	while (bits.size() % 8 != 0) bits.push_back(0);
	std::vector<uint8_t> data_bytes;
	data_bytes.reserve(info.data_cw);
	for (size_t i = 0; i < bits.size(); i += 8) {
		uint8_t b = 0;
		for (int k = 0; k < 8; ++k) b = (b << 1) | bits[i + k];
		data_bytes.push_back(b);
	}
	const uint8_t pad[2] = {0xEC, 0x11};
	int idx = 0;
	while (static_cast<int>(data_bytes.size()) < info.data_cw) {
		data_bytes.push_back(pad[idx % 2]);
		++idx;
	}
	std::vector<std::vector<uint8_t>> blocks_d, blocks_e;
	size_t off = 0;
	auto add_group = [&](int cnt, int len) {
		for (int i = 0; i < cnt; ++i) {
			std::vector<uint8_t> chunk(data_bytes.begin() + off, data_bytes.begin() + off + len);
			off += len;
			blocks_e.push_back(rs_encode(chunk, info.ec_per_block));
			blocks_d.push_back(std::move(chunk));
		}
	};
	add_group(info.g1_blocks, info.g1_len);
	add_group(info.g2_blocks, info.g2_len);
	std::vector<uint8_t> interleaved;
	size_t max_d = 0;
	for (const auto& b : blocks_d) max_d = std::max(max_d, b.size());
	for (size_t i = 0; i < max_d; ++i) {
		for (const auto& b : blocks_d) {
			if (i < b.size()) interleaved.push_back(b[i]);
		}
	}
	for (int i = 0; i < info.ec_per_block; ++i) {
		for (const auto& e : blocks_e) interleaved.push_back(e[i]);
	}
	std::vector<uint8_t> out;
	out.reserve(interleaved.size() * 8);
	for (uint8_t byte : interleaved) {
		for (int s = 7; s >= 0; --s) out.push_back((byte >> s) & 1);
	}
	return out;
}
using Matrix = std::vector<std::vector<uint8_t>>;
static void apply_format(Matrix& mat, int mask_id) {
	int sz = static_cast<int>(mat.size());
	int data = (0b01 << 3) | mask_id;
	int rem = data << 10;
	for (int i = 14; i >= 10; --i) {
		if ((rem >> i) & 1) rem ^= 0x537 << (i - 10);
	}
	int fmt = ((data << 10) | rem) ^ 0x5412;
	const std::pair<int, int> c1[15] = {
		{0, 8}, {1, 8}, {2, 8}, {3, 8}, {4, 8}, {5, 8}, {7, 8}, {8, 8},
		{8, 7}, {8, 5}, {8, 4}, {8, 3}, {8, 2}, {8, 1}, {8, 0}
	};
	const std::pair<int, int> c2[15] = {
		{8, sz - 1}, {8, sz - 2}, {8, sz - 3}, {8, sz - 4},
		{8, sz - 5}, {8, sz - 6}, {8, sz - 7}, {8, sz - 8},
		{sz - 7, 8}, {sz - 6, 8}, {sz - 5, 8}, {sz - 4, 8},
		{sz - 3, 8}, {sz - 2, 8}, {sz - 1, 8}
	};
	for (int i = 0; i < 15; ++i) {
		uint8_t bit = (fmt >> i) & 1;
		mat[c1[i].first][c1[i].second] = bit;
		mat[c2[i].first][c2[i].second] = bit;
	}
}
static int calc_penalty(const Matrix& mat) {
	int sz = static_cast<int>(mat.size());
	int pen = 0;
	for (int r = 0; r < sz; ++r) {
		int run = 1;
		for (int c = 1; c < sz; ++c) {
			run = (mat[r][c] == mat[r][c - 1]) ? (run + 1) : 1;
			if (run == 5) pen += 3;
			else if (run > 5) pen += 1;
		}
	}
	for (int c = 0; c < sz; ++c) {
		int run = 1;
		for (int r = 1; r < sz; ++r) {
			run = (mat[r][c] == mat[r - 1][c]) ? (run + 1) : 1;
			if (run == 5) pen += 3;
			else if (run > 5) pen += 1;
		}
	}
	for (int r = 0; r < sz - 1; ++r) {
		for (int c = 0; c < sz - 1; ++c) {
			uint8_t v = mat[r][c];
			if (v == mat[r][c + 1] && v == mat[r + 1][c] && v == mat[r + 1][c + 1]) pen += 3;
		}
	}
	int dark = 0;
	for (const auto& row : mat) {
		for (uint8_t v : row) dark += v;
	}
	int pct = (dark * 100) / (sz * sz);
	return pen + (std::abs(pct - 50) / 5) * 10;
}
static Matrix make_matrix(int version, const std::vector<uint8_t>& stream) {
	int sz = version * 4 + 17;
	Matrix grid(sz, std::vector<uint8_t>(sz, 0));
	Matrix func(sz, std::vector<uint8_t>(sz, 0));
	auto set_f = [&](int r, int c, uint8_t v) {
		if (r >= 0 && r < sz && c >= 0 && c < sz) {
			grid[r][c] = v;
			func[r][c] = 1;
		}
	};
	const std::pair<int, int> finders[3] = {{0, 0}, {0, sz - 7}, {sz - 7, 0}};
	for (auto [fr, fc] : finders) {
		for (int dr = -1; dr <= 7; ++dr) {
			for (int dc = -1; dc <= 7; ++dc) {
				bool ok = (dr >= 0 && dr <= 6 && dc >= 0 && dc <= 6);
				bool dark = ok && (dr == 0 || dr == 6 || dc == 0 || dc == 6 || (dr >= 2 && dr <= 4 && dc >= 2 && dc <= 4));
				set_f(fr + dr, fc + dc, dark ? 1 : 0);
			}
		}
	}
	for (int i = 8; i < sz - 8; ++i) {
		set_f(6, i, 1 - (i % 2));
		set_f(i, 6, 1 - (i % 2));
	}
	auto ac = get_align_coords(version);
	for (int r : ac) {
		for (int c : ac) {
			if ((r == 6 && c == 6) || (r == 6 && c == sz - 7) || (r == sz - 7 && c == 6)) continue;
			for (int dr = -2; dr <= 2; ++dr) {
				for (int dc = -2; dc <= 2; ++dc) {
					set_f(r + dr, c + dc, (std::max(std::abs(dr), std::abs(dc)) != 1) ? 1 : 0);
				}
			}
		}
	}
	for (int i = 0; i < 9; ++i) {
		if (i != 6) {
			set_f(8, i, 0);
			set_f(i, 8, 0);
		}
	}
	for (int i = 0; i < 8; ++i) {
		set_f(8, sz - 1 - i, 0);
		if (i < 7) set_f(sz - 1 - i, 8, 0);
	}
	set_f(sz - 8, 8, 1);
	if (version >= 7) {
		int vb = version << 12;
		int rem = vb;
		for (int i = 17; i >= 12; --i) {
			if ((rem >> i) & 1) rem ^= 0x1F25 << (i - 12);
		}
		int vi = vb | rem;
		for (int i = 0; i < 18; ++i) {
			uint8_t b = (vi >> i) & 1;
			int r = i / 3;
			int c = sz - 11 + (i % 3);
			set_f(r, c, b);
			set_f(c, r, b);
		}
	}
	size_t idx = 0;
	bool up = true;
	int col = sz - 1;
	while (col > 0) {
		if (col == 6) --col;
		for (int step = 0; step < sz; ++step) {
			int r = up ? (sz - 1 - step) : step;
			for (int dc : {0, -1}) {
				int c = col + dc;
				if (!func[r][c]) {
					grid[r][c] = (idx < stream.size()) ? stream[idx] : 0;
					++idx;
				}
			}
		}
		up = !up;
		col -= 2;
	}
	auto mask_bit = [](int mid, int r, int c) -> bool {
		switch (mid) {
			case 0: return (r + c) % 2 == 0;
			case 1: return r % 2 == 0;
			case 2: return c % 3 == 0;
			case 3: return (r + c) % 3 == 0;
			case 4: return (r / 2 + c / 3) % 2 == 0;
			case 5: return ((r * c) % 2 + (r * c) % 3) == 0;
			case 6: return (((r * c) % 2 + (r * c) % 3) % 2) == 0;
			case 7: return (((r + c) % 2 + (r * c) % 3) % 2) == 0;
			default: return false;
		}
	};
	int best_m = 0;
	int best_p = std::numeric_limits<int>::max();
	Matrix best_g = grid;
	for (int mid = 0; mid < 8; ++mid) {
		Matrix cand = grid;
		for (int r = 0; r < sz; ++r) {
			for (int c = 0; c < sz; ++c) {
				if (!func[r][c] && mask_bit(mid, r, c)) cand[r][c] ^= 1;
			}
		}
		apply_format(cand, mid);
		int p = calc_penalty(cand);
		if (p < best_p) {
			best_p = p;
			best_m = mid;
			best_g = std::move(cand);
		}
	}
	apply_format(best_g, best_m);
	return best_g;
}
static void save_png(const Matrix& mat, const fs::path& out_path, int scale = 12, int border = 4) {
	(void)scale;
	(void)border;
	constexpr int target_size = 512;
	constexpr int pad = 8;
	constexpr int qr_size = target_size - pad * 2;
	int sz = static_cast<int>(mat.size());
	std::vector<int> idx_map(qr_size);
	for (int i = 0; i < qr_size; ++i) {
		idx_map[i] = static_cast<int>((static_cast<int64_t>(i) * sz) / qr_size);
	}
	std::vector<uint8_t> raw;
	raw.reserve(target_size * (target_size + 1));
	auto push_white_row = [&]() {
		raw.push_back(0);
		raw.insert(raw.end(), target_size, 255);
	};
	for (int i = 0; i < pad; ++i) push_white_row();
	for (int r = 0; r < qr_size; ++r) {
		raw.push_back(0);
		raw.insert(raw.end(), pad, 255);
		const auto& src_r = mat[idx_map[r]];
		for (int c = 0; c < qr_size; ++c) {
			raw.push_back(src_r[idx_map[c]] ? 0 : 255);
		}
		raw.insert(raw.end(), pad, 255);
	}
	for (int i = 0; i < pad; ++i) push_white_row();
	auto write_be32 = [](std::vector<uint8_t>& buf, uint32_t v) {
		buf.push_back((v >> 24) & 0xFF);
		buf.push_back((v >> 16) & 0xFF);
		buf.push_back((v >> 8) & 0xFF);
		buf.push_back(v & 0xFF);
	};
	std::vector<uint8_t> raw_png = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
	auto push_chunk = [&](const char type[4], const std::vector<uint8_t>& data) {
		write_be32(raw_png, static_cast<uint32_t>(data.size()));
		size_t crc_start = raw_png.size();
		raw_png.insert(raw_png.end(), type, type + 4);
		raw_png.insert(raw_png.end(), data.begin(), data.end());
		uLong crc = crc32(0L, Z_NULL, 0);
		crc = crc32(crc, raw_png.data() + crc_start, static_cast<uInt>(4 + data.size()));
		write_be32(raw_png, static_cast<uint32_t>(crc));
	};
	std::vector<uint8_t> ihdr;
	write_be32(ihdr, target_size);
	write_be32(ihdr, target_size);
	ihdr.insert(ihdr.end(), {8, 0, 0, 0, 0});
	push_chunk("IHDR", ihdr);
	uLongf comp_bound = compressBound(static_cast<uLong>(raw.size()));
	std::vector<uint8_t> idat(comp_bound);
	if (compress2(idat.data(), &comp_bound, raw.data(), static_cast<uLong>(raw.size()), 9) != Z_OK) throw std::runtime_error("Ошибка сжатия zlib IDAT");
	idat.resize(comp_bound);
	push_chunk("IDAT", idat);
	push_chunk("IEND", {});
	std::ofstream out(out_path, std::ios::binary);
	out.write(reinterpret_cast<const char*>(raw_png.data()), raw_png.size());
}
static std::string trim_str(const std::string& s) {
	size_t b = s.find_first_not_of(" \t\r\n");
	if (b == std::string::npos) return "";
	size_t e = s.find_last_not_of(" \t\r\n");
	return s.substr(b, e - b + 1);
}
static std::string clean_cli_path(const std::string& raw) {
	std::string s = trim_str(raw);
	if (!s.empty() && s[0] == '&') s = trim_str(s.substr(1));
	if (s.size() >= 2 && s.front() == s.back() && (s.front() == '\'' || s.front() == '"')) s = s.substr(1, s.size() - 2);
	else {
		std::string unescaped;
		unescaped.reserve(s.size());
		for (size_t i = 0; i < s.size(); ++i) {
			if (s[i] == '\\' && i + 1 < s.size() &&
				std::string(" ()[]&'\"$!").find(s[i + 1]) != std::string::npos) {
				unescaped.push_back(s[++i]);
			} else unescaped.push_back(s[i]);
		}
		s = std::move(unescaped);
	}
	s = trim_str(s);
	if (!s.empty() && s[0] == '~' && (s.size() == 1 || s[1] == '/')) {
		if (const char* home = std::getenv("HOME")) s = std::string(home) + s.substr(1);
	}
	return s;
}
static std::string to_lower_utf8(const std::string& s) {
	std::string out = s;
	for (size_t i = 0; i < out.size(); ++i) {
		unsigned char c = static_cast<unsigned char>(out[i]);
		if (c < 128) out[i] = static_cast<char>(std::tolower(c));
		else if (c == 0xD0 && i + 1 < out.size()) {
			unsigned char n = static_cast<unsigned char>(out[i + 1]);
			if (n >= 0x90 && n <= 0x9F) out[i + 1] = static_cast<char>(n + 0x20);
			else if (n >= 0xA0 && n <= 0xAF) {
				out[i] = static_cast<char>(0xD1);
				out[i + 1] = static_cast<char>(n - 0x20);
			} else if (n == 0x81) {
				out[i] = static_cast<char>(0xD1);
				out[i + 1] = static_cast<char>(0x91);
			}
			++i;
		}
	}
	return out;
}
static void convert_single_file(const fs::path& path, const fs::path& out_dir = {}, const fs::path& rel_prefix = {}) {
	std::ifstream in(path, std::ios::binary);
	std::vector<uint8_t> raw_bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	if (raw_bytes.size() < 117) {
		std::cout << "[SKIPPED] " << (rel_prefix / path.filename()).make_preferred().string() << ": LOW FILE SIZE (" << raw_bytes.size() << " byte(s))\n";
		return;
	}
	std::vector<uint8_t> qr_binary = {0x0F, 0x01};
	qr_binary.insert(qr_binary.end(), raw_bytes.begin() + 4, raw_bytes.begin() + 117);
	std::string qr_text = NUX_HEADER + base64_encode(qr_binary);
	int ver = choose_version(qr_text.size());
	Matrix mat = make_matrix(ver, build_stream(qr_text, ver));
	fs::path target_dir = out_dir.empty() ? path.parent_path() : out_dir;
	fs::path out_png = target_dir / (path.stem().string() + ".png");
	save_png(mat, out_png, 12, 4);
	fs::path disp_in = (rel_prefix / path.filename()).make_preferred();
	fs::path disp_out = (rel_prefix / out_png.filename()).make_preferred();
	std::cout << "[OK] " << disp_in.string() << " -> " << disp_out.string() << " (Version: " << ver << ", " << mat.size() << "x" << mat.size() << ")\n";
}
static bool is_patch_file(const fs::path& p) {
	std::string ext = to_lower_utf8(p.extension().string());
	return ext == ".mppropatch" || ext == ".mspropatch" || ext == ".mspatch";
}
static std::vector<fs::path> scan_directory(const fs::path& root_dir) {
	std::vector<fs::path> found;
	std::error_code ec;
	if (!fs::exists(root_dir, ec) || !fs::is_directory(root_dir, ec)) return found;
	fs::recursive_directory_iterator it(
		root_dir,
		fs::directory_options::skip_permission_denied,
		ec
	);
	for (const auto& entry : it) {
		if (entry.is_regular_file(ec) && is_patch_file(entry.path())) found.push_back(entry.path());
	}
	std::sort(found.begin(), found.end(), [&root_dir](const fs::path& a, const fs::path& b) {
		std::error_code rel_ec;
		std::string rel_a = fs::relative(a, root_dir, rel_ec).generic_string();
		std::string rel_b = fs::relative(b, root_dir, rel_ec).generic_string();
		bool dir_a = rel_a.find('/') != std::string::npos;
		bool dir_b = rel_b.find('/') != std::string::npos;
		if (dir_a != dir_b) return dir_a > dir_b;
		return rel_a < rel_b;
	});
	return found;
}
static void batch_convert_path(const fs::path& target) {
	std::error_code ec;
	if (!fs::exists(target, ec)) {
		std::cout << "FATAL ERROR: (404) Path wasn't found -> \"" << target.string() << "\"!\n";
		return;
	}
	if (fs::is_regular_file(target, ec)) {
		try {
			convert_single_file(target);
		} catch (const std::exception& err) {
			std::cout << "[FATAL ERROR] \"" << target.filename().string() << "\": " << err.what() << "\n";
		}
		return;
	}
	if (fs::is_directory(target, ec)) {
		std::vector<fs::path> patches = scan_directory(target);
		if (patches.empty()) {
			std::cout << "No files found (.mppropatch / .mspropatch / .mspatch) in: \"" << target.string() << "\"\n";
			return;
		}
		fs::path out_folder = target / "qr_png";
		fs::create_directories(out_folder, ec);
		std::cout << "Presets found: " << patches.size() << ". Saving PNG to: \"" << out_folder.string() << "\"\n\n";
		size_t ok_count = 0;
		for (const auto& patch : patches) {
			fs::path rel_dir = fs::relative(patch.parent_path(), target, ec);
			bool is_root = rel_dir.empty() || rel_dir == ".";
			fs::path dest_dir = is_root ? out_folder : (out_folder / rel_dir);
			fs::path rel_prefix = is_root ? fs::path{} : rel_dir;
			try {
				fs::create_directories(dest_dir, ec);
				convert_single_file(patch, dest_dir, rel_prefix);
				++ok_count;
			} catch (const std::exception& err) {
				std::cout << "[FATAL ERROR] \"" << (rel_prefix / patch.filename()).make_preferred().string() << "\": " << err.what() << "\n";
			}
		}
		std::cout << "\nFinished! Processed: " << ok_count << " / " << patches.size() << " files!\n";
	}
}
static void batch_convert(const std::string& input_path) {
	#ifdef _WIN32
		fs::path target = fs::u8path(clean_cli_path(input_path));
	#else
		fs::path target(clean_cli_path(input_path));
	#endif
	batch_convert_path(target);
}
static void print_scan_results(const fs::path& root_dir, const std::vector<fs::path>& files) {
	std::error_code ec;
	std::cout << "PWD: " << fs::weakly_canonical(root_dir, ec).string() << "\n";
	if (files.empty()) {
		std::cout << "No patch files found (.mppropatch / .mspropatch / .mspatch).\n";
		return;
	}
	for (size_t i = 0; i < files.size(); ++i) {
		fs::path rel = fs::relative(files[i], root_dir, ec);
		std::cout << i << ": " << rel.make_preferred().string() << "\n";
	}
}
bool hasTargetExtension(const fs::path& p, const std::string& targetExt = ".mspropatch") {
    std::string ext = p.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext == targetExt;
}
std::vector<fs::path> scanDirectory(const fs::path& rootDir) {
    std::vector<fs::path> found;
    std::error_code ec;
    if (!fs::exists(rootDir, ec) || !fs::is_directory(rootDir, ec)) return found;
    fs::recursive_directory_iterator it(
        rootDir,
        fs::directory_options::skip_permission_denied,
        ec
    );
    for (const auto& entry : it) {
        if (entry.is_regular_file(ec) && hasTargetExtension(entry.path())) found.push_back(entry.path());
    }
    std::sort(found.begin(), found.end(), [&rootDir](const fs::path& a, const fs::path& b) {
        std::error_code relEc;
        auto relA = fs::relative(a, rootDir, relEc).generic_string();
        auto relB = fs::relative(b, rootDir, relEc).generic_string();
        bool dirA = relA.find('/') != std::string::npos;
        bool dirB = relB.find('/') != std::string::npos;
        if (dirA != dirB) return dirA > dirB;
        return relA < relB;
    });
    return found;
}
void printScanResults(const fs::path& rootDir, const std::vector<fs::path>& files) {
    std::error_code ec;
    std::cout << "PWD: " << fs::weakly_canonical(rootDir, ec).string() << "\n";
    if (files.empty()) {
        std::cout << "No .mspropatch files found.\n";
        return;
    }
    for (size_t i = 0; i < files.size(); ++i) {
        fs::path rel = fs::relative(files[i], rootDir, ec);
        std::cout << i << ": " << rel.make_preferred().string() << "\n";
    }
}
static std::vector<fs::path> get_cli_args(int argc, char** argv) {
	std::vector<fs::path> args;
	#ifdef _WIN32
		int wargc = 0;
		LPWSTR* wargv = CommandLineToArgvW(GetCommandLineW(), &wargc);
		if (wargv) {
			for (int i = 1; i < wargc; ++i) { args.emplace_back(wargv[i]); }
			LocalFree(wargv);
			return args;
		}
	#endif
	for (int i = 1; i < argc; ++i) {args.emplace_back(clean_cli_path(argv[i])); }
	return args;
}
static bool is_all_digits(const std::string& s) {
	return !s.empty() && std::all_of(s.begin(), s.end(), [](unsigned char c) { return std::isdigit(c); });
}

int main(int argc, char** argv) {
	#ifdef _WIN32
		SetConsoleOutputCP(CP_UTF8);
		SetConsoleCP(CP_UTF8);
	#endif
	std::vector<fs::path> cli_targets = get_cli_args(argc, argv);
	if (!cli_targets.empty()) {
		for (const auto& target : cli_targets) {
			batch_convert_path(target);
		}
		return 0;
	}
	static const std::unordered_set<std::string> EXIT_COMMANDS = {
		"q", "й", "exit", "e", "quit", "выход", "в", "стоп", "хватит",
		"заебал", "бля", "заебал!", "бля!", "хорош", "хорош!", "харош", "харош!",
		"иди нахуй", "иди на хуй", "иди нахуй!", "иди на хуй!", "в пизду", "в пизду!"
	};
	static const std::unordered_set<std::string> ALL_COMMANDS = {
		"all", "*", "все", "всё"
	};
	fs::path pwd = fs::current_path();
	std::vector<fs::path> local_files = scan_directory(pwd);
	print_scan_results(pwd, local_files);
	std::cout << "\n";
	std::string raw_in;
	while (true) {
		if (!local_files.empty()) std::cout << "Enter index (0.." << (local_files.size() - 1) << "), 'all' for PWD batch, path, or 'q' to exit: ";
		else std::cout << "Input path for patch or folder (for batch conversion) or 'q' for exit: ";
		if (!std::getline(std::cin, raw_in)) {
			std::cout << "\nOkay, okay... Gonna killin myself, damn ya...\n";
			break;
		}
		std::string trimmed = trim_str(raw_in);
		if (trimmed.empty()) continue;
		std::string low = to_lower_utf8(trimmed);
		if (EXIT_COMMANDS.count(low)) {
			std::cout << "Well... Oky have fun...\n";
			break;
		}
		if (!local_files.empty() && ALL_COMMANDS.count(low)) {
			batch_convert_path(pwd);
			std::cout << "\n";
			continue;
		}
		if (!local_files.empty() && is_all_digits(trimmed)) {
			try {
				size_t idx = std::stoull(trimmed);
				if (idx < local_files.size()) {
					convert_single_file(local_files[idx]);
					std::cout << "\n";
					continue;
				}
			} catch (...) {}
		}
		batch_convert(trimmed);
		std::cout << "\n";
	}
	return 0;
}
