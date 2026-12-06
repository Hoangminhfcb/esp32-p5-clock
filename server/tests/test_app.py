import json
import re
import tempfile
import unittest
from pathlib import Path
from app import create_app
from schedule import validate_events,encode_payload
class AppTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory()
        self.settings={'TESTING':True,'SECRET_KEY':'test-key'*8,'ADMIN_PASSWORD':'test-admin-password','DATABASE':str(Path(self.temp.name)/'state.db'),'SESSION_COOKIE_SECURE':False,'DEVICE_PASSWORD':'device-test-only'}
        self.app=create_app(self.settings,start_mqtt=False);self.client=self.app.test_client()
    def tearDown(self):self.temp.cleanup()
    def login(self):
        response=self.client.get('/login');token=re.search(r'name="csrf" value="([^"]+)"',response.text)[1]
        response=self.client.post('/login',data={'csrf':token,'username':'admin','password':'test-admin-password'})
        self.assertEqual(response.status_code,302)
        with self.client.session_transaction() as s:return s['csrf']
    def test_auth_and_csrf(self):
        self.assertEqual(self.client.get('/api/schedule').status_code,401)
        self.assertEqual(self.client.get('/api/device').status_code,401)
        token=self.login()
        self.assertEqual(self.client.put('/api/schedule',json={'revision':0,'events':[]}).status_code,403)
        self.assertEqual(self.client.put('/api/schedule',json={'revision':0,'events':[]},headers={'X-CSRF-Token':token}).status_code,200)
        self.assertIn("default-src 'self'",self.client.get('/').headers['Content-Security-Policy'])
    def test_unicode_rotation_data_and_conflict(self):
        token=self.login();events=[{'date':'2026-12-25','duration_s':10,'messages':['Chúc mừng Giáng sinh!','An lành và hạnh phúc','Một mùa lễ thật vui!']}]
        response=self.client.put('/api/schedule',json={'revision':0,'events':events},headers={'X-CSRF-Token':token})
        self.assertEqual(response.status_code,200);self.assertEqual(response.json['revision'],1)
        self.assertEqual(self.client.get('/api/schedule').json['events'],events)
        stale=self.client.put('/api/schedule',json={'revision':0,'events':[]},headers={'X-CSRF-Token':token});self.assertEqual(stale.status_code,409)
        app2=create_app(self.settings,start_mqtt=False);self.assertEqual(app2.extensions['store'].get()[1],events)
        clear=self.client.put('/api/schedule',json={'revision':1,'events':[]},headers={'X-CSRF-Token':token});self.assertEqual(clear.status_code,200)
        self.assertEqual(json.loads(encode_payload(clear.json['events'])),{'version':1,'events':[]})
    def test_invalid_data(self):
        for events in ([{'date':'2026-02-29','messages':['a']}],[{'date':'2026-12-25','messages':['a']*5}],[{'date':'2026-12-25','messages':['ấ'*64]}],[{'date':'2026-12-25','messages':['bad\nline']}],[{'date':'2026-12-25','messages':['a'],'duration_s':True}]):
            with self.assertRaises(ValueError):validate_events(events)
        day={'date':'2026-12-25','messages':['a']}
        with self.assertRaises(ValueError):validate_events([day,day])
        self.assertEqual(validate_events([{'date':'2028-02-29','messages':['Chu\u0301c']}])[0]['messages'],['Chúc'])
    def test_device_secret_only_after_login(self):
        self.login();self.assertEqual(self.client.get('/api/device').json['password'],'device-test-only')
        self.assertNotIn('device-test-only',self.client.get('/').text)
    def test_non_ascii_login_and_rate_limit(self):
        page=self.client.get('/login');token=re.search(r'name="csrf" value="([^"]+)"',page.text)[1]
        for _ in range(8):self.assertEqual(self.client.post('/login',data={'csrf':token,'username':'tài khoản','password':'bad'}).status_code,200)
        self.assertEqual(self.client.post('/login',data={'csrf':token,'username':'admin','password':'bad'}).status_code,429)
if __name__=='__main__':unittest.main()
