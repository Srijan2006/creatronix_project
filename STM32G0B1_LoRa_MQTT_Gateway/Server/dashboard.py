from __future__ import annotations
import json
import os
import threading
import time
from datetime import datetime, timezone
from flask import Flask, jsonify, request, render_template_string
import paho.mqtt.client as mqtt

BROKER = os.getenv("MQTT_HOST", "127.0.0.1")
PORT = int(os.getenv("MQTT_PORT", "1883"))
DEVICE = os.getenv("DEVICE_ID", "gw01")
BASE = f"lab/{DEVICE}"
TELEMETRY = f"{BASE}/telemetry"
COMMAND = f"{BASE}/command"
ACK = f"{BASE}/command_ack"

app = Flask(__name__)
lock = threading.Lock()
state = {"latest": None, "acks": [], "last_update": None, "connected": False}

HTML = r'''<!doctype html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>STM32 LoRa MQTT Gateway</title>
<style>
body{font-family:Segoe UI,Arial,sans-serif;margin:24px;background:#f4f7fb;color:#1b2430}
h1{margin-bottom:4px}.muted{color:#667085}.panel{background:#fff;border:1px solid #dce3ec;border-radius:12px;padding:16px;margin:16px 0}
.stats{display:flex;gap:12px;flex-wrap:wrap}.stat{background:#eef4ff;padding:12px 16px;border-radius:8px;min-width:130px}
.stat b{display:block;font-size:25px}table{border-collapse:collapse;width:100%;background:#fff}th,td{padding:9px;border-bottom:1px solid #e7ebf0;text-align:left;font-size:14px}th{background:#f7f9fc}
.online{color:#087443;font-weight:600}.offline{color:#b42318;font-weight:600}input,select,button{padding:9px;border-radius:7px;border:1px solid #cbd5e1}button{background:#175cd3;color:white;border:0;cursor:pointer}button:hover{background:#1849a9}
</style></head><body>
<h1>STM32G0B1 LoRa → MQTT Gateway</h1><div class="muted">Live demo dashboard · broker <span id="broker"></span> · device <span id="device"></span></div>
<div class="panel"><div class="stats"><div class="stat">Broker<b id="conn">--</b></div><div class="stat">Online nodes<b id="online">0 / 20</b></div><div class="stat">Telemetry sequence<b id="seq">--</b></div><div class="stat">Last packet<b id="last">--</b></div></div></div>
<div class="panel"><h2>LoRa node telemetry</h2><table><thead><tr><th>Node</th><th>Status</th><th>Temperature</th><th>Humidity</th><th>Battery</th><th>RSSI</th><th>Samples</th><th>Relay flag</th></tr></thead><tbody id="nodes"></tbody></table></div>
<div class="panel"><h2>Send server → gateway → LoRa node command</h2>
<label>Node ID <select id="node"></select></label> <label>Command <select id="cmd"><option value="1">Set relay state</option></select></label>
<label>Value <select id="value"><option value="1">ON (1)</option><option value="0">OFF (0)</option></select></label>
<button onclick="sendCommand()">Send command</button> <span id="result" class="muted"></span>
<p class="muted">The gateway queues this command and sends it to the selected node during that node's next LoRa poll slot.</p></div>
<div class="panel"><h2>Command acknowledgements</h2><pre id="acks">No acknowledgements yet.</pre></div>
<script>
document.getElementById('broker').textContent=location.hostname+':1883';
document.getElementById('device').textContent=''' + json.dumps(DEVICE) + r''';
for(let i=1;i<=20;i++){let o=document.createElement('option');o.value=i;o.textContent=i;document.getElementById('node').appendChild(o)}
async function refresh(){try{let r=await fetch('/api/state');let s=await r.json();document.getElementById('conn').textContent=s.connected?'Connected':'Disconnected';
let t=s.latest;if(t){document.getElementById('online').textContent=(t.online_count??0)+' / 20';document.getElementById('seq').textContent=t.seq;document.getElementById('last').textContent=new Date(s.last_update).toLocaleTimeString();
let body='';for(let n of (t.nodes||[])){body+=`<tr><td>${n.id}</td><td class="${n.online?'online':'offline'}">${n.online?'Online':'Offline'}</td><td>${n.online?n.temperature_c.toFixed(2)+' °C':'--'}</td><td>${n.online?n.humidity_pct.toFixed(2)+' %':'--'}</td><td>${n.online?n.battery_mv+' mV':'--'}</td><td>${n.online?n.rssi_dbm+' dBm':'--'}</td><td>${n.samples??'--'}</td><td>${n.flags??'--'}</td></tr>`}document.getElementById('nodes').innerHTML=body;}
document.getElementById('acks').textContent=(s.acks||[]).map(x=>JSON.stringify(x)).join('\n')||'No acknowledgements yet.';
}catch(e){document.getElementById('conn').textContent='Error'}}
async function sendCommand(){let data={node_id:Number(document.getElementById('node').value),command:Number(document.getElementById('cmd').value),value:Number(document.getElementById('value').value),command_id:Date.now()&65535};let r=await fetch('/api/command',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(data)});let j=await r.json();document.getElementById('result').textContent=r.ok?'Queued command '+j.command_id:j.error}
setInterval(refresh,1500);refresh();
</script></body></html>'''


def make_client():
    try:
        return mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id=f"dashboard-{DEVICE}")
    except Exception:
        return mqtt.Client(client_id=f"dashboard-{DEVICE}")

client = make_client()

def on_connect(c, userdata, flags, reason_code, properties=None):
    rc = getattr(reason_code, "value", reason_code)
    with lock:
        state["connected"] = (rc == 0)
    if rc == 0:
        c.subscribe([(TELEMETRY, 0), (ACK, 0)])

def on_disconnect(c, userdata, disconnect_flags=None, reason_code=None, properties=None):
    with lock:
        state["connected"] = False

def on_message(c, userdata, msg):
    try:
        payload = json.loads(msg.payload.decode("utf-8", errors="replace"))
    except Exception:
        return
    with lock:
        if msg.topic == TELEMETRY:
            state["latest"] = payload
            state["last_update"] = datetime.now(timezone.utc).isoformat()
        elif msg.topic == ACK:
            state["acks"].insert(0, payload)
            state["acks"] = state["acks"][:12]

client.on_connect = on_connect
client.on_disconnect = on_disconnect
client.on_message = on_message

def mqtt_worker():
    while True:
        try:
            client.connect(BROKER, PORT, 60)
            client.loop_forever(retry_first_connection=True)
        except Exception as exc:
            print(f"MQTT dashboard connection retry: {exc}")
            time.sleep(3)

threading.Thread(target=mqtt_worker, daemon=True).start()

@app.get("/")
def index():
    return render_template_string(HTML)

@app.get("/api/state")
def api_state():
    with lock:
        return jsonify(state)

@app.post("/api/command")
def api_command():
    data = request.get_json(silent=True) or {}
    try:
        node_id = int(data["node_id"])
        command = int(data.get("command", 1))
        value = int(data["value"])
    except (KeyError, TypeError, ValueError):
        return jsonify(error="node_id, command and value must be integers"), 400
    if not 1 <= node_id <= 20 or command != 1 or value not in (0, 1):
        return jsonify(error="Allowed node_id 1..20, command=1 (relay), value=0 or 1"), 400
    command_id = int(data.get("command_id", int(time.time()) & 0xFFFF)) & 0xFFFF
    payload = json.dumps({"node_id": node_id, "command": command, "value": value, "command_id": command_id})
    info = client.publish(COMMAND, payload, qos=1)
    if info.rc != mqtt.MQTT_ERR_SUCCESS:
        return jsonify(error="MQTT publish failed"), 503
    return jsonify(queued=True, command_id=command_id, node_id=node_id)

if __name__ == "__main__":
    app.run(host="127.0.0.1", port=5000, debug=False)
