import Foundation
import Vision

struct MenuLine: Encodable {
    let text: String
    let x: Double
    let y: Double
}

let request = VNRecognizeTextRequest()
request.recognitionLevel = .accurate
let image = URL(fileURLWithPath: CommandLine.arguments[1])
try VNImageRequestHandler(url: image).perform([request])
let rows = request.results?.compactMap { observation -> MenuLine? in
    guard let label = observation.topCandidates(1).first else { return nil }
    return MenuLine(text: label.string, x: observation.boundingBox.midX,
                    y: 1 - observation.boundingBox.midY)
} ?? []
let json = try JSONEncoder().encode(rows)
FileHandle.standardOutput.write(json)
