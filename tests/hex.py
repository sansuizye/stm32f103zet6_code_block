from pathlib import Path
for filename,start,size in [('CT107D',0,61440),('F103ZE',0x08000000,524288)]:
    mem={}
    base=0
    eof=False
    for line in Path('Output/'+filename+'.hex').read_text().splitlines():
        assert line.startswith(':') and not eof
        b=bytes.fromhex(line[1:])
        assert len(b)==b[0]+5 and sum(b)%256==0
        a=int.from_bytes(b[1:3],'big')
        data=b[4:-1]
        if b[3]==0:
            for i,x in enumerate(data):
                addr=base+a+i
                assert start<=addr<start+size and addr not in mem
                mem[addr]=x
        elif b[3]==4: base=int.from_bytes(data,'big')<<16
        elif b[3]==2: base=int.from_bytes(data,'big')<<4
        elif b[3]==1: eof=True
    assert eof and min(mem)==start
    if start:
        def vector(i):
            return int.from_bytes(bytes(mem[start+i*4+k] for k in range(4)),'little')
        assert 0x20000000<vector(0)<=0x20010000
        assert vector(75)&1 and vector(75)-1 in mem  # DMA2 Channel 4/5, high-density vector table
        handlers=[vector(i) for i in (1,11,14,15,53)]
        assert len(set(handlers))==5 and all(x&1 and x-1 in mem for x in handlers)
    else: assert mem[0]==2
    print('PASS', filename, len(mem),'bytes')

