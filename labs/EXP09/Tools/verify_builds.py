from pathlib import Path
import sys,json,hashlib,struct
from lxml import etree as E
sys.path.insert(0,str(Path(__file__).parent/'pythonlibs'))
from elftools.elf.elffile import ELFFile
root=Path(__file__).resolve().parents[1]; project=E.parse(str(root/'Keil5/Exp09_Interrupt.uvprojx'))
targets=json.loads((root/'Tools/targets.json').read_text()); checks=[]
for name in targets:
    log=(root/f'Keil5/Logs/{name}.log').read_text(errors='replace');assert '0 Error(s), 0 Warning(s).' in log
    memory={};base=0;eof=False;p=root/f'HEX/{name}.hex'
    assert p.read_bytes()==(root/f'Keil5/Objects/{name}/{name}.hex').read_bytes()
    for line in p.read_text().splitlines():
        b=bytes.fromhex(line[1:]);assert line[0]==':' and sum(b)%256==0 and len(b)==b[0]+5
        n,a,typ=b[0],int.from_bytes(b[1:3],'big'),b[3]
        if typ==0:
            for i,v in enumerate(b[4:4+n]):memory[base+a+i]=v
        elif typ==4:base=int.from_bytes(b[4:6],'big')<<16
        elif typ==1:eof=True
    size=0x10000 if name.startswith('BOARD') else 0x8000;ram=0x5000 if name.startswith('BOARD') else 0x2800
    assert eof and min(memory)==0x08000000 and max(memory)<0x08000000+size
    word=lambda o:struct.unpack('<I',bytes(memory[0x08000000+o+i] for i in range(4)))[0]
    assert 0x20000000<word(0)<=0x20000000+ram and word(0)%8==0 and word(4)&1
    with (root/f'Keil5/Objects/{name}/{name}.axf').open('rb') as f:
        e=ELFFile(f);sym={s.name:s['st_value'] for s in e.get_section_by_name('.symtab').iter_symbols()}
    vectors={'SysTick_Handler':15}
    if name.endswith(('EXTI','BUZZER')):vectors.update({'EXTI0_IRQHandler':22,'EXTI1_IRQHandler':23,'EXTI15_10_IRQHandler':56})
    else:
        tim=name.split('_')[2];vectors[tim+'_IRQHandler']={'TIM2':44,'TIM3':45,'TIM4':46}[tim]
    for symbol,index in vectors.items():assert word(index*4)==sym[symbol],(name,symbol)
    target=next(t for t in project.findall('Targets/Target') if t.findtext('TargetName')==name)
    files=[f.findtext('FilePath') for f in target.findall('Groups/Group/Files/File')]
    for fp in files:assert (root/'Keil5'/fp.replace('\\','/')).is_file(),fp
    assert any(('startup_stm32f10x_md.s' if name.startswith('BOARD') else 'startup_stm32f10x_ld.s') in fp for fp in files)
    checks.append({'target':name,'bytes':len(memory),'build':'0 errors, 0 warnings','hex_checksum':'passed','vectors':vectors,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()})
data={'targets':checks,'physical_hardware_tested':False}
(root/'Evidence/build_verification.json').write_text(json.dumps(data,indent=2),encoding='utf-8')
print('PASS: 10 builds, checksums, Flash/RAM limits, actual ISR vectors, project source paths')
