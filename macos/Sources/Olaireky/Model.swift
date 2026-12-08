// What the window shows, fetched from whitegated every few seconds while it is open.
import AppKit
import Foundation

/// The spans the window offers.
enum Period: String, CaseIterable, Identifiable {
	case hour = "1h", day = "24h", week = "7d", month = "30d"
	var id: String { rawValue }
	var seconds: Int {
		switch self {
		case .hour: return 3600
		case .day: return 86400
		case .week: return 7 * 86400
		case .month: return 30 * 86400
		}
	}
	/// The sparklines' slot: about 30 of them.
	var step: Int {
		switch self {
		case .hour: return 120
		case .day: return 3600
		case .week: return 6 * 3600
		case .month: return 86400
		}
	}
	/// How often to fetch again: the short spans change by the second.
	var every: Int { self == .hour ? 5 : 30 }
	var label: String {
		switch self {
		case .hour: return T("1 hour", "1時間")
		case .day: return T("24 hours", "24時間")
		case .week: return T("7 days", "7日")
		case .month: return T("30 days", "30日")
		}
	}
}

/// A row: a program (by app) or an other end (by remote), with its parts
/// (the other ends, or the programs), its ports and its sparkline.
struct Item: Identifiable {
	let id: String
	let o: [String: Any]
	var rx: Int { o["rx"] as? Int ?? 0 }
	var tx: Int { o["tx"] as? Int ?? 0 }
	var total: Int { rx + tx }
	var parts: [[String: Any]] { (o["remotes"] ?? o["apps"]) as? [[String: Any]] ?? [] }
	var partCount: Int { (o["remote_count"] ?? o["app_count"]) as? Int ?? parts.count }
	var ports: [[String: Any]] { o["ports"] as? [[String: Any]] ?? [] }
	var points: [Point] = []
	/// "Other": the rows past the top ones, added up.
	var isRest = false
}

struct Point {
	var t: Int
	var rx: Int
	var tx: Int
}

@MainActor
final class Model: ObservableObject {
	static let shared = Model()

	@Published var span: Period = Period(rawValue: UserDefaults.standard.string(forKey: "span") ?? "") ?? .day {
		didSet { UserDefaults.standard.set(span.rawValue, forKey: "span"); refresh(now: true) }
	}
	/// "app" or "remote".
	@Published var by: String = UserDefaults.standard.string(forKey: "by") ?? "app" {
		didSet { UserDefaults.standard.set(by, forKey: "by"); refresh(now: true) }
	}
	/// Whether to count what stays inside this Mac (it is counted twice:
	/// sent by one program, received by another).
	@Published var inside: Bool = UserDefaults.standard.bool(forKey: "inside") {
		didSet { UserDefaults.standard.set(inside, forKey: "inside"); refresh(now: true) }
	}

	@Published var items: [Item] = []
	@Published var rx = 0
	@Published var tx = 0
	/// The sparklines' common slots, from since to now.
	@Published var since = 0
	@Published var until = 0
	@Published var step = 60
	@Published var status: [String: Any] = [:]
	/// Why nothing can be shown, if so: "missing" (whitegated isn't
	/// installed), "stopped", "old" (it keeps no traffic), "error".
	@Published var problem: String?
	@Published var problemDetail = ""
	@Published var loaded = false

	/// How many rows; the rest go into "Other".
	let top = 20
	var windowOpen = false
	private var busy = false
	private var last = Date.distantPast
	private var ticker: Timer?
	private var icons: [String: NSImage] = [:]

	init() {
		ticker = Timer.scheduledTimer(withTimeInterval: 1, repeats: true) { [weak self] _ in
			MainActor.assumeIsolated { self?.refresh() }
		}
	}

	/// Fetches again when it is time (now: at once, as after a change of span).
	func refresh(now: Bool = false) {
		guard windowOpen, !busy else { return }
		guard now || Date().timeIntervalSince(last) >= Double(span.every) else { return }
		busy = true
		last = Date()
		let span = span, by = by, inside = inside, top = top
		DispatchQueue.global(qos: .userInitiated).async {
			let result = Result { try Self.fetch(span: span, by: by, inside: inside, top: top) }
			DispatchQueue.main.async {
				self.busy = false
				switch result {
				case .success(let r):
					// Changed while fetching: fetch again.
					if span != self.span || by != self.by || inside != self.inside {
						self.refresh(now: true)
						return
					}
					self.apply(r)
				case .failure(let e):
					self.problemDetail = "\(e)"
					self.problem = !Service.installed ? "missing" : e is OldService ? "old"
						: (e as? ServiceError)?.unreachable == false ? "error" : "stopped"
					self.loaded = true
				}
			}
		}
	}

	struct OldService: Error {}

	struct Fetched {
		var status: [String: Any]
		var totals: [String: Any]
		var series: [String: Any]
	}

	nonisolated static func fetch(span: Period, by: String, inside: Bool, top: Int) throws -> Fetched {
		let status = try Service.call("GetStatus") as? [String: Any] ?? [:]
		guard (status["features"] as? [String] ?? []).contains("traffic") else { throw OldService() }
		var q: [String: Any] = ["since": -span.seconds, "by": by, "top": 8]
		if !inside { q["where"] = ["internet", "lan", "vm", "unknown"] }
		let totals = try Service.call("GetTraffic", [q]) as? [String: Any] ?? [:]
		q["step"] = span.step
		q["top"] = nil
		// Without it, the rows still show, without their sparklines.
		let series = (try? Service.call("GetTrafficSeries", [q])) as? [String: Any] ?? [:]
		return Fetched(status: status, totals: totals, series: series)
	}

	func apply(_ r: Fetched) {
		problem = nil
		loaded = true
		status = r.status
		rx = r.totals["rx"] as? Int ?? 0
		tx = r.totals["tx"] as? Int ?? 0
		until = r.totals["until"] as? Int ?? Int(Date().timeIntervalSince1970)
		step = r.series["step"] as? Int ?? span.step
		since = until - span.seconds
		var lines: [String: [Point]] = [:]
		for s in r.series["series"] as? [[String: Any]] ?? [] {
			let points = (s["points"] as? [[Int]] ?? []).compactMap { p in p.count == 3 ? Point(t: p[0], rx: p[1], tx: p[2]) : nil }
			lines[Self.key(s, by: by)] = points
		}
		var rows = r.totals["rows"] as? [[String: Any]] ?? []
		if by == "remote" { rows = Self.mergeAlike(rows, lines: &lines) }
		// "Other" for two or more: one is shown as itself.
		let shown = rows.count > top + 1 ? top : rows.count
		var list = rows.prefix(shown).map { o -> Item in
			var i = Item(id: Self.key(o, by: by), o: o)
			i.points = lines[i.id] ?? []
			return i
		}
		if rows.count > shown {
			let rest = rows.dropFirst(shown)
			var o: [String: Any] = ["rx": rest.reduce(0) { $0 + ($1["rx"] as? Int ?? 0) },
				"tx": rest.reduce(0) { $0 + ($1["tx"] as? Int ?? 0) }]
			o["count"] = rest.count
			// Opened, it lists its own rows, the largest first.
			o["rows"] = Array(rest)
			var i = Item(id: "\u{0}rest", o: o)
			i.isRest = true
			var slots: [Int: Point] = [:]
			for r in rest {
				for p in lines[Self.key(r, by: by)] ?? [] {
					var q = slots[p.t] ?? Point(t: p.t, rx: 0, tx: 0)
					q.rx += p.rx
					q.tx += p.tx
					slots[p.t] = q
				}
			}
			i.points = slots.keys.sorted().map { slots[$0]! }
			list.append(i)
		}
		items = list
	}

	/// Other ends shown alike (the addresses of Apple's privacy relay
	/// recorded before whitegated grouped them) as one row, sparklines too.
	static func mergeAlike(_ rows: [[String: Any]], lines: inout [String: [Point]]) -> [[String: Any]] {
		var out: [[String: Any]] = []
		var at: [String: Int] = [:]
		for o in rows {
			let name = "\(Words.peer(o))|\(o["where"] as? String ?? "")"
			guard let i = at[name] else {
				at[name] = out.count
				out.append(o)
				continue
			}
			var m = out[i]
			for k in ["rx", "tx", "flows"] { m[k] = (m[k] as? Int ?? 0) + (o[k] as? Int ?? 0) }
			m["apps"] = Words.merged((m["apps"] as? [[String: Any]] ?? []) + (o["apps"] as? [[String: Any]] ?? []), byApp: true)
			m["app_count"] = max(m["app_count"] as? Int ?? 0, o["app_count"] as? Int ?? 0)
			var ports: [String: [String: Any]] = [:]
			for p in (m["ports"] as? [[String: Any]] ?? []) + (o["ports"] as? [[String: Any]] ?? []) {
				let k = "\(p["proto"] ?? "")|\(p["dir"] ?? "")|\(p["port"] ?? "")"
				var q = ports[k] ?? p
				if ports[k] != nil {
					q["rx"] = (q["rx"] as? Int ?? 0) + (p["rx"] as? Int ?? 0)
					q["tx"] = (q["tx"] as? Int ?? 0) + (p["tx"] as? Int ?? 0)
				}
				ports[k] = q
			}
			m["ports"] = ports.values.sorted { ($0["rx"] as? Int ?? 0) + ($0["tx"] as? Int ?? 0) > ($1["rx"] as? Int ?? 0) + ($1["tx"] as? Int ?? 0) }
			// The sparkline: both, slot by slot, under the kept row's key.
			var slots: [Int: Point] = [:]
			for p in (lines[key(m, by: "remote")] ?? []) + (lines[key(o, by: "remote")] ?? []) {
				var q = slots[p.t] ?? Point(t: p.t, rx: 0, tx: 0)
				q.rx += p.rx
				q.tx += p.tx
				slots[p.t] = q
			}
			lines[key(m, by: "remote")] = slots.keys.sorted().map { slots[$0]! }
			out[i] = m
		}
		return out.sorted { ($0["rx"] as? Int ?? 0) + ($0["tx"] as? Int ?? 0) > ($1["rx"] as? Int ?? 0) + ($1["tx"] as? Int ?? 0) }
	}

	/// What a row and its sparkline are matched by.
	nonisolated static func key(_ o: [String: Any], by: String) -> String {
		by == "remote" ? "\(o["remote"] as? String ?? "")|\(o["where"] as? String ?? "")"
			: "\(o["app"] as? String ?? "?")|\((o["uid"] as? Int).map(String.init) ?? "-1")"
	}

	/// The largest row's bytes: the bars' common scale.
	var scale: Int { max(1, items.map(\.total).max() ?? 1) }

	/// The app's icon, else a program's.
	func icon(_ o: [String: Any]) -> NSImage {
		let path = o["bundle"] as? String ?? o["exe"] as? String
		guard let path, path.hasSuffix(".app") else { return NSWorkspace.shared.icon(for: .unixExecutable) }
		if let i = icons[path] { return i }
		let i = NSWorkspace.shared.icon(forFile: path)
		icons[path] = i
		return i
	}
}
