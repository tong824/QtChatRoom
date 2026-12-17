import socket, json, time

HOST, PORT = "127.0.0.1", 8888

class Client:
    def __init__(self, name):
        self.s = socket.create_connection((HOST, PORT))
        self.buf = b""
        self.name = name
        self.send({"type": "login", "username": name})
        self.drain(0.5)

    def send(self, obj):
        self.s.sendall((json.dumps(obj, ensure_ascii=False) + "\n").encode("utf-8"))

    def read_once(self, timeout=1.0):
        self.s.settimeout(timeout)
        while b"\n" not in self.buf:
            chunk = self.s.recv(4096)
            if not chunk:
                return None
            self.buf += chunk
        line, _, self.buf = self.buf.partition(b"\n")
        return json.loads(line.decode("utf-8"))

    def drain(self, timeout=0.5):
        out = []
        try:
            while True:
                obj = self.read_once(timeout)
                if obj is None:
                    break
                out.append(obj)
        except socket.timeout:
            pass
        return out

    def close(self):
        self.s.close()

clients = {}
for name in ["Alice", "Bob", "Carol"]:
    c = Client(name)
    clients[name] = c
    time.sleep(0.3)

for name, c in clients.items():
    frames = c.drain(0.5)
    ul = [f for f in frames if f.get("type") == "userlist"]
    print(f"[userlist] {name} -> {ul[-1]['users'] if ul else 'MISSING'}")

clients["Alice"].send({"type": "chat", "text": "大家好，这是广播消息"})
time.sleep(0.5)
for name in ["Bob", "Carol"]:
    obj = clients[name].read_once(1.0)
    print(f"[broadcast] {name} 收到: {obj}")

clients["Alice"].send({"type": "private", "to": "Bob", "text": "Bob 你好，私聊"})
time.sleep(0.5)
obj = clients["Bob"].read_once(1.0)
print(f"[private] Bob 收到: {obj}")

print("[abnormal] Bob 直接关闭套接字")
clients["Bob"].close()
del clients["Bob"]
time.sleep(0.8)
for name, c in clients.items():
    frames = c.drain(0.5)
    ul = [f for f in frames if f.get("type") == "userlist"]
    sysm = [f for f in frames if f.get("type") == "system"]
    print(f"[after-leave] {name} users={ul[-1]['users'] if ul else 'MISSING'} system={sysm[-1] if sysm else None}")

for c in clients.values():
    c.close()
print("TEST DONE")
