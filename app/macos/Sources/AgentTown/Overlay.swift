import RealityKit
import SwiftUI

/// What the 2D layer over the scene shows: call lines, context bars and tags, in world space.
struct OverlayFrame: Equatable {
    var calls: [(SIMD3<Float>, SIMD3<Float>)] = []
    var meters: [TownScene.MeterItem] = []
    var labels: [TownScene.LabelItem] = []

    static func == (a: OverlayFrame, b: OverlayFrame) -> Bool {
        a.meters == b.meters && a.labels == b.labels && a.calls.elementsEqual(b.calls) { $0.0 == $1.0 && $0.1 == $1.1 }
    }
}

/// Keeps the overlay in step with the scene (spec: Drawing only while seen). After each frame
/// RealityKit draws, the overlay's items are worked out again, and the overlay is redrawn only
/// when they differ: when a character moves, a tag's text changes or a bar fills. An office where
/// nothing moves redraws no labels. The view is still redrawn when the camera pans or zooms.
@MainActor
final class OverlayModel: ObservableObject {
    @Published private(set) var frame = OverlayFrame()
    private var updates: EventSubscription?

    /// Follows `scene` through the frames of `content`, the RealityView it is in. While the office
    /// is out of the scene (out of sight), nothing is worked out.
    func follow(_ scene: TownScene, in content: some RealityViewContentProtocol) {
        updates?.cancel()
        refresh(scene)
        updates = content.subscribe(to: SceneEvents.Update.self) { [weak self, weak scene] (_: SceneEvents.Update) in
            MainActor.assumeIsolated {
                guard let self, let scene, scene.root.scene != nil else { return }
                self.refresh(scene)
            }
        }
    }

    func refresh(_ scene: TownScene) {
        let next = OverlayFrame(calls: scene.callLines(), meters: scene.meterItems(), labels: scene.labelItems())
        if next != frame { frame = next }
    }
}

/// The 2D layer over the scene, redrawn when `model` publishes a new frame or the camera moves.
struct OverlayLayer: View {
    @ObservedObject var model: OverlayModel
    let projector: Projector
    let zoom: CGFloat

    var body: some View {
        ZStack(alignment: .topLeading) {
            CallLines(lines: model.frame.calls, projector: projector)
            MeterOverlay(items: model.frame.meters, projector: projector, zoom: zoom)
            // After the context bars, so a statement or tag is never hidden under one.
            LabelOverlay(items: model.frame.labels, projector: projector, zoom: zoom)
        }
    }
}

