#!/usr/bin/env python3
"""Modbus RTU test slave over a serial port; supports FC03 and FC06."""
import argparse
try:import serial
except ImportError:serial=None
def crc16(data):
 c=0xFFFF
 for b in data:
  c^=b
  for _ in range(8):c=(c>>1)^0xA001 if c&1 else c>>1
 return c
def frame(data):
 c=crc16(data);return data+bytes((c&255,c>>8))
def main():
 p=argparse.ArgumentParser();p.add_argument('--port',required=True);p.add_argument('--baud',type=int,default=9600);p.add_argument('--address',type=int,default=1);a=p.parse_args()
 if serial is None:raise SystemExit('Install pyserial: pip install pyserial')
 regs=[230,510,4000,1]+[0]*60
 with serial.Serial(a.port,a.baud,timeout=.05) as ser:
  print('Modbus RTU simulator on',a.port);buf=bytearray()
  while True:
   buf.extend(ser.read(64))
   while len(buf)>=8:
    q=bytes(buf[:8]);del buf[:8]
    if q[0] not in (a.address,0) or crc16(q[:6])!=(q[6]|q[7]<<8):continue
    fn=q[1];start=q[2]<<8|q[3];v=q[4]<<8|q[5]
    if fn==3 and 0<v<=125 and start+v<=len(regs):ser.write(frame(bytes((a.address,3,v*2))+b''.join(x.to_bytes(2,'big') for x in regs[start:start+v])))
    elif fn==6 and start<len(regs):regs[start]=v;ser.write(frame(q[:6]))
    else:ser.write(frame(bytes((a.address,fn|0x80,2))))
if __name__=='__main__':main()
