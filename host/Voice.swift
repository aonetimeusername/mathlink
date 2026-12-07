import Foundation
import AVFoundation
import Speech
import Combine

final class VoiceController: ObservableObject {
    @Published var recording = false
    @Published var transcript = ""
    @Published var language = UserDefaults.standard.string(forKey: "speechLanguage") ?? "ru-RU" {
        didSet { UserDefaults.standard.set(language, forKey: "speechLanguage") }
    }
    @Published var status = "Микрофон запускается кнопкой F6 на калькуляторе."
    var send: (([String: String]) -> Void)?
    private var activeID: String?
    private var lastID: String?
    private var engine: AVAudioEngine?
    private var recognition: SFSpeechRecognizer?
    private var request: SFSpeechAudioBufferRecognitionRequest?
    private var task: SFSpeechRecognitionTask?
    private var timer: Timer?
    private var stopping = false
    private var tapInstalled = false

    func begin(id: String) {
        cancel()
        activeID = id
        lastID = id
        transcript = ""
        status = "Разреши микрофон и распознавание речи в запросах macOS."
        send?(["event":"voice_status", "id":id, "text":"Allow microphone and speech recognition on the Mac. Please wait..."])
        SFSpeechRecognizer.requestAuthorization { [weak self] auth in
            DispatchQueue.main.async {
                guard let self = self, self.activeID == id else { return }
                guard auth == .authorized else {
                    self.fail("Speech recognition permission was not granted. Check Mac System Settings.")
                    return
                }
                AVCaptureDevice.requestAccess(for: .audio) { [weak self] allowed in
                    DispatchQueue.main.async {
                        guard let self = self, self.activeID == id else { return }
                        guard allowed else {
                            self.fail("Microphone permission was not granted. Check Mac System Settings.")
                            return
                        }
                        self.record(id: id)
                    }
                }
            }
        }
    }

    private func record(id: String) {
        guard let recognizer = SFSpeechRecognizer(locale: Locale(identifier: language)), recognizer.isAvailable else {
            fail("Speech recognition is unavailable for this language. Check internet or change language on Mac.")
            return
        }
        recognition = recognizer
        let req = SFSpeechAudioBufferRecognitionRequest()
        req.shouldReportPartialResults = true
        req.taskHint = .dictation
        req.addsPunctuation = true
        req.requiresOnDeviceRecognition = recognizer.supportsOnDeviceRecognition
        req.contextualStrings = language.hasPrefix("ru")
            ? ["икс", "игрек", "функция", "обратная функция", "градиент", "область определения", "параллельная", "перпендикулярная", "квадратный корень"]
            : ["gradient", "y intercept", "inverse function", "composite function", "perpendicular", "domain", "range", "square root"]
        request = req
        let audio = AVAudioEngine()
        engine = audio
        let input = audio.inputNode
        let format = input.outputFormat(forBus: 0)
        guard format.sampleRate > 0, format.channelCount > 0 else {
            fail("Mac microphone is unavailable. Check the selected input device.")
            return
        }
        input.installTap(onBus: 0, bufferSize: 1024, format: format) { buffer, _ in req.append(buffer) }
        tapInstalled = true
        audio.prepare()
        do {
            try audio.start()
        } catch {
            fail("Could not start the Mac microphone.")
            return
        }
        recording = true
        stopping = false
        status = "Запись идёт. Говори. Нажми F6 ещё раз, чтобы закончить."
        send?(["event":"voice_status", "id":id, "text":"RECORDING on Mac. Speak now.\nF6 or EXE: stop.\nEXIT: cancel.\nMaximum 45 seconds."])
        task = recognizer.recognitionTask(with: req) { [weak self] result, error in
            DispatchQueue.main.async {
                guard let self = self, self.activeID == id else { return }
                if let result = result {
                    self.transcript = result.bestTranscription.formattedString
                    if result.isFinal { self.finish(); return }
                }
                if error != nil {
                    if !self.transcript.isEmpty { self.finish() }
                    else { self.fail("Speech was not recognized. Check language and microphone, then retry.") }
                }
            }
        }
        timer = Timer.scheduledTimer(withTimeInterval: 45, repeats: false) { [weak self] _ in self?.stop() }
    }

    func stop() {
        guard activeID != nil, !stopping else { return }
        // If the user stops while a permission prompt is open, cancel rather
        // than allowing an eventual permission response to start recording.
        guard request != nil else { fail("Recording was cancelled before the microphone started. Press F6 to retry."); return }
        stopping = true
        stopAudio()
        request?.endAudio()
        status = "Завершаю распознавание…"
        timer?.invalidate()
        timer = Timer.scheduledTimer(withTimeInterval: 2.5, repeats: false) { [weak self] _ in self?.finish() }
    }

    func resend() {
        guard let id = lastID, !transcript.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty else { return }
        send?(["event":"transcript", "id":id, "text":transcript])
        status = "Текст передан. Проверь и подтверди его на калькуляторе."
    }

    private func finish() {
        guard let id = activeID else { return }
        let text = transcript.trimmingCharacters(in: .whitespacesAndNewlines)
        if text.isEmpty { fail("No speech detected. Press F6 and try again."); return }
        lastID = id
        cancel()
        status = "Черновик передан. Проверь его на калькуляторе; F1 отправляет задачу модели."
        send?(["event":"transcript", "id":id, "text":text])
    }

    private func fail(_ message: String) {
        guard let id = activeID else { return }
        cancel()
        status = message
        send?(["event":"voice_error", "id":id, "text":message])
    }

    private func stopAudio() {
        engine?.stop()
        if tapInstalled { engine?.inputNode.removeTap(onBus: 0); tapInstalled = false }
        recording = false
    }

    func cancel() {
        activeID = nil
        timer?.invalidate(); timer = nil
        stopAudio()
        request?.endAudio()
        task?.cancel(); task = nil
        request = nil; engine = nil; recognition = nil
        stopping = false
    }
}
