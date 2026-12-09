import SwiftUI
import AppKit

final class BridgeModel: ObservableObject {
    @Published var log = ""
    @Published var running = false
    @Published var conversation = ""
    @Published var modelStatus = ""
    private var process: Process?
    let voice = VoiceController()
    private var commands: Pipe?
    private var outputBuffer = Data()

    func start() {
        guard !running, let resources = Bundle.main.resourceURL else { return }
        outputBuffer = Data()
        let p = Process()
        p.executableURL = URL(fileURLWithPath: "/usr/bin/python3")
        p.arguments = ["-u", resources.appendingPathComponent("bridge.py").path, "--voice-ui"]
        if let diagnosticDirectory = ProcessInfo.processInfo.environment["MATHLINK_DIAGNOSTICS_DIR"] {
            p.arguments?.append(contentsOf: ["--capture-dir", diagnosticDirectory])
        }
        var env = ProcessInfo.processInfo.environment
        env["PYTHONPATH"] = resources.appendingPathComponent("lib").path
        env["PYTHONUNBUFFERED"] = "1"
        env["PYTHONDONTWRITEBYTECODE"] = "1"
        p.environment = env
        let commandPipe = Pipe()
        p.standardInput = commandPipe
        commands = commandPipe
        voice.send = { [weak self] message in self?.send(message) }
        let pipe = Pipe()
        p.standardOutput = pipe
        p.standardError = pipe
        pipe.fileHandleForReading.readabilityHandler = { [weak self] handle in
            let data = handle.availableData
            guard !data.isEmpty else { return }
            DispatchQueue.main.async {
                self?.consume(data)
            }
        }
        p.terminationHandler = { [weak self, weak p] _ in
            DispatchQueue.main.async {
                guard let self = self, let p = p, self.process === p else { return }
                self.running = false
                self.process = nil
                self.commands = nil
                self.voice.cancel()
            }
        }
        do {
            try p.run()
            process = p
            running = true
        } catch {
            log.append("Could not start: \(error.localizedDescription)\n")
        }
    }

    func stop() {
        voice.cancel()
        process?.terminate()
        process = nil
        commands = nil
        running = false
    }

    private func send(_ object: [String: String]) {
        guard let data = try? JSONSerialization.data(withJSONObject: object), let pipe = commands else { return }
        do { try pipe.fileHandleForWriting.write(contentsOf: data + Data([10])) }
        catch { log.append("Could not send control message. Restart MathLink.\n") }
    }

    func newChat() { send(["event":"new_chat"]) }

    private func consume(_ data: Data) {
        outputBuffer.append(data)
        while let newline = outputBuffer.firstIndex(of: 10) {
            let line = String(decoding: outputBuffer[..<newline], as: UTF8.self)
            outputBuffer.removeSubrange(...newline)
            if let data = line.data(using: .utf8),
               let message = (try? JSONSerialization.jsonObject(with: data)) as? [String: String],
               let event = message["event"] {
                switch event {
                case "log": log.append((message["text"] ?? "") + "\n")
                case "conversation": conversation = message["text"] ?? ""
                case "model_config":
                    let model = message["model"] ?? ""
                    let reasoning = message["reasoning"] ?? ""
                    let speed = message["speed"] == "fast" ? "Fast" : (message["speed"] ?? "")
                    modelStatus = "\(model) · reasoning: \(reasoning) · \(speed)"
                case "voice_start": voice.begin(id: message["id"] ?? "")
                case "voice_stop": voice.stop()
                case "voice_cancel": voice.cancel()
                default: break
                }
            } else { log.append(line + "\n") }
        }
        if log.count > 24000 { log = String(log.suffix(16000)) }
    }
}

final class AppDelegate: NSObject, NSApplicationDelegate {
    static weak var bridge: BridgeModel?
    func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool { true }
    func applicationWillTerminate(_ notification: Notification) { Self.bridge?.stop() }
}

struct ContentView: View {
    @StateObject private var bridge = BridgeModel()
    @State private var confirmNewChat = false
    var body: some View {
        VStack(alignment: .leading, spacing: 14) {
            HStack {
                Image(systemName: "cable.connector").font(.system(size: 30)).foregroundColor(.blue)
                VStack(alignment: .leading) {
                    Text("MathLink 2.6").font(.largeTitle.bold())
                    Text("Casio fx-CG50 ↔ Mac ↔ Claude Code / Codex").foregroundColor(.secondary)
                    if !bridge.modelStatus.isEmpty {
                        Text(bridge.modelStatus).font(.caption).foregroundColor(.secondary)
                    }
                }
                Spacer()
                Circle().fill(bridge.running ? Color.green : Color.gray).frame(width: 10, height: 10)
                Text(bridge.running ? "Running" : "Stopped")
            }
            Text("F4 — готовые фразы с поиском, F6 — диктовка, F1 — отправить. Можно писать всё условие без выбора типа задачи. WRITE ON PAPER — решение для листка, EXPLANATION — объяснение ниже.")
            Text("Сначала открой MathLink на калькуляторе без кабеля, затем подключи USB. USB Flash нужен для установки обновлений.")
                .font(.callout).foregroundColor(.secondary)
            VoiceView(voice: bridge.voice)
            TabView {
                ScrollView {
                    Text(bridge.conversation.isEmpty ? "История загружается…" : bridge.conversation)
                        .font(.system(.body, design: .monospaced))
                        .frame(maxWidth: .infinity, alignment: .leading)
                        .textSelection(.enabled).padding(12)
                }.tabItem { Text("Переписка") }
                ScrollView {
                    Text(bridge.log.isEmpty ? "Starting..." : bridge.log)
                        .font(.system(.body, design: .monospaced))
                        .frame(maxWidth: .infinity, alignment: .leading)
                        .textSelection(.enabled).padding(12)
                }.tabItem { Text("Соединение") }
                ScrollView {
                    Text(Self.topicGuide)
                        .font(.system(.body, design: .monospaced))
                        .frame(maxWidth: .infinity, alignment: .leading)
                        .textSelection(.enabled).padding(12)
                }.tabItem { Text("Темы и кнопки") }
            }
            .background(Color(nsColor: .textBackgroundColor))
            .cornerRadius(8)
            HStack {
                Text("Ответы ИИ могут содержать ошибки — проверяй решение.")
                    .font(.caption).foregroundColor(.secondary)
                Spacer()
                Button("Новый чат") { confirmNewChat = true }.disabled(!bridge.running)
                Button(bridge.running ? "Остановить" : "Запустить") {
                    if bridge.running { bridge.stop() } else { bridge.start() }
                }
                Button("Закрыть") { bridge.stop(); NSApplication.shared.terminate(nil) }
            }
        }
        .padding(22)
        .frame(minWidth: 740, minHeight: 700)
        .onAppear { AppDelegate.bridge = bridge; bridge.start() }
        .alert("Начать новую задачу?", isPresented: $confirmNewChat) {
            Button("Отмена", role: .cancel) { }
            Button("Новый чат") { bridge.newChat() }
        } message: { Text("Текущая переписка сохранится на Mac. Новая задача начнётся с пустым контекстом.") }
    }
    private static let topicGuide = (try? String(contentsOf: Bundle.main.url(forResource: "topics", withExtension: "txt") ?? URL(fileURLWithPath: "/nonexistent"), encoding: .utf8)) ?? "F4 на калькуляторе → Today's maths."
}

struct VoiceView: View {
    @ObservedObject var voice: VoiceController
    var body: some View {
        VStack(alignment: .leading, spacing: 8) {
            HStack {
                Image(systemName: voice.recording ? "mic.fill" : "mic")
                    .foregroundColor(voice.recording ? .red : .secondary)
                Text(voice.recording ? "Микрофон включён" : "Голосовой ввод с калькулятора")
                Spacer()
                Picker("Язык", selection: $voice.language) {
                    Text("Русский").tag("ru-RU")
                    Text("English").tag("en-GB")
                }.frame(width: 190).disabled(voice.recording)
                if voice.recording { Button("Остановить") { voice.stop() } }
            }
            Text(voice.status).font(.callout).foregroundColor(.secondary)
            TextEditor(text: $voice.transcript).font(.body).frame(height: 75)
                .overlay(RoundedRectangle(cornerRadius: 4).stroke(Color.gray.opacity(0.3)))
            HStack {
                Text("F6 на калькуляторе: запись / стоп. Перед отправкой модели проверь черновик.")
                    .font(.caption).foregroundColor(.secondary)
                Spacer()
                Button("Передать исправленный текст") { voice.resend() }
                    .disabled(voice.recording || voice.transcript.isEmpty)
            }
        }.padding(12).background(Color.blue.opacity(0.06)).cornerRadius(8)
    }
}

@main
struct MathLinkApp: App {
    @NSApplicationDelegateAdaptor(AppDelegate.self) var delegate
    var body: some Scene { WindowGroup { ContentView() } }
}
