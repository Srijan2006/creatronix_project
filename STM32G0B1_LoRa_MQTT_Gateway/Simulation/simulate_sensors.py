#!/usr/bin/env python3
"""Generate ADC-like samples, optionally append JSON Lines to a file."""
import argparse,json,math,random,time
def main():
 p=argparse.ArgumentParser();p.add_argument('--count',type=int,default=4);p.add_argument('--period',type=float,default=2);p.add_argument('--output',default='-');p.add_argument('--seed',type=int,default=7);a=p.parse_args();random.seed(a.seed);start=time.monotonic();f=open(a.output,'a') if a.output!='-' else None
 try:
  while True:
   t=time.monotonic()-start;doc={'timestamp_s':round(t,2),'channels':[]}
   for ch in range(a.count):
    v=1.65+0.7*math.sin(t/15+ch)+random.uniform(-.02,.02);raw=max(0,min(4095,round(v/3.3*4095)));doc['channels'].append({'channel':ch,'raw':raw,'voltage_v':round(v,3)})
   line=json.dumps(doc);print(line)
   if f:f.write(line+'\n');f.flush()
   time.sleep(a.period)
 except KeyboardInterrupt:pass
 finally:
  if f:f.close()
if __name__=='__main__':main()
