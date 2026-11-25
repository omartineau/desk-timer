// swift-tools-version:5.10
// App de barre des menus qui envoie les créneaux occupés du jour au minuteur de bureau.
// Construite et empaquetée par scripts/build-mac-app.sh (bundle .app signé, puis .dmg).
import PackageDescription

let package = Package(
    name: "DeskTimer",
    defaultLocalization: "en",
    platforms: [.macOS(.v14)],
    targets: [
        .executableTarget(name: "DeskTimer", path: "Sources/DeskTimer")
    ]
)
