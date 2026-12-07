"""Local, atomic conversation storage for MathLink."""
from __future__ import annotations
import datetime
import json
import os
from pathlib import Path
import tempfile
import textwrap
import threading
import uuid

CONTEXT_LIMIT = 100000

def default_history_path():
    return Path.home()/"Library/Application Support/MathLink/conversation.json"

class Conversation:
    def __init__(self, path=None):
        self.path = Path(path) if path else default_history_path()
        self.lock = threading.RLock()
        self.warning = None
        self.data = self.empty()
        if self.path.exists():
            try:
                data = json.loads(self.path.read_text())
                if (data.get("version") != 1 or not isinstance(data.get("messages"), list)
                        or not isinstance(data.get("chat_id"), str)):
                    raise ValueError("Invalid chat file")
                for message in data["messages"]:
                    if message.get("role") not in ("user", "assistant") or not isinstance(message.get("content"), str):
                        raise ValueError("Invalid message")
                self.data = data
                if data.get("pending") and data["pending"].get("token"):
                    data["pending"]["token"] = None
                    data["pending"]["error"] = "The Mac app stopped before the answer completed. Press F1 to retry."
                    self.save()
            except (ValueError, TypeError, AttributeError):
                backup = self.path.with_name("conversation-unreadable-"+uuid.uuid4().hex+".json")
                self.path.rename(backup)
                self.data = self.empty()
                self.warning = "Saved chat was unreadable; its original file was preserved at "+str(backup)
                self.save()

    @staticmethod
    def empty():
        return {"version":1, "chat_id":uuid.uuid4().hex, "messages":[], "pending":None}

    def save(self):
        with self.lock:
            self.path.parent.mkdir(parents=True, exist_ok=True)
            with tempfile.NamedTemporaryFile(mode="w", encoding="utf-8", prefix=".chat-",
                    dir=self.path.parent, delete=False) as file:
                temporary = Path(file.name)
                try:
                    os.fchmod(file.fileno(), 0o600)
                    json.dump(self.data, file, ensure_ascii=False, indent=2)
                    file.write("\n"); file.flush(); os.fsync(file.fileno())
                except BaseException:
                    temporary.unlink(missing_ok=True)
                    raise
            try:
                os.replace(temporary, self.path)
            finally:
                temporary.unlink(missing_ok=True)

    def seed(self, question, answer):
        with self.lock:
            if self.data["messages"] or self.data.get("pending"): return False
            self.data["messages"] = [{"role":"user", "content":question}, {"role":"assistant", "content":answer}]
            self.save(); return True

    def context(self):
        with self.lock:
            result=[]; size=0
            for message in reversed(self.data["messages"]):
                count=len(message["content"])
                if result and size+count>CONTEXT_LIMIT: break
                result.append(dict(message)); size+=count
            return list(reversed(result))

    def begin(self, question):
        with self.lock:
            token=uuid.uuid4().hex
            self.data["pending"]={"token":token, "question":question, "error":None}
            self.save()
            return token, self.context()

    def complete(self, token, answer):
        with self.lock:
            pending=self.data.get("pending")
            if not pending or pending.get("token")!=token: return False
            self.data["messages"].extend([{"role":"user", "content":pending["question"]},
                                          {"role":"assistant", "content":answer}])
            self.data["pending"]=None
            self.save(); return True

    def fail(self, token, error):
        with self.lock:
            pending=self.data.get("pending")
            if not pending or pending.get("token")!=token: return False
            pending["token"]=None; pending["error"]=error
            self.save(); return True

    def interrupt(self, error):
        with self.lock:
            if not self.data.get("pending"): return
            self.data["pending"]["token"]=None
            self.data["pending"]["error"]=error
            self.save()

    def retry_question(self):
        with self.lock:
            pending=self.data.get("pending")
            return pending.get("question") if pending else None

    def new_chat(self):
        with self.lock:
            if self.data["messages"] or self.data.get("pending"):
                folder=self.path.parent/"Saved chats"
                folder.mkdir(parents=True, exist_ok=True)
                stamp=datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
                archive=folder/(stamp+"-"+self.data["chat_id"]+".json")
                with archive.open("x", encoding="utf-8") as file:
                    os.fchmod(file.fileno(),0o600)
                    json.dump(self.data,file,ensure_ascii=False,indent=2)
            self.data=self.empty(); self.save()

    def snapshot(self):
        with self.lock:
            pending=self.data.get("pending")
            latest=next((m["content"] for m in reversed(self.data["messages"]) if m["role"]=="assistant"),"")
            if pending:
                mode=3 if pending.get("error") else 2
                text=pending.get("error") or "The Mac is still working on your question. The answer will appear automatically."
            else:
                mode=1 if latest else 0; text=latest
            return {"chat_id":self.data["chat_id"], "mode":mode, "text":text, "turns":len(self.data["messages"])//2,
                    "draft":pending["question"] if pending else "", "latest":latest}

    def transcript(self):
        with self.lock:
            parts=[]
            for i,message in enumerate(self.data["messages"]):
                label="YOU" if message["role"]=="user" else "MATHLINK"
                parts.extend(["["+str(i//2+1)+"] "+label, message["content"], ""])
            pending=self.data.get("pending")
            if pending:
                parts.extend(["YOU (not completed)",pending["question"],
                    pending.get("error") or "Waiting for an answer...",""])
            return "\n".join(parts).strip() or "This chat is empty. Send a question to begin."

    def history_page(self, offset, rows=11, columns=46):
        lines=[]
        for line in self.transcript().split("\n"):
            lines.extend(textwrap.wrap(line,width=columns,expand_tabs=True,
                replace_whitespace=False,drop_whitespace=True,break_long_words=True,
                break_on_hyphens=False) or [""])
        maximum=max(0,len(lines)-rows)
        offset=maximum if offset<0 else min(maximum,max(0,offset))
        return offset,len(lines),"\n".join(lines[offset:offset+rows])
