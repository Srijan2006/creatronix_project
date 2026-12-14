#!/usr/bin/env python3
"""Simulate 1..20 LoRa node readings and publish a gateway aggregate to MQTT."""
import argparse,json,random,time
try: import paho.mqtt.client as mqtt
except ImportError: mqtt=None
def make_nodes(count):
 return [{"id":i,"online":True,"temperature_c":round(random.uniform(20,32),2),"humidity_pct":round(random.uniform(35,75),2),"battery_mv":random.randint(3500,4200),"rssi_dbm":random.randint(-115,-65)} for i in range(1,count+1)]
def main():
 p=argparse.ArgumentParser();p.add_argument('--count',type=int,default=20);p.add_argument('--period',type=float,default=5);p.add_argument('--broker',default='127.0.0.1');p.add_argument('--port',type=int,default=1883);p.add_argument('--gateway',default='gw01');a=p.parse_args()
 if not 1<=a.count<=20:p.error('count must be 1..20')
 if mqtt is None:raise SystemExit('Install paho-mqtt: pip install paho-mqtt')
 c=mqtt.Client(mqtt.CallbackAPIVersion.VERSION2,client_id='python-lora-node-sim')
 def connected(client,userdata,flags,reason,props):client.subscribe(f'lab/{a.gateway}/command');print('MQTT connected',reason)
 def message(client,userdata,msg):
  try:
   cmd=json.loads(msg.payload);print('Downlink:',cmd);ack={'command_id':cmd.get('command_id'),'node_id':cmd.get('node_id'),'status':'simulated_ack'};client.publish(f'lab/{a.gateway}/command_ack',json.dumps(ack),qos=1)
  except Exception as e:print('Bad command:',e)
 c.on_connect=connected;c.on_message=message;c.connect(a.broker,a.port,60);c.loop_start();seq=0
 try:
  while True:
   seq+=1;nodes=make_nodes(a.count);doc={'device_id':a.gateway,'seq':seq,'period_s':int(a.period),'node_count':a.count,'online_count':a.count,'nodes':nodes};topic=f'lab/{a.gateway}/telemetry';c.publish(topic,json.dumps(doc),qos=1).wait_for_publish();print(f'Published sequence {seq}: {a.count} nodes');time.sleep(a.period)
 except KeyboardInterrupt:pass
 finally:c.loop_stop();c.disconnect()
if __name__=='__main__':main()
