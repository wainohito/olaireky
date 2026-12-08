// The rows: one a program (or an other end), small, so that the whole is
// seen at once (../olaireky.md §6.2). A row opens to show where (or who),
// and by which protocol and port.
import SwiftUI

struct TrafficList: View {
	@EnvironmentObject var model: Model
	@State private var open: Set<String> = []

	var body: some View {
		List {
			ForEach(model.items) { item in
				VStack(alignment: .leading, spacing: 0) {
					TrafficRow(item: item, open: open.contains(item.id))
						.contentShape(Rectangle())
						.onTapGesture {
							if open.contains(item.id) { open.remove(item.id) } else { open.insert(item.id) }
						}
					if open.contains(item.id) {
						Breakdown(item: item)
							.padding(.vertical, 4)
					}
				}
				.listRowInsets(EdgeInsets(top: 1, leading: 6, bottom: 1, trailing: 10))
			}
		}
		.listStyle(.inset)
		.alternatingRowBackgrounds()
		.onChange(of: model.by) { _, _ in open.removeAll() }
	}
}

/// The widths of the columns, the same in every row.
enum Column {
	static let name: CGFloat = 190
	static let bar: CGFloat = 170
	static let amount: CGFloat = 74
	static let spark: CGFloat = 84
}

struct TrafficRow: View {
	@EnvironmentObject var model: Model
	let item: Item
	let open: Bool

	var byRemote: Bool { model.by == "remote" }

	var body: some View {
		HStack(spacing: 8) {
			Image(systemName: "chevron.right")
				.font(.caption2.weight(.semibold))
				.foregroundStyle(.tertiary)
				.rotationEffect(.degrees(open ? 90 : 0))
				.frame(width: 10)
			icon.frame(width: 18, height: 18)
			Text(title)
				.lineLimit(1)
				.truncationMode(.middle)
				.frame(width: Column.name, alignment: .leading)
				.help(subtitle)
			Bar(rx: item.rx, tx: item.tx, scale: model.scale)
				.frame(width: Column.bar, height: 9)
			Group {
				(Text("↓").foregroundStyle(Palette.rx) + Text(Words.bytes(item.rx)))
					.frame(width: Column.amount, alignment: .trailing)
				(Text("↑").foregroundStyle(Palette.tx) + Text(Words.bytes(item.tx)))
					.frame(width: Column.amount, alignment: .trailing)
			}
			.font(.callout.monospacedDigit())
			Sparkline(points: item.points, since: model.since, until: model.until, step: model.step)
				.frame(width: Column.spark, height: 16)
			parts
				.frame(maxWidth: .infinity, alignment: .leading)
		}
		.frame(height: 22)
	}

	@ViewBuilder var icon: some View {
		if item.isRest {
			Image(systemName: "ellipsis.circle").foregroundStyle(.secondary)
		} else if byRemote {
			Image(systemName: Words.placeSymbol(item.o["where"] as? String)).foregroundStyle(.secondary)
		} else {
			Image(nsImage: model.icon(item.o)).resizable()
		}
	}

	var title: String {
		if item.isRest { return T("Other (\(item.o["count"] as? Int ?? 0))", "その他（\(item.o["count"] as? Int ?? 0) 件）") }
		return byRemote ? Words.peer(item.o) : Words.name(item.o)
	}

	var subtitle: String {
		if item.isRest { return "" }
		if byRemote {
			return [Words.place(item.o["where"] as? String), item.o["ip"] as? String].compactMap { $0 }.joined(separator: " · ")
		}
		return item.o["exe"] as? String ?? item.o["app"] as? String ?? ""
	}

	/// The main parts, in a line: "cdn… 55% · video… 20% · 3 more"; by
	/// other end, the apps' icons first.
	@ViewBuilder var parts: some View {
		if item.isRest {
			Text((item.o["rows"] as? [[String: Any]] ?? []).prefix(4).map { byRemote ? Words.peer($0) : Words.name($0) }
				.joined(separator: " · "))
				.font(.caption).foregroundStyle(.secondary).lineLimit(1)
		} else {
			HStack(spacing: 4) {
				if byRemote {
					ForEach(Array(item.parts.prefix(4).enumerated()), id: \.offset) { _, p in
						Image(nsImage: model.icon(p)).resizable().frame(width: 14, height: 14)
							.help(Words.name(p))
					}
				}
				Text(summary).font(.caption).foregroundStyle(.secondary).lineLimit(1).truncationMode(.tail)
			}
		}
	}

	var summary: String {
		let parts = Words.merged(item.parts, byApp: byRemote)
		let shown = parts.prefix(2).map { p -> String in
			let name = byRemote ? Words.name(p) : Words.peer(p)
			return "\(name) \(Words.percent((p["rx"] as? Int ?? 0) + (p["tx"] as? Int ?? 0), of: item.total))"
		}
		let more = item.partCount - (item.parts.count - parts.count) - shown.count
		return (shown + (more > 0 ? [T("\(more) more", "他 \(more)")] : [])).joined(separator: " · ")
	}
}

/// Received then sent, end to end, on the scale all rows share.
struct Bar: View {
	let rx: Int
	let tx: Int
	let scale: Int

	var body: some View {
		GeometryReader { g in
			let w = g.size.width
			let r = CGFloat(rx) / CGFloat(scale) * w
			let t = CGFloat(tx) / CGFloat(scale) * w
			ZStack(alignment: .leading) {
				Capsule().fill(.quaternary)
				HStack(spacing: 0) {
					Rectangle().fill(Palette.rx).frame(width: max(r, rx > 0 ? 1 : 0))
					Rectangle().fill(Palette.tx).frame(width: max(t, tx > 0 ? 1 : 0))
				}
				.clipShape(Capsule())
			}
		}
	}
}

/// The bytes over the span, a column a slot, each row on its own scale.
struct Sparkline: View {
	let points: [Point]
	let since: Int
	let until: Int
	let step: Int

	var body: some View {
		Canvas { c, size in
			guard until > since, step > 0 else { return }
			let slots = max(1, (until - since + step - 1) / step)
			let w = size.width / CGFloat(slots)
			let top = CGFloat(max(1, points.map { $0.rx + $0.tx }.max() ?? 1))
			c.fill(Path(CGRect(x: 0, y: size.height - 0.5, width: size.width, height: 0.5)), with: .color(.secondary.opacity(0.4)))
			for p in points {
				let i = (p.t - since) / step
				guard i >= 0, i < slots else { continue }
				let h = max(1, CGFloat(p.rx + p.tx) / top * size.height)
				let rect = CGRect(x: CGFloat(i) * w, y: size.height - h, width: max(1, w - 0.5), height: h)
				c.fill(Path(rect), with: .color(Palette.rx.opacity(0.75)))
			}
		}
		.help(T("Over the span chosen", "選んだ期間の推移"))
	}
}

/// An open row: its other ends (or programs) with how much each, and its ports.
struct Breakdown: View {
	@EnvironmentObject var model: Model
	let item: Item

	var byRemote: Bool { model.by == "remote" }

	var rows: [[String: Any]] {
		item.isRest ? item.o["rows"] as? [[String: Any]] ?? [] : Words.merged(item.parts, byApp: byRemote)
	}

	var body: some View {
		VStack(alignment: .leading, spacing: 3) {
			ForEach(Array(rows.prefix(item.isRest ? 30 : 8).enumerated()), id: \.offset) { _, p in
				// The row's columns: the name indented under the row's name.
				HStack(spacing: 8) {
					Color.clear.frame(width: 10 + 8 + 18, height: 1)
					partIcon(p).frame(width: 14, height: 14)
					Text(partName(p))
						.lineLimit(1)
						.truncationMode(.middle)
						// The row's chevron, icon and name take 10+8+18+8+name; here the
						// room and the small icon take 36+8+14+8: the bar lands under the row's.
						.frame(width: Column.name - 22, alignment: .leading)
						.textSelection(.enabled)
						.help(partHelp(p))
					Bar(rx: p["rx"] as? Int ?? 0, tx: p["tx"] as? Int ?? 0, scale: max(1, item.isRest ? model.scale : item.total))
						.frame(width: Column.bar, height: 6)
					(Text("↓").foregroundStyle(Palette.rx) + Text(Words.bytes(p["rx"] as? Int ?? 0)))
						.frame(width: Column.amount, alignment: .trailing)
					(Text("↑").foregroundStyle(Palette.tx) + Text(Words.bytes(p["tx"] as? Int ?? 0)))
						.frame(width: Column.amount, alignment: .trailing)
					Text(Words.percent((p["rx"] as? Int ?? 0) + (p["tx"] as? Int ?? 0), of: item.total))
						.foregroundStyle(.secondary)
						.frame(width: Column.spark, alignment: .leading)
					if !partsAreApps, let place = p["where"] as? String, !["internet", "unknown"].contains(place) {
						Text(Words.place(place)).foregroundStyle(.secondary)
					}
				}
				.font(.caption.monospacedDigit())
			}
			if !item.isRest, item.partCount > item.parts.count {
				Text(T("… and \(item.partCount - item.parts.count) more", "…ほか \(item.partCount - item.parts.count) 件"))
					.font(.caption).foregroundStyle(.tertiary)
					.padding(.leading, 10 + 8 + 18 + 8)
			}
			if !item.ports.isEmpty {
				Text(T("By port: ", "ポート別：") + item.ports.map { p in
					let port = p["port"] as? Int ?? 0, proto = p["proto"] as? String ?? "?"
					let use = Words.portUse(port, proto).map { " \($0)" } ?? ""
					let dir = p["dir"] as? String == "in" ? T(" (incoming)", "（受け付け）") : ""
					let what = port == 0 ? proto.uppercased() + T(" (no fixed other end)", "（相手を決めない通信）") : "\(port)/\(proto)\(use)\(dir)"
					return "\(what) \(Words.percent((p["rx"] as? Int ?? 0) + (p["tx"] as? Int ?? 0), of: item.total))"
				}.joined(separator: " · "))
				.font(.caption)
				.foregroundStyle(.secondary)
				.padding(.leading, 10 + 8 + 18 + 8)
				.padding(.top, 2)
			}
		}
	}

	/// In the other ends of a program; or the programs of an other end (and of "Other", the rows themselves).
	var partsAreApps: Bool { item.isRest ? !byRemote : byRemote }

	@ViewBuilder func partIcon(_ p: [String: Any]) -> some View {
		if partsAreApps {
			Image(nsImage: model.icon(p)).resizable()
		} else {
			Image(systemName: Words.placeSymbol(p["where"] as? String)).foregroundStyle(.secondary)
		}
	}

	func partName(_ p: [String: Any]) -> String {
		partsAreApps ? Words.name(p) : Words.peer(p)
	}

	func partHelp(_ p: [String: Any]) -> String {
		partsAreApps ? (p["exe"] as? String ?? p["app"] as? String ?? "")
			: [Words.place(p["where"] as? String), p["ip"] as? String].compactMap { $0 }.joined(separator: " · ")
	}
}
