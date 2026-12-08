// What Olaireky says, in the person's language (Japanese or English). The
// words follow WhiteGate Lite's (its Words.swift), so the two read alike.
import Foundation

let isJapanese = Locale.preferredLanguages.first?.hasPrefix("ja") ?? false

func T(_ en: String, _ ja: String) -> String { isJapanese ? ja : en }

enum Words {
	/// The program's own name, in the person's language where the app has one.
	static func name(_ o: [String: Any]) -> String {
		(isJapanese ? o["name_ja"] as? String : nil) ?? o["name"] as? String ?? "?"
	}

	/// Where the other end is (whitegated's "where").
	static func place(_ p: String?) -> String {
		switch p {
		case "internal": return T("Inside this Mac (the T2 chip)", "Mac の内部の部品")
		case "local": return T("This Mac", "この Mac の中")
		case "vm": return T("Virtual machines", "この Mac の仮想マシン")
		case "lan": return T("Local network", "LAN")
		case "unknown": return T("Not told", "不明")
		default: return T("Internet", "インターネット")
		}
	}

	static func placeSymbol(_ p: String?) -> String {
		switch p {
		case "internal", "local": return "laptopcomputer"
		case "vm": return "square.stack.3d.up"
		case "lan": return "house"
		case "unknown": return "questionmark.circle"
		default: return "globe"
		}
	}

	/// The other end as people read it: what it is if known, else its name
	/// (a reverse lookup's marked as such), else its address.
	static func peer(_ o: [String: Any]) -> String {
		let port = o["port"] as? Int ?? 0
		if let k = o["known"] as? String, let t = known(k, port: port) { return t }
		let remote = o["remote"] as? String ?? ""
		if remote.isEmpty { return T("(not told)", "（相手不明）") }
		if let h = o["host"] as? String, o["host_from"] as? String == "ptr", h != remote {
			return h + T(" (reverse lookup)", "（逆引き）")
		}
		return remote
	}

	/// The other ends named without a host name (WhiteGate's Known).
	static func known(_ id: String, port: Int) -> String? {
		let encrypted = port == 443 || port == 853 ? T(" (encrypted DNS)", "（暗号化 DNS）") : ""
		switch id {
		case "dns-network": return T("This network's DNS server", "このネットワークの DNS サーバー")
		case "dns-google": return "Google Public DNS" + encrypted
		case "dns-cloudflare": return "Cloudflare DNS (1.1.1.1)" + encrypted
		case "dns-quad9": return "Quad9 DNS" + encrypted
		case "dns-opendns": return "OpenDNS" + encrypted
		case "dns-adguard": return "AdGuard DNS" + encrypted
		case "apple-relay": return T("Apple's privacy relay", "Apple のプライバシー中継")
		default: return nil
		}
	}

	/// What a port is commonly for (WhiteGate's portUse).
	static func portUse(_ port: Int, _ proto: String) -> String? {
		switch port {
		case 443: return proto == "tcp" ? T("Web (encrypted)", "Web（暗号化）") : T("Web (QUIC)", "Web（QUIC）")
		case 80: return T("Web", "Web")
		case 53: return T("Name lookup", "名前の問い合わせ")
		case 853: return T("Encrypted DNS", "暗号化 DNS")
		case 123: return T("Clock", "時刻合わせ")
		case 22: return "SSH"
		case 25, 465, 587, 993, 995, 143, 110: return T("Mail", "メール")
		case 5353, 1900, 3702: return T("Finding devices", "近くの機器を探す")
		case 445, 139, 548, 2049: return T("File sharing", "ファイル共有")
		case 5900, 3389: return T("Screen sharing", "画面共有")
		case 5223: return T("Apple notifications", "Apple の通知")
		default: return nil
		}
	}

	/// The parts named alike as one (the addresses of Apple's privacy
	/// relay, say), the largest first.
	static func merged(_ parts: [[String: Any]], byApp: Bool) -> [[String: Any]] {
		var out: [[String: Any]] = []
		var at: [String: Int] = [:]
		for p in parts {
			let name = byApp ? "\(p["app"] ?? "")|\(p["uid"] ?? "")" : peer(p)
			if let i = at[name] {
				out[i]["rx"] = (out[i]["rx"] as? Int ?? 0) + (p["rx"] as? Int ?? 0)
				out[i]["tx"] = (out[i]["tx"] as? Int ?? 0) + (p["tx"] as? Int ?? 0)
			} else {
				at[name] = out.count
				out.append(p)
			}
		}
		return out.sorted { ($0["rx"] as? Int ?? 0) + ($0["tx"] as? Int ?? 0) > ($1["rx"] as? Int ?? 0) + ($1["tx"] as? Int ?? 0) }
	}

	/// "938 B", "12 KB", "1.2 GB": short, the same in both languages, so
	/// that the columns read alike (decimal units, as Finder's).
	static func bytes(_ n: Int) -> String {
		if n < 1000 { return "\(n) B" }
		var v = Double(n)
		for unit in ["KB", "MB", "GB", "TB"] {
			v /= 1000
			if v < 999.5 || unit == "TB" {
				return v < 9.95 ? String(format: "%.1f %@", v, unit) : String(format: "%.0f %@", v, unit)
			}
		}
		return "\(n) B"
	}

	/// "55%"; "<1%" for a little.
	static func percent(_ part: Int, of whole: Int) -> String {
		guard whole > 0 else { return "" }
		let p = part * 100 / whole
		return p == 0 && part > 0 ? "<1%" : "\(p)%"
	}
}
