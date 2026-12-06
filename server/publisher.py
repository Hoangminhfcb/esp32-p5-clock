import hashlib
import logging
import threading
import time
import paho.mqtt.client as mqtt
from schedule import encode_payload
class Publisher:
    def __init__(self,store,config):
        self.store=store;self.topic='p5/'+config['DEVICE_ID']+'/schedule';self.connected=threading.Event();self.last=None
        self.client=mqtt.Client(mqtt.CallbackAPIVersion.VERSION2,client_id='p5-web-publisher')
        self.client.username_pw_set(config['MQTT_USER'],config['MQTT_PASSWORD'])
        self.client.on_connect=self.on_connect;self.client.on_disconnect=self.on_disconnect
        self.client.reconnect_delay_set(1,30)
        self.client.connect_async(config['MQTT_HOST'],int(config['MQTT_PORT']),30)
        self.client.loop_start()
        threading.Thread(target=self.run,daemon=True).start()
    def on_connect(self,client,userdata,flags,reason_code,properties):
        if reason_code==0:self.last=None;self.connected.set()
    def on_disconnect(self,client,userdata,flags,reason_code,properties):self.connected.clear()
    def run(self):
        while True:
            try:
                if self.connected.is_set():
                    _,events=self.store.get();payload=encode_payload(events);digest=hashlib.sha256(payload.encode()).hexdigest()
                    if digest!=self.last:
                        info=self.client.publish(self.topic,payload,qos=1,retain=True);info.wait_for_publish(timeout=5)
                        if info.is_published():self.last=digest
            except Exception as error:logging.warning('MQTT publish retry: %s',type(error).__name__)
            time.sleep(2)
