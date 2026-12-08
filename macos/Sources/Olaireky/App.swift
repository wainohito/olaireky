// Olaireky for macOS: which app sent and received how much, and with
// whom, over the last hour to month (../olaireky.md §6). It runs only while
// looked at; whitegated (WhiteGate Lite's service) keeps the record.
import SwiftUI

@main
struct OlairekyApp: App {
	private let model = Model.shared
	@NSApplicationDelegateAdaptor(AppDelegate.self) private var delegate

	var body: some Scene {
		Window("Olaireky", id: "main") {
			ContentView()
				.environmentObject(model)
				.frame(minWidth: 780, minHeight: 420)
		}
		.defaultSize(width: 1000, height: 640)
	}
}

final class AppDelegate: NSObject, NSApplicationDelegate {
	/// Nothing stays behind: whitegated keeps recording on its own.
	func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool { true }
}

struct ContentView: View {
	@EnvironmentObject var model: Model

	var body: some View {
		VStack(spacing: 0) {
			Controls()
			Divider()
			if let problem = model.problem {
				ProblemView(problem: problem)
			} else if !model.loaded {
				ProgressView().frame(maxWidth: .infinity, maxHeight: .infinity)
			} else if model.items.isEmpty {
				Text(T("Nothing sent or received in this time.", "この期間の送受信はありません。"))
					.foregroundStyle(.secondary)
					.frame(maxWidth: .infinity, maxHeight: .infinity)
			} else {
				TrafficList()
			}
			Divider()
			Footer()
		}
		.onAppear {
			model.windowOpen = true
			model.refresh(now: true)
		}
		.onDisappear { model.windowOpen = false }
	}
}

/// The span, by app or by other end, and the totals.
struct Controls: View {
	@EnvironmentObject var model: Model

	var body: some View {
		HStack(spacing: 14) {
			Picker(T("Period", "期間"), selection: $model.span) {
				ForEach(Period.allCases) { Text($0.label).tag($0) }
			}
			.pickerStyle(.segmented)
			.labelsHidden()
			.frame(width: 260)
			Picker(T("Rows", "表示"), selection: $model.by) {
				Text(T("By app", "アプリ別")).tag("app")
				Text(T("By other end", "通信先別")).tag("remote")
			}
			.pickerStyle(.segmented)
			.labelsHidden()
			.frame(width: 170)
			Toggle(T("Inside this Mac too", "この Mac の中も含める"), isOn: $model.inside)
				.toggleStyle(.checkbox)
				.help(T("Connections between programs on this Mac. They count twice: sent by one, received by the other.",
					"この Mac の中のプログラムどうしの通信です。送った側と受け取った側の両方で数えるため、2 倍に見えます。"))
			Spacer()
			if model.problem == nil, model.loaded {
				Legend()
				Text(T("Total", "合計")).foregroundStyle(.secondary)
				Amounts(rx: model.rx, tx: model.tx).font(.body.monospacedDigit().weight(.semibold))
			}
		}
		.padding(.horizontal, 14)
		.padding(.vertical, 10)
	}
}

struct Legend: View {
	var body: some View {
		HStack(spacing: 8) {
			HStack(spacing: 3) {
				RoundedRectangle(cornerRadius: 2).fill(Palette.rx).frame(width: 10, height: 8)
				Text(T("received", "受信"))
			}
			HStack(spacing: 3) {
				RoundedRectangle(cornerRadius: 2).fill(Palette.tx).frame(width: 10, height: 8)
				Text(T("sent", "送信"))
			}
		}
		.font(.caption)
		.foregroundStyle(.secondary)
	}
}

/// "↓820 MB ↑45 MB", the arrows in the bars' colours.
struct Amounts: View {
	let rx: Int
	let tx: Int
	var body: some View {
		HStack(spacing: 6) {
			(Text("↓").foregroundStyle(Palette.rx) + Text(Words.bytes(rx)))
			(Text("↑").foregroundStyle(Palette.tx) + Text(Words.bytes(tx)))
		}
	}
}

/// Why there is nothing to show, and what to do; as WhiteGate Lite says it.
struct ProblemView: View {
	@EnvironmentObject var model: Model
	let problem: String

	var body: some View {
		VStack(spacing: 10) {
			Image(systemName: "exclamationmark.triangle.fill").font(.largeTitle).foregroundStyle(.orange)
			switch problem {
			case "missing":
				Text(T("The service that records the traffic (whitegated) isn't installed.",
					"通信量を記録するサービス（whitegated）が入っていません。")).bold()
				Text(T("Olaireky's installer puts it in. From source: in WhiteGate's macos folder, make && sudo make install.",
					"Olaireky のインストーラーで入ります。ソースからは、WhiteGate の macos フォルダーで make && sudo make install。"))
			case "old":
				Text(T("The service (whitegated) installed doesn't record the traffic.",
					"入っているサービス（whitegated）は、通信量を記録しない古い版です。")).bold()
				Text(T("Install Olaireky again, or WhiteGate Lite 0.3 or later.",
					"Olaireky を入れ直すか、WhiteGate Lite を 0.3 以降にしてください。"))
			case "error":
				Text(T("The service that records the traffic (whitegated) refused.",
					"通信量を記録するサービス（whitegated）がエラーを返しました。")).bold()
				Text(T("Its version may not suit this Olaireky: install Olaireky again.",
					"この Olaireky と版が合っていないかもしれません。Olaireky を入れ直してください。"))
			default:
				Text(T("Cannot reach the service that records the traffic (whitegated).",
					"通信量を記録するサービス（whitegated）とやりとりできません。")).bold()
				Text(T("It may be stopped: WhiteGate Lite's Settings can start it.",
					"止まっているかもしれません。WhiteGate Lite の設定から動かせます。"))
			}
			Text(model.problemDetail).font(.caption2).foregroundStyle(.tertiary).lineLimit(2)
		}
		.multilineTextAlignment(.center)
		.foregroundStyle(.secondary)
		.padding(30)
		.frame(maxWidth: .infinity, maxHeight: .infinity)
	}
}

/// The service, and its own load (../olaireky.md §2.5).
struct Footer: View {
	@EnvironmentObject var model: Model

	var body: some View {
		HStack(spacing: 12) {
			if model.status["only_yours"] as? Bool == true {
				Label(T("Not an administrator: only the programs you run", "管理者ではないので、あなたが動かしているプログラムの分だけ"),
					systemImage: "person.fill")
					.foregroundStyle(.orange)
			}
			if !model.inside {
				Text(T("Not counting inside this Mac", "この Mac の中の通信は数えていません"))
			}
			Spacer()
			if let v = model.status["version"] as? String {
				Text("whitegated \(v)")
			}
			if let u = model.status["usage"] as? [String: Any], let cpu = u["cpu"] as? Double {
				Text(T("load", "負荷") + String(format: " CPU %.1f%% · ", cpu) + T("memory ", "メモリ ") + Words.bytes(u["memory"] as? Int ?? 0))
					.help(T("whitegated's own use of this Mac, over the last minute", "whitegated 自身の、直近 1 分の負荷"))
			}
			Text(T("updated every \(model.span.every) s", "\(model.span.every) 秒ごとに更新"))
		}
		.font(.caption)
		.foregroundStyle(.secondary)
		.padding(.horizontal, 14)
		.padding(.vertical, 6)
	}
}

enum Palette {
	static let rx = Color.blue
	static let tx = Color.orange
}
