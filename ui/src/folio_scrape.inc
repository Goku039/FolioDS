// Called only by the explicit DS scan action. No libretro probe, cover
// downloads, gamelist rewrites or writes beside a game on either card.
static bool writeScanFile(const std::string& path, const std::string& bytes)
{
	std::string tmp = path + ".part";
	FILE* fp = fopen(tmp.c_str(), "wb");
	if (!fp) return false;
	bool ok = fwrite(bytes.data(), 1, bytes.size(), fp) == bytes.size()
		&& !fflush(fp) && !fsync(fileno(fp));
	if (fclose(fp) || !ok || rename(tmp.c_str(), path.c_str())) { unlink(tmp.c_str()); return false; }
	return true;
}

// Compiled into banana-scrape so the device never needs a metadata download.
static const char* launchBoxFront(const std::string& id)
{
	struct Front { char code[5], file[44]; };
	static constexpr Front fronts[] = {
#include "folio_fronts.inc"
	};
	auto it = std::lower_bound(std::begin(fronts), std::end(fronts), id,
		[](const Front& f, const std::string& k) { return f.code < k; });
	return it != std::end(fronts) && it->code == id ? it->file : nullptr;
}

// A few verified cartridge scans include a wide border. Keep the normal
// aspect limit for network responses and unknown images. Recognize only
// these specific local PNGs, including when read back from the TF1 cache.
// CRC here identifies an edition. All size and decode checks still apply.
static bool knownWideScan(const std::string& id, const std::string& body)
{
	struct Scan { char code[5]; size_t size; unsigned crc; };
	static constexpr Scan scans[] = {
		{"AD7E",138508,0xdea54e7au}, {"AH6E",532000,0xa0a30603u},
		{"AH8J",621451,0x5da1901bu}, {"AVKJ",310766,0xf9141734u},
		{"BKKJ",326098,0xb6c5c4e6u}, {"BTCE",447103,0xbffa9fd7u},
		{"BYUP",180682,0x3e6b6ddeu}, {"C4ES",368550,0xf6326da5u},
		{"CNAF",245403,0x835b5cfau}, {"CPHP",204186,0xbebaea69u},
		{"TBLD",392820,0xf3732cc1u}, {"YRCS",200183,0x38817433u},
		{"YYWF",230748,0xe1e6f7d7u},
	};
	for (const auto& scan : scans)
		if (body.size() == scan.size && id == scan.code)
			return crc32(0, reinterpret_cast<const Bytef*>(body.data()), body.size()) == scan.crc;
	return false;
}

// Keep the cache PNG-only for existing launchers. Convert JPEG fronts once.
static bool cardPng(std::string& body, bool allowJpeg = false, const std::string& localId = {})
{
	int w, h, components;
	auto bytes = reinterpret_cast<const unsigned char*>(body.data());
	bool jpeg = allowJpeg && body.size() >= 4 && bytes[0] == 0xff && bytes[1] == 0xd8
		&& bytes[body.size()-2] == 0xff && bytes[body.size()-1] == 0xd9;
	if (body.size() < 32 || body.size() > 4*1024*1024 || (!jpeg && (memcmp(bytes, "\211PNG\r\n\032\n", 8)
			|| memcmp(bytes + body.size() - 8, "IEND\256\102\140\202", 8)))
		|| !stbi_info_from_memory(bytes, body.size(), &w, &h, &components)
		|| w < 120 || h < 120 || w > 2048 || h > 2048 || w*100 < h*82 || w*100 > h*110
		|| (w*100 > h*103 && (jpeg || localId.empty() || !knownWideScan(localId, body)))) return false;
	auto pixels = stbi_load_from_memory(bytes, body.size(), &w, &h, &components, 4);
	if (!pixels) return false;
	bool ok = true;
	if (jpeg)
	{
		auto encode = [&]() {
			body.clear();
			return stbi_write_png_to_func([](void* out, void* data, int n) {
				static_cast<std::string*>(out)->append(static_cast<const char*>(data), n);
			}, &body, w, h, 4, pixels, w*4) && !body.empty();
		};
		ok = encode();
		// A small JPEG can expand past the PNG cache limit. Keep the original
		// on TF2 and average 2x2 blocks in place for the cached copy only.
		while (ok && body.size() > 4*1024*1024 && w >= 240 && h >= 240) {
			const int width = w / 2, height = h / 2;
			for (int y = 0; y < height; ++y)
				for (int x = 0; x < width; ++x) {
					const auto* src = pixels + (2*y*w + 2*x)*4;
					auto* dest = pixels + (y*width + x)*4;
					for (int c = 0; c < 4; ++c)
						dest[c] = (src[c] + src[4+c] + src[4*w+c] + src[4*w+4+c] + 2) / 4;
				}
			w = width;
			h = height;
			ok = encode();
		}
		ok = ok && body.size() <= 4*1024*1024 && w*100 >= h*82 && w*100 <= h*103;
	}
	stbi_image_free(pixels);
	return ok;
}

static std::string cardRegion(char suffix)
{
	switch (suffix)
	{
		case 'E': case 'O': return "US";
		case 'J': return "JA";
		case 'P': case 'X': case 'Y': return "EN";
		case 'D': return "DE";
		case 'F': return "FR";
		case 'I': return "IT";
		case 'S': return "ES";
		case 'K': return "KO";
		case 'U': return "AU";
		case 'H': return "NL";
		case 'C': return "ZH";
		default: return {};
	}
}

// The scanner can wait in the background without keeping the handheld
// awake. Never remove another job's sleep inhibitor.
static void scrapeAwake(bool active)
{
	const std::string path = RUN + "/awake.pid";
	int owner = 0;
	std::ifstream(path) >> owner;
	if (active) {
		if (owner > 0 && owner != getpid() && kill(owner, 0) == 0) return;
		std::ofstream(path) << getpid() << "\n";
	} else if (owner == getpid()) unlink(path.c_str());
}

using CardClock = std::chrono::steady_clock;
struct CardSource
{
	std::string name, base, cooldown, problem;
	int failures = 0, limits = 0;
	bool stopped = false;
	CardClock::time_point next{}, resume{};

	CardSource(std::string label, std::string url) :
		name(label), base(url), cooldown(RUN + "/cards-" + label + ".until")
	{
		// /run is cleared on reboot. Reopening Settings or requesting a
		// single game must not bypass a cooldown received by a bulk scan.
		int64_t until = 0;
		std::ifstream saved(cooldown);
		if (saved >> until && until > 0 && until <= INT64_MAX / 1000000) {
			auto deadline = CardClock::time_point(std::chrono::milliseconds(until));
			if (deadline > CardClock::now()) {
				resume = deadline;
				int code = 0;
				problem = name + (saved >> code && code == 503 ? " HTTP 503" : " rate limited");
			}
		}
	}

	bool waiting() const { return resume != CardClock::time_point{}; }
	bool paused() const { return waiting() || stopped; }
	bool canRetry() const {
		return waiting() && !stopped && resume <= CardClock::now() + std::chrono::minutes(15);
	}

	void backoff(long code, int64_t after)
	{
		using namespace std::chrono;
		// A working fallback may satisfy every missing game during this wait.
		// Keep server deadlines across manual scans, but let a fresh scan
		// try immediately after a local Wi-Fi repair.
		bool persist = code == 429 || after > 0;
		if (code == 429) {
			stopped = ++limits > 2;
			if (after <= 0) after = limits == 1 ? 60 : 120;
		} else {
			stopped = ++failures > 2;
			if (after <= 0) after = failures == 1 ? 5 : 15;
		}
		resume = CardClock::now() + seconds(std::min<int64_t>(after, INT32_MAX));
		if (persist) {
			auto until = ceil<milliseconds>(resume.time_since_epoch()).count();
			writeScanFile(cooldown, std::to_string(until) + (code == 503 ? " 503" : ""));
		}
	}

	static bool temporary(long code, int failure)
	{
		if (code) return code == 408 || code == 500 || code == 502 || code == 503 || code == 504
			|| (code >= 520 && code <= 524);
		// libcurl transport errors only. Don't retry a rejected certificate,
		// oversized image, unsupported protocol or malformed URL.
		switch (failure) {
			case 5: case 6: case 7: // proxy DNS, host DNS, connect
			case 16: case 18: case 28: case 35: // HTTP/2, partial file, timeout, TLS handshake
			case 52: case 55: case 56: case 92: // empty response, send, receive, stream reset
				return true;
			default: return false;
		}
	}

	std::string fetch(const std::string& path, bool allowJpeg = false)
	{
		using namespace std::chrono;
		if (paused()) return {};
		std::this_thread::sleep_until(next);
		next = CardClock::now() + milliseconds(600);
		long code = 0;
		int failure = 0;
		int64_t after = 0;
		auto body = request(base + "/" + path, {}, nullptr, &code, true, &failure, &after);
		problem.clear();
		if (code == 429 || temporary(code, failure)) backoff(code, after);
		else {
			failures = 0;
			if (code == 403 || failure == 60) stopped = true;
		}
		if (code == 200 && cardPng(body, allowJpeg)) return body;
		if (code == 429) problem = name + " rate limited";
		else if (code == 403) problem = name + " denied access (403)";
		else if (!code) {
			if (failure == 28) problem = name + " timed out";
			else if (failure == 5 || failure == 6) problem = name + " DNS lookup failed";
			else if (failure == 60) problem = name + " certificate error";
			else if (failure == 23) problem = name + " image too large";
			else problem = name + " connection failed";
		} else if (code == 200) problem = name + " invalid image";
		else if (code != 404) problem = name + " HTTP " + std::to_string(code);
		return {};
	}
};

// A removable pack is untrusted. Read one bounded regular file per code,
// never traverse the pack or use a game title as a path component.
static bool readPackFile(const std::string& path, std::string& body, off_t limit)
{
	int fd = open(path.c_str(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
	if (fd < 0) return false;
	struct stat st{};
	bool ok = !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size > 0 && st.st_size <= limit;
	if (ok) {
		body.resize(st.st_size);
		for (size_t pos = 0; pos < body.size();) {
			ssize_t n = read(fd, body.data()+pos, body.size()-pos);
			if (n < 0 && errno == EINTR) continue;
			if (n <= 0) { ok = false; break; }
			pos += n;
		}
	}
	close(fd);
	return ok;
}

static bool readFront(const std::string& path, std::string& body, bool jpeg, const std::string& id)
{
	return readPackFile(path, body, 4*1024*1024) && cardPng(body, jpeg, id);
}

// A fan patch can change the header to an existing region's code. Never
// remap every copy of that code. Match one library path AND expected header.
// Values are only keys, never filenames to open. Ignore ambiguous entries.
static std::map<std::string, std::string> translationFronts(const std::string& pack)
{
	std::map<std::string, std::string> result;
	std::string text;
	if (!readPackFile(pack + "translations.tsv", text, 256*1024)) return result;
	std::istringstream input(text);
	for (std::string row; std::getline(input, row);) {
		if (!row.empty() && row.back() == '\r') row.pop_back();
		if (row.size() <= 10 || row[4] != '\t' || row[9] != '\t'
			|| row.find_first_of("\t\r", 10) != std::string::npos) continue;
		auto header = row.substr(0, 4), front = row.substr(5, 4);
		if (!banana::scans::valid(header) || !banana::scans::valid(front)
			|| front[3] != 'J' || front == "NTRJ") continue;
		auto entry = result.emplace(header + row.substr(10), front);
		if (!entry.second && entry.first->second != front) entry.first->second.clear();
	}
	return result;
}

static int scrapeCards(const std::string& conf, const std::vector<std::string>& roots, const std::string& only, bool offline)
{
	using namespace banana::scans;
	Index cache(DATA);
	mkdir((DATA + "/cache").c_str(), 0755);
	if (mkdir(cache.dir.c_str(), 0755) && errno != EEXIST) { status("error card cache"); return 1; }
	struct Entry { std::string file, rel; };
	std::vector<Entry> games;
	for (auto& sys : systems(conf))
	{
		if (sys.id != "nds" || sys.folder.empty()) continue;
		for (size_t i = 0; i < roots.size(); i++)
		{
			if (i && sys.folder[0] == '/') continue;
			std::string dir = sys.folder[0] == '/' ? sys.folder : roots[i] + "/" + sys.folder;
			std::vector<std::string> files;
			listRoms(dir, "", sys.exts, files, 0);
			for (const auto& file : files) {
				std::string rel=(i ? "@sd2/" : "") + file;
				if (only.empty() || only=="nds/"+rel) games.push_back({dir + "/" + file, rel});
			}
		}
	}
	CardSource tdb{"GameTDB", envOr("BANANA_SCRAPE_GAMETDB", "https://art.gametdb.com/ds/cart")};
	CardSource lb{"LaunchBox", envOr("BANANA_SCRAPE_LAUNCHBOX_CARDS", "https://images.launchbox-app.com")};
	std::map<std::string, std::vector<std::string>> keys;
	std::vector<std::string> ids;
	struct Task { std::string id; bool primary, backup; std::string problem; bool stalled; };
	std::vector<Task> missing;
	size_t found = 0;
	bool incomplete = false, invalidated = false;
	auto save = [&]() {
		std::string out;
		for (const auto& pair : cache.codes) out += pair.second + "\t" + pair.first + "\n";
		return writeScanFile(cache.dir + "index.tsv", out);
	};
	// Rebuild the work list from the current cards. A saved front may be
	// shared by multiple games or recovered after an interrupted index write.
	status("running 0 0 DS cards|Checking");
	const auto pack = envOr("FOLIO_TF2", "/run/sd2") + "/Folio/Cartridge Art/";
	const auto translations = translationFronts(pack);
	for (const auto& game : games)
	{
		auto k = key(game.file, game.rel);
		uint8_t header[512];
		if (k.empty()) continue;
		// FAT timestamps can collide after a file is replaced. A scanned
		// key is trustworthy only once the current header and front match.
		// Keep other keys, including duplicates on the other card.
		if (cache.codes.erase(k)) invalidated = true;
		if (!banana::nds::romHeader(game.file, header)) continue;
		std::string id((const char*)header + 12, 4);
		if (!valid(id)) continue;
		if (!translations.empty()) {
			auto it = translations.find(id + game.rel);
			if (it != translations.end() && !it->second.empty()) id = it->second;
		}
		// Shared placeholder codes do not identify a printed cartridge.
		if (id == "NTRJ" || id == "AAAA" || id == "PASS") continue;
		auto& group = keys[id];
		if (group.empty()) ids.push_back(id);
		group.push_back(k);
	}
	auto record = [&](const std::string& id) {
		for (const auto& k : keys.at(id)) cache.codes[k] = id;
		found += keys.at(id).size();
	};
	// Keep large local imports responsive. Count verified library entries,
	// not files attempted or the number of unique IDs in the pack.
	auto nextStatus = CardClock::now();
	for (const auto& id : ids)
	{
		std::string file = cache.dir + id + ".png", body;
		if (readFront(file, body, false, id)) { record(id); continue; }
		if (readFront(pack+id+".png", body, true, id) || readFront(pack+id+".jpg", body, true, id)
		        || readFront(pack+id+".jpeg", body, true, id)) {
			if (!writeScanFile(file, body)) { status("error card cache"); return 1; }
			record(id);
			if (CardClock::now() >= nextStatus) {
				status("running " + std::to_string(found) + " " + std::to_string(games.size()) + " DS cards|Checking");
				nextStatus = CardClock::now() + std::chrono::milliseconds(250);
			}
			continue;
		}
		if (!offline && !cardRegion(id[3]).empty())
			missing.push_back({id, true, launchBoxFront(id) != nullptr, {}, false});
	}
	// Publish verified matches before waiting on Wi-Fi. Only missing or
	// corrupt fronts enter the network queue, even on an explicit retry.
	if ((found || invalidated) && !missing.empty() && !save()) { status("error card cache"); return 1; }
	// Both the running meter and final result count library entries with
	// a validated front, including cached fronts shared by duplicate IDs.
	size_t downloaded = 0;
	std::string reason;
	if (offline && found < games.size()) reason = "Offline. Add fronts to TF2/Folio/Cartridge Art";
	if (!missing.empty() && !cu.load()) { status("error libcurl is missing"); return 1; }
	while (!missing.empty())
	{
		std::vector<Task> deferred;
		CardSource* first = nullptr;
		for (const auto& task : missing)
		{
			const auto& id = task.id;
			const auto progress = "running " + std::to_string(found) + " " + std::to_string(games.size()) + " DS cards|";
			const auto path = cardRegion(id[3]) + "/" + id + ".png";
			const char* alt = launchBoxFront(id);
			std::string body;
			if (task.primary && !tdb.paused()) {
				status(progress + "GameTDB");
				body = tdb.fetch(path);
			}
			if (body.empty() && task.backup && !lb.paused()) {
				status(progress + (task.primary && !tdb.problem.empty() ?
					tdb.problem + ". Trying LaunchBox." : "LaunchBox"));
				body = lb.fetch(alt, true);
			}
			if (body.empty())
			{
				// Only the sources that didn't finish this ID get another
				// chance. Never repeat 404s, refusals or successful matches.
				auto defer = [&](CardSource& source) {
					if (!source.canRetry()) return false;
					if (!first || source.resume < first->resume) first = &source;
					return true;
				};
				Task pending = task;
				auto update = [&](CardSource& source, bool& eligible) {
					if (!eligible || defer(source)) return;
					eligible = false;
					if (source.problem.empty()) return;
					bool stalled = source.paused();
					if (pending.problem.empty() || stalled) pending.problem = source.problem;
					pending.stalled |= stalled;
				};
				update(lb, pending.backup);
				update(tdb, pending.primary);
				if (pending.primary || pending.backup) {
					deferred.push_back(std::move(pending));
					continue;
				}
				if (reason.empty() || pending.stalled) reason = pending.problem;
				incomplete |= pending.stalled;
				continue;
			}
			if (!writeScanFile(cache.dir + id + ".png", body)) { status("error card cache"); return 1; }
			record(id);
			if ((++downloaded <= 2 || downloaded % 32 == 0) && !save()) { status("error card cache"); return 1; }
		}
		if (!first) break;
		if (!save()) { status("error card cache"); return 1; }
		scrapeAwake(false);
		for (;;) {
			using namespace std::chrono;
			auto left = ceil<seconds>(first->resume - CardClock::now()).count();
			if (left <= 0) break;
			status("running " + std::to_string(found) + " " + std::to_string(games.size()) +
				" DS cards|" + first->problem + ". Retry in " + std::to_string(left) + "s.");
			std::this_thread::sleep_until(std::min(first->resume, CardClock::now() + seconds(left > 60 ? 10 : 1)));
		}
		scrapeAwake(true);
		for (CardSource* source : {&tdb, &lb})
			if (source->canRetry() && source->resume <= CardClock::now()) source->resume = {};
		missing.swap(deferred);
	}
	if (!save()) { status("error card cache"); return 1; }
	std::string detail = reason.empty() ? "" : "|" + reason + (incomplete ? ". Try later." : ".");
	if (incomplete && !found) { status("error 0 " + std::to_string(games.size()) + " DS cards paused" + detail); return 1; }
	status("done " + std::to_string(found) + " " + std::to_string(games.size()) +
		(incomplete ? " cards paused" : " cards") + detail);
	return 0;
}
