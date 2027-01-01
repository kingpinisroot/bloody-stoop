"""Local OpenAI-compatible provider with scripted replies. A reply is a list of
`act` actions, or a string for a final answer; `delay` holds it back."""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import threading


class Provider:
    def __init__(self):
        self.replies, self.requests = [], []
        self.release = threading.Event()
        self.release.set()
        outer = self

        class Handler(BaseHTTPRequestHandler):
            def do_POST(self):
                body = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
                outer.requests.append(body)
                outer.release.wait(60)
                reply = outer.replies.pop(0) if outer.replies else "The task is done."
                if callable(reply):
                    reply = reply(body)
                delta = {"content": reply} if isinstance(reply, str) else {"content": "I see the screen.", "tool_calls": [
                    {"index": 0, "id": f"c{len(outer.requests)}", "type": "function",
                     "function": {"name": "act", "arguments": json.dumps({"actions": reply})}}]}
                lines = [{"choices": [{"delta": delta}]},
                         {"choices": [{"delta": {}, "finish_reason": "stop"}], "usage": {"prompt_tokens": 1, "completion_tokens": 1}}]
                data = "".join(f"data: {json.dumps(x)}\n\n" for x in lines) + "data: [DONE]\n\n"
                try:
                    self.send_response(200)
                    self.send_header("Content-Type", "text/event-stream")
                    self.send_header("Content-Length", str(len(data)))
                    self.end_headers()
                    self.wfile.write(data.encode())
                except OSError:
                    pass

            def log_message(self, *_):
                pass

        self.server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        self.server.daemon_threads = True
        self.port = self.server.server_port
        threading.Thread(target=self.server.serve_forever, daemon=True).start()

    @property
    def url(self):
        return f"http://127.0.0.1:{self.port}/v1"
