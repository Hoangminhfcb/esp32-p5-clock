import hmac
import os
import secrets
import threading
import time
from datetime import timedelta
from functools import wraps
from flask import Flask,abort,jsonify,redirect,render_template,request,session,url_for
from werkzeug.security import check_password_hash,generate_password_hash
from werkzeug.middleware.proxy_fix import ProxyFix
from schedule import validate_events
from store import Store,Conflict

def create_app(overrides=None,start_mqtt=True):
    app=Flask(__name__)
    app.config.update(SECRET_KEY=os.getenv('SECRET_KEY',''),ADMIN_USER=os.getenv('ADMIN_USER','admin'),ADMIN_PASSWORD=os.getenv('ADMIN_PASSWORD',''),
        DATABASE=os.getenv('DATABASE','/data/schedule.db'),DEVICE_ID=os.getenv('DEVICE_ID','clock-c878'),
        DEVICE_PASSWORD=os.getenv('DEVICE_PASSWORD',''),MQTT_PUBLIC_URI=os.getenv('MQTT_PUBLIC_URI','wss://mqtt.zanis.id.vn/mqtt'),
        MQTT_HOST=os.getenv('MQTT_HOST','broker'),MQTT_PORT=os.getenv('MQTT_PORT','1883'),MQTT_USER=os.getenv('MQTT_USER','publisher'),MQTT_PASSWORD=os.getenv('MQTT_PASSWORD',''),
        SESSION_COOKIE_HTTPONLY=True,SESSION_COOKIE_SECURE=os.getenv('COOKIE_SECURE','1')=='1',SESSION_COOKIE_SAMESITE='Lax',PERMANENT_SESSION_LIFETIME=timedelta(hours=8),MAX_CONTENT_LENGTH=16384)
    if overrides:app.config.update(overrides)
    if len(app.config['SECRET_KEY'])<32 or len(app.config['ADMIN_PASSWORD'])<12:raise RuntimeError('Set SECRET_KEY (32+ chars) and ADMIN_PASSWORD (12+ chars).')
    app.wsgi_app=ProxyFix(app.wsgi_app,x_proto=1,x_for=1)
    store=Store(app.config['DATABASE']);app.extensions['store']=store
    password_hash=generate_password_hash(app.config['ADMIN_PASSWORD'])
    publisher=None
    if start_mqtt:
        from publisher import Publisher
        publisher=Publisher(store,app.config)
    app.extensions['publisher']=publisher
    attempts={};lock=threading.Lock()
    def csrf():
        if 'csrf' not in session:session['csrf']=secrets.token_urlsafe(24)
        return session['csrf']
    def protect(fn):
        @wraps(fn)
        def wrapper(*args,**kwargs):
            if not session.get('authenticated'):
                if request.path.startswith('/api/'):return jsonify(error='Cần đăng nhập.'),401
                return redirect(url_for('login'))
            return fn(*args,**kwargs)
        return wrapper
    @app.before_request
    def verify_csrf():
        if request.method in ('POST','PUT','DELETE','PATCH'):
            supplied=request.headers.get('X-CSRF-Token') or request.form.get('csrf','')
            if not isinstance(supplied,str) or not session.get('csrf') or not hmac.compare_digest(supplied.encode(),session['csrf'].encode()):abort(403)
    @app.after_request
    def headers(response):
        response.headers['Cache-Control']='no-store'
        response.headers['X-Content-Type-Options']='nosniff'
        response.headers['X-Frame-Options']='DENY'
        response.headers['Referrer-Policy']='same-origin'
        response.headers['Content-Security-Policy']="default-src 'self'; script-src 'self'; style-src 'self'; img-src 'self'; connect-src 'self'; base-uri 'none'; frame-ancestors 'none'; form-action 'self'"
        return response
    @app.route('/login',methods=['GET','POST'])
    def login():
        error=None
        if request.method=='POST':
            ip=request.remote_addr or 'unknown';now=time.monotonic()
            with lock:
                if len(attempts)>2000:attempts.clear()
                failures=[stamp for stamp in attempts.get(ip,[]) if now-stamp<600]
                if len(failures)>=8:return render_template('login.html',csrf=csrf(),error='Quá nhiều lần thử. Thử lại sau 10 phút.'),429
                # Ghi nhận trước khi kiểm tra để giới hạn cả các request đồng thời.
                attempts[ip]=failures+[now]
            valid_user=hmac.compare_digest(request.form.get('username','').encode(),app.config['ADMIN_USER'].encode())
            valid_password=check_password_hash(password_hash,request.form.get('password',''))
            if valid_user and valid_password:
                with lock:attempts.pop(ip,None)
                session.clear();session['authenticated']=True;session['csrf']=secrets.token_urlsafe(24);session.permanent=True
                return redirect(url_for('index'))
            error='Sai tên đăng nhập hoặc mật khẩu.'
        return render_template('login.html',csrf=csrf(),error=error)
    @app.get('/')
    @protect
    def index():return render_template('index.html',csrf=csrf(),device=app.config['DEVICE_ID'])
    @app.post('/logout')
    @protect
    def logout():session.clear();return redirect(url_for('login'))
    @app.get('/api/schedule')
    @protect
    def get_schedule():
        revision,events=store.get()
        return jsonify(revision=revision,events=events,broker_connected=bool(publisher and publisher.connected.is_set()))
    @app.put('/api/schedule')
    @protect
    def put_schedule():
        body=request.get_json(silent=True)
        if not isinstance(body,dict):return jsonify(error='JSON không hợp lệ.'),400
        try:events=validate_events(body.get('events'));revision=store.put(events,body.get('revision'))
        except ValueError as error:return jsonify(error=str(error)),400
        except Conflict:return jsonify(error='Lịch đã thay đổi ở nơi khác. Tải lại trang rồi sửa tiếp.'),409
        return jsonify(revision=revision,events=events,broker_connected=bool(publisher and publisher.connected.is_set()))
    @app.get('/api/device')
    @protect
    def device_config():return jsonify(uri=app.config['MQTT_PUBLIC_URI'],username=app.config['DEVICE_ID'],device=app.config['DEVICE_ID'],password=app.config['DEVICE_PASSWORD'])
    @app.get('/healthz')
    def health():return jsonify(ok=True)
    @app.errorhandler(403)
    def csrf_error(error):return jsonify(error='Phiên làm việc hết hạn hoặc mã xác nhận không hợp lệ. Tải lại trang.'),403
    return app
