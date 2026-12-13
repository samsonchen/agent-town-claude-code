import AppKit
import RealityKit
import Combine

/// Whether anyone can see the office window (spec: Drawing only while seen). RealityKit draws
/// every frame for as long as its view is in a window, and macOS does not slow it down when the
/// window cannot be seen: covered by other windows, minimized, on another Space, ordered out with
/// no session open, or with the display asleep. While `seen` is false the office view takes the
/// office out of its scene and the labels out of the window, so nothing is drawn; the town itself
/// carries on.
@MainActor
final class OfficeVisibility: ObservableObject {
    @Published private(set) var seen = true

    /// How long the window stays unseen before drawing stops, so a quick Space switch or a window
    /// passing over it does not rebuild the view. Drawing starts again at once.
    static let pauseDelay: TimeInterval = 1

    private weak var window: NSWindow?
    private var displaysAsleep = false
    private var windowObserver: NSObjectProtocol?
    private var workspaceObservers: [NSObjectProtocol] = []
    private var pendingPause: Task<Void, Never>?

    init() {
        let center = NSWorkspace.shared.notificationCenter
        workspaceObservers = [
            center.addObserver(forName: NSWorkspace.screensDidSleepNotification, object: nil, queue: .main) { [weak self] _ in
                MainActor.assumeIsolated { self?.displaysAsleep = true; self?.update() }
            },
            center.addObserver(forName: NSWorkspace.screensDidWakeNotification, object: nil, queue: .main) { [weak self] _ in
                MainActor.assumeIsolated { self?.displaysAsleep = false; self?.update() }
            },
        ]
    }

    deinit {
        workspaceObservers.forEach { NSWorkspace.shared.notificationCenter.removeObserver($0) }
        if let windowObserver { NotificationCenter.default.removeObserver(windowObserver) }
    }

    /// Follows `w`, the window the office is in.
    func watch(_ w: NSWindow) {
        guard w !== window else { return }
        if let windowObserver { NotificationCenter.default.removeObserver(windowObserver) }
        window = w
        windowObserver = NotificationCenter.default.addObserver(
            forName: NSWindow.didChangeOcclusionStateNotification, object: w, queue: .main) { [weak self] _ in
            MainActor.assumeIsolated { self?.update() }
        }
        update()
    }

    private func update() {
        let visible = !displaysAsleep && (window?.occlusionState.contains(.visible) ?? true)
        if visible {
            pendingPause?.cancel()
            pendingPause = nil
            if !seen { seen = true }
            return
        }
        guard seen, pendingPause == nil else { return }
        pendingPause = Task { [weak self] in
            try? await Task.sleep(for: .seconds(Self.pauseDelay))
            guard !Task.isCancelled, let self else { return }
            self.pendingPause = nil
            self.seen = false
        }
    }
}

/// Moves that come out right after the office was out of sight. A timed move under way when the
/// office leaves its scene stops where it is, so a character walking then stood frozen mid-floor
/// (characters' clips, by contrast, play on when the scene comes back). Every timed move goes through `glide`, which notes where it ends and when;
/// when the scene is drawn again, `resume` puts what has arrived in place and finishes the rest
/// in the time left.
@MainActor
enum Glides {
    private struct Glide {
        weak var entity: Entity?
        /// The end, relative to the entity's parent when the move began.
        let target: Transform
        let ends: Date
        let timing: AnimationTimingFunction
    }

    private static var glides: [ObjectIdentifier: Glide] = [:]
    /// When the scene stopped being drawn; moves that ended before then ended in place.
    private static var pausedAt: Date?

    /// The scene is no longer drawn.
    static func pause() {
        if pausedAt == nil { pausedAt = Date() }
    }

    /// The scene is drawn again.
    static func resume() {
        guard let since = pausedAt else { return }
        pausedAt = nil
        let now = Date()
        for (key, g) in glides {
            guard let e = g.entity, g.ends > since else { glides[key] = nil; continue }
            let left = g.ends.timeIntervalSince(now)
            if left > 0.05 {
                e.move(to: g.target, relativeTo: e.parent, duration: left, timingFunction: g.timing)
            } else {
                e.transform = g.target
                glides[key] = nil
            }
        }
    }

    fileprivate static func record(_ e: Entity, target: Transform, duration: TimeInterval, timing: AnimationTimingFunction) {
        let now = Date()
        glides = glides.filter { $0.value.entity != nil && $0.value.ends > now }
        glides[ObjectIdentifier(e)] = Glide(entity: e, target: target, ends: now.addingTimeInterval(duration), timing: timing)
    }
}

extension Entity {
    /// `move(to:relativeTo:duration:timingFunction:)` that ends in the right place even when the
    /// office is out of sight part of the way (see `Glides`).
    @MainActor
    func glide(to t: Transform, relativeTo ref: Entity?, duration: TimeInterval,
               timingFunction timing: AnimationTimingFunction = .default) {
        let local = ref === parent ? t : (parent?.convert(transform: t, from: ref) ?? t)
        Glides.record(self, target: local, duration: duration, timing: timing)
        move(to: local, relativeTo: parent, duration: duration, timingFunction: timing)
    }
}
