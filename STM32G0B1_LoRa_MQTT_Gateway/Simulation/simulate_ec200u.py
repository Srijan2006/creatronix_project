#!/usr/bin/env python3
"""TCP AT-command test double; it is not a real EC200U or cellular network."""
import argparse,socket,threading
R={'AT':'OK','ATE0':'OK','AT+CPIN?':'+CPIN: READY\r\nOK','AT+CSQ':'+CSQ: 18,99\r\nOK','AT+CREG?':'+CREG: 0,1\r\nOK','AT+CGATT?':'+CGATT: 1\r\nOK','AT+CGPADDR=1':'+CGPADDR: 1,10.10.0.2\r\nOK'}
def worker(c,a):
 print('AT test client',a);buf=b''
 with c:
  while True:
   d=c.recv(512)
   if not d:break
   buf+=d
   while b'\n' in buf:
    line,buf=buf.split(b'\n',1);cmd=line.decode(errors='ignore').strip()
    if cmd:resp=R.get(cmd,'ERROR');c.sendall((resp+'\r\n').encode());print(cmd,'=>',resp)
def main():
 p=argparse.ArgumentParser();p.add_argument('--host',default='127.0.0.1');p.add_argument('--port',type=int,default=9000);a=p.parse_args()
 with socket.socket() as s:
  s.setsockopt(socket.SOL_SOCKET,socket.SO_REUSEADDR,1);s.bind((a.host,a.port));s.listen();print(f'EC200U AT test double at {a.host}:{a.port}')
  while True:c,addr=s.accept();threading.Thread(target=worker,args=(c,addr),daemon=True).start()
if __name__=='__main__':main()
