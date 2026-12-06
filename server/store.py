import json
import sqlite3
from pathlib import Path
from contextlib import contextmanager
class Conflict(Exception):pass
class Store:
    def __init__(self,path):
        self.path=path;Path(path).parent.mkdir(parents=True,exist_ok=True)
        with self.connect() as db:
            db.execute('PRAGMA journal_mode=WAL')
            db.execute('CREATE TABLE IF NOT EXISTS schedule (id INTEGER PRIMARY KEY CHECK(id=1), revision INTEGER NOT NULL, events TEXT NOT NULL)')
            db.execute("INSERT OR IGNORE INTO schedule VALUES (1,0,'[]')")
    @contextmanager
    def connect(self):
        db=sqlite3.connect(self.path,timeout=10)
        try:
            yield db
            db.commit()
        except Exception:
            db.rollback()
            raise
        finally:db.close()
    def get(self):
        with self.connect() as db:
            revision,events=db.execute('SELECT revision,events FROM schedule WHERE id=1').fetchone()
            return revision,json.loads(events)
    def put(self,events,expected):
        with self.connect() as db:
            db.execute('BEGIN IMMEDIATE')
            revision=db.execute('SELECT revision FROM schedule WHERE id=1').fetchone()[0]
            if type(expected) is not int or expected!=revision:raise Conflict()
            revision+=1
            db.execute('UPDATE schedule SET revision=?,events=? WHERE id=1',(revision,json.dumps(events,ensure_ascii=False)))
            return revision
