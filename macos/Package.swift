// swift-tools-version: 5.9
// Olaireky for macOS: the window. It reads what whitegated (WhiteGate Lite's
// service) keeps of the traffic, over its socket: see ../olaireky.md §3.1.
import PackageDescription

let package = Package(
	name: "Olaireky",
	platforms: [.macOS(.v14)],
	products: [
		.executable(name: "Olaireky", targets: ["Olaireky"]),
	],
	targets: [
		.executableTarget(name: "Olaireky", path: "Sources/Olaireky"),
	]
)
