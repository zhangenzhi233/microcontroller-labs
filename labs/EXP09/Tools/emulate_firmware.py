from pathlib import Path
import sys,struct,json
sys.path.insert(0,str(Path(__file__).parent/'pythonlibs'))
from unicorn import Uc,UC_ARCH_ARM,UC_MODE_THUMB,UC_MODE_MCLASS,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_READ
from unicorn.arm_const import UC_ARM_REG_SP,UC_ARM_REG_LR,UC_ARM_REG_PC,UC_ARM_REG_XPSR
from elftools.elf.elffile import ELFFile

ROOT=Path(__file__).resolve().parents[1]
class Firmware:
    def __init__(self,target):
        self.target=target;self.u=Uc(UC_ARCH_ARM,UC_MODE_THUMB|UC_MODE_MCLASS)
        for a,s in [(0x08000000,0x10000),(0x20000000,0x5000),(0x40000000,0x30000),(0xe000e000,0x2000)]:self.u.mem_map(a,s)
        with (ROOT/f'Keil5/Objects/{target}/{target}.axf').open('rb') as f:
            e=ELFFile(f);self.sym={s.name:s['st_value'] for s in e.get_section_by_name('.symtab').iter_symbols()}
            for s in e.iter_sections():
                if s['sh_flags']&2 and s['sh_type']=='SHT_PROGBITS':self.u.mem_write(s['sh_addr'],s.data())
        self.exti_pr=0;self.timer_sr={};self.mmio_writes=[]
        self.put(0x40021000,3);self.put(0x40021004,0);self.put(0x40010c08,0xffff)
        self.u.hook_add(UC_HOOK_MEM_WRITE,self.write)
        self.u.hook_add(UC_HOOK_MEM_READ,self.read)
        self.u.reg_write(UC_ARM_REG_SP,0x20004ff0);self.u.reg_write(UC_ARM_REG_XPSR,0x01000000)
        self.u.emu_start(self.sym['main'],0,count=8000)
    def val(self,a,size=4):return int.from_bytes(self.u.mem_read(a,size),'little')
    def put(self,a,v):self.u.mem_write(a,struct.pack('<I',v&0xffffffff))
    def variable(self,n):return self.val(self.sym[n],1 if n in ['muted','freq_index','duty_index'] else 4)
    def write(self,u,access,a,size,v,data):
        if a in [0x40010810,0x40010c10]:
            odr=a-4;self.put(odr,(self.val(odr)|(v&0xffff))&~(v>>16))
        elif a in [0x40010814,0x40010c14]:self.put(a-8,self.val(a-8)&~v)
        elif a==0x40010414:self.exti_pr&=~v
        elif a in [0x40000010,0x40000410,0x40000810,0x40012c10]:self.timer_sr[a]=self.timer_sr.get(a,0)&v
        elif a in [0x40000014,0x40000414,0x40000814,0x40012c14] and v&1:self.timer_sr[a-4]=self.timer_sr.get(a-4,0)|1
    def read(self,u,access,a,size,v,data):
        if a==0x40010414:self.put(a,self.exti_pr)
        if a in self.timer_sr:self.put(a,self.timer_sr[a])
    def resume(self,n=1500):self.u.emu_start(self.u.reg_read(UC_ARM_REG_PC)|1,0,count=n)
    def call(self,name):
        ctx=self.u.context_save()
        self.u.reg_write(UC_ARM_REG_LR,0x0800fff1)
        self.u.emu_start(self.sym[name],0x0800fff0,count=10000)
        assert self.u.reg_read(UC_ARM_REG_PC)==0x0800fff0,name
        self.u.context_restore(ctx)
    def tick(self,n):
        for _ in range(n):self.call('SysTick_Handler');self.resume()
    def input(self,k,pressed):
        pin=[0,1,10,11][k];old=self.val(0x40010c08);new=(old&~(1<<pin)) if pressed else (old|(1<<pin));self.put(0x40010c08,new)
        if pressed and old&(1<<pin):
            self.exti_pr|=1<<pin;self.call(['EXTI0_IRQHandler','EXTI1_IRQHandler','EXTI15_10_IRQHandler','EXTI15_10_IRQHandler'][k])
        self.resume()
    def press(self,k):self.input(k,True);self.tick(25);self.input(k,False);self.tick(25)
    def count(self,k):return self.val(self.sym['key_count']+4*k)
    def led(self,k):return not bool(self.val(0x4001080c)&(1<<(5+k)))

results=[]
for prefix in ['SIM_R6_','BOARD_C8_']:
    m=Firmware(prefix+'EXTI')
    assert m.variable('SystemCoreClock')==8000000
    assert m.val(0xe000e014)==7999
    assert m.val(0x40010400)&0xc03==0xc03
    assert m.val(0x4001040c)&0xc03==0xc03
    expected = [(True, False, False), (True, True, False),
                (True, True, True), (False, False, False)]
    def leds():
        return tuple(m.led(i) for i in range(3))
    assert leds() == expected[3]
    m.input(0, True); m.tick(19)
    assert leds() == expected[3] and m.count(0) == 0
    m.tick(1)
    assert leds() == expected[0] and m.count(0) == 1
    m.tick(240)
    assert leds() == expected[0] and m.count(0) == 1
    m.input(0, False); m.tick(25)
    observations = []
    for previous in range(4):
        for key in range(4):
            m.press(previous)
            assert leds() == expected[previous]
            m.press(key)
            assert leds() == expected[key]
            observations.append({'from_key': previous + 1, 'key': key + 1,
                                 'lit_after_release': [i+1 for i, lit in enumerate(leds()) if lit]})
    for key in range(4):
        m.press(key)
        m.tick(200)
        assert leds() == expected[key]
    # Both EXTI10 and 11 pending: shared ISR must service both.
    previous_counts = (m.count(2), m.count(3))
    m.put(0x40010c08,m.val(0x40010c08)&~0xc00);m.exti_pr=0xc00;m.call('EXTI15_10_IRQHandler');m.resume();m.tick(25)
    assert (m.count(2), m.count(3)) == tuple(n+1 for n in previous_counts)
    assert m.exti_pr == 0 and leds() == expected[3]
    results.append({'target':m.target,'tests':'all 16 key transitions, latched D1-D3, 20ms debounce, hold, shared IRQ both flags',
                    'transitions':observations,'pass':True})
    m=Firmware(prefix+'BUZZER');assert m.variable('muted')==1 and m.val(0x40012c34)==0
    assert m.val(0x40012c44)&0x8000
    m.press(3);assert m.variable('muted')==0 and m.val(0x40012c2c)==999 and m.val(0x40012c34)==500
    m.press(0);assert m.val(0x40012c2c)==499
    m.press(0);m.press(0);assert m.variable('freq_index')==3
    m.press(1);m.press(1);m.press(1);m.press(1);assert m.variable('freq_index')==0
    m.press(2);assert m.val(0x40012c34)==200
    m.press(2);assert m.val(0x40012c34)==500
    m.press(2);assert m.val(0x40012c34)==1000
    m.press(3);assert m.val(0x40012c34)==0
    results.append({'target':m.target,'tests':'PWM MOE, initial mute, 500-4000Hz clamps, 10/25/50% duty, mute','pass':True})
    for suffix,arr,period in [('TIM4_500ms' if prefix.startswith('BOARD') else 'TIM2_500ms',499,500),('TIM4_1s' if prefix.startswith('BOARD') else 'TIM2_1s',999,1000),('TIM3_250ms',249,250)]:
        m=Firmware(prefix+suffix);timer=suffix.split('_')[0];base={'TIM2':0x40000000,'TIM3':0x40000400,'TIM4':0x40000800}[timer]
        assert m.val(base+0x28)==7999 and m.val(base+0x2c)==arr
        assert m.val(base+0x0c)&1 and m.val(base)&1 and not m.timer_sr[base+0x10]&1
        assert m.variable('timer_irq_count')==0
        before=m.led(0);m.tick(200);assert m.led(0)!=before
        for i in range(4):
            m.timer_sr[base+0x10]=1;m.call(timer+'_IRQHandler');assert m.variable('timer_irq_count')==i+1 and m.led(1)==(i%2==0) and m.timer_sr[base+0x10]==0
        results.append({'target':m.target,'tests':'PSC/ARR, UG flag clearing, interrupt enabled, four ISR toggles, concurrent heartbeat','configured_interval_ms':period,'pass':True})
record={'method':'Unicorn executes actual ARM AXF instructions; MMIO flags/GPIO and interrupt arrivals are modeled by this harness. Not full Proteus or physical hardware timing measurement.','results':results}
(ROOT/'Evidence/cpu_emulation.json').write_text(json.dumps(record,indent=2),encoding='utf-8')
print(json.dumps(record,indent=2))
