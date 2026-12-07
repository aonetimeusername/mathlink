"""USB conversation service. Conversation state survives USB reconnects."""
from __future__ import annotations
import concurrent.futures
import queue
import sys
import threading
import time

class BridgeService:
    def __init__(self, protocol, conversation, backend=None, solver=None, voice_ui=False,
                 demo=False, capture_dir=None):
        self.p=protocol; self.chat=conversation; self.backend=backend
        self.solver=solver or protocol.solve
        self.voice_ui=voice_ui; self.demo=demo; self.capture_dir=capture_dir
        self.connection=None; self.generation=0; self.announced=False
        self.decoder=protocol.Decoder(); self.active_voice=None
        self.results=queue.Queue(); self.controls=queue.Queue()
        self.worker=concurrent.futures.ThreadPoolExecutor(max_workers=1)
        self.running=None; self.last_wait=0

    def publish(self):
        if self.voice_ui: self.p.emit("conversation",text=self.chat.transcript())

    def send(self, kind, body):
        if self.connection is None: return False
        self.connection[3].write(self.p.encode_message(kind,body),timeout=5000)
        return True

    def send_state(self):
        state=self.chat.snapshot()
        if state["draft"]: self.send("draft",state["draft"])
        self.send("state",str(state["turns"])+"|"+str(state["mode"])+"|"+state["text"])

    def new_chat(self):
        self.chat.interrupt("Cancelled when a new chat was started.")
        self.p.cancel_active(); self.running=None
        self.chat.new_chat(); self.publish()
        self.send("reset","")

    def cancel(self):
        self.chat.interrupt("Request cancelled. Press F1 to retry, or start a new chat.")
        self.p.cancel_active(); self.running=None
        self.publish(); self.send_state()

    def start_question(self, request, question):
        if self.running is not None and not self.running.done():
            self.send("error",request+"|A previous request is still running. Please wait.")
            return
        token,context=self.chat.begin(question)
        chat_id=self.chat.snapshot()["chat_id"]
        self.publish()
        generation=self.generation
        future=self.worker.submit(self.solver,question,self.demo,context)
        self.running=future
        def finished(job):
            try:
                text=self.p.ascii_answer(job.result())
                accepted=self.chat.complete(token,text)
                kind="answer"
            except Exception as error:
                text=str(error) if isinstance(error,self.p.ModelError) else "Mac could not complete the request. Press F1 to retry."
                text=self.p.ascii_answer(text)
                accepted=self.chat.fail(token,text); kind="error"
                self.p.log("Request ended:",type(error).__name__)
            if accepted: self.results.put((chat_id,generation,request,kind,text))
        future.add_done_callback(finished)
        self.send("progress",request+"|Thinking on Mac...\n\nThis reply uses the chat above.\nThe answer is saved even if USB disconnects.\nF4 cancels the request.")

    def drain_results(self):
        while not self.results.empty():
            chat_id,generation,request,kind,text=self.results.get_nowait()
            if chat_id!=self.chat.snapshot()["chat_id"]: continue
            self.publish()
            if self.connection is None: continue
            if generation==self.generation:
                self.send(kind,request+"|"+text)
            else:
                self.send_state()
            self.p.log("Answer saved and delivered." if kind=="answer" else "Request can be retried.")
            if self.capture_dir: self.send("capture","")

    def handle(self, app, kind, body):
        if self.capture_dir and app==b"fxlink" and kind==b"image":
            (self.capture_dir/"screen.bin").write_bytes(body)
            self.p.log("Calculator screen captured."); return
        if app!=self.p.APP: return
        if kind==b"hello":
            self.send("ready","Mac ready"); self.send_state()
            self.p.log("USB handshake OK.")
            if self.capture_dir: self.send("capture","")
        elif kind==b"history":
            ident,sep,offset=body.decode("ascii").partition("|")
            if not sep or not ident.isdigit() or len(offset)>12: return
            offset,total,text=self.chat.history_page(int(offset))
            self.send("history",ident+"|"+str(offset)+"|"+str(total)+"|"+text)
        elif kind==b"new_chat": self.new_chat()
        elif kind==b"cancel": self.cancel()
        elif kind in (b"voice_start",b"voice_stop",b"voice_cancel"):
            ident=body.decode("ascii")
            if not ident.isdigit(): return
            if kind==b"voice_start": self.active_voice=(self.generation,ident)
            if self.active_voice!=(self.generation,ident): return
            if self.voice_ui:
                self.p.emit(kind.decode("ascii"),id=ident)
                if kind==b"voice_cancel": self.active_voice=None
            else:
                self.send("voice_error",ident+"|Voice requires the Math Link Mac app.")
        elif kind in (b"question",b"retry"):
            request,sep,question=body.decode("utf-8").partition("|")
            if not sep or not request.isdigit() or len(request)>12: return
            if kind==b"retry":
                question=self.chat.retry_question()
                if not question:
                    self.send("error",request+"|There is no unfinished request. Press EXIT to write a reply.")
                    return
            if not question.strip() or len(question.encode("utf-8"))>2047: return
            self.p.log("Question:",question)
            self.start_question(request,question)

    def drain_controls(self):
        while not self.controls.empty():
            control=self.controls.get_nowait()
            event=control.get("event")
            if event=="new_chat": self.new_chat(); continue
            if event=="cancel": self.cancel(); continue
            ident=str(control.get("id",""))
            if self.active_voice!=(self.generation,ident) or self.connection is None: continue
            if event=="transcript":
                text=self.p.clean_transcript(str(control.get("text","")))
                if not text or len(text.encode("utf-8"))>2047:
                    error="No speech detected. EXIT, then F6 retries." if not text else "Speech is too long. Dictate one shorter question."
                    self.send("voice_error",ident+"|"+error)
                else:
                    self.send("transcript",ident+"|"+text)
                    self.p.log("Draft ready; waiting for confirmation. No model request sent.")
                    if self.capture_dir: self.send("capture","")
            elif event in ("voice_error","voice_status"):
                text=self.p.ascii_answer(str(control.get("text","")))[:600]
                self.send(event,ident+"|"+text); self.p.log("Microphone:",text)

    def disconnect(self):
        import usb.util
        if self.voice_ui and self.active_voice: self.p.emit("voice_cancel",id=self.active_voice[1])
        self.active_voice=None
        if self.connection: usb.util.dispose_resources(self.connection[0])
        self.connection=None; self.announced=False

    def read_controls(self):
        import json
        for line in sys.stdin:
            try:
                item=json.loads(line)
                if isinstance(item,dict): self.controls.put(item)
            except (ValueError,TypeError): pass

    def run(self):
        import usb.core
        if self.voice_ui: threading.Thread(target=self.read_controls,daemon=True).start()
        self.publish()
        if self.chat.warning: self.p.log(self.chat.warning)
        self.p.log("MathLink started. Chat history is saved on this Mac.")
        self.p.log("Open MathLink on the calculator before connecting USB.")
        try:
            while True:
                try:
                    self.drain_controls(); self.drain_results()
                    if self.connection is None:
                        self.connection=self.p.connect(self.backend)
                        if self.connection is None:
                            if time.monotonic()-self.last_wait>20:
                                self.p.log("Waiting for calculator MathLink app...")
                                self.last_wait=time.monotonic()
                            time.sleep(0.2); continue
                        self.generation+=1
                        self.decoder=self.p.Decoder(); self.announced=False
                        self.p.log("Calculator connected.")
                    if not self.announced:
                        self.send("ready","Mac ready"); self.send_state(); self.announced=True
                    data=self.connection[2].read(2048,timeout=150)
                    for message in self.decoder.feed(data): self.handle(*message)
                except usb.core.USBTimeoutError: continue
                except (usb.core.USBError,ValueError) as error:
                    self.p.log("USB disconnected:",str(error))
                    self.disconnect(); time.sleep(0.2)
        except KeyboardInterrupt: self.p.log("MathLink stopped.")
        finally: self.close()

    def close(self):
        self.chat.interrupt("The Mac app stopped before the answer completed. Press F1 to retry.")
        self.p.cancel_active()
        if self.connection: self.disconnect()
        self.worker.shutdown(wait=False,cancel_futures=True)
