// whitegated, the service that keeps the traffic (WhiteGate Lite's): one
// JSON object a line over its Unix socket.
//   → {"method": "GetTraffic", "args": [{…}]}
//   ← {"ok": true, "result": …}  or  {"ok": false, "error": "…"}
import Darwin
import Foundation

struct ServiceError: Error, CustomStringConvertible {
	var description: String
	/// Whether it could not be reached at all (rather than refused).
	var unreachable = true
}

enum Service {
	static let socketPath = ProcessInfo.processInfo.environment["WHITEGATE_SOCKET"] ?? "/var/run/whitegate.sock"
	static let label = "org.whitegate.whitegated"
	static let plist = "/Library/LaunchDaemons/org.whitegate.whitegated.plist"

	/// One call, on a connection of its own (the calls are few: every few seconds).
	static func call(_ method: String, _ args: [Any] = []) throws -> Any {
		let fd = socket(AF_UNIX, SOCK_STREAM, 0)
		guard fd >= 0 else { throw ServiceError(description: String(cString: strerror(errno))) }
		defer { close(fd) }
		var addr = sockaddr_un()
		addr.sun_family = sa_family_t(AF_UNIX)
		withUnsafeMutableBytes(of: &addr.sun_path) { p in
			socketPath.utf8CString.withUnsafeBytes { p.copyMemory(from: UnsafeRawBufferPointer(rebasing: $0.prefix(p.count - 1))) }
		}
		let ok = withUnsafePointer(to: &addr) {
			$0.withMemoryRebound(to: sockaddr.self, capacity: 1) { connect(fd, $0, socklen_t(MemoryLayout<sockaddr_un>.size)) }
		}
		guard ok == 0 else {
			throw ServiceError(description: "\(socketPath): \(String(cString: strerror(errno)))")
		}
		var req = try JSONSerialization.data(withJSONObject: ["method": method, "args": args])
		req.append(0x0a)
		let sent = req.withUnsafeBytes { b -> Bool in
			var off = 0
			while off < b.count {
				let n = write(fd, b.baseAddress! + off, b.count - off)
				if n <= 0 { return false }
				off += n
			}
			return true
		}
		guard sent else { throw ServiceError(description: T("the service closed the connection", "サービスが接続を閉じました")) }
		var data = Data()
		var buf = [UInt8](repeating: 0, count: 65536)
		while data.last != 0x0a {
			let n = read(fd, &buf, buf.count)
			if n <= 0 { throw ServiceError(description: T("the service closed the connection", "サービスが接続を閉じました")) }
			data.append(buf, count: n)
		}
		guard let reply = try JSONSerialization.jsonObject(with: data.dropLast()) as? [String: Any] else {
			throw ServiceError(description: T("the service's answer isn't JSON", "サービスの答えが JSON ではありません"))
		}
		if reply["ok"] as? Bool == true { return reply["result"] ?? NSNull() }
		throw ServiceError(description: reply["error"] as? String ?? "refused", unreachable: false)
	}

	/// Whether whitegated is installed at all.
	static var installed: Bool { FileManager.default.fileExists(atPath: plist) }
}
