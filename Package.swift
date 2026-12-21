// swift-tools-version: 6.0

import PackageDescription

let package = Package(
    name: "MediasoupSwift",
    platforms: [
        .iOS(.v17),
        .macOS(.v14),
    ],
    products: [
        .library(name: "MediasoupSwift", targets: ["MediasoupSwift"]),
        .library(name: "WebRTC", targets: ["WebRTC"])
    ],
    targets: [
        .target(
            name: "MediasoupSwift",
            dependencies: [
                "Mediasoup",
                "WebRTC"
            ],
            path: "Empty"
        ),
        .binaryTarget(
            name: "Mediasoup",
            url: "https://github.com/riversidefm/mediasoup-apple/releases/download/1.0.37/Mediasoup.xcframework.zip",
            checksum: "fc0b0cc1e7947abccd55239b38e5e27d4d6b7bbc70e52178760865fae1e3a372"
        ),
        .binaryTarget(
            name: "WebRTC",
            url: "https://github.com/riversidefm/mediasoup-apple/releases/download/1.0.37/WebRTC.xcframework.zip",
            checksum: "2b00f546ff7a5b3ec72a11cf17aaeac65d7cc66c2bf90314b288260149f5e88a"
        )
    ]
)
