import Foundation
import Vision
let request = VNRecognizeTextRequest()
request.recognitionLevel = .accurate
try VNImageRequestHandler(url: URL(fileURLWithPath: CommandLine.arguments[1])).perform([request])
for first in request.results?.compactMap({$0.topCandidates(1).first}) ?? [] {
    print(first.string)
}
