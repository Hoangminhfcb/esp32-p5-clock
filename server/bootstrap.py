"""Chạy trên Debian trong thư mục server. Không ghi đè bí mật đã có."""
import os
import secrets
from pathlib import Path
base=Path(__file__).resolve().parent
env=base/'.env'
if env.exists():
    print('.env already exists; credentials unchanged.')
else:
    values={'SECRET_KEY':secrets.token_hex(32),'ADMIN_USER':'admin','ADMIN_PASSWORD':secrets.token_urlsafe(24),
            'MQTT_PASSWORD':secrets.token_hex(24),'DEVICE_PASSWORD':secrets.token_hex(24),'DEVICE_ID':'clock-c878',
            'MQTT_PUBLIC_URI':'wss://mqtt.zanis.id.vn/mqtt','WEB_URL':'https://led.zanis.id.vn'}
    fd=os.open(env,os.O_WRONLY|os.O_CREAT|os.O_EXCL,0o600)
    with os.fdopen(fd,'w') as f:f.write(''.join(key+'='+value+'\n' for key,value in values.items()))
    secret_dir=base/'secrets';secret_dir.mkdir(mode=0o700,exist_ok=True)
    fd=os.open(secret_dir/'access.txt',os.O_WRONLY|os.O_CREAT|os.O_EXCL,0o600)
    with os.fdopen(fd,'w') as f:
        f.write('Web: '+values['WEB_URL']+'\nUser: admin\nPassword: '+values['ADMIN_PASSWORD']+'\n\nESP broker: '+values['MQTT_PUBLIC_URI']+'\nMQTT user / device ID: '+values['DEVICE_ID']+'\nMQTT password: '+values['DEVICE_PASSWORD']+'\n')
    print('Created private .env and secrets/access.txt (mode 600).')
(base/'broker-auth').mkdir(exist_ok=True)
