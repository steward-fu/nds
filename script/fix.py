#!/usr/bin/python3
import re
import sys
import subprocess

pattern = re.compile(
    r'^\s*([0-9a-fA-F]{8})\s+'
    r'((?:[0-9a-fA-F]{2}\s+){3}[0-9a-fA-F]{2})\s*'
)

with open('detour/disasm.S', 'r') as f:
    lines = f.readlines()

relist = [
    'vst1',
    'vtbl',
    'vld1',
    'vzip',
    'vcvt',
    'vcvt',
    'simdExpand',
    'param',
]

replace_list = [
    (
        r'@',
         ':'
    ),
    (
        r'vld1.32\s+\{d26\[\]-d27\[\]\},\s*\[r0\s+:32\]',
         'vld1.32 {d26[]-d27[]}, [r0]'
    ),
]

with open('detour/hook.S', 'w') as f:
    for line in lines:
        line = line.rstrip('\r\n')

        m = pattern.match(line)

        if m:
            addr, opcode = m.groups()
            original_asm = line[m.end():].strip()

            if any(keyword in original_asm for keyword in relist):
                r = subprocess.check_output(
                    ['dis_opcode', opcode],
                    text=True
                )
                asm = r.strip().split(None, 2)[2]
                asm = asm.split(';', 1)[0].strip()
            else:
                asm = original_asm

            if ',' in asm:
                asm = asm.replace(',', ', ')

            line = f'/* {addr} {opcode} */ {asm}'
            line = line.replace('\t', ' ')
            line = re.sub(r' +', ' ', line).strip()
            line = '    ' + line

        for old, new in replace_list:
            line = re.sub(old, new, line)

        f.write(line + '\n')
