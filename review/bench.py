"""Measure 4K exposure costs for different combinations of workers and threads."""
from subprocess import Popen, DEVNULL, run
import sys, time
def bench(jobs, threads, n, samples, start):
    t0=time.perf_counter()
    tasks=[]
    for index in range(jobs):
        cmd=['./film','-w','3840','-q','3','-s','1','-fps','60','-j',str(threads),'-n',str(n),'-shutter','.305','-wing','.92','-m',str(samples),'-a',str(start+index),'-o','-']
        tasks.append(Popen(cmd,stdout=DEVNULL,stderr=DEVNULL))
    for task in tasks:
        if task.wait()!=0: raise RuntimeError('Test rendering failed')
    elapsed=time.perf_counter()-t0
    print('frame',start,'workers',jobs,'threads',threads,'n',n,'m',samples,'elapsed',round(elapsed,2),'wall / subframe',round(elapsed/n/jobs,4),flush=True)
if __name__=='__main__':
    run(['./film','-cache'],check=True)
    for config in sys.argv[1:]:
        bench(*map(int,config.split(',')))
