# Venice Unleashed's crash dumps read without a debugger: whose each is (our server's, or the client's with the mod in it), the fault, the registers and the
# code addresses on the crashed thread's stack, as module+offset. Prints nothing else of the dump (it may hold the join link).
#   python tools/crashdump.py              every dump, a line each, the newest last
#   python tools/crashdump.py b7c38b2c     that one (the start of its name; several can be given) with its registers and stack
#   python tools/crashdump.py <file.dmp>   a dump elsewhere
import datetime
import glob
import os
import struct
import sys

FOLDER = os.path.join(os.environ.get('LOCALAPPDATA', ''), 'VeniceUnleashed', 'dumps')
SYSTEM = ('ntdll', 'kernel', 'ucrt', 'msvc', 'user32', 'win32u', 'inputhost', 'windows.storage')


class Dump:
    def __init__(self, path):
        self.b = b = open(path, 'rb').read()
        if b[:4] != b'MDMP':
            raise ValueError('not a minidump')
        count, at = struct.unpack_from('<II', b, 8)
        streams = {}
        for i in range(count):
            kind, _, rva = struct.unpack_from('<III', b, at + 12 * i)
            streams[kind] = rva
        self.modules, self.memory = [], []
        at = streams[4]
        for i in range(struct.unpack_from('<I', b, at)[0]):
            m = at + 4 + 108 * i
            base, size = struct.unpack_from('<QI', b, m)
            name = struct.unpack_from('<I', b, m + 20)[0]
            length = struct.unpack_from('<I', b, name)[0]
            self.modules.append((base, size, b[name + 4:name + 4 + length].decode('utf-16le').split('\\')[-1]))
        if 5 in streams:
            at = streams[5]
            self.memory = [struct.unpack_from('<QII', b, at + 4 + 16 * i) for i in range(struct.unpack_from('<I', b, at)[0])]
        self.code = None
        if 6 in streams:
            at = streams[6]
            self.code, _, _, self.address, params = struct.unpack_from('<IIQQI', b, at + 8)
            self.info = struct.unpack_from('<15Q', b, at + 40)[:params]
            context = struct.unpack_from('<I', b, at + 164)[0]
            names = 'edi esi ebx edx ecx eax ebp eip cs flags esp'.split()
            self.registers = dict(zip(names, struct.unpack_from('<11I', b, context + 0x9C)))  # (x86's CONTEXT)

    def where(self, address):
        for base, size, name in self.modules:
            if base <= address < base + size:
                return f'{name}+{address - base:X}'
        return f'{address:08X}'

    def word(self, address):
        for base, size, rva in self.memory:
            if base <= address and address + 4 <= base + size:
                return struct.unpack_from('<I', self.b, rva + address - base)[0]
        return None

    def whose(self):
        return 'client, the mod in it' if any(m[2].lower() == 'bf3vr.dll' for m in self.modules) else 'server (or a client without the mod)'

    def fault(self):
        if self.code is None:
            return 'no fault recorded'
        text = f'{self.code:08X} at {self.where(self.address)}'
        if self.code == 0xC0000005 and len(self.info) >= 2:
            text += f", {'writing' if self.info[0] == 1 else 'reading' if self.info[0] == 0 else 'running'} {self.info[1] & 0xFFFFFFFF:08X}"
        return text

    def stack(self, most=60):
        found, at = [], self.registers['esp']
        for i in range(0, 0x2400, 4):
            value = self.word(at + i)
            if value is None or len(found) >= most:
                break
            name = self.where(value)
            if '+' in name and not name.lower().startswith(SYSTEM):
                found.append(name)
        return found


def main(words):
    paths = sorted(glob.glob(os.path.join(FOLDER, '*.dmp')), key=os.path.getmtime)
    picked = [p for w in words for p in ([w] if os.path.isfile(w) else [q for q in paths if os.path.basename(q).startswith(w)])]
    if words and not picked:
        print('no such dump')
        return 1
    for path in picked or paths:
        when = datetime.datetime.fromtimestamp(os.path.getmtime(path)).strftime('%Y-%m-%d %H:%M:%S')
        try:
            dump = Dump(path)
        except (ValueError, KeyError, struct.error) as e:
            print(f'{when}  {os.path.basename(path)[:8]}  not read: {e}')
            continue
        print(f'{when}  {os.path.basename(path)[:8]}  {dump.whose()}: {dump.fault()}')
        if picked and dump.code is not None:
            print('  ' + ' '.join(f'{k}={v:08X}' for k, v in dump.registers.items() if k not in ('cs', 'flags')))
            print('  on its stack (old calls too, the newest first):')
            stack = dump.stack()
            for i in range(0, len(stack), 5):
                print('    ' + '  '.join(stack[i:i + 5]))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
