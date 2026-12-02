"""Run against the packaged Cortex-M3 AXF/HEX: pip install unicorn pyelftools"""
from pathlib import Path
import json,struct,hashlib,xml.etree.ElementTree as ET
from unicorn import Uc,UC_ARCH_ARM,UC_MODE_THUMB,UC_MODE_MCLASS,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE
from unicorn.arm_const import *
from elftools.elf.elffile import ELFFile
import sys
BASE=Path(__file__).resolve().parents[1] if not sys.argv[1:] else Path(sys.argv[1])
NUM=int(next((BASE/'Keil5').glob('*.uvprojx')).stem[3:])
U1,U2,U3=0x40013800,0x40004400,0x40004800
def lint_hex(f):
    mem={};base=0;end=False
    for line in f.read_text().splitlines():
        b=bytes.fromhex(line[1:]);n=b[0];assert line[0]==':' and len(b)==n+5 and not sum(b)%256 and not end
        a=int.from_bytes(b[1:3],'big');kind=b[3]
        if kind==4: base=int.from_bytes(b[4:6],'big')<<16
        if kind==0:
            for i,v in enumerate(b[4:4+n]):
                assert base+a+i not in mem;mem[base+a+i]=v
        if kind==1:end=True
    assert end;return mem
class Image:
    def __init__(self,n):
        self.n=n;fw=BASE/'HEX'/(n+'.hex');self.mem=lint_hex(fw)
        obj=BASE/'Keil5/Objects'/n
        assert fw.read_bytes()==(obj/fw.name).read_bytes()
        assert '0 Error(s), 0 Warning(s).' in (BASE/'Keil5/Logs'/(n+'.log')).read_text(errors='replace')
        self.u=Uc(UC_ARCH_ARM,UC_MODE_THUMB|UC_MODE_MCLASS)
        for a,l in [(0x08000000,65536),(0x20000000,20480),(0x40000000,0x30000),(0xe000e000,0x2000)]:self.u.mem_map(a,l)
        with (obj/(n+'.axf')).open('rb') as f:
            elf=ELFFile(f);self.sym={s.name:s['st_value'] for s in elf.get_section_by_name('.symtab').iter_symbols()}
            for seg in elf.iter_segments():
                if seg['p_type']=='PT_LOAD' and seg['p_filesz']:
                    self.u.mem_write(seg['p_paddr'],seg.data())
            for sec in elf.iter_sections():
                if sec['sh_flags']&2 and sec['sh_type']=='SHT_PROGBITS':
                    self.u.mem_write(sec['sh_addr'],sec.data())
        for a,v in self.mem.items():
            if a in range(0x08000000,0x08010000):assert self.u.mem_read(a,1)[0]==v
        self.board=n.startswith(('BOARD_C8_', 'PRECHIN_C8_'))
        assert min(self.mem)==0x08000000 and max(self.mem)<0x08000000+(0x10000 if self.board else 0x8000)
        assert 0x20000000<self.val(0x08000000)<=0x20000000+(0x5000 if self.board else 0x2800)
        vec={'Reset_Handler':1,'SysTick_Handler':15}
        if NUM==10:vec[('USART3' if 'USART3' in n else 'USART1')+'_IRQHandler']=55 if 'USART3' in n else 53
        if n=='PRECHIN_C8_USART1_IO':vec['USART3_IRQHandler']=55
        if NUM==12:vec.update({'EXTI0_IRQHandler':22,'TIM2_IRQHandler':44})
        for s,i in vec.items():assert self.val(0x08000000+4*i)==self.sym[s],(n,s)
        self.vec=vec;self.tx={U1:[],U2:[],U3:[]};self.sr={u:0xc0 for u in self.tx};self.dr={u:0 for u in self.tx}
        self.put(0x40021000,3); self.put(0x40010c08,0xffff);self.timer=0
        self.bus=None
        self.u.hook_add(UC_HOOK_MEM_READ,self.read);self.u.hook_add(UC_HOOK_MEM_WRITE,self.write)
        self.u.reg_write(UC_ARM_REG_SP,0x20002780);self.u.reg_write(UC_ARM_REG_XPSR,0x01000000)
    def val(self,a,s=4):return int.from_bytes(self.u.mem_read(a,s),'little')
    def put(self,a,v):self.u.mem_write(a,struct.pack('<I',v&0xffffffff))
    def write(self,u,op,a,size,v,user):
        if a in (0x40010810,0x40010c10):self.put(a-4,(self.val(a-4)|v&65535)&~(v>>16))
        if a in (0x40010814,0x40010c14):self.put(a-8,self.val(a-8)&~v)
        if self.bus and a==0x40010c00 and (v>>20)&15 in (4,6,8):
            self.bus.drive((v>>20)&15!=6,self.timer)
        if a-4 in self.tx:
            p=a-4;self.tx[p].append(v&255)
    def read(self,u,op,a,size,v,user):
        if a in self.sr:self.put(a,self.sr[a])
        if a-4 in self.sr:
            p=a-4;self.put(a,self.dr[p]);self.sr[p]&=~0x2f
        if self.bus and a==0x40010c08:self.put(a,0xffdf|(self.bus.level(self.timer)<<5))
        if a==0x40000024:
            self.timer+=1 if self.bus else 16;self.put(a,self.timer&65535)
    def call(self,name,*args):
        ctx=self.u.context_save();stop=0x0800fff0
        for r,v in zip((UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3),args):self.u.reg_write(r,v&0xffffffff)
        self.u.reg_write(UC_ARM_REG_LR,stop|1);self.u.emu_start(self.sym[name],stop,count=250000)
        assert self.u.reg_read(UC_ARM_REG_PC)==stop,(name,hex(self.u.reg_read(UC_ARM_REG_PC)))
        result=self.u.reg_read(UC_ARM_REG_R0);self.u.context_restore(ctx);return result
    def begin(self):self.u.emu_start(self.sym['main'],0,count=12000)
    def var(self,n):return self.val(self.sym[n])
def crc(b):
    c=0
    for v in b:
        c^=v
        for _ in range(8): c=(c>>1)^0x8c if c&1 else c>>1
    return c
def scratch(raw):
    b=bytes([raw&255,raw>>8&255,75,70,0x5f,0xff,0x0c,0x10]);return b+bytes([crc(b)])
def uart(m):
    p=U3 if 'USART3' in m.n else U1
    m.begin();irq='USART3_IRQHandler' if p==U3 else 'USART1_IRQHandler'
    assert m.val(p+8)==(69 if p==U3 else 833) and m.val(p+12)&0x202c==0x202c
    def rx(x,status=0xe0):
        m.dr[p]=x;m.sr[p]=status;m.call(irq)
    seq=b'test123'+bytes(range(256))
    for b in seq:rx(b)
    assert bytes(m.tx[p])==seq
    for i in range(130):rx(i,0x20)
    assert m.var('rx_dropped')==3
    for i in range(127):m.sr[p]=0xc0;m.call(irq)
    assert bytes(m.tx[p][-127:])==bytes(range(127))
    assert m.var('tx_count')==len(seq)+127
    rx(0xff,0xe8);assert m.var('rx_errors')==1 and m.var('tx_count')==len(seq)+127
    fresh=Image(m.n);fresh.begin();fresh.dr[p]=255;fresh.sr[p]=0xe8;fresh.call(irq)
    assert fresh.var('rx_errors')==1 and fresh.var('tx_count')==0 and not fresh.tx[p]
    return {'baud_BRR':m.val(p+8),'echo':'test123 + 00..FF: 263/263 equal','backpressure':'127 sent in order; 3 excess dropped and counted','line_error':'ORE counted; bad byte not echoed'}
def physical_panel_image(name):
    m = Image(name)
    m.begin()
    def feed(port, data):
        handler = 'USART1_IRQHandler' if port == U1 else 'USART3_IRQHandler'
        for byte in data:
            m.dr[port], m.sr[port] = byte, 0xe0
            m.call(handler)
    def motor():
        return bool(m.val(0x40010c0c) & (1 << 8))
    def visible():
        return bytes(m.u.mem_read(m.sym['screen'], 64)).decode('ascii')
    assert not motor()
    assert m.val(U3 + 8) == 69 and m.val(U3+12) & 0x202c == 0x202c
    u3_data = b'MOTOR ON\r\n' + bytes(range(256))
    feed(U3, u3_data)
    assert bytes(m.tx[U3]) == u3_data and not motor()
    feed(U1, b'\fUART10 OK\r\nHello 123')
    assert visible() == 'UART10 OK'.ljust(16) + 'Hello 123'.ljust(48)
    feed(U1, b'\f' + b'A' * 16 + b'B\r\nC\nD\nE')
    assert visible() == ''.join(c.ljust(16) for c in 'BCDE')
    feed(U1, b'\fXMOTOR ON\r\nMOTOR ON!\n' + b'x'*100 + b'MOTOR ON\r')
    assert not motor()
    feed(U1, b'MOTOR ')
    m.dr[U1], m.sr[U1] = 0, 0xe8
    m.call('USART1_IRQHandler')
    feed(U1, b'ON\r')
    assert not motor()
    feed(U1, b'MOTOR ON')
    assert not motor()
    feed(U1, b'\r\n')
    assert motor()
    feed(U1, b'MOTOR OFF\n')
    assert not motor()
    m.put(m.sym['ms'], 0xfffffff0)
    feed(U1, b'MOTOR TEST\r\n')
    assert motor()
    m.put(m.sym['ms'], (0xfffffff0 + 1499) & 0xffffffff)
    m.call('panel_step')
    assert motor()
    m.put(m.sym['ms'], (0xfffffff0 + 1500) & 0xffffffff)
    m.call('panel_step')
    assert not motor()
    return dict(secondary_uart='BRR=69; exact bytes; motor isolated from USART3',
                screen='CRLF, printable ASCII, exact 16-column wrap and 4-line scroll',
                motor='PB8 low on reset, strict line parsing, on/off, 1500 ms pulse across tick wrap')

class Sensor:
    """Single, externally powered slave; reconstruct writes and reads bit by bit."""
    def __init__(self):
        self.seq=[];self.present=True;self.data=scratch(400);self.readbits=[];self.writebits=[]
        self.low=None;self.hold=(-1,-1);self.widths=[]
    def level(self,t):return int(self.low is None and not (self.present and self.hold[0]<=t<self.hold[1]))
    def drive(self,release,t):
        if not release:self.low=t;return
        if self.low is None:return
        width=t-self.low;self.low=None;self.widths.append(width)
        if width>=480:
            self.seq.append([]);self.readbits=[];self.writebits=[];self.hold=(t+15,t+190);return
        assert 1<=width<=15 or 60<=width<=120,width
        one=width<=15
        if self.readbits:
            assert one;self.hold=(-1,-1) if self.readbits.pop(0) else (t,t+35);return
        self.writebits.append(one)
        if len(self.writebits)==8:
            byte=sum(int(v)<<i for i,v in enumerate(self.writebits));self.seq[-1].append(byte);self.writebits=[]
            if self.seq[-1]==[0xcc,0xbe]:self.readbits=[v>>i&1 for v in self.data for i in range(8)]
def temp(m):
    bus=m.bus=Sensor();m.call('base_init');m.call('ow_init');buf=0x20002000;c=buf+100;sbuf=c+40
    m.u.mem_write(c,struct.pack('<iii',18,28,0)+b'\0'*12)
    assert m.call('start_sample')==1 and m.call('read_sample',buf)==1
    assert bytes(m.u.mem_read(buf,9))==bus.data and bus.seq==[[204,78,75,70,95],[204,68],[204,190]]
    bus.present=False;assert m.call('start_sample')==0
    rows=[]
    for raw,state_expected,shown in [(400,1,'25.0000'),(-162,2,'-10.1250'),(288,1,'18.0000'),(448,1,'28.0000'),(560,3,'35.0000'),(1360,3,'85.0000'),(-880,2,'-55.0000'),(2000,3,'125.0000')]:
        m.u.mem_write(buf,scratch(raw));assert m.call('accept_scratch',c,buf)==1
        # In the shipped Arm Compiler ABI, the 32-bit enum follows two pad bytes.
        assert m.val(c+16)==state_expected
        m.call('format_temp',sbuf,raw);got=bytes(m.u.mem_read(sbuf,14)).split(b'\0')[0].decode()
        assert got==shown;rows.append([got,['WAIT','OK','LOW','HIGH'][state_expected]])
    bad=bytearray(scratch(400));bad[8]^=1;m.u.mem_write(buf,bytes(bad));assert m.call('accept_scratch',c,buf)==0 and m.val(c+16)==5
    m.u.mem_write(buf,bytes(9));assert m.call('accept_scratch',c,buf)==0 and m.val(c+16)==6
    for _ in range(25):m.call('limits_key',c,2)
    assert m.val(c)==27 and m.val(c+4)==28
    m.call('limits_key',c,0);m.call('limits_key',c,1);assert m.val(c+4)==28
    return {'wire_transactions_hex':['CC 4E 4B 46 5F','CC 44','CC BE'],'sensor_absent':'rejected','CRC_error_and_zero_scratchpad':'rejected','temperatures':rows,'thresholds':'low<high enforced'}
def remote(m):
    # Call the real decoder in the shipped image. Timestamps represent demodulated edges.
    d,e=0x20002000,0x20002100;t=0xffff9000;events=[]
    def edge(dt,level):
        nonlocal t
        t=(t+dt)&0xffffffff
        if m.call('nec_edge',d,t,level,e):
            events.append(list(m.u.mem_read(e,3)))
    def frame(vals,mark=560):
        edge(33000,0);edge(9000,1);edge(4500,0)
        for b in vals:
            for bit in range(8):edge(mark,1);edge(1690 if b>>bit&1 else 560,0)
        edge(560,1)
    def repeat(gap):edge(gap,0);edge(9000,1);edge(2250,0);edge(560,1)
    m.call('nec_init',d);repeat(100);assert not events
    frame([0,255,69,186]);repeat(40000);repeat(170000);assert events==[[0,69,0],[0,69,1]]
    for bad in [[0,254,69,186],[0,255,69,185]]:frame(bad)
    frame([0,255,69,186],950);assert len(events)==2
    edge(20000,0);edge(600,1);edge(560,0);edge(560,1);assert len(events)==2
    for cmd in [70,71]:frame([0,255,cmd,255^cmd])
    assert events[-2:]==[[0,70,0],[0,71,0]]
    return {'decoded_events':events,'cases':'valid, both inverted-byte failures, bad mark, missing leader, fresh/stale/orphan repeat, recovery, 32-bit timestamp wrap'}
if __name__=='__main__':
    proj=ET.parse(next((BASE/'Keil5').glob('*.uvprojx')));results=[]
    for target in proj.findall('Targets/Target'):
        n=target.findtext('TargetName')
        for f in target.findall('Groups/Group/Files/File/FilePath'):assert (BASE/'Keil5'/f.text.replace('\\','/')).is_file(),f.text
        m=Image(n);res={10:uart,11:temp,12:remote}[NUM](m)
        if n=='PRECHIN_C8_USART1_IO':res.update(physical_panel_image(n))
        results.append({'target':n,'build':'0 errors, 0 warnings','hex_sha256':hashlib.sha256((BASE/'HEX'/(n+'.hex')).read_bytes()).hexdigest(),'vectors':m.vec,'checks':res})
    p=BASE/'Evidence/firmware_tests.json';p.write_text(json.dumps({'method':'Actual compiled ARM instructions with modeled MMIO/timestamps, plus HEX and ELF comparison. Not physical hardware.','targets':results},indent=2),encoding='utf-8');print('PASS',p)
