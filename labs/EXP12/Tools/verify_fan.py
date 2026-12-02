"""Exercise the compiled fan target through PA8 edges, PA11 wire slots and PB8."""
from unicorn import UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_PC


def verify_fan(m, bus, scratch):
    gpioa, gpiob = 0x40010800, 0x40010c00
    tim2, exti, uart = 0x40000000, 0x40010400, 0x40013800
    ir_pin = 1 << 8
    poll = m.sym['fan_poll'] & ~1
    m.bus = bus
    m.u.emu_start(m.sym['main'], poll, count=400000)
    assert m.u.reg_read(UC_ARM_REG_PC) == poll

    visits = []
    def on_poll(uc, address, size, user):
        visits.append(address)
        if len(visits) == 2:
            uc.emu_stop()
    m.u.hook_add(UC_HOOK_CODE, on_poll, None, poll, poll)

    def visit():
        # Run from one foreground poll to the next, including queued NEC events.
        visits.clear()
        m.u.emu_start(poll | 1, 0, count=500000)
        assert len(visits) == 2 and m.u.reg_read(UC_ARM_REG_PC) == poll

    def tick(ms):
        m.put(m.sym['ms'], ms)
        visit()

    def edge(delay, high):
        now = m.timer + delay
        while m.var('upper') != (now & 0xffff0000):
            m.put(tim2 + 0x10, 1)
            m.call('TIM2_IRQHandler')
        m.timer = now - 1  # This target advances one microsecond per CNT read.
        m.put(gpioa + 8, ir_pin if high else 0)
        m.put(exti + 0x14, ir_pin)
        m.call('EXTI9_5_IRQHandler')
        m.put(exti + 0x14, 0)

    def press(command=None, address=0):
        edge(33000, False)
        edge(9000, True)
        edge(2250 if command is None else 4500, False)
        if command is not None:
            for byte in (address, address ^ 255, command, command ^ 255):
                for bit in range(8):
                    edge(560, True)
                    edge(1690 if byte & (1 << bit) else 560, False)
        edge(560, True)
        visit()

    def screen():
        raw = bytes(m.u.mem_read(m.sym['screen'], 64)).decode('ascii')
        return [raw[i:i+16].rstrip() for i in range(0, 64, 16)]

    def state(auto, on):
        rows = screen()
        mode = 'AUTO' if auto else 'MANUAL'
        assert rows[0] == mode + '  FAN ' + ('ON' if on else 'OFF'), rows
        assert bool(m.val(gpiob + 12) & (1 << 8)) == on
        leds = ~m.val(gpioa + 12)
        assert bool(leds & 2) == on and bool(leds & 4) == auto

    def sample(at, data):
        bus.data = data
        tick(at)
        tick(at + 400)

    # Hardware profile and initial motor latch, without an attached OLED.
    assert b'NEC FAN READY\r\n' in bytes(m.tx[uart])
    assert m.val(uart + 8) == 69
    assert m.val(gpiob + 4) & 15 == 2
    assert (m.val(gpioa + 4) >> 12) & 15 == 6
    assert m.val(gpioa + 4) & 15 == 8 and m.val(exti) & ir_pin
    assert m.val(tim2 + 0x28) == 7 and m.val(tim2 + 0x2c) == 65535
    assert screen() == ['MANUAL  FAN OFF', 'TEMP WAIT', 'START 27 C', 'STOP  26 C']
    state(False, False)
    visit()             # conversion in flight, accept keys before the sample is ready
    press(0x45); state(False, True)
    press(0x45); state(False, True)
    press(); state(False, True)
    press(0x47); state(False, False)
    press(0x47); state(False, False)
    press(0x45, address=1); press(0x81); state(False, False)
    press(0x46); state(True, False)        # no valid sample yet
    press(); state(True, False)            # Mode must not toggle on long press
    bus.data = scratch(27 * 16)
    tick(399); state(True, False)
    tick(400); state(True, True)
    assert bus.seq[:3] == [[204,78,75,70,95],[204,68],[204,190]]
    sample(500, scratch(26 * 16 + 8)); state(True, True)
    assert screen()[1] == 'TEMP 26.5 C'
    sample(1000, scratch(26 * 16)); state(True, False)
    sample(1500, scratch(26 * 16 + 8)); state(True, False)
    press(0x15); state(True, True)         # threshold 26, reevaluate immediately
    press(); assert screen()[2] == 'START 26 C'
    press(0x09); state(True, True)         # threshold 27, inside band
    press(0x09); state(True, False)        # threshold 28, stop at 27
    sample(2000, scratch(30 * 16)); state(True, True)
    press(0x47); state(False, False)
    sample(2500, scratch(31 * 16)); state(False, False)
    press(0x46); state(True, True)
    damaged = bytearray(scratch(29 * 16))
    damaged[8] ^= 1
    sample(3000, bytes(damaged)); state(True, False)
    assert screen()[1] == 'TEMP DATA ERROR'
    sample(3500, scratch(29 * 16)); state(True, True)
    bus.present = False
    tick(4000); state(True, False)
    assert screen()[1] == 'TEMP NO SENSOR'
    press(0x45); state(False, True)
    tick(4500); state(False, True)
    press(0x44); press(); state(False, False)
    press(0x44); state(False, True)
    press(0x47); state(False, False)
    assert m.var('ir_overflow') == 0
    return {
        'input': 'Encoded NEC edges on PA8, including repeat, unknown command and foreign address; real PA11 1-Wire transactions',
        'manual': 'Boot OFF; repeated ON and OFF are idempotent; play toggles once; manual OFF persists at 31 C',
        'auto': '27 C starts, 26 C stops; both previous states retained at 26.5 C; threshold edits reevaluate immediately',
        'sensor': '375 ms conversion allowed; commands processed while converting; CRC and absent probe stop AUTO; recovery and manual operation verified',
        'outputs': 'PB8 motor drive, D2/D3 indicators, four 16-character OLED text rows in RAM and USART1 at 115200, no physical board',
    }
