"""Run against the packaged Cortex-M3 AXF/HEX: pip install unicorn pyelftools"""
from pathlib import Path
import json,struct,hashlib,xml.etree.ElementTree as ET
from unicorn import Uc,UC_ARCH_ARM,UC_MODE_THUMB,UC_MODE_MCLASS,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE
from unicorn.arm_const import *
from elftools.elf.elffile import ELFFile
import sys
BASE=Path(__file__).resolve().parents[1] if not sys.argv[1:] else Path(sys.argv[1])
NUM=int(next((BASE/'Keil5').glob('*.uvprojx')).stem[3:])
PERIPHERAL_BASE = 0x40000000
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
        self.mmio = bytearray(0x30000)
        self.u=Uc(UC_ARCH_ARM,UC_MODE_THUMB|UC_MODE_MCLASS)
        self.u.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_M3)
        for a,l in [(0x08000000,65536),(0x20000000,20480),(0xe000e000,0x2000)]:self.u.mem_map(a,l)
        self.u.mmio_map(PERIPHERAL_BASE, len(self.mmio), self.mmio_read, None, self.mmio_write, None)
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
        self.board=n.startswith(('BOARD', 'PRECHIN_C8_IR'))
        assert min(self.mem)==0x08000000 and max(self.mem)<0x08000000+(0x10000 if self.board else 0x8000)
        assert 0x20000000<self.val(0x08000000)<=0x20000000+(0x5000 if self.board else 0x2800)
        vec={'Reset_Handler':1,'SysTick_Handler':15}
        if NUM==10:vec[('USART3' if 'USART3' in n else 'USART1')+'_IRQHandler']=55 if 'USART3' in n else 53
        if NUM==12:
            vec['TIM2_IRQHandler']=44
            if n.startswith('PRECHIN_C8_IR'):
                vec['EXTI9_5_IRQHandler']=39
            else:
                vec['EXTI0_IRQHandler']=22
        for s,i in vec.items():assert self.val(0x08000000+4*i)==self.sym[s],(n,s)
        self.vec=vec;self.tx={U1:[],U2:[],U3:[]};self.sr={u:0xc0 for u in self.tx};self.dr={u:0 for u in self.tx}
        self.put(0x40021000,3); self.put(0x40010c08,0xffff);self.timer=0
        self.bus=None

        self.u.reg_write(UC_ARM_REG_SP,0x20002780);self.u.reg_write(UC_ARM_REG_XPSR,0x01000000)
    def val(self, address, size=4):
        offset = address - PERIPHERAL_BASE
        if 0 <= offset < len(self.mmio):
            return int.from_bytes(self.mmio[offset:offset + size], 'little')
        return int.from_bytes(self.u.mem_read(address, size), 'little')

    def put(self, address, value):
        data = struct.pack('<I', value & 0xffffffff)
        offset = address - PERIPHERAL_BASE
        if 0 <= offset < len(self.mmio):
            self.mmio[offset:offset + 4] = data
        else:
            self.u.mem_write(address, data)

    # Back peripheral registers with a device region. GPIO alias writes must
    # remain a single modeled bus operation, including in Thumb IT blocks.
    def mmio_read(self, uc, offset, size, user):
        address = PERIPHERAL_BASE + offset
        self.read(uc, None, address, size, None, user)
        return self.val(address, size)

    def mmio_write(self, uc, offset, size, value, user):
        self.write(uc, None, PERIPHERAL_BASE + offset, size, value, user)
        self.mmio[offset:offset + size] = value.to_bytes(size, 'little')

    def write(self,u,op,a,size,v,user):
        if a in (0x40010810,0x40010c10):self.put(a-4,(self.val(a-4)|v&65535)&~(v>>16))
        if a in (0x40010814,0x40010c14):self.put(a-8,self.val(a-8)&~v)
        if self.bus and self.n=='PRECHIN_C8_IR_FAN' and a in (0x40010810,0x40010814) and v & (1<<11):
            self.bus.drive(a==0x40010810,self.timer)
        elif self.bus and self.n!='PRECHIN_C8_IR_FAN' and a==0x40010c00 and (v>>20)&15 in (4,6,8):
            self.bus.drive((v>>20)&15!=6,self.timer)
        if a-4 in self.tx:
            p=a-4;self.tx[p].append(v&255)
    def read(self,u,op,a,size,v,user):
        if a in self.sr:self.put(a,self.sr[a])
        if a-4 in self.sr:
            p=a-4;self.put(a,self.dr[p]);self.sr[p]&=~0x2f
        if self.bus and self.n=='PRECHIN_C8_IR_FAN' and a==0x40010808:
            self.put(a, (self.val(a) & ~(1<<11)) | (self.bus.level(self.timer)<<11))
        elif self.bus and self.n!='PRECHIN_C8_IR_FAN' and a==0x40010c08:
            self.put(a,0xffdf|(self.bus.level(self.timer)<<5))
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
def prechin_ir(m):
    """Inject demodulated edges at PA8 and run the actual ISR and main loop."""
    gpioa, gpiob = 0x40010800, 0x40010C00
    exti, tim2, tim3 = 0x40010400, 0x40000000, 0x40000400
    ir = 1 << 8
    m.begin()
    assert bytes(m.tx[U1]) == b'NEC READY\r\n'
    assert m.val(U1 + 8) == 833             # USART1, 8 MHz / 9600
    assert m.val(gpioa + 4) & 15 == 8       # PA8 input with pull-up
    assert m.val(gpioa + 12) & ir
    assert m.val(0x40010010) & 15 == 0       # AFIO_EXTICR3 maps EXTI8 to port A
    assert all(m.val(exti + offset) & ir for offset in (0, 8, 12))
    assert m.val(gpioa) & 0xFFF == 0x222    # D1, D2, D3 push-pull
    assert m.val(gpiob) & 15 == 10           # PB0 alternate-function push-pull
    assert m.val(tim2 + 0x28) == 7 and m.val(tim2 + 0x2C) == 65535
    assert m.val(tim3 + 0x28) == 7 and m.val(tim3 + 0x2C) == 499
    assert m.val(tim3 + 0x1C) & 0x70 == 0x60 and m.val(tim3 + 0x20) & 0x100
    assert m.val(tim3) & 1 and m.val(tim3 + 0x3C) == 0
    assert m.val(gpioa + 12) & 7 == 7

    def resume_main():
        pc = m.u.reg_read(UC_ARM_REG_PC)
        m.u.emu_start(pc | 1, 0, count=9000)

    for _ in range(200):
        m.call('SysTick_Handler')
    resume_main()
    assert m.val(gpioa + 12) & 7 == 6       # Only the running indicator changed

    now = 0
    def edge(delay, high):
        nonlocal now
        old = now
        now += delay
        if now // 65536 != old // 65536:
            m.put(tim2 + 0x10, 1)
            m.call('TIM2_IRQHandler')
        m.timer = now - 16                   # Image.read advances CNT by 16
        m.put(gpioa + 8, ir if high else 0)
        m.put(exti + 0x14, ir)
        m.call('EXTI9_5_IRQHandler')
        m.put(exti + 0x14, 0)                # Model the write-one-to-clear PR

    def frame(address, command, repeat):
        edge(33000, False)
        edge(9000, True)
        edge(2250 if repeat else 4500, False)
        if not repeat:
            for byte in (address, address ^ 255, command, command ^ 255):
                for bit in range(8):
                    edge(560, True)
                    edge(1690 if byte & (1 << bit) else 560, False)
        edge(560, True)
        resume_main()

    # Read the physical profile so a different handset can use the same test.
    profile = (BASE / 'Keil5/User/board.h').read_text(encoding='utf-8').split('#else', 1)[0]
    keys = {}
    for line in profile.splitlines():
        fields = line.split()
        if len(fields) >= 3 and fields[0] == '#define':
            name = fields[1]
            if name == 'IR_ADDRESS' or name.startswith('IR_COMMAND_'):
                keys[name] = int(fields[2].rstrip('uU'), 0)
    address = keys['IR_ADDRESS']
    d2, d3, buzzer = (keys['IR_COMMAND_' + name] for name in ('D2', 'D3', 'BUZZER'))
    assert len({d2, d3, buzzer}) == 3
    other = next(code for code in range(256) if code not in (d2, d3, buzzer))
    lines = []
    cases = [
        (address, d2, False, 1), (address, d2, True, 1),
        (address, d3, False, 3), (address, buzzer, False, 7),
        (address, buzzer, True, 7), (address ^ 1, d2, False, 7),
        (address, other, False, 7), (address, d2, False, 6),
        (address, d3, False, 4), (address, buzzer, False, 0),
    ]
    for address, command, repeat, mask in cases:
        m.tx[U1].clear()
        frame(address, command, repeat)
        prefix = 'REP' if repeat else 'KEY'
        expected = (f'{prefix} {address:02X} {address ^ 255:02X} '
                    f'{command:02X} {command ^ 255:02X} OUT={mask:02X}\r\n')
        line = bytes(m.tx[U1]).decode('ascii')
        assert line == expected, (line, expected)
        assert (((~m.val(gpioa + 12)) >> 1) & 3) == (mask & 3)
        assert m.val(tim3 + 0x3C) == (250 if mask & 4 else 0)
        lines.append(line.strip())
    return {'input': 'Modeled PA8 edges through EXTI8, including TIM2 wrap',
            'outputs': 'PA0 heartbeat, active-low PA1/PA2, PB0 TIM3_CH3 2 kHz',
            'uart_lines': lines}

if __name__=='__main__':
    proj=ET.parse(next((BASE/'Keil5').glob('*.uvprojx')));results=[]
    for target in proj.findall('Targets/Target'):
        n=target.findtext('TargetName')
        for f in target.findall('Groups/Group/Files/File/FilePath'):assert (BASE/'Keil5'/f.text.replace('\\','/')).is_file(),f.text
        m=Image(n);res={10:uart,11:temp,12:remote}[NUM](m)
        if n=='PRECHIN_C8_IR':
            res['board_io']=prechin_ir(m)
        if n=='PRECHIN_C8_IR_FAN':
            from verify_fan import verify_fan
            res['fan']=verify_fan(m, Sensor(), scratch)
        results.append({'target':n,'build':'0 errors, 0 warnings','hex_sha256':hashlib.sha256((BASE/'HEX'/(n+'.hex')).read_bytes()).hexdigest(),'vectors':m.vec,'checks':res})
    p=BASE/'Evidence/firmware_tests.json';p.write_text(json.dumps({'method':'Actual compiled ARM instructions with modeled MMIO/timestamps, plus HEX and ELF comparison. Not physical hardware.','targets':results},indent=2),encoding='utf-8');print('PASS',p)
