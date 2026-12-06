"""Dữ liệu lịch chung cho web và payload MQTT. Giới hạn khớp firmware."""
import json
import unicodedata
from datetime import date
MAX_DAYS,MAX_MESSAGES,MAX_BYTES=8,4,191

def validate_events(events):
    if not isinstance(events,list) or len(events)>MAX_DAYS:
        raise ValueError('Tối đa 8 ngày trong một lịch.')
    result=[];seen=set()
    for event in events:
        if not isinstance(event,dict):raise ValueError('Lịch không hợp lệ.')
        day=event.get('date','')
        try: parsed=date.fromisoformat(day)
        except (ValueError,TypeError):raise ValueError('Ngày phải theo định dạng YYYY-MM-DD.')
        if parsed.isoformat()!=day or not 2000<=parsed.year<=2099 or day in seen:raise ValueError('Ngày trùng hoặc ngoài khoảng 2000–2099.')
        seen.add(day)
        messages=event.get('messages')
        if not isinstance(messages,list) or not 1<=len(messages)<=MAX_MESSAGES:raise ValueError('Mỗi ngày cần 1–4 lời chúc.')
        clean=[]
        for text in messages:
            if not isinstance(text,str):raise ValueError('Lời chúc phải là chữ.')
            text=unicodedata.normalize('NFC',text.strip())
            if not text or len(text.encode('utf-8'))>MAX_BYTES or any(ord(c)<32 for c in text):raise ValueError('Mỗi lời chúc tối đa 191 byte UTF-8, không xuống dòng.')
            clean.append(text)
        duration=event.get('duration_s',10)
        if type(duration) is not int or not 5<=duration<=30:raise ValueError('Thời lượng mỗi lần từ 5 đến 30 giây.')
        result.append({'date':day,'messages':clean,'duration_s':duration})
    result.sort(key=lambda item:item['date'])
    if len(encode_payload(result).encode('utf-8'))>8192:raise ValueError('Lịch quá lớn cho ESP.')
    return result

def encode_payload(events):
    return json.dumps({'version':1,'events':events},ensure_ascii=False,separators=(',',':'))
